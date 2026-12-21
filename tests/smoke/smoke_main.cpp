// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <objbase.h>

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "account_folder.hpp"
#include "program_under_test.hpp"
#include "test_framework.hpp"

namespace {

// ctest reports this exit code as a skipped test.
constexpr int kSkipped = 77;

std::string NarrowAscii(const wchar_t* text) {
    std::string result;
    for (const wchar_t* p = text; *p; ++p) {
        result += (*p >= L' ' && *p <= L'~') ? static_cast<char>(*p) : '?';
    }
    return result;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    constexpr std::wstring_view kAccountIn = polarpins::test::kAccountInOption;
    if (argc == 2 && std::wstring_view(argv[1]).starts_with(kAccountIn)) {
        return polarpins::test::AccountIsIn(argv[1] + kAccountIn.size()) ? 0 : 1;
    }
    std::vector<std::string> narrowed;
    std::vector<const char*> args;
    narrowed.emplace_back("polarpins_smoke_tests");
    for (int i = 1; i < argc; ++i) {
        narrowed.push_back(NarrowAscii(argv[i]));
    }
    // Check if the caller only wants to list tests without starting PolarPins.exe.
    bool hasProgram = false;
    args.push_back(narrowed[0].c_str());
    for (int i = 1; i < argc; ++i) {
        if (!hasProgram && narrowed[static_cast<size_t>(i)] != "--list" &&
            !narrowed[static_cast<size_t>(i)].starts_with("--filter")) {
            polarpins::test::ProgramUnderTest() = argv[i];
            hasProgram = true;
        } else {
            args.push_back(narrowed[static_cast<size_t>(i)].c_str());
        }
    }
    const polarpins::test::RunOptions options =
        polarpins::test::ParseRunOptions(static_cast<int>(args.size()), args.data());
    if (options.listOnly) {
        return polarpins::test::RunAllTests(options);
    }
    if (!hasProgram) {
        std::printf(
            "usage: polarpins_smoke_tests PATH\\TO\\PolarPins.exe [--list] [--filter=NAME]\n");
        return 2;
    }

    // The program runs once per session: a copy the user has running would
    // keep the one under test from starting.
    if (const HANDLE running = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\PolarPins.Instance")) {
        CloseHandle(running);
        std::printf("skipped: Polar Pins is running in this session\n");
        return kSkipped;
    }

    // For the pictures of the test profiles.
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const int result = polarpins::test::RunAllTests(options);
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return result;
}
