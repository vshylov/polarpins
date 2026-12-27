// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "app/photo_tasks.hpp"
#include "app/profile.hpp"
#include "core/photo_style.hpp"
#include "core/pixel_buffer.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"

using namespace polarpins;

namespace {

// A profile that is never opened: the tasks only name the files that it would have.
struct Bench {
    test::ScratchFolder folder;
    app::Profile profile{folder / L"profile"};
};

core::MonitorBounds Monitor(int width, int height, float scale) {
    core::MonitorBounds monitor;
    monitor.width = width;
    monitor.height = height;
    monitor.scale = scale;
    monitor.device = L"\\\\.\\DISPLAY1";
    return monitor;
}

// A photo as the list of a profile has it, on a monitor at 100%.
core::PhotoRecord Listed(core::PhotoId id, const wchar_t* extension) {
    core::PhotoRecord record;
    record.id = id;
    record.pictureFile = core::PhotoIdString(id) + extension;
    record.order = 3;
    record.placement.centerX = 800;
    record.placement.centerY = 500;
    record.placement.sideLength = 300;
    record.style.text = L"A caption";
    record.crop = {0.1f, 0.2f, 0.5f, 0.6f};
    record.monitor = Monitor(1920, 1080, 1);
    return record;
}

}  // namespace

TEST(ListedPhotoIsReadFromItsFilesForTheMonitorsThatThereAre) {
    const Bench bench;
    const core::PhotoRecord record = Listed(7, L".jpg");
    // The list has the photo on a monitor of 1920 x 1080 at 100%, and the computer now has a
    // larger one at 200% in its place.
    const std::vector<core::MonitorBounds> monitors{Monitor(5120, 2880, 2)};

    const app::PhotoTask task = app::ListedPhotoTask(bench.profile, record, monitors, true, false);
    CHECK_EQ(task.record.id, 7);
    CHECK(task.record.pictureFile == L"00007.jpg");
    CHECK_EQ(task.record.order, 3);
    CHECK(task.record.style.text == L"A caption");
    CHECK(task.record.crop == record.crop);
    CHECK(task.picturePath == bench.profile.PicturePath(L"00007.jpg"));
    CHECK(task.thumbPath == bench.profile.ThumbPath(7));
    CHECK(std::holds_alternative<std::monostate>(task.source));  // nothing is put there
    CHECK(!task.isNewPicture);
    CHECK(!task.needsPlacement);
    CHECK(task.batch == nullptr);

    // The picture is decoded for the photo as its window will have it there. With the option,
    // the photo is as large on the larger screen as it was on its own: 400 logical pixels of
    // 1440 for 300 of 1080. Without it, the photo keeps its 300.
    CHECK_EQ(task.displaySide, core::DisplaySideFor(record, monitors, true));
    CHECK_EQ(task.displaySide, 800);
    const app::PhotoTask kept = app::ListedPhotoTask(bench.profile, record, monitors, false, false);
    CHECK_EQ(kept.displaySide, core::DisplaySideFor(record, monitors, false));
    CHECK_EQ(kept.displaySide, 600);
    // On the monitor that the list names, it would be the 300 pixels of the list.
    const std::vector<core::MonitorBounds> listed{record.monitor};
    CHECK_EQ(app::ListedPhotoTask(bench.profile, record, listed, true, false).displaySide, 300);

    // A restored picture has just been put there, beside a thumbnail of another picture.
    CHECK(app::ListedPhotoTask(bench.profile, record, monitors, true, true).isNewPicture);
}

TEST(AddedFileKeepsItsKindAndPixelsBecomeAPngFile) {
    const Bench bench;
    const std::filesystem::path file = L"C:\\Photos\\Holiday in June.JPEG";
    const app::PhotoTask fromFile = app::AddedPhotoTask(bench.profile, 12, file);
    CHECK_EQ(fromFile.record.id, 12);
    CHECK(fromFile.record.pictureFile == L"00012.jpeg");
    CHECK(fromFile.picturePath == bench.profile.PicturePath(L"00012.jpeg"));
    CHECK(fromFile.thumbPath == bench.profile.ThumbPath(12));
    REQUIRE(std::holds_alternative<std::filesystem::path>(fromFile.source));
    CHECK(std::get<std::filesystem::path>(fromFile.source) == file);
    // It gets its place and its look when the picture has been read.
    CHECK(fromFile.needsPlacement);
    CHECK_EQ(fromFile.displaySide, 500);
    CHECK(!fromFile.isNewPicture);
    CHECK_EQ(fromFile.batchIndex, 0);
    CHECK(fromFile.batch == nullptr);

    core::PixelBuffer pasted{2, 1, std::vector<std::uint32_t>{0xFF0000FF, 0xFFFF0000}};
    const app::PhotoTask fromPixels = app::AddedPhotoTask(bench.profile, 13, std::move(pasted));
    CHECK(fromPixels.record.pictureFile == L"00013.png");
    CHECK(fromPixels.picturePath == bench.profile.PicturePath(L"00013.png"));
    CHECK(fromPixels.thumbPath == bench.profile.ThumbPath(13));
    REQUIRE(std::holds_alternative<core::PixelBuffer>(fromPixels.source));
    CHECK_EQ(std::get<core::PixelBuffer>(fromPixels.source).width, 2);
    CHECK(fromPixels.needsPlacement);
    CHECK_EQ(fromPixels.displaySide, 500);
}

TEST(WelcomePhotoHasItsPlaceTheLookOfNewPhotosAndForTwoOfThemACaption) {
    const Bench bench;
    core::PhotoStyle look;
    look.text = L"Not for these";  // the look of new photos has no caption
    core::PhotoPlacement placement;
    placement.centerX = 960;
    placement.centerY = 400;
    placement.sideLength = 280;
    placement.angle = -6;
    const core::MonitorBounds monitor = Monitor(1920, 1080, 1);

    for (int i = 0; i < core::kWelcomePictureCount; ++i) {
        const auto picture = static_cast<core::WelcomePicture>(i);
        const core::PhotoId id = 20 + i;
        const app::PhotoTask task =
            app::WelcomePhotoTask(bench.profile, id, picture, placement, look, monitor);
        const std::wstring which = std::to_wstring(i);
        CHECK_FOR(task.record.id == id, which);
        CHECK_FOR(task.record.pictureFile == core::PhotoIdString(id) + L".png", which);
        CHECK_FOR(task.picturePath == bench.profile.PicturePath(task.record.pictureFile), which);
        CHECK_FOR(task.thumbPath == bench.profile.ThumbPath(id), which);
        CHECK_FOR(task.record.placement.centerX == 960 && task.record.placement.centerY == 400,
                  which);
        CHECK_FOR(task.record.placement.sideLength == 280 && task.record.placement.angle == -6,
                  which);
        CHECK_FOR(task.record.monitor == monitor, which);
        CHECK_FOR(!task.needsPlacement, which);  // it lies where the layout has put it
        CHECK_FOR(task.displaySide == core::DisplaySideFor(task.record), which);
        CHECK_FOR(task.displaySide > 0, which);

        const std::wstring caption = picture == core::WelcomePicture::PolarNight   ? L"Polar night"
                                     : picture == core::WelcomePicture::Lighthouse ? L"Lighthouse"
                                                                                   : L"";
        CHECK_FOR(task.record.style.text == caption, which);
        core::PhotoStyle expected = core::WithoutCaption(look);
        expected.text = caption;
        CHECK_FOR(task.record.style == expected, which);
        CHECK_FOR(std::holds_alternative<std::function<core::PixelBuffer()>>(task.source), which);
    }

    // The loader draws the picture, at the size that the largest photo of a large screen needs.
    const app::PhotoTask task = app::WelcomePhotoTask(
        bench.profile, 30, core::WelcomePicture::Iceberg, placement, look, monitor);
    REQUIRE(std::holds_alternative<std::function<core::PixelBuffer()>>(task.source));
    const core::PixelBuffer drawn = std::get<std::function<core::PixelBuffer()>>(task.source)();
    CHECK_EQ(std::max(drawn.width, drawn.height), app::kWelcomePictureSide);
    CHECK_EQ(app::kWelcomePictureSide, 1280);
}

TEST(PictureForAWindowIsDecodedFromThePictureAndAMiniatureFromTheThumbnail) {
    const Bench bench;
    const core::PhotoRecord record = Listed(4, L".png");

    const app::DecodeTask display = app::DisplayTask(bench.profile, record, 640);
    CHECK_EQ(display.id, 4);
    CHECK(display.purpose == app::DecodePurpose::Display);
    CHECK(display.picturePath == bench.profile.PicturePath(L"00004.png"));
    CHECK(display.fallbackPath.empty());
    CHECK(display.crop == record.crop);
    CHECK_EQ(display.side, 640);
    CHECK_EQ(display.token, 0);

    for (const app::DecodePurpose purpose :
         {app::DecodePurpose::ConfirmThumbnail, app::DecodePurpose::ManagerThumbnail,
          app::DecodePurpose::StyleSample}) {
        const app::DecodeTask thumbnail = app::ThumbnailTask(bench.profile, record, purpose, 96);
        CHECK_EQ(thumbnail.id, 4);
        CHECK(thumbnail.purpose == purpose);
        // The thumbnail is cropped already. Without its file, the picture is cropped instead.
        CHECK(thumbnail.picturePath == bench.profile.ThumbPath(4));
        CHECK(thumbnail.fallbackPath == bench.profile.PicturePath(L"00004.png"));
        CHECK(thumbnail.crop == record.crop);
        CHECK_EQ(thumbnail.side, 96);
    }
}

TEST(CropBoardGetsTheWholePictureOfThePhotoOrOfAnotherFile) {
    const Bench bench;
    const core::PhotoRecord record = Listed(4, L".png");

    const app::DecodeTask own = app::CropBoardTask(bench.profile, record, {}, 5);
    CHECK_EQ(own.id, 4);
    CHECK(own.purpose == app::DecodePurpose::CropBoard);
    CHECK_EQ(own.token, 5);
    CHECK(own.picturePath == bench.profile.PicturePath(L"00004.png"));
    CHECK(own.fallbackPath.empty());
    CHECK(own.crop == core::CropRatio{});  // the board shows what is cut away, too
    CHECK_EQ(own.side, app::kCropBoardMaxSide);
    CHECK_EQ(app::kCropBoardMaxSide, 3000);

    const std::filesystem::path other = L"C:\\Photos\\Another.jpg";
    const app::DecodeTask replaced = app::CropBoardTask(bench.profile, record, other, 6);
    CHECK_EQ(replaced.id, 4);
    CHECK_EQ(replaced.token, 6);
    CHECK(replaced.picturePath == other);
    CHECK(replaced.crop == core::CropRatio{});
}

TEST(ChangedPictureGoesToTheLoaderWithWhatTheCropBoardChanged) {
    const Bench bench;
    const core::PhotoRecord record = Listed(9, L".jpg");

    ui::PictureEdit edit;
    edit.source = std::filesystem::path(L"C:\\Photos\\Better.png");
    edit.transforms = {core::PictureTransform::RotateRight, core::PictureTransform::FlipVertical};
    edit.crop = {0.25f, 0, 0.5f, 1};
    const app::PictureChangeTask task =
        app::ChangedPictureTask(bench.profile, record, std::move(edit));
    CHECK_EQ(task.id, 9);
    CHECK(task.currentPath == bench.profile.PicturePath(L"00009.jpg"));
    CHECK(task.thumbPath == bench.profile.ThumbPath(9));
    REQUIRE(std::holds_alternative<std::filesystem::path>(task.source));
    CHECK(std::get<std::filesystem::path>(task.source) == L"C:\\Photos\\Better.png");
    CHECK((task.transforms ==
           std::vector{core::PictureTransform::RotateRight, core::PictureTransform::FlipVertical}));
    CHECK((task.crop == core::CropRatio{0.25f, 0, 0.5f, 1}));  // the new one, not that of the list
    CHECK_EQ(task.displaySide, core::DisplaySideFor(record));

    // Only cropped anew: the stored picture stays.
    ui::PictureEdit cropOnly;
    cropOnly.crop = {0, 0, 0.5f, 0.5f};
    const app::PictureChangeTask kept =
        app::ChangedPictureTask(bench.profile, record, std::move(cropOnly));
    CHECK(std::holds_alternative<std::monostate>(kept.source));
    CHECK(kept.transforms.empty());
    CHECK((kept.crop == core::CropRatio{0, 0, 0.5f, 0.5f}));
}
