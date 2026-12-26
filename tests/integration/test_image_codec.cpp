// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <propidl.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <atomic>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <new>
#include <string>
#include <string_view>
#include <vector>

#include "disk_calls.hpp"
#include "import_table.hpp"
#include "refused_memory.hpp"
#include "render/image_codec.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "vast_picture.hpp"
#include "win/content.hpp"

using namespace polarpins;
using Microsoft::WRL::ComPtr;
using render::ImageError;
using test::ScratchFolder;

namespace {

// A JPEG with an EXIF orientation, the way cameras store pictures taken upright.
bool SaveJpegWithOrientation(const std::filesystem::path& path, const core::PixelBuffer& image,
                             USHORT orientation) {
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> properties;
    ComPtr<IWICMetadataQueryWriter> metadata;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) ||
        FAILED(factory->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(&frame, &properties)) ||
        FAILED(frame->Initialize(properties.Get())) ||
        FAILED(frame->SetSize(static_cast<UINT>(image.width), static_cast<UINT>(image.height))) ||
        FAILED(frame->GetMetadataQueryWriter(&metadata))) {
        return false;
    }
    PROPVARIANT value;
    PropVariantInit(&value);
    value.vt = VT_UI2;
    value.uiVal = orientation;
    if (FAILED(metadata->SetMetadataByName(L"/app1/ifd/{ushort=274}", &value))) {
        return false;
    }
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    const UINT stride = (static_cast<UINT>(image.width) * 3 + 3) & ~3u;
    std::vector<BYTE> bgr(static_cast<size_t>(stride) * image.height);
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const std::uint32_t pixel = test::PixelAt(image, x, y);
            for (int c = 0; c < 3; ++c) {
                bgr[static_cast<size_t>(y) * stride + x * 3 + c] =
                    static_cast<BYTE>(test::Channel(pixel, c));
            }
        }
    }
    return SUCCEEDED(frame->SetPixelFormat(&format)) &&
           IsEqualGUID(format, GUID_WICPixelFormat24bppBGR) &&
           SUCCEEDED(frame->WritePixels(static_cast<UINT>(image.height), stride,
                                        static_cast<UINT>(bgr.size()), bgr.data())) &&
           SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

// A PNG whose rows are stored in seven passes, each finer than the one before, as for a page
// that shows a picture while it still arrives. WIC holds such a picture whole while it reads it.
bool SaveInterlacedPng(const std::filesystem::path& path, const core::PixelBuffer& image) {
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> properties;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) ||
        FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(&frame, &properties))) {
        return false;
    }
    wchar_t name[] = L"InterlaceOption";
    PROPBAG2 option{};
    option.pstrName = name;
    VARIANT interlaced;
    VariantInit(&interlaced);
    interlaced.vt = VT_BOOL;
    interlaced.boolVal = VARIANT_TRUE;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    const UINT width = static_cast<UINT>(image.width);
    const UINT height = static_cast<UINT>(image.height);
    return SUCCEEDED(properties->Write(1, &option, &interlaced)) &&
           SUCCEEDED(frame->Initialize(properties.Get())) &&
           SUCCEEDED(frame->SetSize(width, height)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
           IsEqualGUID(format, GUID_WICPixelFormat32bppBGRA) &&
           SUCCEEDED(frame->WritePixels(
               height, width * 4, width * height * 4,
               reinterpret_cast<BYTE*>(const_cast<std::uint32_t*>(image.pixels.data())))) &&
           SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

// A piece of memory as large as the pixels of a picture that a test decodes or saves whole,
// and larger than anything else that the codec asks for.
constexpr std::size_t kMuchMemory = 1024 * 1024;

// WIC asks the C runtime of Windows for its memory, through a table of its own, so
// test::RefusedMemory does not see what it asks for. While one of these lives, WIC is refused
// every piece of at least so many bytes. There is one of them at a time.
std::atomic<std::size_t> g_refusedToWicFrom{static_cast<std::size_t>(-1)};
std::atomic<std::size_t> g_refusedToWic{0};
void*(__cdecl* g_mallocOfWic)(std::size_t) = nullptr;

void* __cdecl MallocRefusedToWic(std::size_t size) {
    if (size >= g_refusedToWicFrom.load()) {
        ++g_refusedToWic;
        return nullptr;
    }
    return g_mallocOfWic(size);
}

class MemoryRefusedToWic {
public:
    explicit MemoryRefusedToWic(std::size_t atLeast) {
        // WIC is loaded once there is a codec. The first name is the one under which the WIC of
        // Windows 11 asks, the second the plain one.
        const HMODULE library = GetModuleHandleW(L"windowscodecs.dll");
        for (const char* name : {"_o_malloc", "malloc"}) {
            void** const slot = library ? test::ImportSlot(name, library) : nullptr;
            if (!slot) {
                continue;
            }
            // The function needs the one that was there, so that comes first.
            g_mallocOfWic = reinterpret_cast<decltype(g_mallocOfWic)>(*slot);
            g_refusedToWic = 0;
            g_refusedToWicFrom = atLeast;
            test::ExchangeImport(name, reinterpret_cast<void*>(&MallocRefusedToWic), library);
            library_ = library;
            name_ = name;
            break;
        }
    }
    ~MemoryRefusedToWic() {
        if (name_) {
            g_refusedToWicFrom = static_cast<std::size_t>(-1);
            test::ExchangeImport(name_, reinterpret_cast<void*>(g_mallocOfWic), library_);
        }
    }
    MemoryRefusedToWic(const MemoryRefusedToWic&) = delete;
    MemoryRefusedToWic& operator=(const MemoryRefusedToWic&) = delete;

    // Whether WIC asks in a way that this knows. If not, nothing is refused.
    bool placed() const { return name_ != nullptr; }
    // How many pieces were refused.
    std::size_t refused() const { return g_refusedToWic.load(); }

private:
    HMODULE library_ = nullptr;
    const char* name_ = nullptr;
};

}  // namespace

TEST(PngKeepsEveryPixel) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.ok());
    core::PixelBuffer image = test::SolidPicture(3, 2, test::kRed);
    image.pixels[1] = test::kGreen;
    image.pixels[5] = test::kBlue;
    CHECK(codec.SavePng(folder / L"exact.png", image));
    const render::DecodedImage decoded = codec.Decode(folder / L"exact.png", 100, {});
    CHECK(decoded.error == ImageError::None);
    CHECK(decoded.fullWidth == 3 && decoded.fullHeight == 2);
    CHECK(decoded.pixels.width == 3 && decoded.pixels.height == 2);
    CHECK(decoded.pixels.pixels == image.pixels);
}

TEST(PngKeepsTranslucency) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    // Half-transparent red, premultiplied, and a fully transparent pixel.
    core::PixelBuffer image = test::SolidPicture(2, 1, 0x80400000);
    image.pixels[1] = test::kClear;
    CHECK(codec.SavePng(folder / L"glass.png", image));
    const render::DecodedImage decoded = codec.Decode(folder / L"glass.png", 100, {});
    CHECK(test::CloseTo(test::PixelAt(decoded.pixels, 0, 0), 0x80400000, 1));
    CHECK(test::PixelAt(decoded.pixels, 1, 0) == test::kClear);
}

TEST(JpegKeepsColorsClose) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.SaveJpeg(folder / L"blue.jpg", test::SolidPicture(16, 16, 0xFF2040C0)));
    const render::DecodedImage decoded = codec.Decode(folder / L"blue.jpg", 100, {});
    CHECK(decoded.error == ImageError::None);
    CHECK(test::AllCloseTo(decoded.pixels, 0xFF2040C0, 8));
}

TEST(JpegPutsTransparencyOnWhite) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.SaveJpeg(folder / L"clear.jpg", test::SolidPicture(16, 16, test::kClear)));
    CHECK(test::AllCloseTo(codec.Decode(folder / L"clear.jpg", 100, {}).pixels, test::kWhite, 3));
}

TEST(DecodeShrinksToTheLongerSide) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.SavePng(folder / L"wide.png", test::SolidPicture(200, 100, test::kGreen)));
    const render::DecodedImage reduced = codec.Decode(folder / L"wide.png", 50, {});
    CHECK(reduced.pixels.width == 50 && reduced.pixels.height == 25);
    CHECK(reduced.fullWidth == 200 && reduced.fullHeight == 100);
    CHECK(test::AllCloseTo(reduced.pixels, test::kGreen, 1));
    // Never larger than the picture itself.
    const render::DecodedImage large = codec.Decode(folder / L"wide.png", 1000, {});
    CHECK(large.pixels.width == 200 && large.pixels.height == 100);
}

// Others count the side, from numbers that may come from a file. A side below zero was taken
// for a width and a height of billions of pixels.
TEST(DecodeGivesOnePixelForASideThatIsNone) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.SavePng(folder / L"wide.png", test::SolidPicture(200, 100, test::kGreen)));
    CHECK(codec.SaveJpeg(folder / L"large.jpg", test::SolidPicture(2000, 1000, test::kGreen)));
    for (const wchar_t* name : {L"wide.png", L"large.jpg"}) {
        const int fullWidth = codec.Decode(folder / name, 100, {}).fullWidth;
        for (const int side : {0, -1, -980, INT_MIN}) {
            const std::wstring what = std::format(L"{} for {}", name, side);
            const render::DecodedImage decoded = codec.Decode(folder / name, side, {});
            CHECK_FOR(decoded.error == ImageError::None, what);
            CHECK_FOR(decoded.pixels.width == 1 && decoded.pixels.height == 1, what);
            CHECK_FOR(decoded.pixels.pixels.size() == 1, what);
            CHECK_FOR(decoded.fullWidth == fullWidth, what);
        }
    }
}

TEST(DecodeCutsTheCrop) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(
        codec.SavePng(folder / L"split.png", test::SplitPicture(100, 50, test::kBlue, test::kRed)));
    const core::CropRatio rightHalf{0.5f, 0, 0.5f, 1};
    const render::DecodedImage decoded = codec.Decode(folder / L"split.png", 1000, rightHalf);
    CHECK(decoded.fullWidth == 50 && decoded.fullHeight == 50);
    CHECK(decoded.pixels.width == 50 && decoded.pixels.height == 50);
    CHECK(test::AllCloseTo(decoded.pixels, test::kRed, 0));
    // The size limit applies to the cropped part.
    const render::DecodedImage reduced = codec.Decode(folder / L"split.png", 25, rightHalf);
    CHECK(reduced.pixels.width == 25 && reduced.pixels.height == 25);
    CHECK(reduced.fullWidth == 50);
}

TEST(DecodeTurnsPicturesByTheirExifOrientation) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    // Orientation 6: turn 90 degrees clockwise to show it, so the left side ends up on top.
    CHECK(SaveJpegWithOrientation(folder / L"camera.jpg",
                                  test::SplitPicture(64, 32, test::kBlue, test::kRed), 6));
    const render::DecodedImage decoded = codec.Decode(folder / L"camera.jpg", 1000, {});
    CHECK(decoded.error == ImageError::None);
    CHECK(decoded.fullWidth == 32 && decoded.fullHeight == 64);
    CHECK(decoded.pixels.width == 32 && decoded.pixels.height == 64);
    CHECK(test::CloseTo(test::PixelAt(decoded.pixels, 16, 8), test::kBlue, 12));
    CHECK(test::CloseTo(test::PixelAt(decoded.pixels, 16, 56), test::kRed, 12));
}

// A JPEG much larger than the picture asked for is reduced by its decoder
// before it is scaled, which no other format is.
TEST(LargeJpegShrinksToTheSamePictureAsAPng) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const core::PixelBuffer image = test::SplitPicture(1600, 1200, test::kBlue, test::kRed);
    CHECK(codec.SaveJpeg(folder / L"camera.jpg", image, 1.0f));
    CHECK(codec.SavePng(folder / L"camera.png", image));
    const render::DecodedImage jpeg = codec.Decode(folder / L"camera.jpg", 100, {});
    const render::DecodedImage png = codec.Decode(folder / L"camera.png", 100, {});
    CHECK(jpeg.error == ImageError::None);
    CHECK(jpeg.fullWidth == 1600 && jpeg.fullHeight == 1200);
    CHECK(jpeg.pixels.width == 100 && jpeg.pixels.height == 75);
    CHECK(png.pixels.width == 100 && png.pixels.height == 75);
    if (jpeg.pixels.width != 100 || jpeg.pixels.height != 75 || png.pixels.width != 100 ||
        png.pixels.height != 75) {
        return;
    }
    // The two colors meet between columns 49 and 50, where JPEG blurs them a little.
    bool same = true;
    bool inPlace = true;
    for (int y = 0; y < 75; ++y) {
        for (int x = 0; x < 100; ++x) {
            if (x >= 48 && x <= 51) {
                continue;
            }
            const std::uint32_t pixel = test::PixelAt(jpeg.pixels, x, y);
            same = same && test::CloseTo(pixel, test::PixelAt(png.pixels, x, y), 12);
            inPlace = inPlace && test::CloseTo(pixel, x < 50 ? test::kBlue : test::kRed, 12);
        }
    }
    CHECK(same);
    CHECK(inPlace);
}

TEST(LargeJpegIsStillTurnedAndCropped) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(SaveJpegWithOrientation(folder / L"upright.jpg",
                                  test::SplitPicture(1600, 800, test::kBlue, test::kRed), 6));
    const render::DecodedImage turned = codec.Decode(folder / L"upright.jpg", 100, {});
    CHECK(turned.error == ImageError::None);
    CHECK(turned.fullWidth == 800 && turned.fullHeight == 1600);
    CHECK(turned.pixels.width == 50 && turned.pixels.height == 100);
    if (turned.pixels.width == 50 && turned.pixels.height == 100) {
        CHECK(test::CloseTo(test::PixelAt(turned.pixels, 25, 20), test::kBlue, 12));
        CHECK(test::CloseTo(test::PixelAt(turned.pixels, 25, 80), test::kRed, 12));
    }

    // The top half of the picture as it is shown, which is the left one as it is stored.
    const core::CropRatio topHalf{0, 0, 1, 0.5f};
    const render::DecodedImage cropped = codec.Decode(folder / L"upright.jpg", 100, topHalf);
    CHECK(cropped.fullWidth == 800 && cropped.fullHeight == 800);
    CHECK(cropped.pixels.width == 100 && cropped.pixels.height == 100);
    if (cropped.pixels.width == 100 && cropped.pixels.height == 100) {
        CHECK(test::CloseTo(test::PixelAt(cropped.pixels, 50, 50), test::kBlue, 12));
        CHECK(test::CloseTo(test::PixelAt(cropped.pixels, 50, 90), test::kBlue, 12));
    }
}

// A picture can be too large for the memory of the computer, which is then refused: for its
// pixels, for turning them as the camera says, and for cutting the crop out of them. Only the
// first refusal was caught. The others ended the program from a thread of the loader.
TEST(DecodeGivesAnErrorWhenMemoryIsRefused) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    REQUIRE(SaveJpegWithOrientation(folder / L"camera.jpg",
                                    test::SplitPicture(1200, 800, test::kBlue, test::kRed), 6));
    const core::CropRatio topHalf{0, 0, 1, 0.5f};
    std::size_t pieces = 0;
    for (std::size_t which = 0;; ++which) {
        REQUIRE(which < 20);
        const std::wstring what = std::format(L"piece {}", which);
        const test::RefusedMemory memory(kMuchMemory, which);
        render::DecodedImage decoded;
        bool thrown = false;
        try {
            decoded = codec.Decode(folder / L"camera.jpg", INT_MAX, topHalf);
        } catch (const std::bad_alloc&) {
            thrown = true;
        }
        CHECK_FOR(!thrown, what);
        if (memory.refused() == 0) {
            CHECK(decoded.error == ImageError::None);
            CHECK(decoded.pixels.width == 800 && decoded.pixels.height == 600);
            break;
        }
        ++pieces;
        // Nothing is wrong with the file, and the error says so.
        CHECK_FOR(decoded.error == ImageError::TooLarge, what);
        CHECK_FOR(decoded.pixels.empty(), what);
    }
    // The pixels, the turned ones and the cut ones.
    CHECK_EQ(pieces, std::size_t{3});
}

// WIC reads most pictures some rows at a time and asks for little memory of its own, whatever
// their size. An interlaced PNG it holds whole. Refused the memory for that, it says so, and
// that was taken for a picture of a format that the program does not know.
TEST(DecodeSaysWhenWicWasRefusedItsMemory) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    REQUIRE(SaveInterlacedPng(folder / L"interlaced.png",
                              test::SplitPicture(1200, 800, test::kBlue, test::kRed)));
    {
        const MemoryRefusedToWic memory(kMuchMemory);
        // If this fails, the WIC of this Windows asks for its memory in another way, which
        // the class above has to learn.
        REQUIRE(memory.placed());
        const render::DecodedImage decoded = codec.Decode(folder / L"interlaced.png", 100, {});
        CHECK(memory.refused() > 0);
        CHECK(decoded.error == ImageError::TooLarge);
        CHECK(decoded.pixels.empty());
    }
    const render::DecodedImage decoded = codec.Decode(folder / L"interlaced.png", 100, {});
    CHECK(decoded.error == ImageError::None);
    CHECK(decoded.fullWidth == 1200 && decoded.pixels.width == 100);
}

// WIC is told in 32 bits how many bytes there is room for. For a picture of 2^30 pixels that
// number is 2^32 and was cut to nothing, after 4 GB had been asked for and filled with zeros.
TEST(DecodeAsksForNoMemoryForAPictureThatWicCannotGiveWhole) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    REQUIRE(test::SaveBlankPng(folder / L"vast.png", 32768, 32768));
    {
        const test::RefusedMemory memory(1024 * kMuchMemory, test::RefusedMemory::kEvery);
        const render::DecodedImage whole = codec.Decode(folder / L"vast.png", INT_MAX, {});
        CHECK(whole.error == ImageError::TooLarge);
        CHECK(whole.pixels.empty());
        CHECK_EQ(memory.asked(), std::size_t{0});
    }
    // One row less, and WIC can be told.
    REQUIRE(test::SaveBlankPng(folder / L"large.png", 32768, 32767));
    {
        const test::RefusedMemory memory(1024 * kMuchMemory, test::RefusedMemory::kEvery);
        const render::DecodedImage whole = codec.Decode(folder / L"large.png", INT_MAX, {});
        CHECK(whole.error == ImageError::TooLarge);
        CHECK_EQ(memory.asked(), std::size_t{1});
    }
}

TEST(SavingGivesFalseWhenMemoryIsRefused) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const core::PixelBuffer old = test::SolidPicture(4, 4, test::kRed);
    const core::PixelBuffer image = test::SolidPicture(800, 600, 0x80400000);
    for (const wchar_t* name : {L"00001.png", L"00001.jpg"}) {
        const std::filesystem::path path = folder / name;
        const bool isPng = path.extension() == L".png";
        const auto save = [&](const core::PixelBuffer& pixels) {
            return isPng ? codec.SavePng(path, pixels) : codec.SaveJpeg(path, pixels);
        };
        REQUIRE(save(old));
        const std::string before = test::ReadBytes(path);
        std::size_t pieces = 0;
        for (std::size_t which = 0;; ++which) {
            REQUIRE(which < 20);
            const std::wstring what = std::format(L"{}, piece {}", name, which);
            const test::RefusedMemory memory(kMuchMemory, which);
            render::SaveResult saved;
            bool thrown = false;
            try {
                saved = save(image);
            } catch (const std::bad_alloc&) {
                thrown = true;
            }
            CHECK_FOR(!thrown, what);
            if (memory.refused() == 0) {
                CHECK_FOR(saved && !saved.tooLarge, what);
                break;
            }
            ++pieces;
            // The disk was in order: it is the picture that was too large.
            CHECK_FOR(!saved && saved.tooLarge, what);
            CHECK_FOR(test::ReadBytes(path) == before, what);
        }
        // The pixels as the format wants them.
        CHECK_FOR(pieces == 1, name);
        CHECK_FOR(codec.Decode(path, 1000, {}).fullWidth == 800, name);
        CHECK_FOR(!std::filesystem::exists(folder / (std::wstring(name) + L".tmp")), name);
    }
}

// The size is looked at before the pixels are, so the test needs no 6 GB of them.
TEST(SavingAsksForNoMemoryForAPictureThatWicCannotTakeWhole) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const core::PixelBuffer vast{40000, 40000, {test::kRed}};
    {
        const test::RefusedMemory memory(1024 * kMuchMemory, test::RefusedMemory::kEvery);
        const render::SaveResult png = codec.SavePng(folder / L"vast.png", vast);
        const render::SaveResult jpeg = codec.SaveJpeg(folder / L"vast.jpg", vast);
        CHECK(!png && png.tooLarge);
        CHECK(!jpeg && jpeg.tooLarge);
        CHECK_EQ(memory.asked(), std::size_t{0});
    }
    // Nor is there a size to tell for sides that are none. Such a picture is not too large.
    const render::SaveResult png =
        codec.SavePng(folder / L"none.png", core::PixelBuffer{-4, 4, {test::kRed}});
    const render::SaveResult jpeg =
        codec.SaveJpeg(folder / L"none.jpg", core::PixelBuffer{4, 0, {test::kRed}});
    CHECK(!png && !png.tooLarge);
    CHECK(!jpeg && !jpeg.tooLarge);
    CHECK(std::filesystem::is_empty(folder.path()));
}

TEST(PictureInMemoryGivesNothingWhenMemoryIsRefused) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    REQUIRE(codec.SavePng(folder / L"large.png", test::SolidPicture(800, 600, test::kBlue)));
    const std::string bytes = test::ReadBytes(folder / L"large.png");
    {
        const test::RefusedMemory memory(kMuchMemory, 0);
        core::PixelBuffer decoded;
        bool thrown = false;
        try {
            decoded = codec.DecodeBytes(bytes);
        } catch (const std::bad_alloc&) {
            thrown = true;
        }
        CHECK(!thrown);
        CHECK(decoded.empty());
        CHECK_EQ(memory.refused(), std::size_t{1});
    }
    CHECK(codec.DecodeBytes(bytes).width == 800);
}

TEST(DecodeTellsMissingFromBroken) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.Decode(folder / L"missing.jpg", 100, {}).error == ImageError::NotFound);
    CHECK(codec.Decode(folder / L"gone" / L"missing.jpg", 100, {}).error == ImageError::NotFound);
    test::WriteBytes(folder / L"notes.jpg", "these are not pixels");
    CHECK(codec.Decode(folder / L"notes.jpg", 100, {}).error == ImageError::Unsupported);
    test::WriteBytes(folder / L"empty.png", "");
    const render::DecodedImage empty = codec.Decode(folder / L"empty.png", 100, {});
    CHECK(empty.error == ImageError::Unsupported);
    CHECK(empty.pixels.empty() && empty.fullWidth == 0);
}

// WIC finds the decoder for a file by its first bytes and not by its name. So a picture is read
// under a name that says another format, one that says nothing, and one without an extension.
// A restored picture can have a name without one: core::PlanRestore leaves out an extension that
// is not of a picture.
TEST(DecodeGoesByTheBytesOfAFileAndNotByItsName) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const core::PixelBuffer image = test::SplitPicture(40, 30, test::kBlue, test::kRed);
    REQUIRE(codec.SavePng(folder / L"picture.png", image));
    REQUIRE(codec.SaveJpeg(folder / L"picture.jpg", image));
    const std::string png = test::ReadBytes(folder / L"picture.png");
    const std::string jpeg = test::ReadBytes(folder / L"picture.jpg");
    for (const wchar_t* name : {L"00001", L"00002.jpg", L"00003.picture", L"00004.txt"}) {
        test::WriteBytes(folder / name, png);
        const render::DecodedImage decoded = codec.Decode(folder / name, 100, {});
        CHECK_FOR(decoded.error == ImageError::None, name);
        CHECK_FOR(decoded.pixels.pixels == image.pixels, name);
    }
    for (const wchar_t* name : {L"00005", L"00006.png", L"00007.picture", L"00008.txt"}) {
        test::WriteBytes(folder / name, jpeg);
        const render::DecodedImage decoded = codec.Decode(folder / name, 100, {});
        CHECK_FOR(decoded.error == ImageError::None, name);
        CHECK_FOR(decoded.fullWidth == 40 && decoded.fullHeight == 30, name);
    }
}

// The head of a JPEG says how large its picture is, and the pixels come after it. WIC reads a
// picture whose file ends in the middle of them, or has other bytes there, without an error, and
// the rest of the picture is missing. It gives an error for one that ends before they begin.
TEST(JpegThatEndsBeforeItsPixelsCannotBeRead) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    REQUIRE(codec.SaveJpeg(folder / L"whole.jpg",
                           test::SplitPicture(400, 300, test::kBlue, test::kRed)));
    const std::string bytes = test::ReadBytes(folder / L"whole.jpg");
    const size_t pixels = bytes.find("\xFF\xDA");  // the mark that the scan begins with
    REQUIRE(pixels != std::string::npos);
    test::WriteBytes(folder / L"head.jpg", std::string_view(bytes).substr(0, pixels));
    const render::DecodedImage head = codec.Decode(folder / L"head.jpg", 1000, {});
    CHECK(head.error == ImageError::Unsupported);
    CHECK(head.pixels.empty());
}

TEST(DecodeReportsALockedFile) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.SavePng(folder / L"locked.png", test::SolidPicture(4, 4, test::kRed)));
    const HANDLE lock = CreateFileW((folder / L"locked.png").c_str(), GENERIC_READ, 0, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    CHECK(codec.Decode(folder / L"locked.png", 100, {}).error == ImageError::Unreadable);
    CloseHandle(lock);
    CHECK(codec.Decode(folder / L"locked.png", 100, {}).error == ImageError::None);
}

TEST(SavingReplacesTheOldFile) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.SaveJpeg(folder / L"00001.jpg", test::SolidPicture(10, 10, test::kRed)));
    CHECK(codec.SaveJpeg(folder / L"00001.jpg", test::SolidPicture(20, 10, test::kBlue)));
    CHECK(codec.Decode(folder / L"00001.jpg", 100, {}).fullWidth == 20);
    CHECK(codec.SavePng(folder / L"00001.png", test::SolidPicture(10, 10, test::kRed)));
    CHECK(codec.SavePng(folder / L"00001.png", test::SolidPicture(5, 5, test::kRed)));
    CHECK(codec.Decode(folder / L"00001.png", 100, {}).fullWidth == 5);
    CHECK(!std::filesystem::exists(folder / L"00001.png.tmp"));
}

// The picture of a photo may take the place of the only copy that there was. Windows keeps
// what a program writes in memory for some seconds and can write the new name down before
// that, so a power failure in between left the name with nothing behind it.
TEST(SavedPictureIsOnDiskBeforeItGetsItsName) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const core::PixelBuffer image = test::SolidPicture(40, 30, test::kRed);
    const test::DiskCalls calls;
    for (const wchar_t* name : {L"00001.jpg", L"00001.png"}) {
        const auto path = folder / name;
        const bool isPng = path.extension() == L".png";
        // A new file, and then one that replaces it.
        for (int time = 0; time < 2; ++time) {
            REQUIRE(isPng ? codec.SavePng(path, image) : codec.SaveJpeg(path, image));
            CHECK_FOR(calls.WasOnDiskBeforeItsName(path), name);
        }
    }
}

// Waiting takes some milliseconds, and there is a thumbnail to save for every photo.
TEST(FileThatCanBeMadeAgainIsSavedWithoutWaitingForTheDisk) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const test::DiskCalls calls;
    for (const wchar_t* name : {L"thumb.jpg", L"thumb.png"}) {
        const auto path = folder / name;
        const bool isPng = path.extension() == L".png";
        for (const int width : {40, 20}) {
            const core::PixelBuffer image = test::SolidPicture(width, 30, test::kRed);
            REQUIRE(isPng ? codec.SavePng(path, image, render::WaitForDisk::No)
                          : codec.SaveJpeg(path, image, 0.9f, render::WaitForDisk::No));
            CHECK_FOR(!calls.WasFlushed(path), name);
            CHECK_FOR(codec.Decode(path, 100, {}).fullWidth == width, name);
        }
    }
    CHECK(!std::filesystem::exists(folder / L"thumb.jpg.tmp"));
    CHECK(!std::filesystem::exists(folder / L"thumb.png.tmp"));
}

TEST(SavingOverAFileInUseKeepsIt) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const auto path = folder / L"00001.png";
    CHECK(codec.SavePng(path, test::SolidPicture(4, 4, test::kRed)));
    const std::string before = test::ReadBytes(path);
    const HANDLE lock = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    // The failure is of the file, and the result does not blame the picture.
    const render::SaveResult png = codec.SavePng(path, test::SolidPicture(8, 8, test::kBlue));
    const render::SaveResult jpeg = codec.SaveJpeg(path, test::SolidPicture(8, 8, test::kBlue));
    CHECK(!png && !png.tooLarge);
    CHECK(!jpeg && !jpeg.tooLarge);
    CloseHandle(lock);
    CHECK(test::ReadBytes(path) == before);
    CHECK(!std::filesystem::exists(folder / L"00001.png.tmp"));
}

TEST(FailedSavingLeavesNoFile) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(!codec.SavePng(folder / L"empty.png", core::PixelBuffer{}));
    CHECK(!codec.SaveJpeg(folder / L"empty.jpg", core::PixelBuffer{}));
    const core::PixelBuffer image = test::SolidPicture(4, 4, test::kRed);
    CHECK(!codec.SavePng(folder / L"gone" / L"a.png", image));
    CHECK(!codec.SaveJpeg(folder / L"gone" / L"a.jpg", image));
    CHECK(std::filesystem::is_empty(folder.path()));
}

TEST(PicturesInMemoryAreDecoded) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    const auto icon = win::FindContent(L"TOOL16_APPLY");
    CHECK(icon.has_value());
    const core::PixelBuffer tick = codec.DecodeBytes(*icon);
    CHECK(tick.width == 16 && tick.height == 16);

    core::PixelBuffer image = test::SolidPicture(3, 2, test::kBlue);
    image.pixels[0] = test::kRed;
    CHECK(codec.SavePng(folder / L"small.png", image));
    CHECK(codec.DecodeBytes(test::ReadBytes(folder / L"small.png")).pixels == image.pixels);
}

TEST(BrokenOrHugePicturesInMemoryGiveNothing) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(codec.DecodeBytes("").empty());
    CHECK(codec.DecodeBytes("\x89PNG but not really").empty());
    CHECK(codec.SavePng(folder / L"huge.png", test::SolidPicture(4097, 1, test::kRed)));
    CHECK(codec.DecodeBytes(test::ReadBytes(folder / L"huge.png")).empty());
}

TEST(PicturesInMemoryAreDecodedAtTheSizeThatIsAskedFor) {
    // As the help shows a picture that was made with two pixels for each of its own.
    const ScratchFolder folder;
    render::ImageCodec codec;
    CHECK(
        codec.SavePng(folder / L"halves.png", test::SplitPicture(40, 20, test::kRed, test::kBlue)));
    const std::string bytes = test::ReadBytes(folder / L"halves.png");

    int width = 0;
    int height = 0;
    CHECK(codec.SizeOfBytes(bytes, width, height));
    CHECK(width == 40 && height == 20);

    const core::PixelBuffer smaller = codec.DecodeBytes(bytes, 20, 10);
    REQUIRE(smaller.width == 20 && smaller.height == 10 && smaller.pixels.size() == 200);
    CHECK(test::PixelAt(smaller, 2, 5) == test::kRed);
    CHECK(test::PixelAt(smaller, 17, 5) == test::kBlue);
    const core::PixelBuffer larger = codec.DecodeBytes(bytes, 80, 40);
    REQUIRE(larger.width == 80 && larger.height == 40);
    CHECK(test::PixelAt(larger, 5, 20) == test::kRed);
    CHECK(test::PixelAt(larger, 75, 20) == test::kBlue);

    // Its own size, asked for by name or by leaving one side out.
    const core::PixelBuffer own = codec.DecodeBytes(bytes);
    CHECK(codec.DecodeBytes(bytes, 40, 20).pixels == own.pixels);
    CHECK(codec.DecodeBytes(bytes, 0, 10).pixels == own.pixels);
    CHECK(codec.DecodeBytes(bytes, 10, -1).pixels == own.pixels);
}

TEST(PixelsAreMadeSmallerWithEveryOneOfThemTakenIntoAccount) {
    // As the help shows a picture that the program has drawn where a narrow pane has less room.
    render::ImageCodec codec;
    const core::PixelBuffer halves = test::SplitPicture(40, 20, test::kRed, test::kBlue);
    const core::PixelBuffer smaller = codec.Resized(halves, 20, 10);
    REQUIRE(smaller.width == 20 && smaller.height == 10 && smaller.pixels.size() == 200);
    CHECK(test::PixelAt(smaller, 2, 5) == test::kRed);
    CHECK(test::PixelAt(smaller, 17, 5) == test::kBlue);
    const core::PixelBuffer larger = codec.Resized(halves, 80, 40);
    REQUIRE(larger.width == 80 && larger.height == 40);
    CHECK(test::PixelAt(larger, 5, 20) == test::kRed);
    CHECK(test::PixelAt(larger, 75, 20) == test::kBlue);
    CHECK(codec.Resized(halves, 40, 20).pixels == halves.pixels);
    // Red and blue pixels in turn become pixels between red and blue: none is left out.
    core::PixelBuffer squares = test::SolidPicture(40, 40, test::kRed);
    for (int y = 0; y < 40; ++y) {
        for (int x = y % 2; x < 40; x += 2) {
            squares.pixels[static_cast<size_t>(y) * 40 + x] = test::kBlue;
        }
    }
    const core::PixelBuffer mixed = codec.Resized(squares, 20, 20);
    REQUIRE(mixed.width == 20 && mixed.height == 20);
    const std::uint32_t between = test::PixelAt(mixed, 10, 10);
    CHECK(((between >> 16) & 0xFF) > 90 && ((between >> 16) & 0xFF) < 165);
    CHECK((between & 0xFF) > 90 && (between & 0xFF) < 165);
    // What was given is as it was.
    CHECK(halves.pixels == test::SplitPicture(40, 20, test::kRed, test::kBlue).pixels);

    // Clear pixels stay clear, and those beside them get no rim.
    core::PixelBuffer window = test::SolidPicture(40, 40, test::kClear);
    for (int y = 10; y < 30; ++y) {
        for (int x = 10; x < 30; ++x) {
            window.pixels[static_cast<size_t>(y) * 40 + x] = test::kRed;
        }
    }
    const core::PixelBuffer half = codec.Resized(window, 20, 20);
    REQUIRE(half.width == 20);
    CHECK(test::PixelAt(half, 1, 1) == test::kClear);
    CHECK(test::PixelAt(half, 10, 10) == test::kRed);

    CHECK(codec.Resized(halves, 0, 10).empty());
    CHECK(codec.Resized(halves, 10, -1).empty());
    CHECK(codec.Resized({}, 10, 10).empty());
}

TEST(PicturesInMemoryThatCannotBeReadHaveNoSizeEither) {
    const ScratchFolder folder;
    render::ImageCodec codec;
    int width = 7;
    int height = 7;
    CHECK(!codec.SizeOfBytes("", width, height));
    CHECK(!codec.SizeOfBytes("\x89PNG but not really", width, height));
    CHECK(width == 7 && height == 7);
    CHECK(codec.DecodeBytes("\x89PNG but not really", 10, 10).empty());

    // A size whose pixels take more bytes than WIC counts.
    CHECK(codec.SavePng(folder / L"dot.png", test::SolidPicture(1, 1, test::kRed)));
    CHECK(codec.DecodeBytes(test::ReadBytes(folder / L"dot.png"), 40000, 40000).empty());
}
