// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <functional>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

#include "app/photo_loader.hpp"
#include "disk_calls.hpp"
#include "refused_memory.hpp"
#include "render/image_codec.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"

using namespace polarpins;
using app::DecodePurpose;
using render::ImageError;
using test::ScratchFolder;

namespace {

constexpr UINT kLoadedMessage = WM_APP + 7;
const core::CropRatio kRightHalf{0.5f, 0, 0.5f, 1};
// A picture is scaled before it is cropped, so the column at the edge of a
// reduced crop takes a little color from the part that was cut off.
constexpr int kCropEdgeBlend = 24;
// A piece of memory as large as the pixels of a picture that a test changes, and larger than
// those of a thumbnail and anything else that the loader asks for.
constexpr std::size_t kMuchMemory = 1024 * 1024;

// A profile folder, and a loader that reports to a hidden window as it does
// to the main window of the program. It works on as many pictures at a time
// as the program's, unless the test says how many.
class LoaderBench {
public:
    explicit LoaderBench(unsigned threads = 0, unsigned photosAhead = app::kPhotosAhead)
        : window_(CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr,
                                  nullptr)),
          loader_(window_, kLoadedMessage, threads, photosAhead) {
        std::filesystem::create_directories(folder_ / L"images");
        std::filesystem::create_directories(folder_ / L"thumbs");
    }
    ~LoaderBench() {
        loader_.Stop();
        DestroyWindow(window_);
    }
    LoaderBench(const LoaderBench&) = delete;
    LoaderBench& operator=(const LoaderBench&) = delete;

    app::PhotoLoader& loader() { return loader_; }
    render::ImageCodec& codec() { return codec_; }
    const ScratchFolder& folder() const { return folder_; }
    std::filesystem::path Image(const wchar_t* name) const { return folder_ / L"images" / name; }
    std::filesystem::path Thumb(const wchar_t* name) const { return folder_ / L"thumbs" / name; }

    std::filesystem::path SavePicture(const std::filesystem::path& path,
                                      const core::PixelBuffer& image) {
        const bool jpeg = path.extension() == L".jpg";
        CHECK(jpeg ? codec_.SaveJpeg(path, image) : codec_.SavePng(path, image));
        return path;
    }

    // Collects results as the main window does on each notice, until one of
    // them is the last one wanted.
    std::vector<app::PhotoResult> WaitUntil(
        const std::function<bool(const app::PhotoResult&)>& last) {
        std::vector<app::PhotoResult> results;
        const ULONGLONG deadline = GetTickCount64() + 30000;
        while (GetTickCount64() < deadline) {
            MSG message;
            if (!PeekMessageW(&message, window_, kLoadedMessage, kLoadedMessage, PM_REMOVE)) {
                MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_POSTMESSAGE);
                continue;
            }
            bool done = false;
            for (app::PhotoResult& result : loader_.TakeResults()) {
                done = done || last(result);
                results.push_back(std::move(result));
            }
            if (done) {
                return results;
            }
        }
        test::ReportFailure(__FILE__, __LINE__, "the loader did not finish in time");
        return results;
    }

    std::vector<app::PhotoResult> Wait(size_t count) {
        size_t seen = 0;
        return WaitUntil([&](const app::PhotoResult&) { return ++seen == count; });
    }

    // Long enough for the loader to finish a small picture that it was free to start.
    void NothingMoreComes() {
        Sleep(200);
        CHECK(loader_.TakeResults().empty());
    }

    template <typename T>
    T WaitOne() {
        std::vector<app::PhotoResult> results = Wait(1);
        REQUIRE(results.size() == 1);
        REQUIRE(std::holds_alternative<T>(results.front()));
        return std::get<T>(std::move(results.front()));
    }

    // Keeps the loader busy for a while with a picture change of a large
    // picture: nothing else is worked on beside a picture change.
    void Occupy() {
        app::PictureChangeTask task;
        task.id = 999;
        task.currentPath = SavePicture(Image(L"00999.png"),
                                       test::SplitPicture(2400, 2400, test::kRed, test::kBlue));
        task.thumbPath = Thumb(L"00999.jpg");
        loader_.Enqueue(std::move(task));
    }

private:
    ScratchFolder folder_;
    render::ImageCodec codec_;
    HWND window_;
    app::PhotoLoader loader_;
};

app::PhotoTask NewPhoto(LoaderBench& bench, core::PhotoId id, const wchar_t* picture,
                        const wchar_t* thumb) {
    app::PhotoTask task;
    task.record.id = id;
    task.picturePath = bench.Image(picture);
    task.thumbPath = bench.Thumb(thumb);
    task.displaySide = 100;
    return task;
}

app::DecodeTask Decode(core::PhotoId id, std::filesystem::path picture, int side,
                       DecodePurpose purpose) {
    app::DecodeTask task;
    task.id = id;
    task.picturePath = std::move(picture);
    task.side = side;
    task.purpose = purpose;
    return task;
}

// A picture that takes long to read: nothing in it repeats, so all of it is
// work for the decoder. Long enough for another thread to get ahead of it,
// if the loader let it.
std::filesystem::path SaveSlowPicture(LoaderBench& bench, const std::filesystem::path& path) {
    static std::string bytes;
    if (bytes.empty()) {
        core::PixelBuffer noise = test::SolidPicture(2400, 2400, test::kBlack);
        std::uint32_t state = 12345;
        for (std::uint32_t& pixel : noise.pixels) {
            state = state * 1664525u + 1013904223u;
            pixel = 0xFF000000 | (state >> 8);
        }
        bench.SavePicture(path, noise);
        bytes = test::ReadBytes(path);
    } else {
        test::WriteBytes(path, bytes);
    }
    return path;
}

bool IsReadOnly(const std::filesystem::path& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY) != 0;
}

std::vector<core::PhotoId> IdsOf(const std::vector<app::PhotoResult>& results) {
    std::vector<core::PhotoId> ids;
    for (const app::PhotoResult& result : results) {
        ids.push_back(std::visit([](const auto& item) { return item.id; }, result));
    }
    return ids;
}

// For the pictures of different photos, which are decoded side by side: they come in the order in
// which they are finished.
std::vector<core::PhotoId> SortedIdsOf(const std::vector<app::PhotoResult>& results) {
    std::vector<core::PhotoId> ids = IdsOf(results);
    std::ranges::sort(ids);
    return ids;
}

template <typename T>
const T& Expect(const app::PhotoResult& result) {
    REQUIRE(std::holds_alternative<T>(result));
    return std::get<T>(result);
}

}  // namespace

TEST(AddedPhotoIsCopiedIntoTheProfile) {
    LoaderBench bench;
    const auto source =
        bench.SavePicture(bench.folder() / L"Summer.PNG", test::SolidPicture(64, 32, test::kRed));
    SetFileAttributesW(source.c_str(), FILE_ATTRIBUTE_READONLY);
    auto batch = std::make_shared<app::LoadBatch>();
    app::PhotoTask task = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    task.source = source;
    task.needsPlacement = true;
    task.batchIndex = 3;
    task.batch = batch;
    bench.loader().Enqueue(std::move(task));

    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.error == ImageError::None && !result.canceled);
    CHECK(result.id == 1 && result.record.id == 1);
    CHECK(result.sourceName == L"Summer.PNG");
    CHECK(result.needsPlacement && result.batchIndex == 3 && result.batch == batch);
    CHECK(result.pixels.width == 64 && result.pixels.height == 32);
    CHECK(result.fullWidth == 64 && result.fullHeight == 32);
    CHECK(test::AllCloseTo(result.pixels, test::kRed, 0));
    // The copy may be changed later, unlike its read-only source.
    CHECK(test::ReadBytes(bench.Image(L"00001.png")) == test::ReadBytes(source));
    CHECK(!IsReadOnly(bench.Image(L"00001.png")));
    CHECK(bench.codec().Decode(bench.Thumb(L"00001.jpg"), 1000, {}).fullWidth == 64);
    SetFileAttributesW(source.c_str(), FILE_ATTRIBUTE_NORMAL);
}

TEST(LargePhotoGetsAThumbnailOfItsOwn) {
    LoaderBench bench;
    const auto source =
        bench.SavePicture(bench.folder() / L"wide.png", test::SolidPicture(1200, 600, test::kBlue));
    app::PhotoTask reduced = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    reduced.source = source;
    app::PhotoTask large = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    large.source = source;
    large.displaySide = 1000;
    bench.loader().Enqueue(std::move(reduced));
    bench.loader().Enqueue(std::move(large));

    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& first = Expect<app::PhotoLoaded>(results[0]);
    const auto& second = Expect<app::PhotoLoaded>(results[1]);
    // Decoded for the screen with some room to grow, and never below the thumbnail size.
    CHECK(first.id == 1 && first.pixels.width == 512);
    CHECK(second.id == 2 && second.pixels.width == 1020);
    CHECK(second.fullWidth == 1200);
    for (const wchar_t* thumb : {L"00001.jpg", L"00002.jpg"}) {
        const render::DecodedImage decoded = bench.codec().Decode(bench.Thumb(thumb), 2000, {});
        CHECK(decoded.fullWidth == 512 && decoded.fullHeight == 256);
    }
}

TEST(ExistingThumbnailIsKept) {
    LoaderBench bench;
    bench.SavePicture(bench.Image(L"00001.png"), test::SolidPicture(40, 40, test::kRed));
    test::WriteBytes(bench.Thumb(L"00001.jpg"), "kept");
    bench.loader().Enqueue(NewPhoto(bench, 1, L"00001.png", L"00001.jpg"));
    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.error == ImageError::None && result.pixels.width == 40);
    CHECK(result.sourceName == L"00001.png");
    CHECK(test::ReadBytes(bench.Thumb(L"00001.jpg")) == "kept");
}

TEST(PhotoWithAThumbnailIsDecodedForTheScreenAlone) {
    LoaderBench bench;
    bench.SavePicture(bench.Image(L"00001.png"), test::SolidPicture(1200, 600, test::kBlue));
    test::WriteBytes(bench.Thumb(L"00001.jpg"), "kept");
    bench.loader().Enqueue(NewPhoto(bench, 1, L"00001.png", L"00001.jpg"));
    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    // Not at the size of a thumbnail, which the photo without one is decoded at.
    CHECK(result.error == ImageError::None && result.pixels.width == 120);
    CHECK(result.fullWidth == 1200 && result.fullHeight == 600);
    CHECK(test::ReadBytes(bench.Thumb(L"00001.jpg")) == "kept");
}

// The thumbnails of a profile may be left when its pictures and lists are
// gone, and then the numbers start again.
TEST(NewPhotoReplacesAThumbnailLeftOfItsNumber) {
    LoaderBench bench;
    const auto source =
        bench.SavePicture(bench.folder() / L"new.png", test::SolidPicture(64, 32, test::kBlue));
    const std::vector<const wchar_t*> thumbs = {L"00001.jpg", L"00002.jpg", L"00003.jpg"};
    for (const wchar_t* thumb : thumbs) {
        bench.SavePicture(bench.Thumb(thumb), test::SolidPicture(40, 40, test::kRed));
    }
    app::PhotoTask added = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    added.source = source;
    app::PhotoTask pasted = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    pasted.source = test::SolidPicture(64, 32, test::kBlue);
    // A restored picture is put in place before its photo is loaded.
    std::filesystem::copy_file(source, bench.Image(L"00003.png"));
    app::PhotoTask restored = NewPhoto(bench, 3, L"00003.png", L"00003.jpg");
    restored.isNewPicture = true;
    bench.loader().Enqueue(std::move(added));
    bench.loader().Enqueue(std::move(pasted));
    bench.loader().Enqueue(std::move(restored));

    const auto results = bench.Wait(3);
    REQUIRE(results.size() == 3);
    for (const app::PhotoResult& result : results) {
        CHECK(Expect<app::PhotoLoaded>(result).error == ImageError::None);
    }
    for (const wchar_t* thumb : thumbs) {
        const render::DecodedImage decoded = bench.codec().Decode(bench.Thumb(thumb), 1000, {});
        CHECK_FOR(decoded.fullWidth == 64 && decoded.fullHeight == 32, thumb);
        CHECK_FOR(test::AllCloseTo(decoded.pixels, test::kBlue, 8), thumb);
    }
}

// A file that is open cannot be replaced, and a virus scanner may open the
// thumbnail just then. So does a program that only asks for its time or size,
// as the smoke test that waits for the new thumbnail did.
TEST(ThumbnailThatIsOpenForAMomentIsStillReplaced) {
    LoaderBench bench;
    const auto thumb =
        bench.SavePicture(bench.Thumb(L"00001.jpg"), test::SolidPicture(40, 40, test::kRed));
    bench.SavePicture(bench.Image(L"00001.png"), test::SolidPicture(64, 32, test::kBlue));
    app::PhotoTask restored = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    restored.isNewPicture = true;

    // Opened as a virus scanner does, sharing everything.
    const HANDLE open = CreateFileW(thumb.c_str(), GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(open != INVALID_HANDLE_VALUE);
    bench.loader().Enqueue(std::move(restored));
    Sleep(300);  // long enough for the loader to come to the thumbnail
    CloseHandle(open);

    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.error == ImageError::None && result.pixels.width == 64);
    const render::DecodedImage decoded = bench.codec().Decode(thumb, 1000, {});
    CHECK(decoded.fullWidth == 64 && decoded.fullHeight == 32);
    CHECK(test::AllCloseTo(decoded.pixels, test::kBlue, 8));
}

// Then the thumbnail of another picture is not kept either. Without one, the
// Photo Manager shows the picture, and the next start makes the thumbnail.
TEST(ThumbnailThatCannotBeMadeIsNotLeftFromAnotherPicture) {
    LoaderBench bench;
    const auto thumb =
        bench.SavePicture(bench.Thumb(L"00001.jpg"), test::SolidPicture(40, 40, test::kRed));
    bench.SavePicture(bench.Image(L"00001.png"), test::SolidPicture(64, 32, test::kBlue));
    app::PhotoTask restored = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    restored.isNewPicture = true;
    // A folder where the new thumbnail is written first, so that it never can be.
    std::filesystem::create_directory(bench.Thumb(L"00001.jpg.tmp"));
    bench.loader().Enqueue(std::move(restored));

    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.error == ImageError::None && result.pixels.width == 64);
    CHECK(!std::filesystem::exists(thumb));
}

TEST(PhotoIsShownWithItsCrop) {
    LoaderBench bench;
    bench.SavePicture(bench.Image(L"00001.png"),
                      test::SplitPicture(200, 100, test::kBlue, test::kRed));
    app::PhotoTask task = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    task.record.crop = kRightHalf;
    bench.loader().Enqueue(std::move(task));
    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.fullWidth == 100 && result.fullHeight == 100);
    CHECK(test::AllCloseTo(result.pixels, test::kRed, 0));
    CHECK(test::AllCloseTo(bench.codec().Decode(bench.Thumb(L"00001.jpg"), 2000, {}).pixels,
                           test::kRed, 8));
}

TEST(PastedPixelsAreStoredAsPng) {
    LoaderBench bench;
    app::PhotoTask task = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    task.source = test::SolidPicture(20, 10, test::kGreen);
    bench.loader().Enqueue(std::move(task));
    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.error == ImageError::None);
    CHECK(test::AllCloseTo(result.pixels, test::kGreen, 0));
    CHECK(bench.codec().Decode(bench.Image(L"00002.png"), 100, {}).pixels.pixels ==
          test::SolidPicture(20, 10, test::kGreen).pixels);
    CHECK(std::filesystem::exists(bench.Thumb(L"00002.jpg")));
}

TEST(DrawnPictureIsStoredAsAPastedOneAndDrawnOffTheUiThread) {
    LoaderBench bench;
    app::PhotoTask task = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    std::atomic<DWORD> drawingThread{0};
    task.source = std::function<core::PixelBuffer()>([&drawingThread] {
        drawingThread = GetCurrentThreadId();
        return test::SolidPicture(20, 10, test::kGreen);
    });
    bench.loader().Enqueue(std::move(task));
    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.error == ImageError::None);
    CHECK(result.id == 2);
    CHECK(test::AllCloseTo(result.pixels, test::kGreen, 0));
    CHECK(result.fullWidth == 20 && result.fullHeight == 10);
    CHECK(bench.codec().Decode(bench.Image(L"00002.png"), 100, {}).pixels.pixels ==
          test::SolidPicture(20, 10, test::kGreen).pixels);
    CHECK(std::filesystem::exists(bench.Thumb(L"00002.jpg")));
    CHECK(drawingThread != 0 && drawingThread != GetCurrentThreadId());
}

TEST(PictureThatCannotBeDrawnIsNotAdded) {
    LoaderBench bench;
    app::PhotoTask nothing = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    nothing.source = std::function<core::PixelBuffer()>([] { return core::PixelBuffer{}; });
    // What is drawn has to have the shape of a photo, as what is pasted.
    app::PhotoTask narrow = NewPhoto(bench, 3, L"00003.png", L"00003.jpg");
    narrow.source =
        std::function<core::PixelBuffer()>([] { return test::SolidPicture(10, 41, test::kGreen); });
    bench.loader().Enqueue(std::move(nothing));
    bench.loader().Enqueue(std::move(narrow));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& first = Expect<app::PhotoLoaded>(results[0]);
    const auto& second = Expect<app::PhotoLoaded>(results[1]);
    CHECK(first.error == ImageError::Unreadable && first.pixels.empty());
    CHECK(second.error == ImageError::TooNarrow && second.pixels.empty());
    CHECK(!std::filesystem::exists(bench.Image(L"00002.png")));
    CHECK(!std::filesystem::exists(bench.Image(L"00003.png")));
    CHECK(std::filesystem::is_empty(bench.folder() / L"thumbs"));
}

TEST(FilesThatAreNotPicturesAreNotAdded) {
    LoaderBench bench;
    test::WriteBytes(bench.folder() / L"notes.jpg", "not a picture");
    app::PhotoTask notes = NewPhoto(bench, 1, L"00001.jpg", L"00001.jpg");
    notes.source = bench.folder() / L"notes.jpg";
    app::PhotoTask missing = NewPhoto(bench, 2, L"00002.jpg", L"00002.jpg");
    missing.source = bench.folder() / L"missing.jpg";
    bench.loader().Enqueue(std::move(notes));
    bench.loader().Enqueue(std::move(missing));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& first = Expect<app::PhotoLoaded>(results[0]);
    const auto& second = Expect<app::PhotoLoaded>(results[1]);
    CHECK(first.error == ImageError::Unsupported && first.sourceName == L"notes.jpg");
    CHECK(second.error == ImageError::NotFound && second.sourceName == L"missing.jpg");
    CHECK(first.pixels.empty());
    CHECK(std::filesystem::is_empty(bench.folder() / L"images"));
    CHECK(std::filesystem::is_empty(bench.folder() / L"thumbs"));
}

// On the desktop such a photo would be a strip, hard to see and to take hold of.
TEST(PicturesTooLongAndNarrowForAPhotoAreNotAdded) {
    LoaderBench bench;
    const auto wide =
        bench.SavePicture(bench.folder() / L"wide.png", test::SolidPicture(401, 100, test::kRed));
    const auto tall =
        bench.SavePicture(bench.folder() / L"tall.jpg", test::SolidPicture(100, 401, test::kRed));
    const auto widest =
        bench.SavePicture(bench.folder() / L"widest.png", test::SolidPicture(400, 100, test::kRed));
    app::PhotoTask first = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    first.source = wide;
    app::PhotoTask second = NewPhoto(bench, 2, L"00002.jpg", L"00002.jpg");
    second.source = tall;
    app::PhotoTask pasted = NewPhoto(bench, 3, L"00003.png", L"00003.jpg");
    pasted.source = test::SolidPicture(10, 41, test::kGreen);
    app::PhotoTask fitting = NewPhoto(bench, 4, L"00004.png", L"00004.jpg");
    fitting.source = widest;
    bench.loader().Enqueue(std::move(first));
    bench.loader().Enqueue(std::move(second));
    bench.loader().Enqueue(std::move(pasted));
    bench.loader().Enqueue(std::move(fitting));

    const auto results = bench.Wait(4);
    REQUIRE(results.size() == 4);
    const auto& r0 = Expect<app::PhotoLoaded>(results[0]);
    const auto& r1 = Expect<app::PhotoLoaded>(results[1]);
    const auto& r2 = Expect<app::PhotoLoaded>(results[2]);
    const auto& r3 = Expect<app::PhotoLoaded>(results[3]);
    CHECK(r0.error == ImageError::TooNarrow && r0.sourceName == L"wide.png");
    CHECK(r1.error == ImageError::TooNarrow && r1.sourceName == L"tall.jpg");
    CHECK(r2.error == ImageError::TooNarrow);
    CHECK(r0.pixels.empty() && r1.pixels.empty() && r2.pixels.empty());
    CHECK(r3.error == ImageError::None);
    CHECK(r3.fullWidth == 400 && r3.fullHeight == 100);
    // Nothing is stored of the pictures that were refused.
    std::vector<std::wstring> stored;
    for (const auto& entry : std::filesystem::directory_iterator(bench.folder() / L"images")) {
        stored.push_back(entry.path().filename().wstring());
    }
    for (const auto& entry : std::filesystem::directory_iterator(bench.folder() / L"thumbs")) {
        stored.push_back(entry.path().filename().wstring());
    }
    CHECK((stored == std::vector<std::wstring>{L"00004.png", L"00004.jpg"}));
}

// Older profiles keep working, and so do the pictures of a backup.
TEST(PhotosOfTheProfileAreLoadedWhateverTheirShape) {
    LoaderBench bench;
    bench.SavePicture(bench.Image(L"00001.png"), test::SolidPicture(1000, 10, test::kBlue));
    bench.SavePicture(bench.Image(L"00002.png"), test::SolidPicture(10, 1000, test::kBlue));
    app::PhotoTask restored = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    restored.isNewPicture = true;
    bench.loader().Enqueue(NewPhoto(bench, 1, L"00001.png", L"00001.jpg"));
    bench.loader().Enqueue(std::move(restored));

    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& r0 = Expect<app::PhotoLoaded>(results[0]);
    const auto& r1 = Expect<app::PhotoLoaded>(results[1]);
    CHECK(r0.error == ImageError::None && r0.fullWidth == 1000);
    CHECK(r1.error == ImageError::None && r1.fullHeight == 1000);
}

TEST(PhotoThatCannotBeStoredIsNotAdded) {
    LoaderBench bench;
    const auto source =
        bench.SavePicture(bench.folder() / L"fine.png", test::SolidPicture(10, 10, test::kRed));
    app::PhotoTask copied = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    copied.picturePath = bench.folder() / L"gone" / L"00001.png";
    copied.source = source;
    app::PhotoTask pasted = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    pasted.picturePath = bench.folder() / L"gone" / L"00002.png";
    pasted.source = test::SolidPicture(10, 10, test::kRed);
    bench.loader().Enqueue(std::move(copied));
    bench.loader().Enqueue(std::move(pasted));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& r0 = Expect<app::PhotoLoaded>(results[0]);
    const auto& r1 = Expect<app::PhotoLoaded>(results[1]);
    CHECK(r0.error != ImageError::None && r0.pixels.empty());
    CHECK(r1.error == ImageError::Unreadable);
    CHECK(std::filesystem::is_empty(bench.folder() / L"thumbs"));
}

TEST(CanceledBatchSkipsItsPhotos) {
    LoaderBench bench;
    auto batch = std::make_shared<app::LoadBatch>();
    batch->canceled = true;
    app::PhotoTask task = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    task.source = test::SolidPicture(10, 10, test::kRed);
    task.batch = batch;
    bench.loader().Enqueue(std::move(task));
    const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
    CHECK(result.canceled && result.batch == batch);
    CHECK(std::filesystem::is_empty(bench.folder() / L"images"));
}

TEST(PhotoIsDecodedAgainForANewSize) {
    LoaderBench bench;
    const auto picture = bench.SavePicture(bench.Image(L"00005.png"),
                                           test::SplitPicture(200, 100, test::kBlue, test::kRed));
    app::DecodeTask display = Decode(5, picture, 30, DecodePurpose::Display);
    display.crop = kRightHalf;
    bench.loader().Enqueue(std::move(display));
    const app::PictureDecoded result = bench.WaitOne<app::PictureDecoded>();
    CHECK(result.purpose == DecodePurpose::Display && result.id == 5);
    CHECK(result.pixels.width == 50 && result.pixels.height == 50);  // 20 pixels to spare
    CHECK(result.fullWidth == 100 && result.fullHeight == 100);
    CHECK(test::AllCloseTo(result.pixels, test::kRed, kCropEdgeBlend));
    CHECK(test::PixelAt(result.pixels, 25, 25) == test::kRed);
}

TEST(ThumbnailsFallBackToThePicture) {
    LoaderBench bench;
    const auto picture = bench.SavePicture(bench.Image(L"00005.png"),
                                           test::SplitPicture(200, 100, test::kBlue, test::kRed));
    // A thumbnail is cropped already, so its crop is not applied again.
    const auto thumb =
        bench.SavePicture(bench.Thumb(L"00005.jpg"), test::SolidPicture(64, 64, test::kGreen));
    app::DecodeTask stored = Decode(5, thumb, 32, DecodePurpose::ManagerThumbnail);
    stored.crop = kRightHalf;
    stored.fallbackPath = picture;
    app::DecodeTask missing =
        Decode(6, bench.Thumb(L"00006.jpg"), 40, DecodePurpose::ConfirmThumbnail);
    missing.crop = kRightHalf;
    missing.fallbackPath = picture;
    bench.loader().Enqueue(std::move(stored));
    bench.loader().Enqueue(std::move(missing));
    auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    auto first = Expect<app::PictureDecoded>(results[0]);
    auto second = Expect<app::PictureDecoded>(results[1]);
    // Pictures of different photos are read side by side, so either may be first.
    if (first.id == 6) {
        std::swap(first, second);
    }
    CHECK(first.purpose == DecodePurpose::ManagerThumbnail && first.id == 5);
    CHECK(first.pixels.width == 32 && first.pixels.height == 32);
    CHECK(test::AllCloseTo(first.pixels, test::kGreen, 8));
    CHECK(second.purpose == DecodePurpose::ConfirmThumbnail && second.id == 6);
    CHECK(second.error == ImageError::None);
    CHECK(second.pixels.width == 40 && second.pixels.height == 40);
    CHECK(test::AllCloseTo(second.pixels, test::kRed, kCropEdgeBlend));
}

TEST(CropBoardGetsTheWholePicture) {
    LoaderBench bench;
    const auto picture = bench.SavePicture(bench.Image(L"00005.png"),
                                           test::SplitPicture(200, 100, test::kBlue, test::kRed));
    app::DecodeTask task = Decode(5, picture, 100, DecodePurpose::CropBoard);
    task.crop = kRightHalf;
    task.token = 17;
    bench.loader().Enqueue(std::move(task));
    const app::PictureDecoded result = bench.WaitOne<app::PictureDecoded>();
    CHECK(result.purpose == DecodePurpose::CropBoard && result.token == 17);
    CHECK(result.pixels.width == 100 && result.pixels.height == 50);
    CHECK(result.fullWidth == 200);
    CHECK(bench.loader().TakeResults().empty());
}

TEST(OnlyTheNewestSizeIsDecoded) {
    LoaderBench bench;
    const auto picture =
        bench.SavePicture(bench.Image(L"00005.png"), test::SolidPicture(200, 200, test::kRed));
    bench.Occupy();
    bench.loader().Enqueue(Decode(5, picture, 10, DecodePurpose::Display));
    bench.loader().Enqueue(Decode(5, picture, 60, DecodePurpose::Display));
    bench.loader().Enqueue(Decode(5, picture, 20, DecodePurpose::ManagerThumbnail));
    bench.loader().Enqueue(Decode(6, picture, 10, DecodePurpose::Display));
    const auto results = bench.Wait(4);  // with the picture change that kept the loader busy
    std::vector<int> displaySizes;
    int thumbnails = 0;
    for (const app::PhotoResult& result : results) {
        if (const auto* decoded = std::get_if<app::PictureDecoded>(&result)) {
            if (decoded->id == 5 && decoded->purpose == DecodePurpose::Display) {
                displaySizes.push_back(decoded->pixels.width);
            } else if (decoded->id == 5) {
                ++thumbnails;
            }
        }
    }
    CHECK(displaySizes == std::vector<int>{80});
    CHECK(thumbnails == 1);
}

TEST(WhatTheUserWaitsForGoesFirst) {
    LoaderBench bench(1);  // one thing at a time shows the order they are taken in
    const auto picture =
        bench.SavePicture(bench.Image(L"00005.png"), test::SolidPicture(100, 100, test::kRed));
    bench.Occupy();
    bench.loader().Enqueue(NewPhoto(bench, 5, L"00005.png", L"00005.jpg"));
    bench.loader().Enqueue(Decode(5, picture, 30, DecodePurpose::Display));
    app::PictureChangeTask change;
    change.id = 5;
    change.currentPath = picture;
    change.thumbPath = bench.Thumb(L"00005.jpg");
    bench.loader().Enqueue(std::move(change));
    const auto results = bench.Wait(4);
    REQUIRE(results.size() == 4);
    CHECK(Expect<app::PictureChanged>(results[0]).id == 999);
    CHECK(std::holds_alternative<app::PictureChanged>(results[1]));
    CHECK(std::holds_alternative<app::PictureDecoded>(results[2]));
    CHECK(std::holds_alternative<app::PhotoLoaded>(results[3]));
}

TEST(PastedPictureReplacesTheStoredOne) {
    LoaderBench bench;
    const auto current =
        bench.SavePicture(bench.Image(L"00003.jpg"), test::SolidPicture(40, 20, test::kRed));
    app::PictureChangeTask task;
    task.id = 3;
    task.currentPath = current;
    task.source = test::SolidPicture(30, 30, test::kGreen);
    task.thumbPath = bench.Thumb(L"00003.jpg");
    bench.loader().Enqueue(std::move(task));
    const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
    CHECK(result.error == ImageError::None);
    CHECK(result.pictureFile == L"00003.png" && result.replacedFile == current);
    CHECK(result.sourceName == L"00003.jpg");
    CHECK(test::AllCloseTo(result.pixels, test::kGreen, 0));
    CHECK(result.fullWidth == 30);
    CHECK(std::filesystem::exists(bench.Thumb(L"00003.jpg")));
    // The program deletes the old file once the photo shows the new one.
    CHECK(std::filesystem::exists(current));
}

TEST(TurnedJpegStaysAJpeg) {
    LoaderBench bench;
    const auto current = bench.SavePicture(bench.Image(L"00004.jpg"),
                                           test::SplitPicture(64, 32, test::kBlue, test::kRed));
    app::PictureChangeTask task;
    task.id = 4;
    task.currentPath = current;
    task.transforms = {core::PictureTransform::RotateRight};
    task.thumbPath = bench.Thumb(L"00004.jpg");
    bench.loader().Enqueue(std::move(task));
    const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
    CHECK(result.error == ImageError::None);
    CHECK(result.pictureFile == L"00004.jpg" && result.replacedFile.empty());
    CHECK(result.fullWidth == 32 && result.fullHeight == 64);
    const render::DecodedImage stored = bench.codec().Decode(current, 1000, {});
    CHECK(stored.fullWidth == 32 && stored.fullHeight == 64);
    CHECK(test::CloseTo(test::PixelAt(stored.pixels, 16, 8), test::kBlue, 12));
    CHECK(test::CloseTo(test::PixelAt(stored.pixels, 16, 56), test::kRed, 12));
}

TEST(FlippedPngStaysAPng) {
    LoaderBench bench;
    const auto current = bench.SavePicture(bench.Image(L"00004.png"),
                                           test::SplitPicture(64, 32, test::kBlue, test::kRed));
    app::PictureChangeTask task;
    task.id = 4;
    task.currentPath = current;
    task.transforms = {core::PictureTransform::FlipHorizontal,
                       core::PictureTransform::FlipVertical};
    task.thumbPath = bench.Thumb(L"00004.jpg");
    bench.loader().Enqueue(std::move(task));
    const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
    CHECK(result.pictureFile == L"00004.png" && result.replacedFile.empty());
    CHECK(bench.codec().Decode(current, 1000, {}).pixels.pixels ==
          test::SplitPicture(64, 32, test::kRed, test::kBlue).pixels);
}

// A turned picture is read whole, turned and saved, and each of the three takes memory for all
// its pixels, which a picture too large for the computer is refused. Refused for the second or
// the third, the thread of the loader ended the program.
TEST(TurnedPictureStaysAsItWasWhenMemoryIsRefused) {
    LoaderBench bench(1);
    const auto current = bench.SavePicture(bench.Image(L"00004.png"),
                                           test::SplitPicture(800, 600, test::kBlue, test::kRed));
    const std::string before = test::ReadBytes(current);
    std::size_t pieces = 0;
    for (std::size_t which = 0;; ++which) {
        REQUIRE(which < 20);
        const std::wstring what = std::format(L"piece {}", which);
        app::PictureChangeTask task;
        task.id = 4;
        task.currentPath = current;
        task.transforms = {core::PictureTransform::RotateRight};
        task.thumbPath = bench.Thumb(L"00004.jpg");
        const test::RefusedMemory memory(kMuchMemory, which);
        bench.loader().Enqueue(std::move(task));
        const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
        if (memory.refused() == 0) {
            CHECK(result.error == ImageError::None);
            CHECK(result.pictureFile == L"00004.png");
            CHECK(result.fullWidth == 600 && result.fullHeight == 800);
            break;
        }
        ++pieces;
        // Whichever of the three it was, the picture was too large, and its file is in order.
        CHECK_FOR(result.id == 4 && result.error == ImageError::TooLarge, what);
        // The codec makes an error of being refused. Turning throws, and the log gets that.
        CHECK_FOR((which == 1) == (result.thrown.find("bad allocation") != std::string::npos),
                  what);
        CHECK_FOR(result.pictureFile.empty() && result.pixels.empty(), what);
        CHECK_FOR(test::ReadBytes(current) == before, what);
        CHECK_FOR(!std::filesystem::exists(bench.Image(L"00004.png.tmp")), what);
        CHECK_FOR(std::filesystem::is_empty(bench.folder() / L"thumbs"), what);
    }
    // The pixels as they are read, as they are turned and as a PNG wants them.
    CHECK_EQ(pieces, std::size_t{3});
}

// A pasted picture is saved as a PNG and then read for the photo, and each asks for the memory
// of its pixels once more. Refused it, the picture is too large, and nothing of it stays in the
// profile. It was a file that could not be read, which there was none of.
TEST(PastedPictureThatIsRefusedItsMemoryIsTooLargeAndNotAdded) {
    LoaderBench bench(1);
    std::size_t pieces = 0;
    for (std::size_t which = 0;; ++which) {
        REQUIRE(which < 20);
        const std::wstring what = std::format(L"piece {}", which);
        app::PhotoTask task = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
        task.source = test::SolidPicture(800, 600, test::kGreen);
        task.displaySide = 1000;  // so that the photo takes all the pixels
        const test::RefusedMemory memory(kMuchMemory, which);
        bench.loader().Enqueue(std::move(task));
        const app::PhotoLoaded result = bench.WaitOne<app::PhotoLoaded>();
        if (memory.refused() == 0) {
            CHECK(result.error == ImageError::None);
            CHECK(result.pixels.width == 800 && result.pixels.height == 600);
            break;
        }
        ++pieces;
        CHECK_FOR(result.id == 2 && result.error == ImageError::TooLarge, what);
        CHECK_FOR(result.pixels.empty() && result.thrown.empty(), what);
        CHECK_FOR(std::filesystem::is_empty(bench.folder() / L"images"), what);
        CHECK_FOR(std::filesystem::is_empty(bench.folder() / L"thumbs"), what);
    }
    // The pixels as a PNG wants them, and as they are read for the photo.
    CHECK_EQ(pieces, std::size_t{2});
}

// The same for a picture pasted into the Crop Board, which takes the place of the one that the
// photo has.
TEST(PicturePastedOverAnotherIsTooLargeWhenItIsRefusedItsMemory) {
    LoaderBench bench(1);
    const auto current =
        bench.SavePicture(bench.Image(L"00006.jpg"), test::SolidPicture(40, 20, test::kRed));
    const std::string before = test::ReadBytes(current);
    app::PictureChangeTask task;
    task.id = 6;
    task.currentPath = current;
    task.source = test::SolidPicture(800, 600, test::kGreen);
    task.thumbPath = bench.Thumb(L"00006.jpg");
    app::PictureChanged result;
    {
        const test::RefusedMemory memory(kMuchMemory, 0);
        bench.loader().Enqueue(std::move(task));
        result = bench.WaitOne<app::PictureChanged>();
        CHECK_EQ(memory.refused(), std::size_t{1});
    }
    CHECK(result.id == 6 && result.error == ImageError::TooLarge);
    CHECK(result.pictureFile.empty() && result.pixels.empty() && result.thrown.empty());
    CHECK(test::ReadBytes(current) == before);
    CHECK(!std::filesystem::exists(bench.Image(L"00006.png")));
    CHECK(!std::filesystem::exists(bench.Image(L"00006.png.tmp")));
    CHECK(std::filesystem::is_empty(bench.folder() / L"thumbs"));
}

// Memory can be refused where the loader has made no error of it, as while a picture is drawn
// or turned. That is thrown, and the picture is then too large as well.
TEST(TaskThatIsRefusedMemoryHasAPictureThatIsTooLarge) {
    LoaderBench bench(1);
    app::PhotoTask thrower = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    thrower.source =
        std::function<core::PixelBuffer()>([]() -> core::PixelBuffer { throw std::bad_alloc(); });
    bench.loader().Enqueue(std::move(thrower));
    const app::PhotoLoaded failed = bench.WaitOne<app::PhotoLoaded>();
    CHECK(failed.id == 2 && failed.error == ImageError::TooLarge && failed.pixels.empty());
    CHECK(failed.thrown.find("bad allocation") != std::string::npos);
    CHECK(std::filesystem::is_empty(bench.folder() / L"images"));
}

// Whatever a task throws is the end of that task, with an error as for a picture that cannot
// be read, and of nothing else. It was the end of the program.
TEST(TaskThatThrowsFailsAndTheLoaderGoesOn) {
    LoaderBench bench(1);
    auto batch = std::make_shared<app::LoadBatch>();
    app::PhotoTask thrower = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    thrower.source = std::function<core::PixelBuffer()>(
        []() -> core::PixelBuffer { throw std::runtime_error("made up"); });
    thrower.needsPlacement = true;
    thrower.batchIndex = 3;
    thrower.batch = batch;
    app::PhotoTask next = NewPhoto(bench, 3, L"00003.png", L"00003.jpg");
    next.source =
        bench.SavePicture(bench.folder() / L"Summer.png", test::SolidPicture(64, 32, test::kRed));
    bench.loader().Enqueue(std::move(thrower));
    bench.loader().Enqueue(std::move(next));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& failed = Expect<app::PhotoLoaded>(results[0]);
    CHECK(failed.id == 2 && failed.record.id == 2);
    CHECK(failed.error == ImageError::Unreadable && failed.pixels.empty() && !failed.canceled);
    CHECK(failed.needsPlacement && failed.batchIndex == 3 && failed.batch == batch);
    CHECK(failed.sourceName == L"00002.png");
    CHECK(failed.thrown.find("made up") != std::string::npos);
    const auto& loaded = Expect<app::PhotoLoaded>(results[1]);
    CHECK(loaded.id == 3 && loaded.error == ImageError::None && loaded.thrown.empty());
    CHECK(test::AllCloseTo(loaded.pixels, test::kRed, 0));
    CHECK(!std::filesystem::exists(bench.Image(L"00002.png")));
    CHECK(!std::filesystem::exists(bench.Thumb(L"00002.jpg")));
}

TEST(PictureIsReplacedByAnotherFile) {
    LoaderBench bench;
    const auto current =
        bench.SavePicture(bench.Image(L"00006.jpg"), test::SolidPicture(40, 20, test::kRed));
    const auto source =
        bench.SavePicture(bench.folder() / L"New.PNG", test::SolidPicture(10, 10, test::kBlue));
    app::PictureChangeTask task;
    task.id = 6;
    task.currentPath = current;
    task.source = source;
    task.thumbPath = bench.Thumb(L"00006.jpg");
    task.crop = kRightHalf;
    bench.loader().Enqueue(std::move(task));
    const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
    CHECK(result.error == ImageError::None && result.crop == kRightHalf);
    CHECK(result.pictureFile == L"00006.png" && result.replacedFile == current);
    CHECK(result.sourceName == L"New.PNG");
    CHECK(result.fullWidth == 5 && result.fullHeight == 10);
    CHECK(test::ReadBytes(bench.Image(L"00006.png")) == test::ReadBytes(source));
    CHECK(!std::filesystem::exists(bench.Image(L"00006.png.tmp")));
}

// A changed picture takes the place of the old one, or the old one is removed soon after, and
// it was the only copy. Windows keeps what a program writes in memory for some seconds and can
// write the new name down before that. So each new picture is flushed to disk before it gets
// its name, however it was made. The thumbnail is not waited for: it can be made again.
TEST(ChangedPictureIsOnDiskBeforeItGetsItsName) {
    LoaderBench bench(1);
    const core::PixelBuffer old = test::SplitPicture(64, 32, test::kBlue, test::kRed);
    const auto other =
        bench.SavePicture(bench.folder() / L"Other.PNG", test::SolidPicture(10, 10, test::kBlue));
    struct Change {
        const wchar_t* what;
        const wchar_t* current;
        bool currentIsJpeg;
        app::PictureChangeSource source;
        std::vector<core::PictureTransform> transforms;
        const wchar_t* expected;
    };
    // clang-format off: a table, with a change in each row
    const Change changes[] = {
        {L"a turned JPEG, under its name", L"00001.jpg", true, {},
         {core::PictureTransform::RotateRight}, L"00001.jpg"},
        {L"a flipped PNG, under its name", L"00002.png", false, {},
         {core::PictureTransform::FlipVertical}, L"00002.png"},
        {L"a turned JPEG, under another name", L"00003.jpeg", true, {},
         {core::PictureTransform::RotateLeft}, L"00003.jpg"},
        {L"a pasted picture", L"00004.jpg", true, test::SolidPicture(30, 30, test::kGreen), {},
         L"00004.png"},
        {L"another file, under another name", L"00005.jpg", true, other, {}, L"00005.png"},
        {L"another file, under the name of the old one", L"00006.png", false, other, {},
         L"00006.png"},
    };
    // clang-format on
    const test::DiskCalls calls;
    core::PhotoId id = 0;
    for (const Change& change : changes) {
        const auto current = bench.Image(change.current);
        REQUIRE(change.currentIsJpeg ? bench.codec().SaveJpeg(current, old)
                                     : bench.codec().SavePng(current, old));
        app::PictureChangeTask task;
        task.id = ++id;
        task.currentPath = current;
        task.source = change.source;
        task.transforms = change.transforms;
        task.thumbPath = bench.Thumb(std::format(L"{:05}.jpg", id).c_str());
        const std::filesystem::path thumb = task.thumbPath;
        bench.loader().Enqueue(std::move(task));
        const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
        CHECK_FOR(result.error == ImageError::None, change.what);
        CHECK_FOR(result.pictureFile == change.expected, change.what);
        CHECK_FOR(calls.WasOnDiskBeforeItsName(bench.Image(change.expected)), change.what);
        CHECK_FOR(std::filesystem::exists(thumb) && !calls.WasFlushed(thumb), change.what);
    }
}

// The same for a picture that the program itself has the only copy of when it adds the photo.
TEST(PastedPhotoIsOnDiskBeforeItGetsItsName) {
    LoaderBench bench(1);
    const test::DiskCalls calls;
    app::PhotoTask pasted = NewPhoto(bench, 1, L"00001.png", L"00001.jpg");
    pasted.source = test::SolidPicture(64, 32, test::kRed);
    app::PhotoTask drawn = NewPhoto(bench, 2, L"00002.png", L"00002.jpg");
    drawn.source =
        std::function<core::PixelBuffer()>([] { return test::SolidPicture(64, 32, test::kGreen); });
    bench.loader().Enqueue(std::move(pasted));
    bench.loader().Enqueue(std::move(drawn));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    for (const app::PhotoResult& result : results) {
        CHECK(Expect<app::PhotoLoaded>(result).error == ImageError::None);
    }
    for (const wchar_t* name : {L"00001.png", L"00002.png"}) {
        CHECK_FOR(calls.WasOnDiskBeforeItsName(bench.Image(name)), name);
    }
    for (const wchar_t* name : {L"00001.jpg", L"00002.jpg"}) {
        const auto thumb = bench.Thumb(name);
        CHECK_FOR(std::filesystem::exists(thumb) && !calls.WasFlushed(thumb), name);
    }
}

TEST(BrokenReplacementChangesNothing) {
    LoaderBench bench;
    const auto current =
        bench.SavePicture(bench.Image(L"00006.jpg"), test::SolidPicture(40, 20, test::kRed));
    const std::string before = test::ReadBytes(current);
    test::WriteBytes(bench.folder() / L"notes.png", "not a picture");
    app::PictureChangeTask replace;
    replace.id = 6;
    replace.currentPath = current;
    replace.source = bench.folder() / L"notes.png";
    replace.thumbPath = bench.Thumb(L"00006.jpg");
    app::PictureChangeTask turnMissing;
    turnMissing.id = 7;
    turnMissing.currentPath = bench.Image(L"00007.jpg");
    turnMissing.transforms = {core::PictureTransform::RotateLeft};
    turnMissing.thumbPath = bench.Thumb(L"00007.jpg");
    bench.loader().Enqueue(std::move(replace));
    bench.loader().Enqueue(std::move(turnMissing));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& r0 = Expect<app::PictureChanged>(results[0]);
    const auto& r1 = Expect<app::PictureChanged>(results[1]);
    CHECK(r0.error == ImageError::Unsupported && r0.pictureFile.empty());
    CHECK(r1.error == ImageError::NotFound);
    CHECK(test::ReadBytes(current) == before);
    CHECK(!std::filesystem::exists(bench.Image(L"00006.png")));
    CHECK(std::filesystem::is_empty(bench.folder() / L"thumbs"));
}

TEST(PictureInUseIsNotReplaced) {
    LoaderBench bench;
    const auto current =
        bench.SavePicture(bench.Image(L"00006.png"), test::SolidPicture(40, 20, test::kRed));
    const std::string before = test::ReadBytes(current);
    const auto source =
        bench.SavePicture(bench.folder() / L"new.png", test::SolidPicture(10, 10, test::kBlue));
    app::PictureChangeTask fromFile;
    fromFile.id = 6;
    fromFile.currentPath = current;
    fromFile.source = source;
    fromFile.thumbPath = bench.Thumb(L"00006.jpg");
    app::PictureChangeTask fromPixels = fromFile;
    fromPixels.source = test::SolidPicture(10, 10, test::kGreen);

    // Another program holds the picture open without sharing it.
    const HANDLE lock = CreateFileW(current.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    bench.loader().Enqueue(std::move(fromFile));
    bench.loader().Enqueue(std::move(fromPixels));
    const auto results = bench.Wait(2);
    CloseHandle(lock);
    REQUIRE(results.size() == 2);
    for (const app::PhotoResult& result : results) {
        const auto& changed = Expect<app::PictureChanged>(result);
        CHECK(changed.error == ImageError::Unreadable && changed.pictureFile.empty());
    }
    CHECK(test::ReadBytes(current) == before);
    CHECK(!std::filesystem::exists(bench.Image(L"00006.png.tmp")));
}

TEST(NewCropMakesANewThumbnail) {
    LoaderBench bench;
    const auto current = bench.SavePicture(bench.Image(L"00007.png"),
                                           test::SplitPicture(200, 100, test::kBlue, test::kRed));
    app::PictureChangeTask task;
    task.id = 7;
    task.currentPath = current;
    task.thumbPath = bench.Thumb(L"00007.jpg");
    task.crop = kRightHalf;
    bench.loader().Enqueue(std::move(task));
    const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
    CHECK(result.pictureFile == L"00007.png" && result.replacedFile.empty());
    CHECK(result.fullWidth == 100 && result.fullHeight == 100);
    CHECK(test::AllCloseTo(result.pixels, test::kRed, 0));
    const render::DecodedImage thumb = bench.codec().Decode(bench.Thumb(L"00007.jpg"), 1000, {});
    CHECK(thumb.fullWidth == 100 && thumb.fullHeight == 100);
    CHECK(test::AllCloseTo(thumb.pixels, test::kRed, 8));
}

TEST(NewCropReplacesAThumbnailThatIsOpenForAMoment) {
    LoaderBench bench;
    const auto current = bench.SavePicture(bench.Image(L"00007.png"),
                                           test::SplitPicture(200, 100, test::kBlue, test::kRed));
    const auto thumb = bench.SavePicture(bench.Thumb(L"00007.jpg"),
                                         test::SplitPicture(200, 100, test::kBlue, test::kRed));
    app::PictureChangeTask task;
    task.id = 7;
    task.currentPath = current;
    task.thumbPath = thumb;
    task.crop = kRightHalf;

    const HANDLE open = CreateFileW(thumb.c_str(), GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(open != INVALID_HANDLE_VALUE);
    bench.loader().Enqueue(std::move(task));
    Sleep(300);
    CloseHandle(open);

    const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
    CHECK(result.error == ImageError::None && result.pictureFile == L"00007.png");
    const render::DecodedImage decoded = bench.codec().Decode(thumb, 1000, {});
    CHECK(decoded.fullWidth == 100 && decoded.fullHeight == 100);
    CHECK(test::AllCloseTo(decoded.pixels, test::kRed, 8));
}

TEST(ChangeAskedForBeforeTheLastOneIsHandledWorksWithTheNewPicture) {
    LoaderBench bench;
    const auto current =
        bench.SavePicture(bench.Image(L"00003.jpg"), test::SolidPicture(40, 20, test::kRed));
    app::PictureChangeTask paste;
    paste.id = 3;
    paste.currentPath = current;
    paste.source = test::SolidPicture(30, 10, test::kGreen);
    paste.thumbPath = bench.Thumb(L"00003.jpg");
    // Asked for at once, as with a second press of Apply: nobody has heard
    // of the new name of the picture yet.
    app::PictureChangeTask crop;
    crop.id = 3;
    crop.currentPath = current;
    crop.thumbPath = paste.thumbPath;
    crop.crop = kRightHalf;
    bench.loader().Enqueue(std::move(paste));
    bench.loader().Enqueue(std::move(crop));

    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& r0 = Expect<app::PictureChanged>(results[0]);
    const auto& r1 = Expect<app::PictureChanged>(results[1]);
    CHECK(r0.pictureFile == L"00003.png" && r0.replacedFile == current);
    CHECK(r1.error == ImageError::None);
    CHECK(r1.pictureFile == L"00003.png" && r1.replacedFile.empty());
    CHECK(r1.crop == kRightHalf && r1.fullWidth == 15);
    CHECK(test::AllCloseTo(r1.pixels, test::kGreen, 0));
}

TEST(QuickTurnsOfAPictureAddUp) {
    LoaderBench bench;
    // It becomes a .jpg when it is turned, so the first turn gives it another name.
    bench.SavePicture(bench.Image(L"00004.jpg"),
                      test::SplitPicture(64, 32, test::kBlue, test::kRed));
    const auto current = bench.Image(L"00004.jpeg");
    std::filesystem::rename(bench.Image(L"00004.jpg"), current);
    for (int i = 0; i < 2; ++i) {
        app::PictureChangeTask task;
        task.id = 4;
        task.currentPath = current;
        task.transforms = {core::PictureTransform::RotateRight};
        task.thumbPath = bench.Thumb(L"00004.jpg");
        bench.loader().Enqueue(std::move(task));
    }
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& r0 = Expect<app::PictureChanged>(results[0]);
    const auto& r1 = Expect<app::PictureChanged>(results[1]);
    CHECK(r0.pictureFile == L"00004.jpg" && r0.replacedFile == current);
    CHECK(r1.pictureFile == L"00004.jpg" && r1.replacedFile.empty());
    CHECK(r1.fullWidth == 64 && r1.fullHeight == 32);
    CHECK(test::CloseTo(test::PixelAt(r1.pixels, 8, 16), test::kRed, 16));
    CHECK(test::CloseTo(test::PixelAt(r1.pixels, 56, 16), test::kBlue, 16));
}

TEST(NameThatAPictureHadIsNotUsedAgain) {
    LoaderBench bench;
    const auto current =
        bench.SavePicture(bench.Image(L"00006.jpg"), test::SolidPicture(40, 20, test::kRed));
    const auto source =
        bench.SavePicture(bench.folder() / L"new.jpg", test::SolidPicture(10, 10, test::kBlue));
    app::PictureChangeTask paste;
    paste.id = 6;
    paste.currentPath = current;
    paste.source = test::SolidPicture(30, 10, test::kGreen);
    paste.thumbPath = bench.Thumb(L"00006.jpg");
    app::PictureChangeTask open;
    open.id = 6;
    open.currentPath = current;
    open.source = source;
    open.thumbPath = paste.thumbPath;
    app::PictureChangeTask pasteAgain = paste;
    bench.loader().Enqueue(std::move(paste));
    bench.loader().Enqueue(std::move(open));
    bench.loader().Enqueue(std::move(pasteAgain));

    const auto results = bench.Wait(3);
    REQUIRE(results.size() == 3);
    // The program removes each old file some time after it has heard of the
    // change, which may be after any of the later changes.
    for (const app::PhotoResult& result : results) {
        const auto& changed = Expect<app::PictureChanged>(result);
        CHECK(changed.error == ImageError::None);
        CHECK(!changed.replacedFile.empty());
        CHECK(DeleteFileW(changed.replacedFile.c_str()));
    }
    const auto left = bench.Image(Expect<app::PictureChanged>(results.back()).pictureFile.c_str());
    CHECK(test::AllCloseTo(bench.codec().Decode(left, 100, {}).pixels, test::kGreen, 0));

    // Also once the changes have been handled and the old files are gone.
    app::PictureChangeTask later;
    later.id = 6;
    later.currentPath = left;
    later.source = source;
    later.thumbPath = bench.Thumb(L"00006.jpg");
    bench.loader().Enqueue(std::move(later));
    const app::PictureChanged last = bench.WaitOne<app::PictureChanged>();
    CHECK(last.error == ImageError::None && last.replacedFile == left);
    for (const app::PhotoResult& result : results) {
        CHECK(bench.Image(last.pictureFile.c_str()) !=
              Expect<app::PictureChanged>(result).replacedFile);
    }
    CHECK(test::ReadBytes(bench.Image(last.pictureFile.c_str())) == test::ReadBytes(source));
}

// Such a file may be a picture that no record names: one left by a change
// whose list could not be saved, or by a crash before the old file was
// removed. It may be the only copy.
TEST(ChangeDoesNotReplaceAFileLeftOfThePhoto) {
    LoaderBench bench;
    const std::vector<std::wstring> left = {L"00001.png", L"00001-2.png", L"00002.jpg",
                                            L"00003.png"};
    for (const std::wstring& name : left) {
        test::WriteBytes(bench.Image(name.c_str()), "left");
    }
    app::PictureChangeTask paste;
    paste.id = 1;
    paste.currentPath =
        bench.SavePicture(bench.Image(L"00001.jpg"), test::SolidPicture(40, 20, test::kRed));
    paste.source = test::SolidPicture(30, 10, test::kGreen);
    paste.thumbPath = bench.Thumb(L"00001.jpg");
    // A turned .jpeg is saved as a .jpg.
    app::PictureChangeTask turn;
    turn.id = 2;
    turn.currentPath = bench.Image(L"00002.jpeg");
    CHECK(bench.codec().SaveJpeg(turn.currentPath, test::SolidPicture(40, 20, test::kRed)));
    turn.transforms = {core::PictureTransform::RotateRight};
    turn.thumbPath = bench.Thumb(L"00002.jpg");
    app::PictureChangeTask open;
    open.id = 3;
    open.currentPath =
        bench.SavePicture(bench.Image(L"00003.jpg"), test::SolidPicture(40, 20, test::kRed));
    open.source =
        bench.SavePicture(bench.folder() / L"New.PNG", test::SolidPicture(10, 10, test::kBlue));
    open.thumbPath = bench.Thumb(L"00003.jpg");
    bench.loader().Enqueue(std::move(paste));
    bench.loader().Enqueue(std::move(turn));
    bench.loader().Enqueue(std::move(open));

    const auto results = bench.Wait(3);
    REQUIRE(results.size() == 3);
    const auto& r0 = Expect<app::PictureChanged>(results[0]);
    const auto& r1 = Expect<app::PictureChanged>(results[1]);
    const auto& r2 = Expect<app::PictureChanged>(results[2]);
    CHECK(r0.error == ImageError::None && r0.pictureFile == L"00001-3.png");
    CHECK(r1.error == ImageError::None && r1.pictureFile == L"00002-2.jpg");
    CHECK(r1.fullWidth == 20 && r1.fullHeight == 40);
    CHECK(r2.error == ImageError::None && r2.pictureFile == L"00003-2.png");
    for (const std::wstring& name : left) {
        CHECK_FOR(test::ReadBytes(bench.Image(name.c_str())) == "left", name);
    }
    CHECK(!std::filesystem::exists(bench.Image(L"00003-2.png.tmp")));
}

// Windows does not tell names apart by case, so 00004.jpg would be the same
// file as 00004.JPG, which the program removes once the list names the new one.
TEST(ChangeKeepsThePictureWhenOnlyTheCaseOfItsNameChanges) {
    LoaderBench bench;
    const auto current = bench.Image(L"00004.JPG");
    CHECK(bench.codec().SaveJpeg(current, test::SolidPicture(40, 20, test::kRed)));
    app::PictureChangeTask task;
    task.id = 4;
    task.currentPath = current;
    task.transforms = {core::PictureTransform::RotateRight};
    task.thumbPath = bench.Thumb(L"00004.jpg");
    bench.loader().Enqueue(std::move(task));
    const app::PictureChanged result = bench.WaitOne<app::PictureChanged>();
    CHECK(result.error == ImageError::None);
    if (!result.replacedFile.empty()) {
        CHECK(DeleteFileW(result.replacedFile.c_str()));
    }
    const render::DecodedImage stored =
        bench.codec().Decode(bench.Image(result.pictureFile.c_str()), 1000, {});
    CHECK(stored.fullWidth == 20 && stored.fullHeight == 40);
}

TEST(ChangeAfterAFailedOneKeepsThePicture) {
    LoaderBench bench;
    const auto current =
        bench.SavePicture(bench.Image(L"00006.jpg"), test::SolidPicture(40, 20, test::kRed));
    test::WriteBytes(bench.folder() / L"notes.png", "not a picture");
    app::PictureChangeTask broken;
    broken.id = 6;
    broken.currentPath = current;
    broken.source = bench.folder() / L"notes.png";
    broken.thumbPath = bench.Thumb(L"00006.jpg");
    app::PictureChangeTask crop;
    crop.id = 6;
    crop.currentPath = current;
    crop.thumbPath = broken.thumbPath;
    crop.crop = kRightHalf;
    bench.loader().Enqueue(std::move(broken));
    bench.loader().Enqueue(std::move(crop));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& r0 = Expect<app::PictureChanged>(results[0]);
    const auto& r1 = Expect<app::PictureChanged>(results[1]);
    CHECK(r0.error == ImageError::Unsupported);
    CHECK(r1.error == ImageError::None && r1.replacedFile.empty());
    CHECK(r1.pictureFile == L"00006.jpg" && r1.fullWidth == 20);
}

TEST(StopFinishesTheRequestedPictureChanges) {
    LoaderBench bench;
    for (int i = 1; i <= 3; ++i) {
        const std::wstring name = core::PhotoIdString(i);
        app::PictureChangeTask task;
        task.id = i;
        task.currentPath = bench.SavePicture(bench.Image((name + L".png").c_str()),
                                             test::SolidPicture(300, 300, test::kRed));
        task.transforms = {core::PictureTransform::RotateLeft};
        task.thumbPath = bench.Thumb((name + L".jpg").c_str());
        bench.loader().Enqueue(std::move(task));
    }
    bench.loader().Stop();
    const auto results = bench.loader().TakeResults();
    REQUIRE(results.size() == 3);
    for (const app::PhotoResult& result : results) {
        CHECK(Expect<app::PictureChanged>(result).error == ImageError::None);
    }
    bench.loader().Stop();  // a second time is harmless
}

// When the program closes, it keeps the photos that are being added by the results that the
// loader has after Stop. So there is a result for every picture that the loader has put into
// the profile, in the order of the photos, and nothing of a photo that it has not come to.
TEST(StopLeavesAResultForEveryPhotoThatItHasStored) {
    LoaderBench bench(4);
    const auto source = bench.SavePicture(bench.folder() / L"source.png",
                                          test::SplitPicture(1800, 1800, test::kRed, test::kBlue));
    constexpr int kPhotos = 12;
    for (int id = 1; id <= kPhotos; ++id) {
        const std::wstring name = core::PhotoIdString(id);
        app::PhotoTask task =
            NewPhoto(bench, id, (name + L".png").c_str(), (name + L".jpg").c_str());
        task.source = source;
        bench.loader().Enqueue(std::move(task));
    }
    bench.loader().Stop();
    const auto results = bench.loader().TakeResults();
    CHECK(results.size() <= static_cast<size_t>(kPhotos));
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& loaded = Expect<app::PhotoLoaded>(results[i]);
        CHECK(loaded.id == static_cast<core::PhotoId>(i + 1));
        CHECK(loaded.error == ImageError::None && !loaded.pixels.empty());
    }
    for (int id = 1; id <= kPhotos; ++id) {
        const std::wstring name = core::PhotoIdString(id);
        const bool finished = static_cast<size_t>(id) <= results.size();
        CHECK_FOR(std::filesystem::exists(bench.Image((name + L".png").c_str())) == finished, name);
        CHECK_FOR(std::filesystem::exists(bench.Thumb((name + L".jpg").c_str())) == finished, name);
    }
}

TEST(PhotosComeInTheOrderTheyWereAdded) {
    LoaderBench bench(4);
    // Large pictures take much longer than small ones, which must not overtake them.
    const auto large = bench.SavePicture(bench.folder() / L"large.png",
                                         test::SplitPicture(1800, 1800, test::kRed, test::kBlue));
    const auto little =
        bench.SavePicture(bench.folder() / L"small.png", test::SolidPicture(8, 8, test::kGreen));
    constexpr int kPhotos = 12;
    for (int id = 1; id <= kPhotos; ++id) {
        const std::wstring name = core::PhotoIdString(id);
        app::PhotoTask task =
            NewPhoto(bench, id, (name + L".png").c_str(), (name + L".jpg").c_str());
        task.source = id % 3 == 1 ? large : little;
        bench.loader().Enqueue(std::move(task));
    }
    const auto results = bench.Wait(kPhotos);
    REQUIRE(results.size() == kPhotos);
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& loaded = Expect<app::PhotoLoaded>(results[i]);
        CHECK(loaded.id == static_cast<core::PhotoId>(i + 1));
        CHECK(loaded.error == ImageError::None);
        CHECK(loaded.pixels.width == (i % 3 == 0 ? 512 : 8));
    }
}

// The pixels of a photo wait from when the loader has decoded them until the photo has been
// drawn, which takes longer. The loader keeps only so many photos ahead of that, but not the
// pictures that other windows wait for.
TEST(LoaderWorksOnlyALittleAheadOfThePhotosThatHaveBeenHandled) {
    LoaderBench bench(4, 2);
    constexpr int kPhotos = 5;
    for (int id = 1; id <= kPhotos; ++id) {
        const std::wstring name = core::PhotoIdString(id);
        bench.SavePicture(bench.Image((name + L".png").c_str()),
                          test::SolidPicture(8, 8, test::kGreen));
        bench.loader().Enqueue(
            NewPhoto(bench, id, (name + L".png").c_str(), (name + L".jpg").c_str()));
    }
    const std::vector<app::PhotoResult> first = bench.Wait(2);
    CHECK(IdsOf(first) == (std::vector<core::PhotoId>{1, 2}));
    bench.NothingMoreComes();
    bench.loader().Enqueue(
        Decode(9, bench.Image(L"00001.png"), 8, DecodePurpose::ManagerThumbnail));
    const std::vector<app::PhotoResult> thumbnail = bench.Wait(1);
    CHECK(IdsOf(thumbnail) == (std::vector<core::PhotoId>{9}));
    bench.loader().Handled(thumbnail.front());  // which lets no photo come
    bench.NothingMoreComes();

    bench.loader().Handled(first[0]);
    const std::vector<app::PhotoResult> third = bench.Wait(1);
    CHECK(IdsOf(third) == (std::vector<core::PhotoId>{3}));
    bench.NothingMoreComes();
    bench.loader().Handled(first[1]);
    bench.loader().Handled(third.front());
    CHECK(IdsOf(bench.Wait(2)) == (std::vector<core::PhotoId>{4, 5}));
}

// The pictures that the photo windows ask for count with the photos: every window asks for its
// picture again when Explorer has started again, or when the grips of all photos are turned on
// after a while.
TEST(PicturesThatPhotoWindowsAskForCountWithThePhotos) {
    LoaderBench bench(4, 2);
    const auto picture =
        bench.SavePicture(bench.Image(L"00005.png"), test::SolidPicture(8, 8, test::kGreen));
    for (core::PhotoId id = 1; id <= 3; ++id) {
        bench.loader().Enqueue(Decode(id, picture, 8, DecodePurpose::Display));
    }
    bench.loader().Enqueue(NewPhoto(bench, 5, L"00005.png", L"00005.jpg"));
    const std::vector<app::PhotoResult> first = bench.Wait(2);
    CHECK(SortedIdsOf(first) == (std::vector<core::PhotoId>{1, 2}));
    bench.NothingMoreComes();
    // The Crop Board does not wait for them.
    bench.loader().Enqueue(Decode(9, picture, 8, DecodePurpose::CropBoard));
    CHECK(IdsOf(bench.Wait(1)) == (std::vector<core::PhotoId>{9}));

    // The pictures that are asked for come before the photos, as they always do.
    bench.loader().Handled(first[0]);
    CHECK(IdsOf(bench.Wait(1)) == (std::vector<core::PhotoId>{3}));
    bench.loader().Handled(first[1]);
    CHECK(IdsOf(bench.Wait(1)) == (std::vector<core::PhotoId>{5}));
}

TEST(SmallPictureDoesNotWaitForALargeOne) {
    LoaderBench bench(2);
    const auto large = SaveSlowPicture(bench, bench.Image(L"00001.png"));
    const auto little =
        bench.SavePicture(bench.Image(L"00002.png"), test::SolidPicture(8, 8, test::kGreen));
    bench.loader().Enqueue(Decode(1, large, 100, DecodePurpose::Display));
    bench.loader().Enqueue(Decode(2, little, 100, DecodePurpose::Display));
    const auto results = bench.Wait(2);
    REQUIRE(results.size() == 2);
    const auto& r0 = Expect<app::PictureDecoded>(results[0]);
    const auto& r1 = Expect<app::PictureDecoded>(results[1]);
    CHECK(r0.id == 2 && r1.id == 1);
    CHECK(r1.pixels.width == 120);
}

TEST(SizesOfOnePhotoComeInTheOrderTheyWereAskedFor) {
    LoaderBench bench(4);
    // The same photo twice: first from a picture that takes long to read,
    // then from one that takes no time. A free thread must not start the
    // second while the first is being read, or the photo would end up with
    // the older of the two.
    const auto slow = SaveSlowPicture(bench, bench.Image(L"slow.png"));
    const auto quick =
        bench.SavePicture(bench.Image(L"quick.png"), test::SolidPicture(8, 8, test::kGreen));
    bench.loader().Enqueue(Decode(5, slow, 100, DecodePurpose::Display));
    Sleep(5);  // long enough to be started, far too short to be finished
    bench.loader().Enqueue(Decode(5, quick, 100, DecodePurpose::Display));
    const auto results = bench.WaitUntil([](const app::PhotoResult& r) {
        const auto* decoded = std::get_if<app::PictureDecoded>(&r);
        return decoded && decoded->pixels.width == 8;
    });
    // Had the first not been started in that time, the second replaced it in the queue.
    REQUIRE(!results.empty() && results.size() <= 2);
    CHECK(Expect<app::PictureDecoded>(results.back()).pixels.width == 8);
    if (results.size() == 2) {
        CHECK(Expect<app::PictureDecoded>(results.front()).pixels.width == 120);
    }
    // Nothing of the photo is still being read, to arrive after its newer size.
    bench.loader().Stop();
    CHECK(bench.loader().TakeResults().empty());
}

TEST(PictureIsChangedWhileNothingElseReadsIt) {
    LoaderBench bench(4);
    const auto current = SaveSlowPicture(bench, bench.Image(L"00003.png"));
    // The photo is being read for the screen when its picture is replaced.
    // A file that is open cannot be replaced, so the change waits its turn.
    bench.loader().Enqueue(Decode(3, current, 100, DecodePurpose::Display));
    Sleep(5);
    app::PictureChangeTask change;
    change.id = 3;
    change.currentPath = current;
    change.source = test::SolidPicture(30, 30, test::kGreen);
    change.thumbPath = bench.Thumb(L"00003.jpg");
    bench.loader().Enqueue(std::move(change));
    // And what is asked for after the change does not start beside it.
    bench.loader().Enqueue(Decode(3, current, 100, DecodePurpose::CropBoard));
    const auto results = bench.Wait(3);
    REQUIRE(results.size() == 3);
    for (const app::PhotoResult& result : results) {
        std::visit([](const auto& item) { CHECK(item.error == ImageError::None); }, result);
        if (const auto* decoded = std::get_if<app::PictureDecoded>(&result);
            decoded && decoded->purpose == DecodePurpose::CropBoard) {
            CHECK(test::AllCloseTo(decoded->pixels, test::kGreen, 0));  // the new picture
        }
    }
    CHECK(test::AllCloseTo(bench.codec().Decode(current, 100, {}).pixels, test::kGreen, 0));
}
