// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/profile_backup.hpp"

#include <algorithm>
#include <cstddef>
#include <format>
#include <ranges>
#include <utility>

#include "core/ini_document.hpp"
#include "core/pixel_buffer.hpp"

namespace polarpins::core {
namespace {

// The names that Windows keeps for devices, as "Naming Files, Paths, and Namespaces" of its
// documentation lists them, and the two that CreateFile has for the console.
constexpr std::wstring_view kDevices[] = {L"CON", L"PRN", L"AUX", L"NUL", L"CONIN$", L"CONOUT$"};
// A serial or a parallel port has one of these and a digit. The digits 1 to 3 that are written
// above the line are digits to Windows there.
constexpr std::wstring_view kPorts[] = {L"COM", L"LPT"};
constexpr std::wstring_view kPortDigits = L"0123456789\x00B9\x00B2\x00B3";

// Whether the name is this one, which is in capital letters, in whatever case.
bool IsNamed(std::wstring_view name, std::wstring_view device) {
    return std::ranges::equal(name, device, {}, [](wchar_t c) {
        return c >= L'a' && c <= L'z' ? static_cast<wchar_t>(c - L'a' + L'A') : c;
    });
}

// Whether Windows takes the name for a device and not for a file. It does so in every folder,
// whatever follows the first point and with spaces before it: to a Windows 10, "com1 .jpg" among
// the pictures is the serial port. A Windows 11 takes far fewer names so, but a profile or a
// backup is to be the same to both, and this is the larger list.
bool IsDeviceName(std::wstring_view name) {
    std::wstring_view base = name.substr(0, name.find(L'.'));
    base = base.substr(0, base.find_last_not_of(L' ') + 1);
    if (std::ranges::any_of(kDevices,
                            [base](std::wstring_view device) { return IsNamed(base, device); })) {
        return true;
    }
    return base.size() == 4 && kPortDigits.find(base.back()) != std::wstring_view::npos &&
           std::ranges::any_of(
               kPorts, [base](std::wstring_view port) { return IsNamed(base.substr(0, 3), port); });
}

// The name that the picture of a restored photo gets among the pictures. A backup can name any
// file as a picture, and with the extension that it has there, the file would be put in place as,
// say, 00012.exe. So only an extension of a picture that the program knows is kept. A picture
// that was added from "All files" under another one loses it, and stays a photo: the decoder goes
// by what is in a file and not by its name. The name that would be given is looked at, and not
// the one of the backup, which may be taken apart in another way.
std::wstring RestoredPictureName(PhotoId id, const std::wstring& nameInBackup) {
    std::wstring name = ProfilePictureName(id, nameInBackup);
    return IsSupportedPictureName(name) ? name : PhotoIdString(id);
}

}  // namespace

std::wstring BackupFileName(int year, int month, int day) {
    return std::format(L"Polar Pins {:04}-{:02}-{:02}.zip", year, month, day);
}

std::wstring BackupLookupName(std::wstring_view name) {
    std::wstring result(name);
    for (wchar_t& c : result) {
        if (c == L'\\') {
            c = L'/';
        } else if (c >= L'A' && c <= L'Z') {
            c = static_cast<wchar_t>(c - L'A' + L'a');
        }
    }
    return result;
}

std::optional<std::wstring> FindBackupFolder(std::span<const std::wstring> names) {
    std::optional<std::wstring> found;
    std::ptrdiff_t foundDepth = 0;
    for (const std::wstring& name : names) {
        if (!name.ends_with(kPhotosFile)) {
            continue;
        }
        const std::wstring folder =
            name.substr(0, name.size() - std::wstring_view(kPhotosFile).size());
        const std::ptrdiff_t depth = std::ranges::count(folder, L'/');
        const bool wholeName = folder.empty() || folder.back() == L'/';
        if (wholeName && (!found || depth < foundDepth)) {
            found = folder;
            foundDepth = depth;
        }
    }
    return found;
}

bool IsPlainFileName(std::wstring_view name) {
    static constexpr std::wstring_view kReserved = LR"(<>:"/\|?*)";
    return !name.empty() && name != L"." && name != L".." && !IsDeviceName(name) &&
           std::ranges::none_of(name, [](wchar_t c) {
               return c < L' ' || kReserved.find(c) != std::wstring_view::npos;
           });
}

std::optional<BackupProfile> ReadBackupProfile(const std::wstring& photosIni,
                                               const std::optional<std::wstring>& optionsIni) {
    const IniDocument photos = IniDocument::Parse(photosIni);
    if (ProfileFormatVersionOf(photos) <= 0 || IsFromNewerVersion(photos)) {
        return std::nullopt;
    }
    BackupProfile profile;
    profile.records = ReadPhotoRecords(photos);
    if (optionsIni) {
        profile.options = ReadOptions(IniDocument::Parse(*optionsIni));
    }
    return profile;
}

RestorePlan PlanRestore(std::vector<PhotoRecord> records, PhotoId& idCounter) {
    RestorePlan plan;
    std::vector<std::pair<int, PhotoId>> listed;
    for (PhotoRecord& record : records) {
        record.id = idCounter++;
        record.pictureFile = RestoredPictureName(record.id, record.pictureFile);
        listed.emplace_back(record.listIndex, record.id);
    }
    std::ranges::sort(listed);
    plan.listOrder.reserve(listed.size());
    for (const PhotoId id : listed | std::views::values) {
        plan.listOrder.push_back(id);
    }
    plan.records = std::move(records);
    return plan;
}

}  // namespace polarpins::core
