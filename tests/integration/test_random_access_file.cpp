// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/random_access_file.hpp"

using namespace polarpins;
using test::ReadBytes;
using test::ScratchFolder;
using test::WriteBytes;

TEST(RandomAccessFileReadsAnywhere) {
    const ScratchFolder folder;
    WriteBytes(folder / L"file", "0123456789");
    win::RandomAccessFile file;
    CHECK(file.Open(folder / L"file"));
    CHECK(file.size() == 10);
    std::vector<std::uint8_t> bytes(3);
    CHECK(file.Read(7, bytes));
    CHECK((bytes == std::vector<std::uint8_t>{'7', '8', '9'}));
    CHECK(file.Read(0, bytes));
    CHECK((bytes == std::vector<std::uint8_t>{'0', '1', '2'}));
    // All of the bytes, or it is a failure.
    CHECK(!file.Read(8, bytes));
    CHECK(file.error() == ERROR_HANDLE_EOF);
    CHECK(!file.Read(100, bytes));
    CHECK(file.Read(100, {}));
}

TEST(RandomAccessFileWritesAnywhere) {
    const ScratchFolder folder;
    WriteBytes(folder / L"file", "an old and longer file");
    {
        win::RandomAccessFile file;
        CHECK(file.Create(folder / L"file"));
        CHECK(file.size() == 0);
        const std::vector<std::uint8_t> bytes{'a', 'b', 'c', 'd'};
        CHECK(file.Write(0, bytes));
        CHECK(file.Write(2, bytes));
        CHECK(file.SetSize(5));
        CHECK(file.Flush());
        CHECK(file.size() == 5);
    }
    CHECK(ReadBytes(folder / L"file") == "ababc");
}

TEST(RandomAccessFileKeepsWritersOut) {
    const ScratchFolder folder;
    WriteBytes(folder / L"file", "data");
    win::RandomAccessFile first;
    win::RandomAccessFile second;
    CHECK(first.Open(folder / L"file"));
    CHECK(second.Open(folder / L"file"));  // others may read it too
    CHECK(!second.Create(folder / L"file"));
    CHECK(second.error() == ERROR_SHARING_VIOLATION);
    CHECK(second.size() == 0);
    first.Close();
    CHECK(second.Create(folder / L"file"));
}

TEST(RandomAccessFileReportsWhatIsWrong) {
    const ScratchFolder folder;
    win::RandomAccessFile file;
    CHECK(!file.Open(folder / L"missing"));
    CHECK(file.error() == ERROR_FILE_NOT_FOUND);
    CHECK(!file.Create(folder / L"missing" / L"file"));
    CHECK(file.error() == ERROR_PATH_NOT_FOUND);
    CHECK(file.size() == 0);
}

TEST(RandomAccessFileKnowsWhenItWasChanged) {
    const ScratchFolder folder;
    WriteBytes(folder / L"file", "data");
    win::RandomAccessFile file;
    CHECK(file.ModifiedAt().date == core::ZipTime{}.date);  // none is open
    CHECK(file.Open(folder / L"file"));
    SYSTEMTIME now{};
    GetLocalTime(&now);
    // Years from 1980, months and days, as MS-DOS counts them.
    const int today = (now.wYear - 1980) << 9 | now.wMonth << 5 | now.wDay;
    CHECK(file.ModifiedAt().date == today || win::ZipTimeNow().date != today);
    CHECK(win::ZipTimeNow().date >= today);
}
