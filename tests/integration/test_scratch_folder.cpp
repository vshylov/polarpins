// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <atomic>
#include <filesystem>
#include <string>
#include <system_error>
#include <thread>

#include "scratch_folder.hpp"
#include "test_framework.hpp"

using namespace polarpins;

namespace {

// Has this program take another folder for %TEMP% while it lives.
class OtherTempFolder {
public:
    explicit OtherTempFolder(const std::filesystem::path& folder) {
        wchar_t before[MAX_PATH + 1]{};
        GetEnvironmentVariableW(L"TMP", before, MAX_PATH + 1);
        before_ = before;
        SetEnvironmentVariableW(L"TMP", folder.c_str());
    }
    ~OtherTempFolder() {
        SetEnvironmentVariableW(L"TMP", before_.empty() ? nullptr : before_.c_str());
    }
    OtherTempFolder(const OtherTempFolder&) = delete;
    OtherTempFolder& operator=(const OtherTempFolder&) = delete;

private:
    std::wstring before_;
};

}  // namespace

// The smoke tests run beside these. Each test of both removes the folder that they share when it
// ends, if nothing else is in it. Where a run that was stopped has left something there, that never
// happens, so this test has a %TEMP% of its own.
TEST(ScratchFolderIsThereThoughAnotherRunRemovesTheSharedOne) {
    const test::ScratchFolder temp;
    const OtherTempFolder other(temp.path());
    std::filesystem::path shared;
    {
        const test::ScratchFolder folder;
        shared = folder.path().parent_path();
    }
    REQUIRE(shared.parent_path() == temp.path());

    std::atomic<bool> done = false;
    std::thread otherRun([&] {
        // A folder for each of its tests, as ScratchFolder makes and removes it.
        const std::filesystem::path its = shared / L"of another run";
        std::error_code error;
        while (!done) {
            std::filesystem::create_directories(its, error);
            std::filesystem::remove_all(its, error);
            std::filesystem::remove(shared, error);
        }
    });
    int missing = 0;
    for (int i = 0; i < 200; ++i) {
        const test::ScratchFolder folder;
        std::error_code error;
        missing += std::filesystem::is_directory(folder.path(), error) ? 0 : 1;
    }
    done = true;
    otherRun.join();
    CHECK_EQ(missing, 0);
}
