// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/command_line.hpp"

#include <windows.h>
#include <shellapi.h>

#include <string_view>

namespace polarpins::app {

CommandLine ParseCommandLine() {
    return ParseCommandLine(GetCommandLineW());
}

CommandLine ParseCommandLine(const std::wstring& commandLine) {
    CommandLine result;
    int count = 0;
    LPWSTR* arguments = CommandLineToArgvW(commandLine.c_str(), &count);
    if (!arguments) {
        return result;
    }
    constexpr std::wstring_view kProfilePrefix = L"--profile=";
    constexpr std::wstring_view kRestorePrefix = L"--restore=";
    constexpr std::wstring_view kBackupPrefix = L"--backup=";
    constexpr std::wstring_view kLanguagePrefix = L"--language=";
    for (int i = 1; i < count; ++i) {
        const std::wstring_view argument = arguments[i];
        if (argument == L"--quit") {
            result.quit = true;
        } else if (argument == L"--no-welcome") {
            result.noWelcome = true;
        } else if (argument == L"--no-sounds") {
            result.noSounds = true;
        } else if (argument == L"--theme=dark") {
            result.theme = Theme::Dark;
        } else if (argument == L"--theme=light") {
            result.theme = Theme::Light;
        } else if (argument.starts_with(kProfilePrefix)) {
            result.profileFolder = argument.substr(kProfilePrefix.size());
        } else if (argument.starts_with(kRestorePrefix)) {
            result.restoreFile = argument.substr(kRestorePrefix.size());
        } else if (argument.starts_with(kBackupPrefix)) {
            result.backupFile = argument.substr(kBackupPrefix.size());
        } else if (argument.starts_with(kLanguagePrefix)) {
            result.language = argument.substr(kLanguagePrefix.size());
        }
    }
    LocalFree(arguments);
    return result;
}

bool WantsDarkPalette(Theme asked, bool windowsIsDark) {
    return asked == Theme::Dark || (asked == Theme::AsWindows && windowsIsDark);
}

}  // namespace polarpins::app
