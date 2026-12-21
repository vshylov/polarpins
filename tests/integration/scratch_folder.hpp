// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <filesystem>
#include <string>
#include <system_error>

namespace polarpins::test {

// An empty folder in %TEMP%, removed with everything in it when the test ends.
class ScratchFolder {
public:
    ScratchFolder() {
        static int counter = 0;
        wchar_t temp[MAX_PATH + 1]{};
        GetTempPathW(MAX_PATH + 1, temp);
        path_ = std::filesystem::path(temp) / L"PolarPinsTests" /
                (std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(++counter));
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        // Another test run may remove the shared folder just before this one gets its own in it.
        for (int attempt = 0; attempt < 100; ++attempt) {
            std::filesystem::create_directories(path_, error);
            if (std::filesystem::is_directory(path_, error)) {
                break;
            }
        }
    }
    ~ScratchFolder() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        // Fails while another test run still uses the shared folder, which is fine.
        std::filesystem::remove(path_.parent_path(), error);
    }
    ScratchFolder(const ScratchFolder&) = delete;
    ScratchFolder& operator=(const ScratchFolder&) = delete;

    const std::filesystem::path& path() const { return path_; }
    std::filesystem::path operator/(const std::filesystem::path& name) const {
        return path_ / name;
    }

private:
    std::filesystem::path path_;
};

}  // namespace polarpins::test
