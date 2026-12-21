// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/profile_format.hpp"

namespace polarpins::core {

// A backup is a zip archive with the files of the profile folder, under the
// names they have there. It has no thumbnails: the program makes them anew.

// The name that is offered for a backup made on this day.
std::wstring BackupFileName(int year, int month, int day);

// The name of a file in an archive as it is looked up: with the Latin letters
// in lower case, and with slashes, which some programs write as backslashes.
// It is as long as the name.
std::wstring BackupLookupName(std::wstring_view name);

// Finds the profile among the files of the archive, whose names are lookup
// names. The result goes before the names of its files: it is empty, or a
// folder with its slash if the archive has been unpacked and packed again
// together with its folder. Nothing if there is no photos.ini.
std::optional<std::wstring> FindBackupFolder(std::span<const std::wstring> names);

// Whether the name is one of a file and nothing more: no path, no stream of a
// file and no characters that a file name cannot have. Nor is it a name that
// Windows keeps for a device, such as NUL or COM1.jpg: joined to any folder,
// that is the device and no file.
bool IsPlainFileName(std::wstring_view name);

struct BackupProfile {
    std::optional<AppOptions> options;  // none if the archive has no options.ini
    std::vector<PhotoRecord> records;   // from the bottom photo to the top one
};

// Reads the profile's files. Nothing if they are not those of Polar Pins, or
// belong to a newer version that this one may not understand.
std::optional<BackupProfile> ReadBackupProfile(const std::wstring& photosIni,
                                               const std::optional<std::wstring>& optionsIni);

struct RestorePlan {
    std::vector<PhotoRecord> records;  // with their new ids and picture names
    std::vector<PhotoId> listOrder;    // the new ids in the list order of the backup
};

// Gives the photos new ids from the counter, which moves on, and names their
// pictures after them. A picture keeps its extension only if that is one of a
// picture (IsSupportedPictureName): a backup can name any file as one, and no
// file of a backup is to be put among the pictures as a program is named. The
// records stay in their order.
RestorePlan PlanRestore(std::vector<PhotoRecord> records, PhotoId& idCounter);

}  // namespace polarpins::core
