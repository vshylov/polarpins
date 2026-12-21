// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// photos.ini and options.ini, as a profile or a backup holds them: any bytes, decoded as the
// program decodes a text file. Every key of a file is found with its own value. What is read and
// saved, and read again, is saved the same, so that a value does not drift each time the profile
// is saved, every value of a photo is a number, its picture has the name of a file, which has no
// path and is no device, as have the names that the program makes from it, its monitor is one
// that a screen could be, or none, and it is decoded for a side that a screen can show: on a
// screen, for one that this screen allows. A backup is planned for restoring, and the pictures
// get no extension there but one of a picture.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/ini_document.hpp"
#include "core/pixel_buffer.hpp"
#include "core/profile_backup.hpp"
#include "core/profile_format.hpp"
#include "fuzz_support.hpp"
#include "win/file_io.hpp"

using namespace polarpins;
using fuzz::Bytes;

namespace {

// A screen for the photos of a list, and the sides of the smallest and of the largest photo
// on it in its pixels: 72 logical pixels, and a third of its shorter side.
const core::MonitorBounds kScreen{0, 0, 2560, 1440, 1.25f, L"\\\\.\\DISPLAY1"};
constexpr int kSmallestOnScreen = 90;
constexpr int kLargestOnScreen = 480;

std::wstring SavedPhotos(const std::vector<core::PhotoRecord>& records) {
    return core::WritePhotoRecords(records).Serialize();
}

std::wstring SavedOptions(const core::AppOptions& options) {
    return core::WriteOptions(options).Serialize();
}

// A value that is not a number would stay so: no clamp takes it away, and it is saved as such.
bool HasOnlyNumbers(const core::PhotoRecord& record) {
    const core::PhotoPlacement& placement = record.placement;
    const core::CropRatio& crop = record.crop;
    return std::isfinite(placement.centerX) && std::isfinite(placement.centerY) &&
           std::isfinite(placement.sideLength) && placement.angle >= 0 && placement.angle < 360 &&
           std::isfinite(record.monitor.scale) && std::isfinite(crop.x) && std::isfinite(crop.y) &&
           std::isfinite(crop.width) && std::isfinite(crop.height);
}

std::vector<core::PhotoRecord> SomePhotos() {
    std::vector<core::PhotoRecord> records(3);
    for (int i = 0; i < 3; ++i) {
        core::PhotoRecord& record = records[i];
        record.id = i + 1;
        record.pictureFile = core::PhotoIdString(record.id) + L".jpg";
        record.order = 2 - i;
        record.listIndex = i;
        record.placement.centerX = 800.5 + i * 300;
        record.placement.centerY = 450.25;
        record.placement.angle = -12.5f * static_cast<float>(i);
        record.monitor = {0, 0, 2560, 1440, 1.25f, L"\\\\.\\DISPLAY1"};
    }
    records[1].style.text = L"Caption = with [brackets] and \"quotes\"";
    records[1].style.textAlign = core::TextAlign::Right;
    records[1].style.font.bold = true;
    records[2].crop = {0.1f, 0.2f, 0.5f, 0.6f};
    records[2].style.texturedBackground = false;
    return records;
}

}  // namespace

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    core::AppOptions options;
    options.recentColors = {{255, 10, 20, 30}, {128, 200, 100, 50}};
    options.settings.language = L"russian";
    const std::wstring photos = SavedPhotos(SomePhotos());
    std::string ansi;
    for (const wchar_t c : photos) {
        ansi.push_back(static_cast<char>(c));
    }
    fuzz::WriteSeedsIfAsked({
        fuzz::BytesOf(photos),
        fuzz::BytesOf(SavedOptions(options)),
        fuzz::BytesOf(SavedOptions({})),
        fuzz::BytesOf(ansi),
        fuzz::BytesOf("\xEF\xBB\xBF[Format]\r\nVersion=3\r\n"),
    });
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, size_t size) {
    const std::wstring text =
        win::DecodeText(std::string_view(reinterpret_cast<const char*>(data), size));
    const core::IniDocument ini = core::IniDocument::Parse(text);
    fuzz::CheckEveryKeyIsFound(ini);
    const std::wstring serialized = ini.Serialize();
    if (core::IniDocument::Parse(serialized).Serialize() != serialized) {
        fuzz::Fail("a document saved and read again is saved the same");
    }
    core::ProfileFormatVersionOf(ini);
    core::IsFromNewerVersion(ini);
    core::IsPhotoList(ini);

    const std::vector<core::PhotoRecord> records = core::ReadPhotoRecords(ini);
    for (const core::PhotoRecord& record : records) {
        if (!HasOnlyNumbers(record)) {
            fuzz::Fail("every value of a photo that was read is a number");
        }
        if (!core::IsPlainFileName(record.pictureFile)) {
            fuzz::Fail(
                "the picture of a photo that was read has the name of a file: no path "
                "and no device");
        }
        if (record.monitor != core::MonitorBounds{} && !core::CouldBeAScreen(record.monitor)) {
            fuzz::Fail(
                "the monitor of a photo that was read is one that a screen could be, "
                "or none");
        }
        if (!core::IsPlainFileName(core::NumberedPictureName(record.pictureFile, 2))) {
            fuzz::Fail("the name that a changed picture gets is one of a file");
        }
        if (const int side = core::DisplaySideFor(record);
            side < 1 || side > core::kLargestDisplaySide) {
            fuzz::Fail("the picture of a photo is decoded for a side that a screen can show");
        }
        for (const bool adaptToResolution : {false, true}) {
            const int side =
                core::DisplaySideFor(record, std::span(&kScreen, 1), adaptToResolution);
            if (side < kSmallestOnScreen || side > kLargestOnScreen) {
                fuzz::Fail(
                    "on a screen, the picture of a photo is decoded for a side that "
                    "the screen allows");
            }
        }
        core::PhotoIdOfPicture(record.pictureFile);
    }
    const std::wstring photos = SavedPhotos(records);
    if (SavedPhotos(core::ReadPhotoRecords(core::IniDocument::Parse(photos))) != photos) {
        fuzz::Fail("photos read and saved again are saved the same");
    }
    const std::wstring options = SavedOptions(core::ReadOptions(ini));
    if (SavedOptions(core::ReadOptions(core::IniDocument::Parse(options))) != options) {
        fuzz::Fail("options read and saved again are saved the same");
    }

    std::optional<core::BackupProfile> backup = core::ReadBackupProfile(text, text);
    if (backup) {
        core::PhotoId counter = 1;
        const core::RestorePlan plan = core::PlanRestore(std::move(backup->records), counter);
        for (const core::PhotoRecord& record : plan.records) {
            if (!core::IsPlainFileName(record.pictureFile)) {
                fuzz::Fail("the name that a restored picture gets is one of a file");
            }
            if (record.pictureFile != core::PhotoIdString(record.id) &&
                !core::IsSupportedPictureName(record.pictureFile)) {
                fuzz::Fail(
                    "the name that a restored picture gets has the extension of a "
                    "picture, or none");
            }
        }
    }
    return 0;
}
