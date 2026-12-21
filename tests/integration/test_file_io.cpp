// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <filesystem>
#include <string>

#include "disk_calls.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/file_io.hpp"

using namespace polarpins;
using test::ScratchFolder;

// clang-format off: a text in two parts stays in one line. The first part ends its last code.
TEST(TextIsDecodedBySignature) {
    CHECK(win::DecodeText(std::string("\xFF\xFE" "A\0\x16\x04", 6)) == L"AЖ");
    CHECK(win::DecodeText("\xEF\xBB\xBF" "A\xD0\x96") == L"AЖ");
    CHECK(win::DecodeText("Plain [Main]") == L"Plain [Main]");
    CHECK(win::DecodeText("").empty());
    CHECK(win::DecodeText("\xEF\xBB\xBF").empty());
}

TEST(DecodingIgnoresAHalfCharacter) {
    CHECK(win::DecodeText(std::string("\xFF\xFE" "A\0B", 5)) == L"A");
}
// clang-format on

TEST(TextFileIsWrittenAsUtf16WithSignature) {
    const ScratchFolder folder;
    const auto path = folder / L"options.ini";
    CHECK(win::WriteTextFileAtomic(path, L"[Main]\r\nName=Рус"));
    const std::string bytes = test::ReadBytes(path);
    CHECK(bytes.size() == 2 + 2 * 16);
    CHECK(bytes.starts_with(std::string_view("\xFF\xFE[\0M\0", 6)));
    CHECK(bytes == win::EncodeText(L"[Main]\r\nName=Рус"));
    CHECK(win::ReadTextFile(path) == L"[Main]\r\nName=Рус");
    CHECK(!std::filesystem::exists(folder / L"options.ini.tmp"));
}

TEST(TextFileIsReplacedWhole) {
    const ScratchFolder folder;
    const auto path = folder / L"photos.ini";
    CHECK(win::WriteTextFileAtomic(path, L"a much longer first version"));
    CHECK(win::WriteTextFileAtomic(path, L"short"));
    CHECK(win::ReadTextFile(path) == L"short");
    CHECK(win::WriteTextFileAtomic(path, L""));
    CHECK(win::ReadTextFile(path) == L"");
}

TEST(WritingIntoAMissingFolderLeavesNothing) {
    const ScratchFolder folder;
    CHECK(!win::WriteTextFileAtomic(folder / L"missing" / L"options.ini", L"x"));
    CHECK(GetLastError() == ERROR_PATH_NOT_FOUND);
    CHECK(std::filesystem::is_empty(folder.path()));
}

TEST(ReadOnlyFileIsNotReplaced) {
    const ScratchFolder folder;
    const auto path = folder / L"options.ini";
    CHECK(win::WriteTextFileAtomic(path, L"old"));
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_READONLY);
    CHECK(!win::WriteTextFileAtomic(path, L"new"));
    CHECK(GetLastError() == ERROR_ACCESS_DENIED);  // of the write, not of the clean-up
    CHECK(win::ReadTextFile(path) == L"old");
    CHECK(!std::filesystem::exists(folder / L"options.ini.tmp"));
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
}

// The lists of the profile have always been written so. The test is here to see that
// test::DiskCalls notes what there is to note.
TEST(TextFileIsOnDiskBeforeItGetsItsName) {
    const ScratchFolder folder;
    const auto path = folder / L"photos.ini";
    const test::DiskCalls calls;
    CHECK(win::WriteTextFileAtomic(path, L"first"));
    CHECK(calls.WasOnDiskBeforeItsName(path) && calls.WasFlushed(path));
    CHECK(win::WriteTextFileAtomic(path, L"second"));
    CHECK(calls.WasOnDiskBeforeItsName(path));

    // A file that is only written, or only moved, was not.
    test::WriteBytes(folder / L"written.bin", "bytes");
    CHECK(!calls.WasFlushed(folder / L"written.bin"));
    CHECK(!calls.WasOnDiskBeforeItsName(folder / L"written.bin"));
    CHECK(MoveFileExW((folder / L"written.bin").c_str(), (folder / L"moved.bin").c_str(),
                      MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH));
    CHECK(!calls.WasOnDiskBeforeItsName(folder / L"moved.bin"));
    CHECK(!calls.WasOnDiskBeforeItsName(folder / L"missing.bin"));
}

TEST(FileIsMovedOnceItIsOnDisk) {
    const ScratchFolder folder;
    const auto from = folder / L"00001.jpg.tmp";
    const auto to = folder / L"00001.jpg";
    const test::DiskCalls calls;
    test::WriteBytes(from, "a new picture");
    CHECK(win::MoveFileOnceOnDisk(from, to));
    CHECK(test::ReadBytes(to) == "a new picture" && !std::filesystem::exists(from));
    CHECK(calls.WasOnDiskBeforeItsName(to));

    // In place of the file that has the name.
    test::WriteBytes(from, "a newer one");
    CHECK(win::MoveFileOnceOnDisk(from, to));
    CHECK(test::ReadBytes(to) == "a newer one" && !std::filesystem::exists(from));
    CHECK(calls.WasOnDiskBeforeItsName(to));
}

TEST(FileOpenInAnotherProgramIsStillMovedOnceItIsOnDisk) {
    // A virus scanner, or a program that only asks for the size, has a new file open for a
    // moment. Those that let others move the file let them write to it as well.
    const ScratchFolder folder;
    const auto from = folder / L"00001.jpg.tmp";
    const auto to = folder / L"00001.jpg";
    test::WriteBytes(from, "a new picture");
    const HANDLE other = CreateFileW(from.c_str(), GENERIC_READ,
                                     FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                     nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(other != INVALID_HANDLE_VALUE);
    CHECK(win::MoveFileOnceOnDisk(from, to));
    CloseHandle(other);
    CHECK(test::ReadBytes(to) == "a new picture" && !std::filesystem::exists(from));
}

TEST(FileThatCannotBeMovedOnceOnDiskStaysAndSoDoesTheOldOne) {
    const ScratchFolder folder;
    const auto from = folder / L"00001.jpg.tmp";
    const auto to = folder / L"00001.jpg";
    test::WriteBytes(to, "the old picture");

    CHECK(!win::MoveFileOnceOnDisk(from, to));  // nothing to move
    CHECK(GetLastError() == ERROR_FILE_NOT_FOUND);
    CHECK(test::ReadBytes(to) == "the old picture");

    // Another program holds the old file open without sharing it.
    test::WriteBytes(from, "a new picture");
    const HANDLE lock = CreateFileW(to.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    CHECK(!win::MoveFileOnceOnDisk(from, to));
    CHECK(GetLastError() == ERROR_ACCESS_DENIED || GetLastError() == ERROR_SHARING_VIOLATION);
    CloseHandle(lock);
    CHECK(test::ReadBytes(to) == "the old picture");
    CHECK(test::ReadBytes(from) == "a new picture");

    // A file that cannot be written to cannot be waited for, and is not moved without that.
    SetFileAttributesW(from.c_str(), FILE_ATTRIBUTE_READONLY);
    CHECK(!win::MoveFileOnceOnDisk(from, to));
    CHECK(GetLastError() == ERROR_ACCESS_DENIED);
    SetFileAttributesW(from.c_str(), FILE_ATTRIBUTE_NORMAL);
    CHECK(test::ReadBytes(to) == "the old picture");
    CHECK(test::ReadBytes(from) == "a new picture");
}

TEST(HugeTextFileIsNotRead) {
    // Larger than any profile could be: such a file is not a profile.
    const ScratchFolder folder;
    const auto path = folder / L"photos.ini";
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(file != INVALID_HANDLE_VALUE);
    LARGE_INTEGER size{};
    size.QuadPart = 64LL * 1024 * 1024 + 1;
    CHECK(SetFilePointerEx(file, size, nullptr, FILE_BEGIN) && SetEndOfFile(file));
    CloseHandle(file);
    CHECK(!win::ReadTextFile(path).has_value());
    CHECK(win::OpenTextFile(path).error == ERROR_FILE_TOO_LARGE);
}

TEST(ReadingAMissingFileGivesNothing) {
    const ScratchFolder folder;
    CHECK(!win::ReadTextFile(folder / L"missing.ini").has_value());
    CHECK(!win::ReadTextFile(folder.path()).has_value());  // a folder
}

TEST(MissingFileIsToldFromOneThatCannotBeRead) {
    const ScratchFolder folder;
    CHECK(win::OpenTextFile(folder / L"missing.ini").missing());
    CHECK(win::OpenTextFile(folder / L"missing" / L"options.ini").missing());
    CHECK(!win::OpenTextFile(folder.path()).missing());

    const auto path = folder / L"photos.ini";
    CHECK(win::WriteTextFileAtomic(path, L"text"));
    const HANDLE other = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                     FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(other != INVALID_HANDLE_VALUE);
    const win::TextFile locked = win::OpenTextFile(path);
    CHECK(!locked.text && !locked.missing() && locked.error == ERROR_SHARING_VIOLATION);
    CloseHandle(other);
    const win::TextFile file = win::OpenTextFile(path);
    CHECK(file.text == L"text" && file.error == ERROR_SUCCESS && !file.missing());
}

TEST(OldProfilesAreReadAsUtf8OrAnsi) {
    const ScratchFolder folder;
    test::WriteBytes(folder / L"utf8.ini", "\xEF\xBB\xBF[Main]\r\nName=\xD0\xA0");
    CHECK(win::ReadTextFile(folder / L"utf8.ini") == L"[Main]\r\nName=Р");
    test::WriteBytes(folder / L"ansi.ini", "[00001]\r\nSideLength=250");
    CHECK(win::ReadTextFile(folder / L"ansi.ini") == L"[00001]\r\nSideLength=250");
    test::WriteBytes(folder / L"empty.ini", "");
    CHECK(win::ReadTextFile(folder / L"empty.ini") == L"");
}

TEST(FileOpenForWritingCanBeRead) {
    // Another program, such as a backup tool or an editor, may hold the file open.
    const ScratchFolder folder;
    const auto path = folder / L"open.ini";
    CHECK(win::WriteTextFileAtomic(path, L"text"));
    const HANDLE other = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(other != INVALID_HANDLE_VALUE);
    CHECK(win::ReadTextFile(path) == L"text");
    CloseHandle(other);
}

TEST(ProfileFolderIsInAppData) {
    // Named as the program file is, without a space that --profile= would need quotes for.
    const auto roaming = win::DefaultProfileDirectory();
    CHECK(roaming.is_absolute() && roaming.filename() == L"PolarPins");
}
