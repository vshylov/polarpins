// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/file_io.hpp"

#include <windows.h>
#include <shlobj.h>

#include <cstdint>
#include <cstring>
#include <vector>

#include "win/handles.hpp"

namespace polarpins::win {
namespace {

constexpr DWORD kMaxTextFileSize = 64 * 1024 * 1024;

UniqueHandle OpenFile(const std::filesystem::path& path, DWORD access, DWORD share,
                      DWORD disposition) {
    const HANDLE file = CreateFileW(path.c_str(), access, share, nullptr, disposition,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    return UniqueHandle(file == INVALID_HANDLE_VALUE ? nullptr : file);
}

// Writes the file and waits until it is on disk. Gives the error of Windows,
// which is taken before the file is closed.
DWORD WriteWholeFile(const std::filesystem::path& path, std::string_view bytes) {
    const UniqueHandle file = OpenFile(path, GENERIC_WRITE, 0, CREATE_ALWAYS);
    if (!file) {
        return GetLastError();
    }
    DWORD written = 0;
    if (!WriteFile(file.get(), bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr)) {
        return GetLastError();
    }
    if (written != bytes.size()) {
        return ERROR_DISK_FULL;
    }
    return FlushFileBuffers(file.get()) ? ERROR_SUCCESS : GetLastError();
}

// Waits until a file that someone else has written is on disk. Gives the error of Windows,
// which is taken before the file is closed. Whoever has the file open for a moment, such as
// a virus scanner, is no reason to fail, so the file is shared with everyone.
DWORD FlushWholeFile(const std::filesystem::path& path) {
    const UniqueHandle file = OpenFile(
        path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, OPEN_EXISTING);
    return file && FlushFileBuffers(file.get()) ? ERROR_SUCCESS : GetLastError();
}

std::wstring FromMultiByte(UINT codePage, const char* data, int size) {
    if (size <= 0) {
        return {};
    }
    const int length = MultiByteToWideChar(codePage, 0, data, size, nullptr, 0);
    std::wstring text(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(codePage, 0, data, size, text.data(), length);
    return text;
}

}  // namespace

TextFile OpenTextFile(const std::filesystem::path& path) {
    const UniqueHandle file =
        OpenFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING);
    if (!file) {
        return {std::nullopt, GetLastError()};
    }
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.get(), &size)) {
        return {std::nullopt, GetLastError()};
    }
    if (size.QuadPart > kMaxTextFileSize) {
        return {std::nullopt, ERROR_FILE_TOO_LARGE};
    }
    std::vector<char> bytes(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    if (!bytes.empty()) {
        if (!ReadFile(file.get(), bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr)) {
            return {std::nullopt, GetLastError()};
        }
        if (read != bytes.size()) {
            return {std::nullopt, ERROR_READ_FAULT};
        }
    }
    return {DecodeText(std::string_view(bytes.data(), bytes.size()))};
}

std::optional<std::wstring> ReadTextFile(const std::filesystem::path& path) {
    return OpenTextFile(path).text;
}

std::wstring DecodeText(std::string_view bytes) {
    const auto byteAt = [&bytes](size_t index) { return static_cast<std::uint8_t>(bytes[index]); };
    if (bytes.size() >= 2 && byteAt(0) == 0xFF && byteAt(1) == 0xFE) {
        std::wstring text((bytes.size() - 2) / sizeof(wchar_t), L'\0');
        std::memcpy(text.data(), bytes.data() + 2, text.size() * sizeof(wchar_t));
        return text;
    }
    if (bytes.size() >= 3 && byteAt(0) == 0xEF && byteAt(1) == 0xBB && byteAt(2) == 0xBF) {
        return FromMultiByte(CP_UTF8, bytes.data() + 3, static_cast<int>(bytes.size() - 3));
    }
    return FromMultiByte(CP_ACP, bytes.data(), static_cast<int>(bytes.size()));
}

std::string EncodeText(std::wstring_view text) {
    std::string bytes{'\xFF', '\xFE'};
    bytes.append(reinterpret_cast<const char*>(text.data()), text.size() * sizeof(wchar_t));
    return bytes;
}

bool WriteTextFileAtomic(const std::filesystem::path& path, std::wstring_view text) {
    std::filesystem::path temporary = path;
    temporary += L".tmp";
    DWORD error = WriteWholeFile(temporary, EncodeText(text));
    if (error == ERROR_SUCCESS &&
        !MoveFileExW(temporary.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = GetLastError();
    }
    if (error != ERROR_SUCCESS) {
        DeleteFileW(temporary.c_str());
        SetLastError(error);  // the one that matters, not that of the clean-up
        return false;
    }
    return true;
}

bool MoveFileOnceOnDisk(const std::filesystem::path& from, const std::filesystem::path& to) {
    const DWORD error = FlushWholeFile(from);
    if (error != ERROR_SUCCESS) {
        SetLastError(error);
        return false;
    }
    return MoveFileExW(from.c_str(), to.c_str(),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

// Named as the program file is, not as the program: a path with a space needs quotes when
// someone types it, as after --profile=.
constexpr wchar_t kDataFolder[] = L"PolarPins";

std::filesystem::path DefaultProfileDirectory() {
    PWSTR raw = nullptr;
    std::filesystem::path result;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_CREATE, nullptr, &raw))) {
        const UniqueCoTaskMem<wchar_t> roaming(raw);
        result = std::filesystem::path(roaming.get()) / kDataFolder;
    }
    return result;
}

std::filesystem::path ExecutablePath() {
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        const DWORD length =
            GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0) {
            return {};
        }
        if (length < path.size()) {
            path.resize(length);
            return path;
        }
        path.resize(path.size() * 2);
    }
}

}  // namespace polarpins::win
