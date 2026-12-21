// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <string>

namespace polarpins::win {

inline constexpr wchar_t kRunKeyPath[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

// The program's entry in the current user's list of startup programs.
class AutoStart {
public:
    AutoStart(std::wstring valueName, std::filesystem::path program,
              std::wstring keyPath = kRunKeyPath);

    // True if the entry starts this very executable.
    bool IsRegistered() const;
    bool Register() const;
    // Leaves an entry that points to another copy of the program alone.
    bool Unregister() const;

private:
    std::wstring valueName_;
    std::filesystem::path program_;
    std::wstring keyPath_;
};

}  // namespace polarpins::win
