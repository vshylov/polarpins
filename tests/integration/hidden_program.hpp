// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <cstdio>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>

#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/file_io.hpp"

namespace polarpins::test {

// A thread that the code under test starts lives on the desktop of the program, wherever the
// thread of the test has moved: SetThreadDesktop moves one thread. A window that such a thread
// shows would come up in front of the person at the computer. So a test of such code runs in a
// program all of whose threads are on a hidden desktop: the program of the tests, started
// again there for that test alone.
//
//     TEST(Name) {
//         if (!test::RunsOnHiddenDesktop("Name")) {
//             return;
//         }
//         ...
//     }
//
// The name must not be a part of the name of another test, which would run there as well.
inline constexpr std::wstring_view kHiddenProgramDesktop = L"PolarPinsHiddenProgram";
inline constexpr DWORD kHiddenProgramMs = 60000;

// Whether this program was started by PassesOnHiddenDesktop.
inline bool ProgramIsOnHiddenDesktop() {
    STARTUPINFOW startup{sizeof(startup)};
    GetStartupInfoW(&startup);
    return startup.lpDesktop &&
           std::wstring_view(startup.lpDesktop).starts_with(kHiddenProgramDesktop);
}

// Starts the program of the tests again on a hidden desktop, for the one test, and tells
// whether the test passed there. What the program printed is printed here if it did not.
inline bool PassesOnHiddenDesktop(std::string_view test) {
    // Of its own for every program of the tests that runs at the moment.
    std::wstring name =
        std::wstring(kHiddenProgramDesktop) + std::to_wstring(GetCurrentProcessId());
    const HDESK desktop = CreateDesktopW(name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop) {
        std::printf("  no hidden desktop: error %lu\n", GetLastError());
        return false;
    }
    const ScratchFolder folder;
    const std::filesystem::path printed = folder / L"printed.txt";
    SECURITY_ATTRIBUTES inherited{sizeof(inherited), nullptr, TRUE};
    const HANDLE output = CreateFileW(printed.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherited,
                                      CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    std::wstring command = std::format(L"\"{}\" --filter={}", win::ExecutablePath().wstring(),
                                       std::wstring(test.begin(), test.end()));
    STARTUPINFOW startup{sizeof(startup)};
    startup.lpDesktop = name.data();
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = output;
    startup.hStdError = output;
    PROCESS_INFORMATION process{};
    bool passed = false;
    if (output != INVALID_HANDLE_VALUE &&
        CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                       nullptr, &startup, &process)) {
        if (WaitForSingleObject(process.hProcess, kHiddenProgramMs) != WAIT_OBJECT_0) {
            std::printf("  the program on the hidden desktop did not end, and was stopped\n");
            TerminateProcess(process.hProcess, 99);
            WaitForSingleObject(process.hProcess, 5000);
        }
        DWORD code = 1;
        passed = GetExitCodeProcess(process.hProcess, &code) && code == 0;
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    } else {
        std::printf("  the program did not start on the hidden desktop: error %lu\n",
                    GetLastError());
    }
    if (output != INVALID_HANDLE_VALUE) {
        CloseHandle(output);
    }
    if (!passed) {
        // Printed here again, a line would get a second end.
        std::string lines = ReadBytes(printed);
        std::erase(lines, '\r');
        std::printf("  on the hidden desktop:\n%s", lines.c_str());
        std::fflush(stdout);
    }
    CloseDesktop(desktop);
    return passed;
}

// For the first line of such a test. True in the program on the hidden desktop, where the test
// goes on. Otherwise the test has run there by now, and has failed here if it failed there.
inline bool RunsOnHiddenDesktop(std::string_view test) {
    if (ProgramIsOnHiddenDesktop()) {
        return true;
    }
    if (!PassesOnHiddenDesktop(test)) {
        ReportFailure(__FILE__, __LINE__, "the test passes on a hidden desktop");
    }
    return false;
}

}  // namespace polarpins::test
