// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <vector>

#include "app/profile.hpp"
#include "core/profile_format.hpp"

namespace polarpins::app {

// Saving a profile to a backup and reading one back. All of this takes a while
// and belongs on a background thread. None of it changes the profile itself.

enum class BackupError {
    None,
    Canceled,
    NotABackup,  // another file, or a backup made by a newer version
    Unreadable,  // the archive cannot be opened, or is damaged altogether
    DiskFull,
    CannotWrite,
};

struct BackupMonitor {
    std::function<void(int done, int total)> report;  // in photos
    std::function<bool()> canceled;
};

// A profile as it is at one moment.
struct ProfileSnapshot {
    core::AppOptions options;
    std::vector<core::PhotoRecord> records;  // in the order of the list
};

struct SavedBackup {
    BackupError error = BackupError::None;
    int photos = 0;
    // Photos that are not in the backup because their pictures cannot be read.
    int leftOut = 0;
};

// Writes the backup to the archive. One that is there already is replaced
// only when the new one is complete. The pictures of the snapshot have to
// stay as they are meanwhile. Neither this nor UnpackBackup throws: what is
// thrown while they work, such as a refusal of memory, is an error of theirs.
SavedBackup SaveBackup(const Profile& profile, const ProfileSnapshot& snapshot,
                       const std::filesystem::path& archive, const BackupMonitor& monitor);

// A backup whose files are unpacked and checked. They wait in the restore
// folder of the profile until they are put in place or thrown away.
struct UnpackedBackup {
    BackupError error = BackupError::None;
    std::optional<core::AppOptions> options;       // none if the backup has no options
    std::vector<core::PhotoRecord> records;        // from the bottom photo to the top one
    std::vector<std::filesystem::path> pictures;   // of the records, in the same order
    std::vector<std::filesystem::path> languages;  // under the names they have in the profile
    // Photos that cannot be restored: their pictures are missing or damaged.
    int lost = 0;
};

// After a failure nothing is left in the restore folder.
UnpackedBackup UnpackBackup(const Profile& profile, const std::filesystem::path& archive,
                            const BackupMonitor& monitor);

// Moves the unpacked pictures to their new places, which are free, and the
// languages to theirs. If one of the pictures cannot be moved, the result is
// false and none of them stays. The restore folder goes in any case.
bool InstallBackup(const Profile& profile, const UnpackedBackup& backup,
                   std::span<const std::filesystem::path> pictures);

// Throws the unpacked files away.
void DiscardBackup(const Profile& profile);

}  // namespace polarpins::app
