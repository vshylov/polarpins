// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <cstdio>
#include <filesystem>
#include <iterator>
#include <string>
#include <utility>

#include "program_under_test.hpp"
#include "win/file_io.hpp"
#include "win/handles.hpp"

namespace polarpins::test {

// With this option and a folder, the program of the tests runs no test. Its exit code says
// whether Windows has the folders of the account in that folder, see AccountIn.
inline constexpr wchar_t kAccountInOption[] = L"--account-in=";

inline std::filesystem::path RoamingIn(const std::filesystem::path& folder) {
    return folder / L"AppData" / L"Roaming" / L"PolarPins";
}

inline bool AccountIsIn(const std::filesystem::path& folder) {
    return win::DefaultProfileDirectory() == RoamingIn(folder);
}

// For a test that starts the program without --profile=, so that it decides by itself where its
// profile is. That must never be the profile of whoever runs the tests. While this lives,
// %APPDATA% of the programs that are started is in the folder: Windows reckons it from a
// variable, as long as nobody has moved it to a place of its own.
class AccountIn {
public:
    explicit AccountIn(std::filesystem::path folder) : folder_(std::move(folder)) {
        wchar_t before[MAX_PATH * 2]{};
        GetEnvironmentVariableW(kVariable, before, static_cast<DWORD>(std::size(before)));
        before_ = before;
        SetEnvironmentVariableW(kVariable, folder_.c_str());
    }
    ~AccountIn() {
        SetEnvironmentVariableW(kVariable, before_.empty() ? nullptr : before_.c_str());
    }
    AccountIn(const AccountIn&) = delete;
    AccountIn& operator=(const AccountIn&) = delete;

    std::filesystem::path Profile() const { return RoamingIn(folder_); }

    // Asks Windows as the program does, in a new process: Windows answers a process that has
    // asked before as it did then. If the answer is elsewhere, the test must not go on.
    bool IsTaken() const {
        const std::filesystem::path self = win::ExecutablePath();
        std::wstring command =
            L"\"" + self.wstring() + L"\" " + kAccountInOption + L"\"" + folder_.wstring() + L"\"";
        STARTUPINFOW startup{sizeof(startup)};
        PROCESS_INFORMATION info{};
        DWORD code = 1;
        if (CreateProcessW(self.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                           nullptr, nullptr, &startup, &info)) {
            CloseHandle(info.hThread);
            const Process asked(win::UniqueHandle(info.hProcess), info.dwProcessId);
            code = asked.WaitForExit(20000).value_or(1);
        }
        if (code != 0) {
            // tools/coverage.ps1 prints this line, so the report shows what was not checked.
            std::printf("  not checked: the folders of this account have places of their own\n");
        }
        return code == 0;
    }

private:
    static constexpr wchar_t kVariable[] = L"USERPROFILE";
    std::filesystem::path folder_;
    std::wstring before_;
};

}  // namespace polarpins::test
