// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <span>

#include "app/photo_loader.hpp"
#include "app/profile.hpp"
#include "core/photo.hpp"
#include "core/photo_style.hpp"
#include "core/placement.hpp"
#include "core/profile_format.hpp"
#include "core/welcome.hpp"
#include "ui/crop_board.hpp"

// What the loader is asked for: each function makes one task, with the places that the picture
// of the photo and its thumbnail have in the profile.

namespace polarpins::app {

// The longer side of a picture that the program draws for a new profile, in
// pixels: enough for the largest photo on a screen 3840 pixels high.
inline constexpr int kWelcomePictureSide = 1280;
// The longer side that a Crop Board gets its picture at, however large the file is.
inline constexpr int kCropBoardMaxSide = 3000;

// A photo that the list of the profile has, whose picture is in the profile already. It is
// decoded for the monitors that there are, where the desk will put the photo, and not for the
// one of the list, which may be another one or none at all. A restored picture has just been
// put there, and a thumbnail of its number is left from another picture.
PhotoTask ListedPhotoTask(const Profile& profile, const core::PhotoRecord& record,
                          std::span<const core::MonitorBounds> monitors, bool adaptToResolution,
                          bool restored);

// A photo that the user adds, from a file or from pixels. The task puts the picture into the
// profile under the number of the photo: a file keeps its kind, and pixels become a PNG file.
// The photo gets its place and its look only when the picture has been read, so it is decoded
// for a photo of the usual size on a screen at 200%.
PhotoTask AddedPhotoTask(const Profile& profile, core::PhotoId id, PhotoSource source);

// One of the photos that a new profile starts with. The loader draws its picture, as large as
// kWelcomePictureSide. The photo has its place already, and the look of new photos. Two of
// them have a caption in the language of the interface, to show what a caption looks like.
PhotoTask WelcomePhotoTask(const Profile& profile, core::PhotoId id, core::WelcomePicture picture,
                           const core::PhotoPlacement& placement,
                           const core::PhotoStyle& defaultStyle,
                           const core::MonitorBounds& monitor);

// The picture of a photo at another size, for its window on the desktop.
DecodeTask DisplayTask(const Profile& profile, const core::PhotoRecord& record, int side);

// A small picture of a photo for a window of the program. It is made from the thumbnail, which
// is cropped already, or from the picture and its crop if the thumbnail is missing.
DecodeTask ThumbnailTask(const Profile& profile, const core::PhotoRecord& record,
                         DecodePurpose purpose, int side);

// The whole picture for a Crop Board, which the token names: that of the photo, or another
// file that the board has been given in its place. An empty path means the picture of the photo.
DecodeTask CropBoardTask(const Profile& profile, const core::PhotoRecord& record,
                         const std::filesystem::path& otherFile, int token);

// What a Crop Board has changed in the picture of a photo.
PictureChangeTask ChangedPictureTask(const Profile& profile, const core::PhotoRecord& record,
                                     ui::PictureEdit edit);

}  // namespace polarpins::app
