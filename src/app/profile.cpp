// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/profile.hpp"

#include <windows.h>

#include <algorithm>
#include <system_error>
#include <utility>
#include <vector>

#include "core/ini_document.hpp"
#include "win/file_io.hpp"

namespace polarpins::app {
namespace {

using core::kImagesFolder;
using core::kOptionsFile;
using core::kPhotosBackupFile;
using core::kPhotosFile;
using core::kRestoreFolder;
using core::kThumbsFolder;

// The ids that the names of the files in the folder begin with.
std::vector<core::PhotoId> PhotoIdsIn(const std::filesystem::path& folder, std::error_code& error) {
    std::vector<core::PhotoId> ids;
    for (std::filesystem::directory_iterator item(folder, error);
         !error && item != std::filesystem::directory_iterator(); item.increment(error)) {
        if (const auto id = core::PhotoIdOfPicture(item->path().filename().native());
            id.has_value()) {
            ids.push_back(*id);
        }
    }
    return ids;
}

// There can be pictures that no photo has, such as those that are left after
// the lists have been deleted or could not be saved. A new photo must not
// replace them: there may be no other copy.
void MoveIdCounterOn(ProfileContents& contents, std::vector<core::PhotoId> pictureIds) {
    core::PhotoId& counter = contents.options.photoIdCounter;
    for (const core::PhotoRecord& record : contents.photos) {
        counter = std::max(counter, record.id + 1);
    }
    counter = core::IdCounterClearOf(counter, std::move(pictureIds));
}

// A folder that is not there yet has no pictures. Neither does a file in its
// place, which keeps the folder from being made instead.
bool IsNoFolder(const std::error_code& error) {
    const auto code = static_cast<DWORD>(error.value());
    return code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND || code == ERROR_DIRECTORY;
}

}  // namespace

Profile::Profile(std::filesystem::path directory) : directory_(std::move(directory)) {}

ProfileContents Profile::Open() {
    ProfileContents contents = Read();
    if (contents.status == ProfileStatus::Ready && !Prepare()) {
        contents.status = ProfileStatus::NoFolder;
    }
    ready_ = contents.status == ProfileStatus::Ready;
    if (ready_ && !contents.photos.empty()) {
        CopyFileW((directory_ / kPhotosFile).c_str(), (directory_ / kPhotosBackupFile).c_str(),
                  FALSE);
    }
    return contents;
}

// Only reads. Nothing may change before it is known what is there.
ProfileContents Profile::Read() const {
    ProfileContents contents;
    const auto fail = [&contents](const std::filesystem::path& file, DWORD error) {
        contents.status = ProfileStatus::Unreadable;
        contents.file = file;
        contents.error = error;
    };
    bool newer = false;

    const std::filesystem::path optionsPath = directory_ / kOptionsFile;
    const win::TextFile optionsFile = win::OpenTextFile(optionsPath);
    if (optionsFile.text) {
        const core::IniDocument ini = core::IniDocument::Parse(*optionsFile.text);
        contents.options = core::ReadOptions(ini);
        newer = core::IsFromNewerVersion(ini);
    } else if (!optionsFile.missing()) {
        fail(optionsPath, optionsFile.error);
    }

    const std::filesystem::path photosPath = directory_ / kPhotosFile;
    const win::TextFile photosFile = win::OpenTextFile(photosPath);
    if (photosFile.text) {
        const core::IniDocument ini = core::IniDocument::Parse(*photosFile.text);
        newer = newer || core::IsFromNewerVersion(ini);
        if (core::IsPhotoList(ini)) {
            contents.photos = core::ReadPhotoRecords(ini);
        } else {
            fail(photosPath, ERROR_FILE_CORRUPT);
        }
    } else if (!photosFile.missing()) {
        fail(photosPath, photosFile.error);
    }

    if (newer) {
        contents.status = ProfileStatus::Newer;
    } else if (contents.status == ProfileStatus::Ready) {
        // Another program that holds the folder keeps it from being listed,
        // but not its files from being replaced.
        const std::filesystem::path imagesPath = directory_ / kImagesFolder;
        std::error_code error;
        std::vector<core::PhotoId> pictureIds = PhotoIdsIn(imagesPath, error);
        if (error && !IsNoFolder(error)) {
            fail(imagesPath, static_cast<DWORD>(error.value()));
        } else {
            contents.isNew = optionsFile.missing() && photosFile.missing() && pictureIds.empty();
            MoveIdCounterOn(contents, std::move(pictureIds));
        }
    }
    return contents;
}

bool Profile::Prepare() const {
    std::error_code error;
    std::filesystem::remove_all(RestoreFolder(), error);  // tried again at the next start
    error.clear();
    std::filesystem::create_directories(directory_ / kImagesFolder, error);
    if (error) {
        return false;
    }
    std::filesystem::create_directories(directory_ / kThumbsFolder, error);
    return !error;
}

std::filesystem::path Profile::PicturePath(const std::wstring& fileName) const {
    return directory_ / kImagesFolder / fileName;
}

std::filesystem::path Profile::ThumbPath(core::PhotoId id) const {
    return directory_ / kThumbsFolder / (core::PhotoIdString(id) + L".jpg");
}

std::filesystem::path Profile::LanguagesFolder() const {
    return directory_ / core::kLanguagesFolder;
}

std::filesystem::path Profile::RestoreFolder() const {
    return directory_ / kRestoreFolder;
}

void Profile::SaveOptions(const core::AppOptions& options) {
    if (ready_) {
        writer_.WriteText(directory_ / kOptionsFile, core::WriteOptions(options).Serialize());
    }
}

void Profile::SavePhotos(std::span<const core::PhotoRecord> records) {
    if (ready_) {
        writer_.WriteText(directory_ / kPhotosFile, core::WritePhotoRecords(records).Serialize());
    }
}

void Profile::DeletePhotoFiles(const core::PhotoRecord& record) {
    RemoveFile(PicturePath(record.pictureFile));
    RemoveFile(ThumbPath(record.id));
}

void Profile::RemoveFile(const std::filesystem::path& path) {
    if (!ready_) {
        return;
    }
    if (filesKept_) {
        keptFiles_.push_back(path);
    } else {
        writer_.Remove(path, directory_ / kPhotosFile);
    }
}

void Profile::KeepFiles() {
    filesKept_ = true;
}

void Profile::ReleaseFiles() {
    filesKept_ = false;
    for (std::filesystem::path& path : keptFiles_) {
        writer_.Remove(std::move(path), directory_ / kPhotosFile);
    }
    keptFiles_.clear();
}

bool Profile::Flush() {
    return writer_.Flush();
}

void Profile::NotifyOfSaveTrouble(HWND window, UINT message) {
    writer_.SetNotification(window, message);
}

}  // namespace polarpins::app
