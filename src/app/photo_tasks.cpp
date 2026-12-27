// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/photo_tasks.hpp"

#include <string>
#include <utility>
#include <variant>

#include "core/photo_style.hpp"
#include "render/welcome_pictures.hpp"
#include "ui/strings.hpp"

namespace polarpins::app {
namespace {

// Two of the photos of a new profile have a caption, so that it shows what a
// caption looks like. They are in the language of the interface.
std::wstring WelcomeCaption(core::WelcomePicture picture) {
    switch (picture) {
        case core::WelcomePicture::PolarNight:
            return ui::strings::kWelcomePolarNight;
        case core::WelcomePicture::Lighthouse:
            return ui::strings::kWelcomeLighthouse;
        default:
            return {};
    }
}

// A photo whose picture the task puts into the profile under this name.
PhotoTask NewPhotoTask(const Profile& profile, core::PhotoId id, std::wstring pictureFile,
                       PhotoSource source) {
    PhotoTask task;
    task.record.id = id;
    task.record.pictureFile = std::move(pictureFile);
    task.picturePath = profile.PicturePath(task.record.pictureFile);
    task.thumbPath = profile.ThumbPath(id);
    task.source = std::move(source);
    return task;
}

}  // namespace

PhotoTask ListedPhotoTask(const Profile& profile, const core::PhotoRecord& record,
                          std::span<const core::MonitorBounds> monitors, bool adaptToResolution,
                          bool restored) {
    PhotoTask task;
    task.record = record;
    task.picturePath = profile.PicturePath(record.pictureFile);
    task.thumbPath = profile.ThumbPath(record.id);
    task.isNewPicture = restored;
    task.displaySide = core::DisplaySideFor(record, monitors, adaptToResolution);
    return task;
}

PhotoTask AddedPhotoTask(const Profile& profile, core::PhotoId id, PhotoSource source) {
    // The name first: the source is moved from below.
    const auto* const file = std::get_if<std::filesystem::path>(&source);
    std::wstring name =
        file ? core::ProfilePictureName(id, *file) : core::PhotoIdString(id) + L".png";
    PhotoTask task = NewPhotoTask(profile, id, std::move(name), std::move(source));
    task.displaySide = static_cast<int>(core::kDefaultSideLength * 2);
    task.needsPlacement = true;
    return task;
}

PhotoTask WelcomePhotoTask(const Profile& profile, core::PhotoId id, core::WelcomePicture picture,
                           const core::PhotoPlacement& placement,
                           const core::PhotoStyle& defaultStyle,
                           const core::MonitorBounds& monitor) {
    PhotoTask task = NewPhotoTask(profile, id, core::PhotoIdString(id) + L".png", [picture] {
        return render::DrawWelcomePicture(picture, kWelcomePictureSide);
    });
    task.record.placement = placement;
    task.record.style = core::WithoutCaption(defaultStyle);
    task.record.style.text = WelcomeCaption(picture);
    task.record.monitor = monitor;
    task.displaySide = core::DisplaySideFor(task.record);
    return task;
}

DecodeTask DisplayTask(const Profile& profile, const core::PhotoRecord& record, int side) {
    DecodeTask task;
    task.id = record.id;
    task.picturePath = profile.PicturePath(record.pictureFile);
    task.crop = record.crop;
    task.side = side;
    return task;
}

DecodeTask ThumbnailTask(const Profile& profile, const core::PhotoRecord& record,
                         DecodePurpose purpose, int side) {
    DecodeTask task;
    task.id = record.id;
    task.purpose = purpose;
    task.picturePath = profile.ThumbPath(record.id);
    task.fallbackPath = profile.PicturePath(record.pictureFile);
    task.crop = record.crop;
    task.side = side;
    return task;
}

DecodeTask CropBoardTask(const Profile& profile, const core::PhotoRecord& record,
                         const std::filesystem::path& otherFile, int token) {
    DecodeTask task;
    task.id = record.id;
    task.purpose = DecodePurpose::CropBoard;
    task.token = token;
    task.side = kCropBoardMaxSide;
    task.picturePath = otherFile.empty() ? profile.PicturePath(record.pictureFile) : otherFile;
    return task;
}

PictureChangeTask ChangedPictureTask(const Profile& profile, const core::PhotoRecord& record,
                                     ui::PictureEdit edit) {
    PictureChangeTask task;
    task.id = record.id;
    task.currentPath = profile.PicturePath(record.pictureFile);
    task.source = std::move(edit.source);
    task.transforms = std::move(edit.transforms);
    task.thumbPath = profile.ThumbPath(record.id);
    task.crop = edit.crop;
    task.displaySide = core::DisplaySideFor(record);
    return task;
}

}  // namespace polarpins::app
