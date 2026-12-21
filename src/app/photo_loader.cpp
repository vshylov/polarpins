// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/photo_loader.hpp"

#include <objbase.h>

#include <algorithm>
#include <cwctype>
#include <limits>
#include <new>
#include <system_error>
#include <utility>

#include "win/failure.hpp"
#include "win/file_io.hpp"

namespace polarpins::app {
namespace {

// Thumbnails are large enough for the Photo Manager at 200% display scale.
constexpr int kThumbSide = 512;
constexpr float kThumbJpegQuality = 0.9f;
constexpr int kDisplayMargin = 20;
constexpr float kEditedJpegQuality = 0.95f;
// More threads than this bring the photos no sooner: each picture that is
// read is then drawn by the one thread of the windows, and with four readers
// that thread is already what the photos wait for.
constexpr unsigned kMaxThreads = 4;
// A file that is open cannot be replaced, and other programs open a thumbnail
// for a moment: a virus scanner, or one that only asks for its time or size.
constexpr int kThumbnailAttempts = 10;
constexpr DWORD kThumbnailRetryMs = 100;

render::ImageError CopyErrorFrom(DWORD error) {
    switch (error) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
            return render::ImageError::NotFound;
        default:
            return render::ImageError::Unreadable;
    }
}

// What the one who asked is told of a picture that could not be saved. One too large for the
// memory of the computer is that, as when it is read. Any other failure is of the disk or of
// the file, and the loader has no error of its own for writing.
render::ImageError SaveErrorOf(const render::SaveResult& result) {
    return result.tooLarge ? render::ImageError::TooLarge : render::ImageError::Unreadable;
}

std::wstring LowercaseExtensionOf(const std::filesystem::path& path) {
    std::wstring extension = path.extension().wstring();
    std::ranges::transform(extension, extension.begin(),
                           [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return extension;
}

bool IsJpegName(const std::filesystem::path& path) {
    const std::wstring extension = LowercaseExtensionOf(path);
    return extension == L".jpg" || extension == L".jpeg" || extension == L".jpe" ||
           extension == L".jfif";
}

// Puts the thumbnail in place of the one that is there, which shows another
// picture or another crop. If that cannot be done, the old one is removed:
// without it the Photo Manager shows the picture, and the next start makes a
// thumbnail. Runs on a loader thread, which may wait. It does not wait for the
// disk, though (render::WaitForDisk): there is a thumbnail to save for every
// photo that is added or restored, and where one cannot be read, the Photo
// Manager shows the picture.
void SaveThumbnail(render::ImageCodec& codec, const std::filesystem::path& path,
                   const core::PixelBuffer& pixels) {
    if (!pixels.empty()) {
        for (int attempt = 1; attempt <= kThumbnailAttempts; ++attempt) {
            if (codec.SaveJpeg(path, pixels, kThumbJpegQuality, render::WaitForDisk::No)) {
                return;
            }
            if (attempt < kThumbnailAttempts) {
                Sleep(kThumbnailRetryMs);
            }
        }
    }
    DeleteFileW(path.c_str());
}

// Draws the pixels of a task that has a picture of its own to draw. False if
// that gives no picture.
bool DrawSourcePixels(PhotoTask& task) {
    const auto* drawer = std::get_if<std::function<core::PixelBuffer()>>(&task.source);
    if (!drawer) {
        return true;
    }
    if (!*drawer) {
        return false;
    }
    core::PixelBuffer pixels = (*drawer)();
    if (pixels.empty()) {
        return false;
    }
    task.source = std::move(pixels);
    return true;
}

// A picture for a photo window: a photo, or a picture that its window has asked for.
bool IsForAPhotoWindow(DecodePurpose purpose) {
    return purpose == DecodePurpose::Display;
}

bool IsForAPhotoWindow(const PhotoResult& result) {
    const auto* decoded = std::get_if<PictureDecoded>(&result);
    return std::holds_alternative<PhotoLoaded>(result) ||
           (decoded && IsForAPhotoWindow(decoded->purpose));
}

}  // namespace

PhotoLoader::PhotoLoader(HWND notifyWindow, UINT notifyMessage, unsigned threads,
                         unsigned photosAhead)
    : notifyWindow_(notifyWindow),
      notifyMessage_(notifyMessage),
      photosAhead_(std::max(photosAhead, 1u)) {
    if (threads == 0) {
        threads = std::clamp(std::thread::hardware_concurrency(), 1u, kMaxThreads);
    }
    threads_.reserve(threads);
    for (unsigned i = 0; i < threads; ++i) {
        // What a task throws ends that task (Run). Anything thrown between the tasks, where
        // the queues are, ends the program: the loader cannot go on without them.
        threads_.push_back(win::StartThread([this] { ThreadMain(); }));
    }
}

PhotoLoader::~PhotoLoader() {
    Stop();
}

void PhotoLoader::Stop() {
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    wake_.notify_all();
    for (std::thread& thread : threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

void PhotoLoader::Enqueue(PhotoTask task) {
    {
        const std::lock_guard lock(mutex_);
        photos_.push_back(std::move(task));
    }
    wake_.notify_one();
}

void PhotoLoader::Enqueue(DecodeTask task) {
    {
        const std::lock_guard lock(mutex_);
        // Only the newest size matters for a photo that is being resized.
        const auto queued = std::ranges::find_if(decodes_, [&task](const DecodeTask& t) {
            return t.id == task.id && t.purpose == task.purpose;
        });
        if (queued != decodes_.end()) {
            *queued = std::move(task);
        } else {
            decodes_.push_back(std::move(task));
        }
    }
    wake_.notify_one();
}

void PhotoLoader::Enqueue(PictureChangeTask task) {
    {
        const std::lock_guard lock(mutex_);
        pictureChanges_.push_back(std::move(task));
    }
    wake_.notify_one();
}

std::vector<PhotoResult> PhotoLoader::TakeResults() {
    const std::lock_guard lock(mutex_);
    return std::exchange(results_, {});
}

void PhotoLoader::Handled(const PhotoResult& result) {
    if (!IsForAPhotoWindow(result)) {
        return;
    }
    {
        const std::lock_guard lock(mutex_);
        // Never more than have been given out, which would let the loader run ahead for good.
        if (givenOut_ > 0) {
            --givenOut_;
            --ahead_;
        }
    }
    wake_.notify_all();
}

// Called with the mutex held, as are the functions below down to ThreadMain.
void PhotoLoader::Publish(PhotoResult result) {
    if (IsForAPhotoWindow(result)) {
        ++givenOut_;
    }
    const bool wasEmpty = results_.empty();
    results_.push_back(std::move(result));
    if (wasEmpty) {
        PostMessageW(notifyWindow_, notifyMessage_, 0, 0);
    }
}

void PhotoLoader::PublishInTurn(std::uint64_t turn, PhotoResult&& result) {
    finishedPhotos_.try_emplace(turn, std::move(result));
    auto next = finishedPhotos_.begin();
    while (next != finishedPhotos_.end() && next->first == photosPublished_) {
        Publish(std::move(next->second));
        next = finishedPhotos_.erase(next);
        ++photosPublished_;
    }
}

bool PhotoLoader::IsDecoding(const DecodeTask& task) const {
    return std::ranges::find(decoding_, std::pair(task.id, task.purpose)) != decoding_.end();
}

// The first queued size that is not of a photo whose earlier size, asked for
// the same purpose, is still being decoded: the two must not overtake each other.
// One for a photo window waits while the loader is far enough ahead.
std::deque<DecodeTask>::const_iterator PhotoLoader::NextDecode() const {
    const bool farEnoughAhead = FarEnoughAhead();
    return std::ranges::find_if(decodes_, [this, farEnoughAhead](const DecodeTask& task) {
        return !IsDecoding(task) && !(farEnoughAhead && IsForAPhotoWindow(task.purpose));
    });
}

// What a free thread may begin now.
PhotoLoader::Work PhotoLoader::NextWork() const {
    // A requested picture change is finished even when the program is closing.
    if (!pictureChanges_.empty()) {
        return working_ == 0 ? Work::PictureChange : Work::None;
    }
    if (stopping_ || changingPicture_) {
        return Work::None;
    }
    if (NextDecode() != decodes_.end()) {
        return Work::Decode;
    }
    return photos_.empty() || FarEnoughAhead() ? Work::None : Work::Photo;
}

// What the window is told of a task that could not be done. It is made before the task, which
// uses up what it is made of.
PhotoLoaded PhotoLoader::FailedResultOf(const PhotoTask& task) {
    PhotoLoaded result;
    result.id = task.record.id;
    result.record = task.record;
    result.needsPlacement = task.needsPlacement;
    result.batchIndex = task.batchIndex;
    result.batch = task.batch;
    const auto* source = std::get_if<std::filesystem::path>(&task.source);
    result.sourceName = (source && !source->empty()) ? source->filename().wstring()
                                                     : task.picturePath.filename().wstring();
    result.error = render::ImageError::Unreadable;
    return result;
}

PictureDecoded PhotoLoader::FailedResultOf(const DecodeTask& task) {
    PictureDecoded result;
    result.id = task.id;
    result.purpose = task.purpose;
    result.token = task.token;
    result.error = render::ImageError::Unreadable;
    return result;
}

PictureChanged PhotoLoader::FailedResultOf(const PictureChangeTask& task) {
    PictureChanged result;
    result.id = task.id;
    result.crop = task.crop;
    const auto* source = std::get_if<std::filesystem::path>(&task.source);
    result.sourceName = (source && !source->empty()) ? source->filename().wstring()
                                                     : task.currentPath.filename().wstring();
    result.error = render::ImageError::Unreadable;
    return result;
}

// Whatever a task throws ends that task, as a picture that cannot be read does, and nothing
// else: the next task depends on nothing that this one has left half done. What is thrown is
// most likely the refusal of memory for a picture too large for the computer, as while it is
// turned, and the result then says so. The caller makes the result of a failed task before the
// task, since nothing leaves this function.
template <typename Task, typename Failed>
PhotoResult PhotoLoader::Run(render::ImageCodec& codec, Task& task, Failed failed) noexcept {
    try {
        return Process(codec, task);
    } catch (const std::bad_alloc&) {
        failed.error = render::ImageError::TooLarge;
        failed.thrown = win::DescribeException();
    } catch (...) {
        failed.thrown = win::DescribeException();
    }
    return PhotoResult(std::move(failed));
}

void PhotoLoader::ThreadMain() {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    {
        render::ImageCodec codec;
        std::unique_lock lock(mutex_);
        while (true) {
            wake_.wait(lock, [this] {
                return NextWork() != Work::None || (stopping_ && pictureChanges_.empty());
            });
            const Work work = NextWork();
            if (work == Work::None) {
                break;
            }
            ++working_;
            if (work == Work::PictureChange) {
                PictureChangeTask task = std::move(pictureChanges_.front());
                pictureChanges_.pop_front();
                changingPicture_ = true;
                lock.unlock();
                PhotoResult result = Run(codec, task, FailedResultOf(task));
                lock.lock();
                changingPicture_ = false;
                Publish(std::move(result));
            } else if (work == Work::Decode) {
                const auto queued = decodes_.begin() + (NextDecode() - decodes_.cbegin());
                const DecodeTask task = std::move(*queued);
                decodes_.erase(queued);
                decoding_.emplace_back(task.id, task.purpose);
                if (IsForAPhotoWindow(task.purpose)) {
                    ++ahead_;
                }
                lock.unlock();
                PhotoResult result = Run(codec, task, FailedResultOf(task));
                lock.lock();
                std::erase(decoding_, std::pair(task.id, task.purpose));
                Publish(std::move(result));
            } else {
                PhotoTask task = std::move(photos_.front());
                photos_.pop_front();
                ++ahead_;
                const std::uint64_t turn = photosStarted_++;
                lock.unlock();
                PhotoResult result = Run(codec, task, FailedResultOf(task));
                lock.lock();
                PublishInTurn(turn, std::move(result));
            }
            --working_;
            // The end of this work may be what another thread waits for.
            wake_.notify_all();
        }
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
}

PhotoResult PhotoLoader::Process(render::ImageCodec& codec, const DecodeTask& task) {
    PictureDecoded result;
    result.id = task.id;
    result.purpose = task.purpose;
    result.token = task.token;
    render::DecodedImage decoded;
    switch (task.purpose) {
        case DecodePurpose::ConfirmThumbnail:
        case DecodePurpose::ManagerThumbnail:
        case DecodePurpose::StyleSample:
            decoded = codec.Decode(task.picturePath, task.side, core::CropRatio{});
            if (decoded.error != render::ImageError::None && !task.fallbackPath.empty()) {
                decoded = codec.Decode(task.fallbackPath, task.side, task.crop);
            }
            break;
        case DecodePurpose::CropBoard:
            decoded = codec.Decode(task.picturePath, task.side, core::CropRatio{});
            break;
        default:
            decoded = codec.Decode(task.picturePath, task.side + kDisplayMargin, task.crop);
            break;
    }
    result.error = decoded.error;
    result.pixels = std::move(decoded.pixels);
    result.fullWidth = decoded.fullWidth;
    result.fullHeight = decoded.fullHeight;
    return result;
}

// Where the picture goes when it is saved with this extension. Another file
// that is there is never replaced. It may be a picture that no record names,
// left by a change whose list could not be saved, and the only copy of it.
// Names that differ only in case are one file, even the current one.
std::filesystem::path PhotoLoader::PathAfterChange(const std::filesystem::path& current,
                                                   const std::filesystem::path& extension) const {
    // A name that cannot be looked up counts as free. Otherwise a disk that
    // fails would keep the loader here for ever.
    std::error_code error;
    const auto isTaken = [&](const std::filesystem::path& path) {
        return renamed_.contains(path) || std::filesystem::exists(path, error);
    };
    std::filesystem::path path = current;
    path.replace_extension(extension);
    int number = 2;
    while (path != current && isTaken(path)) {
        path.replace_filename(core::NumberedPictureName(path.filename(), number));
        ++number;
    }
    return path;
}

PhotoResult PhotoLoader::Process(render::ImageCodec& codec, PictureChangeTask& task) {
    // This comes to an end only because no name is ever used again.
    for (auto next = renamed_.find(task.currentPath); next != renamed_.end();
         next = renamed_.find(task.currentPath)) {
        task.currentPath = next->second;
    }
    const auto* sourcePath = std::get_if<std::filesystem::path>(&task.source);
    const bool hasSourcePath = sourcePath && !sourcePath->empty();
    const auto* sourcePixels = std::get_if<core::PixelBuffer>(&task.source);
    const bool hasSourcePixels = sourcePixels && !sourcePixels->empty();

    PictureChanged result;
    result.id = task.id;
    result.crop = task.crop;
    result.sourceName =
        hasSourcePath ? sourcePath->filename().wstring() : task.currentPath.filename().wstring();

    const std::filesystem::path& readFrom = hasSourcePath ? *sourcePath : task.currentPath;
    std::filesystem::path target = task.currentPath;
    if (hasSourcePixels) {
        target = PathAfterChange(task.currentPath, L".png");
        if (const render::SaveResult saved = codec.SavePng(target, *sourcePixels); !saved) {
            result.error = SaveErrorOf(saved);
            return result;
        }
    } else if (!task.transforms.empty()) {
        // The picture is transformed at full size, not at the size of the preview.
        render::DecodedImage decoded =
            codec.Decode(readFrom, std::numeric_limits<int>::max(), core::CropRatio{});
        if (decoded.error != render::ImageError::None) {
            result.error = decoded.error;
            return result;
        }
        core::PixelBuffer pixels = std::move(decoded.pixels);
        for (const core::PictureTransform transform : task.transforms) {
            pixels = core::ApplyTransform(pixels, transform);
        }
        const bool isJpeg = IsJpegName(readFrom);
        target = PathAfterChange(task.currentPath, isJpeg ? L".jpg" : L".png");
        const render::SaveResult saved = isJpeg ? codec.SaveJpeg(target, pixels, kEditedJpegQuality)
                                                : codec.SavePng(target, pixels);
        if (!saved) {
            result.error = SaveErrorOf(saved);
            return result;
        }
    } else if (hasSourcePath) {
        const render::DecodedImage check = codec.Decode(*sourcePath, 16, core::CropRatio{});
        if (check.error != render::ImageError::None) {
            result.error = check.error;
            return result;
        }
        target = PathAfterChange(task.currentPath, LowercaseExtensionOf(*sourcePath));
        std::filesystem::path temporary = target;
        temporary += L".tmp";
        if (!CopyFileW(sourcePath->c_str(), temporary.c_str(), FALSE)) {
            result.error = CopyErrorFrom(GetLastError());
            return result;
        }
        // The copy may keep the read-only flag of its source, and then it could not be
        // flushed to disk, which it is before it takes the place of the old picture.
        SetFileAttributesW(temporary.c_str(), FILE_ATTRIBUTE_NORMAL);
        if (!win::MoveFileOnceOnDisk(temporary, target)) {
            result.error = CopyErrorFrom(GetLastError());
            DeleteFileW(temporary.c_str());
            return result;
        }
    }

    const render::DecodedImage thumb = codec.Decode(target, kThumbSide, task.crop);
    if (thumb.error != render::ImageError::None) {
        result.error = thumb.error;
        return result;
    }
    SaveThumbnail(codec, task.thumbPath, thumb.pixels);

    render::DecodedImage display =
        codec.Decode(target, std::max(task.displaySide + kDisplayMargin, kThumbSide), task.crop);
    if (display.error != render::ImageError::None) {
        result.error = display.error;
        return result;
    }
    result.pixels = std::move(display.pixels);
    result.fullWidth = display.fullWidth;
    result.fullHeight = display.fullHeight;
    result.pictureFile = target.filename().wstring();
    if (target != task.currentPath) {
        result.replacedFile = task.currentPath;
        renamed_.try_emplace(task.currentPath, target);
    }
    return result;
}

PhotoResult PhotoLoader::Process(render::ImageCodec& codec, PhotoTask& task) {
    PhotoLoaded result;
    result.id = task.record.id;
    result.record = std::move(task.record);
    result.needsPlacement = task.needsPlacement;
    result.batchIndex = task.batchIndex;
    result.batch = task.batch;
    const auto* initialPath = std::get_if<std::filesystem::path>(&task.source);
    result.sourceName = (initialPath && !initialPath->empty())
                            ? initialPath->filename().wstring()
                            : task.picturePath.filename().wstring();
    if (task.batch && task.batch->canceled) {
        result.canceled = true;
        return result;
    }
    if (!DrawSourcePixels(task)) {
        result.error = render::ImageError::Unreadable;
        return result;
    }

    const auto* sourcePath = std::get_if<std::filesystem::path>(&task.source);
    const bool hasSourcePath = sourcePath && !sourcePath->empty();
    const auto* sourcePixels = std::get_if<core::PixelBuffer>(&task.source);
    const bool hasSourcePixels = sourcePixels && !sourcePixels->empty();

    // One decode serves both the photo and its thumbnail in the common case.
    // A photo that has its thumbnail, as all have when a profile is loaded,
    // is decoded for the screen alone, which is quicker the smaller it is.
    // A thumbnail that a new picture finds is left from another one: the
    // thumbnails stay when the pictures and the lists of a profile are deleted.
    const bool isNewPicture = task.isNewPicture || hasSourcePath || hasSourcePixels;
    std::error_code error;
    const bool needsThumbnail = isNewPicture || !std::filesystem::exists(task.thumbPath, error);
    const int displaySide = task.displaySide + kDisplayMargin;
    const int decodeSide = needsThumbnail ? std::max(displaySide, kThumbSide) : displaySide;

    bool storedHere = false;
    std::filesystem::path decodePath = task.picturePath;
    if (hasSourcePath) {
        decodePath = *sourcePath;  // check it is a picture before copying
    } else if (hasSourcePixels) {
        if (!core::IsAcceptableShape(sourcePixels->width, sourcePixels->height)) {
            result.error = render::ImageError::TooNarrow;
            return result;
        }
        if (const render::SaveResult saved = codec.SavePng(task.picturePath, *sourcePixels);
            !saved) {
            result.error = SaveErrorOf(saved);
            return result;
        }
        storedHere = true;
    }

    render::DecodedImage decoded = codec.Decode(decodePath, decodeSide, result.record.crop);
    if (decoded.error != render::ImageError::None) {
        result.error = decoded.error;
        if (storedHere) {
            DeleteFileW(task.picturePath.c_str());
        }
        return result;
    }
    if (hasSourcePath) {
        // A new photo of the whole picture. The pictures of the profile keep their shape.
        if (!core::IsAcceptableShape(decoded.fullWidth, decoded.fullHeight)) {
            result.error = render::ImageError::TooNarrow;
            return result;
        }
        if (!CopyFileW(sourcePath->c_str(), task.picturePath.c_str(), FALSE)) {
            result.error = CopyErrorFrom(GetLastError());
            DeleteFileW(task.picturePath.c_str());
            return result;
        }
        // The copy may keep the read-only flag of its source.
        SetFileAttributesW(task.picturePath.c_str(), FILE_ATTRIBUTE_NORMAL);
    }

    if (needsThumbnail) {
        if (std::max(decoded.pixels.width, decoded.pixels.height) <= kThumbSide) {
            SaveThumbnail(codec, task.thumbPath, decoded.pixels);
        } else {
            const render::DecodedImage thumb =
                codec.Decode(task.picturePath, kThumbSide, result.record.crop);
            SaveThumbnail(codec, task.thumbPath, thumb.pixels);
        }
    }

    result.pixels = std::move(decoded.pixels);
    result.fullWidth = decoded.fullWidth;
    result.fullHeight = decoded.fullHeight;
    return result;
}

}  // namespace polarpins::app
