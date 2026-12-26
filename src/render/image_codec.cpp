// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/image_codec.hpp"

#include <objbase.h>
#include <propidl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <new>
#include <optional>
#include <vector>

#include "win/file_io.hpp"

using Microsoft::WRL::ComPtr;

namespace polarpins::render {
namespace {

ImageError ErrorFrom(HRESULT result) {
    switch (result) {
        case HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND):
        case HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND):
            return ImageError::NotFound;
        case E_ACCESSDENIED:
        case HRESULT_FROM_WIN32(ERROR_SHARING_VIOLATION):
        case HRESULT_FROM_WIN32(ERROR_LOCK_VIOLATION):
            return ImageError::Unreadable;
        // WIC reads most pictures some rows at a time and asks for little memory of its own.
        // An interlaced PNG it holds whole, and this is what it says when it is refused that.
        case E_OUTOFMEMORY:
            return ImageError::TooLarge;
        default:
            return ImageError::Unsupported;
    }
}

int ReadOrientation(IWICBitmapFrameDecode* frame) {
    ComPtr<IWICMetadataQueryReader> reader;
    if (FAILED(frame->GetMetadataQueryReader(&reader))) {
        return 1;
    }
    static constexpr std::array<const wchar_t*, 3> kQueries{
        L"/app1/ifd/{ushort=274}", L"/ifd/{ushort=274}", L"/xmp/tiff:Orientation"};
    for (const wchar_t* query : kQueries) {
        PROPVARIANT value;
        PropVariantInit(&value);
        int orientation = 0;
        if (SUCCEEDED(reader->GetMetadataByName(query, &value)) && value.vt == VT_UI2) {
            orientation = value.uiVal;
        }
        PropVariantClear(&value);
        if (orientation >= 1 && orientation <= 8) {
            return orientation;
        }
    }
    return 1;
}

// A JPEG decoder can hand out its picture already reduced to a half, a quarter
// or an eighth, in a fraction of the time that decoding all of it takes: a
// photo on the desktop is many times smaller than what a camera stores. That
// reduction is rougher than the cubic scaler's, so the decoder leaves this
// many times the wanted size, and the scaler goes the rest of the way.
constexpr UINT kDecoderReductionReserve = 3;

// The frame reduced by its decoder for a picture of the wanted size, with the
// size it is reduced to, or null if the decoder cannot do that or would have
// nothing to leave out. Only JPEG is asked: it has no transparency, which a
// reduction made ahead of the conversion to premultiplied pixels would smear
// into the colors around it.
ComPtr<IWICBitmapSource> ReducedByDecoder(IWICImagingFactory* factory, IWICBitmapDecoder* decoder,
                                          IWICBitmapFrameDecode* frame, UINT rawWidth,
                                          UINT rawHeight, UINT width, UINT height,
                                          UINT& reducedWidth, UINT& reducedHeight) {
    GUID container{};
    ComPtr<IWICBitmapSourceTransform> transform;
    if (FAILED(decoder->GetContainerFormat(&container)) ||
        !IsEqualGUID(container, GUID_ContainerFormatJpeg) ||
        FAILED(frame->QueryInterface(IID_PPV_ARGS(&transform)))) {
        return nullptr;
    }
    const UINT wantedWidth = width * kDecoderReductionReserve;
    const UINT wantedHeight = height * kDecoderReductionReserve;
    UINT offeredWidth = wantedWidth;
    UINT offeredHeight = wantedHeight;
    if (wantedWidth >= rawWidth || wantedHeight >= rawHeight ||
        FAILED(transform->GetClosestSize(&offeredWidth, &offeredHeight)) ||
        offeredWidth < wantedWidth || offeredHeight < wantedHeight || offeredWidth >= rawWidth ||
        offeredHeight >= rawHeight) {
        return nullptr;
    }
    // Asked for a size the decoder offers, this scaler passes the work on to it.
    ComPtr<IWICBitmapScaler> reducer;
    if (FAILED(factory->CreateBitmapScaler(&reducer)) ||
        FAILED(reducer->Initialize(frame, offeredWidth, offeredHeight,
                                   WICBitmapInterpolationModeFant))) {
        return nullptr;
    }
    reducedWidth = offeredWidth;
    reducedHeight = offeredHeight;
    return reducer;
}

// JPEG has no alpha, so transparent areas are flattened onto white.
std::vector<BYTE> FlattenToBgr(const core::PixelBuffer& image, UINT stride) {
    std::vector<BYTE> bgr(static_cast<size_t>(stride) * image.height);
    for (int y = 0; y < image.height; ++y) {
        BYTE* target = bgr.data() + static_cast<size_t>(y) * stride;
        for (int x = 0; x < image.width; ++x) {
            const std::uint32_t pixel = image.pixels[static_cast<size_t>(y) * image.width + x];
            const int inverse = 255 - static_cast<int>(pixel >> 24);
            target[x * 3 + 0] =
                static_cast<BYTE>(std::min(255, static_cast<int>(pixel & 0xFF) + inverse));
            target[x * 3 + 1] =
                static_cast<BYTE>(std::min(255, static_cast<int>((pixel >> 8) & 0xFF) + inverse));
            target[x * 3 + 2] =
                static_cast<BYTE>(std::min(255, static_cast<int>((pixel >> 16) & 0xFF) + inverse));
        }
    }
    return bgr;
}

// PNG stores straight alpha, while pictures are kept premultiplied in memory.
std::vector<std::uint32_t> ToStraightAlpha(const core::PixelBuffer& image) {
    std::vector<std::uint32_t> result = image.pixels;
    for (std::uint32_t& pixel : result) {
        const std::uint32_t alpha = pixel >> 24;
        if (alpha == 255 || alpha == 0) {
            continue;
        }
        const auto restore = [alpha](std::uint32_t channel) {
            return std::min<std::uint32_t>((channel * 255 + alpha / 2) / alpha, 255);
        };
        pixel = (alpha << 24) | (restore((pixel >> 16) & 0xFF) << 16) |
                (restore((pixel >> 8) & 0xFF) << 8) | restore(pixel & 0xFF);
    }
    return result;
}

// How many bytes the rows of a picture take that is saved with that many bytes for a pixel,
// each row a whole number of 32-bit words long. Nothing for a picture without pixels, and for
// one that takes more bytes than WIC can be told, in 32 bits: that one is too large.
std::optional<std::uint32_t> BytesToSave(const core::PixelBuffer& image, UINT bytesPerPixel,
                                         UINT& stride, bool& tooLarge) {
    tooLarge = false;
    if (image.empty() || image.width <= 0 || image.height <= 0) {
        return std::nullopt;
    }
    const std::uint64_t wide =
        (std::uint64_t{static_cast<UINT>(image.width)} * bytesPerPixel + 3) & ~std::uint64_t{3};
    const std::optional<std::uint32_t> bytes =
        core::BytesOfRows(wide, static_cast<UINT>(image.height));
    // The bytes of all the rows fit, so those of one row do.
    stride = bytes.has_value() ? static_cast<UINT>(wide) : 0;
    tooLarge = !bytes.has_value();
    return bytes;
}

}  // namespace

ImageCodec::ImageCodec() {
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory_)))) {
        factory_.Reset();
    }
}

DecodedImage ImageCodec::Decode(const std::filesystem::path& path, int maxSide,
                                const core::CropRatio& crop) {
    DecodedImage result;
    if (!factory_) {
        result.error = ImageError::Unsupported;
        return result;
    }

    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr = factory_->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                     WICDecodeMetadataCacheOnDemand, &decoder);
    if (FAILED(hr)) {
        result.error = ErrorFrom(hr);
        return result;
    }
    ComPtr<IWICBitmapFrameDecode> frame;
    UINT rawWidth = 0;
    UINT rawHeight = 0;
    hr = decoder->GetFrame(0, &frame);
    if (SUCCEEDED(hr)) {
        hr = frame->GetSize(&rawWidth, &rawHeight);
    }
    // The sides are counted as int from here on.
    constexpr UINT kLongestSide = std::numeric_limits<int>::max();
    if (FAILED(hr) || rawWidth == 0 || rawHeight == 0 || rawWidth > kLongestSide ||
        rawHeight > kLongestSide) {
        result.error = ImageError::Unsupported;
        return result;
    }

    const int orientation = ReadOrientation(frame.Get());
    const bool swapped = core::OrientationSwapsSides(orientation);
    const int shownWidth = static_cast<int>(swapped ? rawHeight : rawWidth);
    const int shownHeight = static_cast<int>(swapped ? rawWidth : rawHeight);
    const core::PixelRect cropRect = core::ResolveCrop(shownWidth, shownHeight, crop);
    result.fullWidth = cropRect.width;
    result.fullHeight = cropRect.height;

    // Never larger than the picture, and one pixel each way at least. A factor below zero, for
    // a side below zero, would make a width and a height of billions of pixels.
    const double factor = std::clamp(
        static_cast<double>(maxSide) / std::max(cropRect.width, cropRect.height), 0.0, 1.0);
    const UINT width = std::max(1u, static_cast<UINT>(std::lround(rawWidth * factor)));
    const UINT height = std::max(1u, static_cast<UINT>(std::lround(rawHeight * factor)));

    ComPtr<IWICBitmapSource> decoded = frame;
    UINT decodedWidth = rawWidth;
    UINT decodedHeight = rawHeight;
    if (const ComPtr<IWICBitmapSource> reduced =
            ReducedByDecoder(factory_.Get(), decoder.Get(), frame.Get(), rawWidth, rawHeight, width,
                             height, decodedWidth, decodedHeight)) {
        decoded = reduced;
    }

    ComPtr<IWICFormatConverter> converter;
    hr = factory_->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) {
        hr = converter->Initialize(decoded.Get(), GUID_WICPixelFormat32bppPBGRA,
                                   WICBitmapDitherTypeNone, nullptr, 0,
                                   WICBitmapPaletteTypeMedianCut);
    }
    ComPtr<IWICBitmapSource> source = converter;
    if (SUCCEEDED(hr) && (width != decodedWidth || height != decodedHeight)) {
        ComPtr<IWICBitmapScaler> scaler;
        hr = factory_->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(hr)) {
            hr = scaler->Initialize(converter.Get(), width, height,
                                    WICBitmapInterpolationModeHighQualityCubic);
        }
        source = scaler;
    }
    if (FAILED(hr)) {
        result.error = ImageError::Unsupported;
        return result;
    }

    // WIC is told in 32 bits how many bytes there is room for. A picture that takes more is
    // refused before any memory is asked for: cut short, the number would be a wrong one.
    const std::uint64_t stride = std::uint64_t{width} * 4;
    const std::optional<std::uint32_t> bytes = core::BytesOfRows(stride, height);
    if (!bytes.has_value()) {
        result.error = ImageError::TooLarge;
        return result;
    }
    // The pixels are held up to three times: as they are read, turned and cut. A picture too
    // large for the memory of the computer is refused one of them, the first or a later one.
    // For whoever asked for the picture that is an error, not an exception.
    try {
        core::PixelBuffer image;
        image.width = static_cast<int>(width);
        image.height = static_cast<int>(height);
        image.pixels.resize(static_cast<size_t>(width) * height);
        hr = source->CopyPixels(nullptr, static_cast<UINT>(stride), *bytes,
                                reinterpret_cast<BYTE*>(image.pixels.data()));
        if (FAILED(hr)) {
            result.error = ErrorFrom(hr);
            return result;
        }
        result.pixels =
            core::CropPixels(core::ApplyExifOrientation(std::move(image), orientation), crop);
    } catch (const std::bad_alloc&) {
        result.error = ImageError::TooLarge;
    }
    return result;
}

ComPtr<IWICBitmapFrameDecode> ImageCodec::FrameOfBytes(std::string_view bytes, UINT& width,
                                                       UINT& height) const {
    // No picture that is built into the program has a longer side.
    constexpr UINT kLongestSide = 4096;
    if (!factory_ || bytes.empty() || bytes.size() > MAXDWORD) {
        return nullptr;
    }
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    // WIC only reads from the memory, so the const cast is safe.
    if (FAILED(factory_->CreateStream(&stream)) ||
        FAILED(
            stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(bytes.data())),
                                         static_cast<DWORD>(bytes.size()))) ||
        FAILED(factory_->CreateDecoderFromStream(stream.Get(), nullptr,
                                                 WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&width, &height)) ||
        width == 0 || height == 0 || width > kLongestSide || height > kLongestSide) {
        return nullptr;
    }
    return frame;
}

bool ImageCodec::SizeOfBytes(std::string_view bytes, int& width, int& height) const {
    UINT ownWidth = 0;
    UINT ownHeight = 0;
    if (!FrameOfBytes(bytes, ownWidth, ownHeight)) {
        return false;
    }
    width = static_cast<int>(ownWidth);
    height = static_cast<int>(ownHeight);
    return true;
}

core::PixelBuffer ImageCodec::DecodeBytes(std::string_view bytes) {
    return DecodeBytes(bytes, 0, 0);
}

core::PixelBuffer ImageCodec::DecodeBytes(std::string_view bytes, int width, int height) {
    UINT madeWidth = 0;
    UINT madeHeight = 0;
    const ComPtr<IWICBitmapFrameDecode> frame = FrameOfBytes(bytes, madeWidth, madeHeight);
    ComPtr<IWICFormatConverter> converter;
    if (!frame || FAILED(factory_->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA,
                                     WICBitmapDitherTypeNone, nullptr, 0,
                                     WICBitmapPaletteTypeMedianCut))) {
        return {};
    }
    ComPtr<IWICBitmapSource> source = converter;
    if (width > 0 && height > 0 &&
        (static_cast<UINT>(width) != madeWidth || static_cast<UINT>(height) != madeHeight)) {
        // Fant takes every pixel of the picture into account and adds nothing of its own. A
        // cubic filter leaves a bright rim where a picture that is made smaller ends in clear
        // pixels, as a picture of a window with round corners does.
        ComPtr<IWICBitmapScaler> scaler;
        madeWidth = static_cast<UINT>(width);
        madeHeight = static_cast<UINT>(height);
        if (FAILED(factory_->CreateBitmapScaler(&scaler)) ||
            FAILED(scaler->Initialize(converter.Get(), madeWidth, madeHeight,
                                      WICBitmapInterpolationModeFant))) {
            return {};
        }
        source = scaler;
    }
    const std::optional<std::uint32_t> size =
        core::BytesOfRows(static_cast<std::uint64_t>(madeWidth) * 4, madeHeight);
    if (!size.has_value()) {
        return {};
    }
    core::PixelBuffer image{static_cast<int>(madeWidth), static_cast<int>(madeHeight), {}};
    try {
        image.pixels.resize(static_cast<size_t>(madeWidth) * madeHeight);
    } catch (const std::bad_alloc&) {
        return {};
    }
    if (FAILED(source->CopyPixels(nullptr, madeWidth * 4, *size,
                                  reinterpret_cast<BYTE*>(image.pixels.data())))) {
        return {};
    }
    return image;
}

core::PixelBuffer ImageCodec::Resized(const core::PixelBuffer& image, int width, int height) {
    const std::optional<std::uint32_t> held =
        core::BytesOfRows(static_cast<std::uint64_t>(std::max(image.width, 0)) * 4,
                          static_cast<std::uint64_t>(std::max(image.height, 0)));
    const std::optional<std::uint32_t> made =
        core::BytesOfRows(static_cast<std::uint64_t>(std::max(width, 0)) * 4,
                          static_cast<std::uint64_t>(std::max(height, 0)));
    if (!factory_ || image.empty() || width < 1 || height < 1 || !held.has_value() ||
        !made.has_value()) {
        return {};
    }
    // WIC reads the pixels and changes none of them.
    auto* pixels = reinterpret_cast<BYTE*>(const_cast<std::uint32_t*>(image.pixels.data()));
    ComPtr<IWICBitmap> bitmap;
    ComPtr<IWICBitmapScaler> scaler;
    if (FAILED(factory_->CreateBitmapFromMemory(
            static_cast<UINT>(image.width), static_cast<UINT>(image.height),
            GUID_WICPixelFormat32bppPBGRA, static_cast<UINT>(image.width) * 4, *held, pixels,
            &bitmap)) ||
        FAILED(factory_->CreateBitmapScaler(&scaler)) ||
        FAILED(scaler->Initialize(bitmap.Get(), static_cast<UINT>(width), static_cast<UINT>(height),
                                  WICBitmapInterpolationModeFant))) {
        return {};
    }
    core::PixelBuffer result{width, height, {}};
    try {
        result.pixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height));
    } catch (const std::bad_alloc&) {
        return {};
    }
    if (FAILED(scaler->CopyPixels(nullptr, static_cast<UINT>(width) * 4, *made,
                                  reinterpret_cast<BYTE*>(result.pixels.data())))) {
        return {};
    }
    return result;
}

bool ImageCodec::Encode(const std::filesystem::path& path, const GUID& container,
                        WICPixelFormatGUID format, UINT stride, const BYTE* data, UINT dataSize,
                        UINT width, UINT height, float quality, WaitForDisk wait) {
    if (!factory_) {
        return false;
    }
    std::filesystem::path temporary = path;
    temporary += L".tmp";

    const auto write = [&]() {
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapEncoder> encoder;
        ComPtr<IWICBitmapFrameEncode> frame;
        ComPtr<IPropertyBag2> properties;
        if (FAILED(factory_->CreateStream(&stream)) ||
            FAILED(stream->InitializeFromFilename(temporary.c_str(), GENERIC_WRITE)) ||
            FAILED(factory_->CreateEncoder(container, nullptr, &encoder)) ||
            FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
            FAILED(encoder->CreateNewFrame(&frame, &properties))) {
            return false;
        }
        if (quality > 0) {
            wchar_t name[] = L"ImageQuality";
            PROPBAG2 option{};
            option.pstrName = name;
            VARIANT value;
            VariantInit(&value);
            value.vt = VT_R4;
            value.fltVal = quality;
            if (FAILED(properties->Write(1, &option, &value))) {
                return false;
            }
        }
        WICPixelFormatGUID actual = format;
        return SUCCEEDED(frame->Initialize(properties.Get())) &&
               SUCCEEDED(frame->SetSize(width, height)) &&
               SUCCEEDED(frame->SetPixelFormat(&actual)) && IsEqualGUID(actual, format) &&
               SUCCEEDED(frame->WritePixels(height, stride, dataSize, const_cast<BYTE*>(data))) &&
               SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
    };

    // WIC has closed the file by now, so only here can it be waited for.
    const auto place = [&]() {
        if (wait == WaitForDisk::Yes) {
            return win::MoveFileOnceOnDisk(temporary, path);
        }
        return MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
    };
    if (!write() || !place()) {
        DeleteFileW(temporary.c_str());
        return false;
    }
    return true;
}

// Both take as much memory again as the pixels, for the pixels as the format wants them. A
// picture too large for the computer is refused that, and then it is not saved.
SaveResult ImageCodec::SaveJpeg(const std::filesystem::path& path, const core::PixelBuffer& image,
                                float quality, WaitForDisk wait) {
    SaveResult result;
    UINT stride = 0;
    const std::optional<std::uint32_t> bytes = BytesToSave(image, 3, stride, result.tooLarge);
    if (!bytes.has_value()) {
        return result;
    }
    try {
        const std::vector<BYTE> bgr = FlattenToBgr(image, stride);
        result.saved = Encode(path, GUID_ContainerFormatJpeg, GUID_WICPixelFormat24bppBGR, stride,
                              bgr.data(), *bytes, static_cast<UINT>(image.width),
                              static_cast<UINT>(image.height), quality, wait);
    } catch (const std::bad_alloc&) {
        result.tooLarge = true;
    }
    return result;
}

SaveResult ImageCodec::SavePng(const std::filesystem::path& path, const core::PixelBuffer& image,
                               WaitForDisk wait) {
    SaveResult result;
    UINT stride = 0;
    const std::optional<std::uint32_t> bytes = BytesToSave(image, 4, stride, result.tooLarge);
    if (!bytes.has_value()) {
        return result;
    }
    try {
        const std::vector<std::uint32_t> straight = ToStraightAlpha(image);
        result.saved =
            Encode(path, GUID_ContainerFormatPng, GUID_WICPixelFormat32bppBGRA, stride,
                   reinterpret_cast<const BYTE*>(straight.data()), *bytes,
                   static_cast<UINT>(image.width), static_cast<UINT>(image.height), 0, wait);
    } catch (const std::bad_alloc&) {
        result.tooLarge = true;
    }
    return result;
}

}  // namespace polarpins::render
