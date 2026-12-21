// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/profile_format.hpp"
#include "win/async_file_writer.hpp"

namespace polarpins::app {

enum class ProfileStatus {
    Ready,       // a new profile is ready, too
    NoFolder,    // its folders cannot be made
    Unreadable,  // one of its files is there, but cannot be read or is damaged,
                 // or its pictures cannot be listed
    Newer,       // a newer version of the program has saved it
};

struct ProfileContents {
    ProfileStatus status = ProfileStatus::Ready;
    // The file or folder that cannot be read and the error of Windows, which
    // is ERROR_FILE_CORRUPT for a damaged file.
    std::filesystem::path file;
    DWORD error = ERROR_SUCCESS;
    // Read whenever they can be, as the language is also of use for a message.
    // If ready, the counter of photo ids is past those of the photos, and no
    // file among the pictures is named after an id that it gives out.
    core::AppOptions options;
    std::vector<core::PhotoRecord> photos;  // if ready, from the bottom one to the top one
    // Nothing of a profile was there: neither of its lists, nor a picture. That
    // is the first start of the program, and never one after it: the lists are
    // saved even when the last photo has been deleted.
    bool isNew = false;
};

// The folder with options, the list of photos, their pictures and thumbnails.
class Profile {
public:
    explicit Profile(std::filesystem::path directory);

    // Reads the profile. If that works, it also makes the folders, clears away
    // what a restoration that was cut short has left, and keeps a copy of the
    // list as it is now. Otherwise nothing changes, and it can be tried again.
    // Until the profile is ready, nothing is saved to it or removed from it:
    // what cannot be read must not be replaced either.
    ProfileContents Open();

    const std::filesystem::path& directory() const { return directory_; }
    std::filesystem::path PicturePath(const std::wstring& fileName) const;
    std::filesystem::path ThumbPath(core::PhotoId id) const;
    // The translations that the user has added to those of the program.
    std::filesystem::path LanguagesFolder() const;
    // Where the files of a backup wait until they are put in place.
    std::filesystem::path RestoreFolder() const;

    // Saving happens on a background thread.
    void SaveOptions(const core::AppOptions& options);
    void SavePhotos(std::span<const core::PhotoRecord> records);
    // A file that is removed goes only when the list that was saved before is
    // on disk. If the list cannot be saved, the file stays.
    void DeletePhotoFiles(const core::PhotoRecord& record);
    void RemoveFile(const std::filesystem::path& path);
    // False if something still cannot be saved after a few attempts.
    bool Flush();

    // What cannot be saved is tried again by itself. If it keeps failing, the
    // window gets the message, and again when the trouble is over.
    void NotifyOfSaveTrouble(HWND window, UINT message);
    std::optional<win::WriteFailure> saveFailure() const { return writer_.failure(); }
    std::optional<win::WriteFailure> saveTrouble() const { return writer_.lastingFailure(); }

    // While files are kept, those that should be removed stay, for a backup
    // that reads them. They go once the files are released.
    void KeepFiles();
    void ReleaseFiles();
    bool filesKept() const { return filesKept_; }

private:
    ProfileContents Read() const;
    bool Prepare() const;

    std::filesystem::path directory_;
    win::AsyncFileWriter writer_;
    bool ready_ = false;
    bool filesKept_ = false;
    std::vector<std::filesystem::path> keptFiles_;  // to be removed later
};

}  // namespace polarpins::app
