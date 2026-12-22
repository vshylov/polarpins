// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <string>

namespace polarpins::win {

inline constexpr wchar_t kRunKeyPath[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

// What makes Windows start the program when the user signs in.
class StartupEntry {
public:
    StartupEntry() = default;
    virtual ~StartupEntry() = default;

    virtual bool IsRegistered() const = 0;
    virtual bool Register() const = 0;
    virtual bool Unregister() const = 0;
    // Whether the entry is always there, for the user to turn on in the settings of Windows.
    virtual bool CanBeTurnedOnInWindows() const { return false; }

protected:
    StartupEntry(const StartupEntry&) = default;
    StartupEntry& operator=(const StartupEntry&) = default;
};

// The program's entry in the current user's list of startup programs.
class AutoStart final : public StartupEntry {
public:
    AutoStart(std::wstring valueName, std::filesystem::path program,
              std::wstring keyPath = kRunKeyPath);

    // True if the entry starts this very executable.
    bool IsRegistered() const override;
    bool Register() const override;
    // Leaves an entry that points to another copy of the program alone.
    bool Unregister() const override;

private:
    std::wstring valueName_;
    std::filesystem::path program_;
    std::wstring keyPath_;
};

}  // namespace polarpins::win
