// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace polarpins::win {

// What a text file has in it, or why that is not known.
struct TextFile {
    std::optional<std::wstring> text;
    DWORD error = ERROR_SUCCESS;

    // There is no such file. Any other error is about a file that may have
    // something in it, such as one that another program has open.
    bool missing() const { return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND; }
};

// Reads a text file with a UTF-16 LE or UTF-8 signature, or in the ANSI code page.
TextFile OpenTextFile(const std::filesystem::path& path);

// The same where it does not matter why there is no text.
std::optional<std::wstring> ReadTextFile(const std::filesystem::path& path);

// Decodes text by the same rules.
std::wstring DecodeText(std::string_view bytes);

// The bytes of a text file: UTF-16 LE with a signature.
std::string EncodeText(std::wstring_view text);

// Writes such a file. The old one is replaced only after the new one is fully
// on disk, so a crash cannot leave a half-written profile. If this fails,
// GetLastError tells why.
bool WriteTextFileAtomic(const std::filesystem::path& path, std::wstring_view text);

// Gives a file that has just been written the name `to`, in one step and in place of a file
// that has that name. Before that it waits until the file is on disk, and then until the name
// is. Windows keeps what a program writes in memory for some seconds and can write a new name
// down before that: a power failure in between leaves the name with nothing behind it, and
// the file that it replaced is gone. If this fails, GetLastError tells why, and both files
// are as they were.
bool MoveFileOnceOnDisk(const std::filesystem::path& from, const std::filesystem::path& to);

// %APPDATA%\PolarPins
std::filesystem::path DefaultProfileDirectory();

// The full path of the running executable.
std::filesystem::path ExecutablePath();

}  // namespace polarpins::win
