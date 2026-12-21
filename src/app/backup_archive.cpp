// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/backup_archive.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "core/profile_backup.hpp"
#include "core/zip_format.hpp"
#include "win/file_io.hpp"
#include "win/random_access_file.hpp"

namespace polarpins::app {
namespace {

constexpr size_t kCopySize = 1024 * 1024;
constexpr std::uint64_t kMaxTextSize = 64 * 1024 * 1024;

BackupError ErrorOfWriting(DWORD error) {
    return error == ERROR_DISK_FULL || error == ERROR_HANDLE_DISK_FULL ? BackupError::DiskFull
                                                                       : BackupError::CannotWrite;
}

std::span<const std::uint8_t> BytesOf(std::string_view text) {
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

std::string ToUtf8(std::wstring_view text) {
    const int size = static_cast<int>(text.size());
    const int length =
        WideCharToMultiByte(CP_UTF8, 0, text.data(), size, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<size_t>(std::max(length, 0)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), size, result.data(), length, nullptr, nullptr);
    return result;
}

std::wstring NameOf(const core::ZipEntry& entry) {
    const UINT codePage = entry.utf8Name ? CP_UTF8 : CP_OEMCP;
    const int size = static_cast<int>(entry.name.size());
    const int length = MultiByteToWideChar(codePage, 0, entry.name.data(), size, nullptr, 0);
    std::wstring result(static_cast<size_t>(std::max(length, 0)), L'\0');
    MultiByteToWideChar(codePage, 0, entry.name.data(), size, result.data(), length);
    return result;
}

std::wstring PictureNameInBackup(const std::wstring& pictureFile) {
    return std::wstring(core::kImagesFolder) + L"/" + pictureFile;
}

// The translations that the user has added, as files of the profile.
std::vector<std::filesystem::path> LanguageFiles(const Profile& profile) {
    std::vector<std::filesystem::path> files;
    std::error_code error;
    for (std::filesystem::directory_iterator it(profile.LanguagesFolder(), error), end;
         !error && it != end; it.increment(error)) {
        if (core::BackupLookupName(it->path().extension().wstring()) == L".ini") {
            files.push_back(it->path());
        }
    }
    return files;
}

// An archive that is being written.
class ArchiveWriter {
public:
    ArchiveWriter(win::RandomAccessFile& file, const BackupMonitor& monitor)
        : file_(file), monitor_(monitor), zip_(file) {}

    // Anything but None makes the archive useless.
    BackupError error() const { return error_; }

    void AddText(const std::wstring& name, const std::wstring& text) {
        if (zip_.BeginEntry(ToUtf8(name), win::ZipTimeNow()) &&
            zip_.Append(BytesOf(win::EncodeText(text))) && zip_.EndEntry()) {
            return;
        }
        FailWriting();
    }

    // False if the file is not in the archive, either because it cannot be
    // read or because of an error.
    bool AddFile(const std::wstring& name, const std::filesystem::path& path) {
        win::RandomAccessFile source;
        if (!source.Open(path) || source.size() > core::kMaxZipEntrySize) {
            return false;
        }
        if (!zip_.BeginEntry(ToUtf8(name), source.ModifiedAt())) {
            return FailWriting();
        }
        const std::uint64_t size = source.size();
        for (std::uint64_t offset = 0; offset < size;) {
            if (monitor_.canceled()) {
                error_ = BackupError::Canceled;
                return false;
            }
            const std::span<std::uint8_t> piece = std::span(buffer_).first(
                static_cast<size_t>(std::min<std::uint64_t>(size - offset, buffer_.size())));
            if (!source.Read(offset, piece)) {
                zip_.DropEntry();
                return false;
            }
            if (!zip_.Append(piece)) {
                return FailWriting();
            }
            offset += piece.size();
        }
        return zip_.EndEntry() || FailWriting();
    }

    void Finish() {
        if (!zip_.Finish() || !file_.SetSize(zip_.size()) || !file_.Flush()) {
            FailWriting();
        }
    }

private:
    bool FailWriting() {
        error_ = ErrorOfWriting(file_.error());
        return false;
    }

    win::RandomAccessFile& file_;
    const BackupMonitor& monitor_;
    core::ZipWriter zip_;
    std::vector<std::uint8_t> buffer_ = std::vector<std::uint8_t>(kCopySize);
    BackupError error_ = BackupError::None;
};

SavedBackup WriteArchive(const Profile& profile, const ProfileSnapshot& snapshot,
                         win::RandomAccessFile& file, const BackupMonitor& monitor) {
    SavedBackup result;
    ArchiveWriter archive(file, monitor);
    const int total = static_cast<int>(snapshot.records.size());
    std::vector<core::PhotoRecord> saved;
    saved.reserve(snapshot.records.size());
    for (int i = 0; i < total; ++i) {
        monitor.report(i, total);
        const core::PhotoRecord& record = snapshot.records[static_cast<size_t>(i)];
        const bool added = archive.AddFile(PictureNameInBackup(record.pictureFile),
                                           profile.PicturePath(record.pictureFile));
        if (archive.error() != BackupError::None || monitor.canceled()) {
            result.error = monitor.canceled() ? BackupError::Canceled : archive.error();
            return result;
        }
        if (added) {
            saved.push_back(record);
        } else {
            ++result.leftOut;
        }
    }
    for (const std::filesystem::path& language : LanguageFiles(profile)) {
        archive.AddFile(std::wstring(core::kLanguagesFolder) + L"/" + language.filename().wstring(),
                        language);
        if (archive.error() != BackupError::None) {
            result.error = archive.error();
            return result;
        }
    }
    // The list names only the pictures that are in the archive.
    archive.AddText(core::kPhotosFile, core::WritePhotoRecords(saved).Serialize());
    if (archive.error() == BackupError::None) {
        archive.AddText(core::kOptionsFile, core::WriteOptions(snapshot.options).Serialize());
    }
    if (archive.error() == BackupError::None) {
        archive.Finish();
    }
    result.error = archive.error();
    result.photos = static_cast<int>(saved.size());
    monitor.report(total, total);
    return result;
}

// An archive that is being read. Its files are found by their names in the profile.
class ArchiveReader {
public:
    BackupError Open(const std::filesystem::path& path) {
        if (!file_.Open(path)) {
            return BackupError::Unreadable;
        }
        std::optional<std::vector<core::ZipEntry>> entries = core::ReadZipDirectory(file_);
        if (!entries) {
            return BackupError::NotABackup;
        }
        std::vector<std::wstring> names;
        names.reserve(entries->size());
        for (core::ZipEntry& entry : *entries) {
            std::wstring name = NameOf(entry);
            names.push_back(core::BackupLookupName(name));
            entries_.insert_or_assign(names.back(), Found{std::move(name), std::move(entry)});
        }
        std::optional<std::wstring> folder = core::FindBackupFolder(names);
        if (!folder) {
            return BackupError::NotABackup;
        }
        folder_ = std::move(*folder);
        return BackupError::None;
    }

    const core::ZipEntry* Find(const std::wstring& name) const {
        const auto found = entries_.find(folder_ + core::BackupLookupName(name));
        return found == entries_.end() ? nullptr : &found->second.entry;
    }

    // The names of the files right in this folder of the profile.
    std::vector<std::wstring> FilesIn(const std::wstring& profileFolder) const {
        const std::wstring start = folder_ + core::BackupLookupName(profileFolder) + L"/";
        std::vector<std::wstring> files;
        for (auto it = entries_.lower_bound(start);
             it != entries_.end() && it->first.starts_with(start); ++it) {
            // The name as it was spelled: the lookup name has the same length.
            std::wstring file = it->second.name.substr(start.size());
            if (core::IsPlainFileName(file)) {
                files.push_back(std::move(file));
            }
        }
        return files;
    }

    std::optional<std::wstring> ReadText(const std::wstring& name) {
        const core::ZipEntry* entry = Find(name);
        if (!entry || entry->size > kMaxTextSize) {
            return std::nullopt;
        }
        std::string bytes;
        const core::UnpackStatus status =
            core::UnpackZipEntry(file_, *entry, [&bytes](std::span<const std::uint8_t> piece) {
                bytes.append(reinterpret_cast<const char*>(piece.data()), piece.size());
                return true;
            });
        return status == core::UnpackStatus::Ok ? std::optional(win::DecodeText(bytes))
                                                : std::nullopt;
    }

    // False if the file is missing or damaged, or there is an error, which is
    // the one of writing or of canceling.
    bool Unpack(const std::wstring& name, const std::filesystem::path& target,
                const BackupMonitor& monitor, BackupError& error) {
        const core::ZipEntry* entry = Find(name);
        if (!entry) {
            return false;
        }
        bool unpacked = false;
        {
            win::RandomAccessFile file;
            if (!file.Create(target)) {
                error = ErrorOfWriting(file.error());
                return false;
            }
            std::uint64_t offset = 0;
            const core::UnpackStatus status = core::UnpackZipEntry(
                file_, *entry,
                [&monitor, &error, &file, &offset](std::span<const std::uint8_t> piece) {
                    if (monitor.canceled()) {
                        error = BackupError::Canceled;
                        return false;
                    }
                    if (!file.Write(offset, piece)) {
                        error = ErrorOfWriting(file.error());
                        return false;
                    }
                    offset += piece.size();
                    return true;
                });
            unpacked = status == core::UnpackStatus::Ok;
            // The pictures of the old profile go soon after, so these have to
            // be on the disk, not just on their way to it.
            if (unpacked && !file.Flush()) {
                error = ErrorOfWriting(file.error());
                unpacked = false;
            }
        }
        if (!unpacked) {
            DeleteFileW(target.c_str());
        }
        return unpacked;
    }

private:
    struct Found {
        std::wstring name;
        core::ZipEntry entry;
    };

    win::RandomAccessFile file_;
    std::map<std::wstring, Found, std::less<>> entries_;  // by lookup name
    std::wstring folder_;
};

UnpackedBackup ReadArchive(const Profile& profile, const std::filesystem::path& path,
                           const BackupMonitor& monitor) {
    UnpackedBackup result;
    ArchiveReader archive;
    result.error = archive.Open(path);
    if (result.error != BackupError::None) {
        return result;
    }
    const std::optional<std::wstring> photosIni = archive.ReadText(core::kPhotosFile);
    const std::optional<std::wstring> optionsIni = archive.ReadText(core::kOptionsFile);
    if (!photosIni || (!optionsIni && archive.Find(core::kOptionsFile))) {
        result.error = BackupError::Unreadable;
        return result;
    }
    std::optional<core::BackupProfile> contents = core::ReadBackupProfile(*photosIni, optionsIni);
    if (!contents) {
        result.error = BackupError::NotABackup;
        return result;
    }
    result.options = std::move(contents->options);

    const std::filesystem::path folder = profile.RestoreFolder();
    const std::filesystem::path images = folder / core::kImagesFolder;
    const std::filesystem::path languages = folder / core::kLanguagesFolder;
    std::error_code created;
    std::filesystem::create_directories(images, created);
    if (!created) {
        std::filesystem::create_directories(languages, created);
    }
    if (created) {
        result.error = ErrorOfWriting(static_cast<DWORD>(created.value()));
        return result;
    }

    const int total = static_cast<int>(contents->records.size());
    for (int i = 0; i < total; ++i) {
        monitor.report(i, total);
        core::PhotoRecord& record = contents->records[static_cast<size_t>(i)];
        // The name is only looked up in the archive. The file gets a number
        // here and is named after its photo when it is put in place.
        const std::filesystem::path target = images / std::to_wstring(i);
        const bool unpacked =
            core::IsPlainFileName(record.pictureFile) &&
            archive.Unpack(PictureNameInBackup(record.pictureFile), target, monitor, result.error);
        if (result.error == BackupError::None && monitor.canceled()) {
            result.error = BackupError::Canceled;
        }
        if (result.error != BackupError::None) {
            return result;
        }
        if (unpacked) {
            result.records.push_back(std::move(record));
            result.pictures.push_back(target);
        } else {
            ++result.lost;
        }
    }
    if (result.records.empty() && result.lost > 0) {
        result.error = BackupError::Unreadable;
        return result;
    }

    for (const std::filesystem::path file : archive.FilesIn(core::kLanguagesFolder)) {
        if (core::BackupLookupName(file.extension().wstring()) != L".ini") {
            continue;
        }
        const std::filesystem::path target = languages / file;
        // The program speaks English without a language, so a damaged one is
        // no reason to give up the photos.
        if (archive.Unpack(std::wstring(core::kLanguagesFolder) + L"/" + file.native(), target,
                           monitor, result.error)) {
            result.languages.push_back(target);
        }
        if (result.error != BackupError::None) {
            return result;
        }
    }
    monitor.report(total, total);
    return result;
}

// Whatever is thrown while an archive is written or read, such as a refusal of memory, is an
// error like the others, so that the files are cleared away as after any of them.
SavedBackup WriteArchiveOrFail(const Profile& profile, const ProfileSnapshot& snapshot,
                               win::RandomAccessFile& file, const BackupMonitor& monitor) noexcept {
    try {
        return WriteArchive(profile, snapshot, file, monitor);
    } catch (...) {
        SavedBackup failed;
        failed.error = BackupError::CannotWrite;
        return failed;
    }
}

UnpackedBackup ReadArchiveOrFail(const Profile& profile, const std::filesystem::path& path,
                                 const BackupMonitor& monitor) noexcept {
    try {
        return ReadArchive(profile, path, monitor);
    } catch (...) {
        UnpackedBackup failed;
        failed.error = BackupError::Unreadable;
        return failed;
    }
}

}  // namespace

SavedBackup SaveBackup(const Profile& profile, const ProfileSnapshot& snapshot,
                       const std::filesystem::path& archive, const BackupMonitor& monitor) {
    std::filesystem::path temporary = archive;
    temporary += L".tmp";
    SavedBackup result;
    {
        win::RandomAccessFile file;
        if (!file.Create(temporary)) {
            result.error = ErrorOfWriting(file.error());
            return result;
        }
        result = WriteArchiveOrFail(profile, snapshot, file, monitor);
    }
    if (result.error == BackupError::None &&
        !MoveFileExW(temporary.c_str(), archive.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        result.error = ErrorOfWriting(GetLastError());
    }
    if (result.error != BackupError::None) {
        DeleteFileW(temporary.c_str());
    }
    return result;
}

UnpackedBackup UnpackBackup(const Profile& profile, const std::filesystem::path& archive,
                            const BackupMonitor& monitor) {
    DiscardBackup(profile);
    UnpackedBackup result = ReadArchiveOrFail(profile, archive, monitor);
    if (result.error != BackupError::None) {
        DiscardBackup(profile);
    }
    return result;
}

bool InstallBackup(const Profile& profile, const UnpackedBackup& backup,
                   std::span<const std::filesystem::path> pictures) {
    size_t moved = 0;
    while (moved < backup.pictures.size() && moved < pictures.size() &&
           MoveFileExW(backup.pictures[moved].c_str(), pictures[moved].c_str(),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        ++moved;
    }
    const bool installed = moved == backup.pictures.size();
    if (installed) {
        if (!backup.languages.empty()) {
            std::error_code error;
            std::filesystem::create_directories(profile.LanguagesFolder(), error);
        }
        for (const std::filesystem::path& language : backup.languages) {
            MoveFileExW(language.c_str(), (profile.LanguagesFolder() / language.filename()).c_str(),
                        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        }
    } else {
        for (const std::filesystem::path& picture : pictures.first(moved)) {
            DeleteFileW(picture.c_str());
        }
    }
    DiscardBackup(profile);
    return installed;
}

void DiscardBackup(const Profile& profile) {
    std::error_code error;
    std::filesystem::remove_all(profile.RestoreFolder(), error);
}

}  // namespace polarpins::app
