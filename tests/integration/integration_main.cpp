// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <objbase.h>
#include <shellapi.h>

#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "failing_program.hpp"
#include "render/gdiplus_session.hpp"
#include "test_framework.hpp"
#include "win/failure.hpp"

namespace {

// A start as the program that an exception ends: see failing_program.hpp.
struct FailingStart {
    std::filesystem::path log;
    polarpins::test::DiskOfTheLog disk = polarpins::test::DiskOfTheLog::Slow;
};

// The path of the log may have letters that the bytes of argv cannot hold.
std::optional<FailingStart> AskedToFail() {
    std::optional<FailingStart> start;
    int count = 0;
    wchar_t** const arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (arguments && count == 3) {
        const std::wstring_view option = arguments[1];
        if (option == polarpins::test::kFailInAWindowOption) {
            start = FailingStart{arguments[2], polarpins::test::DiskOfTheLog::Slow};
        } else if (option == polarpins::test::kFailWithoutADiskOption) {
            start = FailingStart{arguments[2], polarpins::test::DiskOfTheLog::NeverAnswers};
        }
    }
    LocalFree(arguments);
    return start;
}

// In the program, an exception that comes to the end of a window procedure or of a thread ends
// the program. Here it fails the test that is running, and that test goes on.
void FailTheTest(const std::string& thrown) {
    std::printf("  EXCEPTION at the end of a window procedure or a thread: %s\n", thrown.c_str());
    std::fflush(stdout);
    ++polarpins::test::FailureCount();
}

}  // namespace

// The same environment as the program's UI thread: COM for WIC, and GDI+.
int main(int argc, char** argv) {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    int result = 1;
    {
        const polarpins::render::GdiplusSession gdiplus;
        if (!gdiplus.ok()) {
            std::printf("GDI+ did not start\n");
        } else if (const std::optional<FailingStart> start = AskedToFail()) {
            result = polarpins::test::FailInAWindow(start->log, start->disk);
        } else {
            polarpins::win::SetFailureReaction(FailTheTest);
            result = polarpins::test::RunAllTests(argc, argv);
        }
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return result;
}
