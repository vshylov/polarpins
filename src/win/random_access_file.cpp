// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/random_access_file.hpp"

#include <algorithm>

namespace polarpins::win {
namespace {

constexpr size_t kMaxTransfer = 16 * 1024 * 1024;  // in one call to the system

OVERLAPPED PositionAt(std::uint64_t offset) {
    OVERLAPPED position{};
    position.Offset = static_cast<DWORD>(offset);
    position.OffsetHigh = static_cast<DWORD>(offset >> 32);
    return position;
}

core::ZipTime ToZipTime(const FILETIME& time) {
    core::ZipTime result;
    FILETIME local{};
    WORD date = 0;
    WORD timeOfDay = 0;
    if (FileTimeToLocalFileTime(&time, &local) &&
        FileTimeToDosDateTime(&local, &date, &timeOfDay)) {
        result.date = date;
        result.time = timeOfDay;
    }
    return result;
}

}  // namespace

bool RandomAccessFile::Check(bool succeeded) {
    if (!succeeded) {
        error_ = GetLastError();
    }
    return succeeded;
}

bool RandomAccessFile::Open(const std::filesystem::path& path) {
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                    nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    const bool opened = Check(file != INVALID_HANDLE_VALUE);
    file_.reset(opened ? file : nullptr);
    return opened;
}

bool RandomAccessFile::Create(const std::filesystem::path& path) {
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    const bool created = Check(file != INVALID_HANDLE_VALUE);
    file_.reset(created ? file : nullptr);
    return created;
}

std::uint64_t RandomAccessFile::size() const {
    LARGE_INTEGER size{};
    return file_ && GetFileSizeEx(file_.get(), &size) ? static_cast<std::uint64_t>(size.QuadPart)
                                                      : 0;
}

bool RandomAccessFile::Read(std::uint64_t offset, std::span<std::uint8_t> bytes) {
    while (!bytes.empty()) {
        OVERLAPPED position = PositionAt(offset);
        const DWORD wanted = static_cast<DWORD>(std::min(bytes.size(), kMaxTransfer));
        DWORD read = 0;
        if (!Check(ReadFile(file_.get(), bytes.data(), wanted, &read, &position) != FALSE)) {
            return false;
        }
        if (read == 0) {
            error_ = ERROR_HANDLE_EOF;
            return false;
        }
        bytes = bytes.subspan(read);
        offset += read;
    }
    return true;
}

bool RandomAccessFile::Write(std::uint64_t offset, std::span<const std::uint8_t> bytes) {
    while (!bytes.empty()) {
        OVERLAPPED position = PositionAt(offset);
        const DWORD wanted = static_cast<DWORD>(std::min(bytes.size(), kMaxTransfer));
        DWORD written = 0;
        if (!Check(WriteFile(file_.get(), bytes.data(), wanted, &written, &position) != FALSE)) {
            return false;
        }
        if (written == 0) {
            error_ = ERROR_DISK_FULL;
            return false;
        }
        bytes = bytes.subspan(written);
        offset += written;
    }
    return true;
}

bool RandomAccessFile::SetSize(std::uint64_t size) {
    LARGE_INTEGER end{};
    end.QuadPart = static_cast<LONGLONG>(size);
    return Check(SetFilePointerEx(file_.get(), end, nullptr, FILE_BEGIN) != FALSE &&
                 SetEndOfFile(file_.get()) != FALSE);
}

bool RandomAccessFile::Flush() {
    return Check(FlushFileBuffers(file_.get()) != FALSE);
}

core::ZipTime RandomAccessFile::ModifiedAt() const {
    FILETIME modified{};
    return file_ && GetFileTime(file_.get(), nullptr, nullptr, &modified) ? ToZipTime(modified)
                                                                          : core::ZipTime{};
}

core::ZipTime ZipTimeNow() {
    FILETIME now{};
    GetSystemTimeAsFileTime(&now);
    return ToZipTime(now);
}

}  // namespace polarpins::win
