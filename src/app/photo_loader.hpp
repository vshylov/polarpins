// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "core/crop_model.hpp"
#include "core/pixel_buffer.hpp"
#include "core/profile_format.hpp"
#include "render/image_codec.hpp"
#include "ui/progress_window.hpp"

namespace polarpins::app {

// A group of photos being added together.
struct LoadBatch {
    int total = 0;
    std::atomic<bool> canceled{false};

    // Used only on the UI thread.
    int finished = 0;
    std::vector<std::wstring> errors;
    ui::ProgressWindow* progress = nullptr;
    std::optional<core::PhotoRecord> inherited;  // new photos continue this one
};

// Where a PhotoTask gets a new picture: monostate means it is already in the profile,
// a path copies an existing file, pixels save an in-memory image, and a callable draws
// pixels on a loader thread (since drawing takes too long for the UI thread).
using PhotoSource = std::variant<std::monostate, std::filesystem::path, core::PixelBuffer,
                                 std::function<core::PixelBuffer()>>;

// Puts a picture into the profile (if it is not there yet) and decodes it.
struct PhotoTask {
    core::PhotoRecord record;
    std::filesystem::path picturePath;
    std::filesystem::path thumbPath;
    PhotoSource source;
    // The picture has just been put there, as a restored one has. It is new
    // too when the task stores it. Then a thumbnail of its number is left from
    // another picture, so a new one is made.
    bool isNewPicture = false;
    int displaySide = 0;
    bool needsPlacement = false;
    int batchIndex = 0;
    std::shared_ptr<LoadBatch> batch;
};

enum class DecodePurpose { Display, ConfirmThumbnail, ManagerThumbnail, CropBoard, StyleSample };

// Decodes a picture that is already in the profile, at another size.
struct DecodeTask {
    core::PhotoId id = 0;
    std::filesystem::path picturePath;
    core::CropRatio crop;
    int side = 0;
    DecodePurpose purpose = DecodePurpose::Display;
    int token = 0;  // identifies the request of a Crop Board
    // A thumbnail is already cropped. If its file is missing, fallbackPath is
    // decoded with the crop instead.
    std::filesystem::path fallbackPath;
};

// Where a PictureChangeTask gets a replacement image: monostate keeps the stored picture.
using PictureChangeSource = std::variant<std::monostate, std::filesystem::path, core::PixelBuffer>;

// Replaces, rotates or re-crops the stored picture of a photo.
struct PictureChangeTask {
    core::PhotoId id = 0;
    // As far as the window knows. An earlier change may have given the
    // picture another name since, and then that is the one to change.
    std::filesystem::path currentPath;
    PictureChangeSource source;
    std::vector<core::PictureTransform> transforms;
    std::filesystem::path thumbPath;
    core::CropRatio crop;
    int displaySide = 0;
};

struct PhotoLoaded {
    core::PhotoId id = 0;
    core::PhotoRecord record;
    core::PixelBuffer pixels;
    int fullWidth = 0;
    int fullHeight = 0;
    render::ImageError error = render::ImageError::None;
    bool canceled = false;
    bool needsPlacement = false;
    int batchIndex = 0;
    std::wstring sourceName;
    std::shared_ptr<LoadBatch> batch;
    std::string thrown;  // what the task threw, for the log
};

struct PictureDecoded {
    core::PhotoId id = 0;
    DecodePurpose purpose = DecodePurpose::Display;
    int token = 0;
    core::PixelBuffer pixels;
    int fullWidth = 0;
    int fullHeight = 0;
    render::ImageError error = render::ImageError::None;
    std::string thrown;
};

struct PictureChanged {
    core::PhotoId id = 0;
    std::wstring pictureFile;            // the file name after a picture change
    std::filesystem::path replacedFile;  // the old picture, if the name has changed
    core::CropRatio crop;
    core::PixelBuffer pixels;
    int fullWidth = 0;
    int fullHeight = 0;
    render::ImageError error = render::ImageError::None;
    std::wstring sourceName;
    std::string thrown;
};

using PhotoResult = std::variant<PhotoLoaded, PictureDecoded, PictureChanged>;

// How many pictures for the photo windows the loader works on before the first of them has been
// handled: photos (PhotoLoaded), and the pictures that their windows ask for (DecodePurpose::
// Display). Their pixels wait meanwhile, and the loader decodes much faster than the photos are
// drawn: unbounded, the pixels of a profile of 153 photos took 60 MB while it was opened, and as
// much when every window asked for its picture again after Explorer had started again.
inline constexpr unsigned kPhotosAhead = 16;

// Reads and stores pictures on background threads: photo windows share an
// input queue with Explorer, so the UI thread must never wait for the disk.
// Several pictures are read at a time, because a profile is full of camera
// pictures that take a while each, and all of them are wanted at once when
// the program starts or when every photo is drawn anew.
class PhotoLoader {
public:
    // threads: how many pictures are worked on at a time, 0 for as many as
    // suit this computer. photosAhead: how many pictures for the photo windows it works on
    // before the first of them has been handled (Handled).
    PhotoLoader(HWND notifyWindow, UINT notifyMessage, unsigned threads = 0,
                unsigned photosAhead = kPhotosAhead);
    ~PhotoLoader();
    PhotoLoader(const PhotoLoader&) = delete;
    PhotoLoader& operator=(const PhotoLoader&) = delete;

    // The results of these come in the order the photos were queued, however
    // long each one takes: a profile is loaded from the bottom photo up.
    void Enqueue(PhotoTask task);

    // Starts before queued photos, because the user is waiting for this one.
    // Two sizes of one photo for one purpose come in the order they were
    // asked for, and a size that has not been started gives way to a newer one.
    void Enqueue(DecodeTask task);

    // Starts before anything else that is queued, and works alone: it
    // replaces files that the other tasks read. Each one goes on from the
    // picture that the one before it has left. A picture never gets a name
    // again that it has had: the old file is removed later, at any time. Nor
    // does it get the name of a file that is there.
    void Enqueue(PictureChangeTask task);

    std::vector<PhotoResult> TakeResults();

    // Whoever takes the results gives each one back here once it is done with it. A picture for
    // a photo window lets the loader start another one. The pictures for other windows, such as
    // the Photo Manager or the Crop Board, and the picture changes do not wait for that.
    void Handled(const PhotoResult& result);

    // Finishes the current work and any requested picture changes.
    void Stop();

private:
    enum class Work { None, PictureChange, Decode, Photo };

    void ThreadMain();
    Work NextWork() const;
    bool FarEnoughAhead() const { return ahead_ >= photosAhead_; }
    std::deque<DecodeTask>::const_iterator NextDecode() const;
    bool IsDecoding(const DecodeTask& task) const;
    static PhotoLoaded FailedResultOf(const PhotoTask& task);
    static PictureDecoded FailedResultOf(const DecodeTask& task);
    static PictureChanged FailedResultOf(const PictureChangeTask& task);
    template <typename Task, typename Failed>
    PhotoResult Run(render::ImageCodec& codec, Task& task, Failed failed) noexcept;
    static PhotoResult Process(render::ImageCodec& codec, PhotoTask& task);
    static PhotoResult Process(render::ImageCodec& codec, const DecodeTask& task);
    PhotoResult Process(render::ImageCodec& codec, PictureChangeTask& task);
    std::filesystem::path PathAfterChange(const std::filesystem::path& current,
                                          const std::filesystem::path& extension) const;
    void Publish(PhotoResult result);
    void PublishInTurn(std::uint64_t turn, PhotoResult&& result);

    HWND notifyWindow_;
    UINT notifyMessage_;
    unsigned photosAhead_;
    // The names that pictures have had, each with the one that came next.
    // Used only by the picture changes, which run one at a time.
    std::map<std::filesystem::path, std::filesystem::path> renamed_;
    // Everything below is guarded by the mutex.
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<PictureChangeTask> pictureChanges_;
    std::deque<DecodeTask> decodes_;
    std::deque<PhotoTask> photos_;
    std::vector<PhotoResult> results_;
    // What the threads are working on now.
    int working_ = 0;
    bool changingPicture_ = false;
    std::vector<std::pair<core::PhotoId, DecodePurpose>> decoding_;
    // Photos are numbered as they are started. One that is finished ahead of
    // its turn waits here for the ones before it.
    std::uint64_t photosStarted_ = 0;
    std::uint64_t photosPublished_ = 0;
    std::map<std::uint64_t, PhotoResult> finishedPhotos_;
    // The pictures for the photo windows that have been started and not handled yet, and those
    // of them that have been given out.
    unsigned ahead_ = 0;
    unsigned givenOut_ = 0;
    bool stopping_ = false;
    std::vector<std::thread> threads_;
};

}  // namespace polarpins::app
