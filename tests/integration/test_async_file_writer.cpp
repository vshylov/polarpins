// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <chrono>
#include <filesystem>
#include <string>

#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "win/async_file_writer.hpp"
#include "win/file_io.hpp"

using namespace polarpins;
using namespace std::chrono_literals;
using test::ScratchFolder;

namespace {

constexpr UINT kTroubleMessage = WM_APP + 9;
// Fails at once and often, but reports nothing while a test runs.
constexpr win::WriterTiming kQuiet{10ms, 60000ms};

// A file that can be read but not replaced, as on a full disk.
class LockedFile {
public:
    explicit LockedFile(std::filesystem::path path) : path_(std::move(path)) {
        CHECK(win::WriteTextFileAtomic(path_, L"old"));
        CHECK(SetFileAttributesW(path_.c_str(), FILE_ATTRIBUTE_READONLY));
    }
    ~LockedFile() { Unlock(); }
    LockedFile(const LockedFile&) = delete;
    LockedFile& operator=(const LockedFile&) = delete;

    void Unlock() { SetFileAttributesW(path_.c_str(), FILE_ATTRIBUTE_NORMAL); }

private:
    std::filesystem::path path_;
};

// Waits until the writer has failed to write something.
bool WaitForFailure(const win::AsyncFileWriter& writer) {
    const ULONGLONG deadline = GetTickCount64() + 10000;
    while (!writer.failure()) {
        if (GetTickCount64() > deadline) {
            return false;
        }
        Sleep(5);
    }
    return true;
}

// How many of the messages are waiting for the window after this time.
int MessagesWithin(HWND window, DWORD milliseconds) {
    Sleep(milliseconds);
    int count = 0;
    MSG message;
    while (PeekMessageW(&message, window, kTroubleMessage, kTroubleMessage, PM_REMOVE)) {
        ++count;
    }
    return count;
}

// Whether one of the messages comes for the window within this time. The
// writer looks at how long a failure has lasted only between two attempts,
// and in Debug with coverage on a runner of CI one attempt took longer than
// the test once slept.
bool MessageArrives(HWND window, DWORD milliseconds = 10000) {
    const ULONGLONG deadline = GetTickCount64() + milliseconds;
    MSG message;
    while (!PeekMessageW(&message, window, kTroubleMessage, kTroubleMessage, PM_REMOVE)) {
        if (GetTickCount64() > deadline) {
            return false;
        }
        Sleep(5);
    }
    return true;
}

// Big enough that the writer is still busy with it while the test queues more.
std::wstring LongText() {
    return std::wstring(16 * 1024 * 1024, L'x');
}

}  // namespace

TEST(WriterPutsTextsOnDisk) {
    const ScratchFolder folder;
    win::AsyncFileWriter writer;
    writer.WriteText(folder / L"options.ini", L"[Program]");
    writer.WriteText(folder / L"photos.ini", L"[00001]");
    writer.Flush();
    CHECK(win::ReadTextFile(folder / L"options.ini") == L"[Program]");
    CHECK(win::ReadTextFile(folder / L"photos.ini") == L"[00001]");
}

TEST(WriterKeepsTheNewestText) {
    const ScratchFolder folder;
    win::AsyncFileWriter writer;
    writer.WriteText(folder / L"busy.ini", LongText());
    for (int i = 1; i <= 5; ++i) {
        writer.WriteText(folder / L"photos.ini", std::to_wstring(i));
    }
    writer.Flush();
    CHECK(win::ReadTextFile(folder / L"photos.ini") == L"5");
}

TEST(WriterRemovesFiles) {
    const ScratchFolder folder;
    CHECK(win::WriteTextFileAtomic(folder / L"00001.jpg", L"picture"));
    win::AsyncFileWriter writer;
    writer.Remove(folder / L"00001.jpg", folder / L"photos.ini");
    writer.Remove(folder / L"missing.jpg", folder / L"photos.ini");
    writer.Flush();
    CHECK(!std::filesystem::exists(folder / L"00001.jpg"));
}

TEST(WriterKeepsTheOrderOfWritesAndRemovals) {
    const ScratchFolder folder;
    win::AsyncFileWriter writer;
    writer.WriteText(folder / L"busy.ini", LongText());
    writer.WriteText(folder / L"a.ini", L"first");
    writer.Remove(folder / L"a.ini", {});
    writer.WriteText(folder / L"a.ini", L"second");
    writer.WriteText(folder / L"b.ini", L"kept");
    writer.Remove(folder / L"b.ini", {});
    CHECK(writer.Flush());
    CHECK(win::ReadTextFile(folder / L"a.ini") == L"second");
    CHECK(!std::filesystem::exists(folder / L"b.ini"));
}

TEST(RemovalDoesNotFollowAFailedWrite) {
    const ScratchFolder folder;
    const auto picture = folder / L"00001.jpg";
    CHECK(win::WriteTextFileAtomic(picture, L"picture"));
    const LockedFile list(folder / L"photos.ini");
    {
        win::AsyncFileWriter writer;
        writer.WriteText(folder / L"photos.ini", L"new");
        writer.Remove(picture, folder / L"photos.ini");
        CHECK(!writer.Flush(100ms));
        CHECK(std::filesystem::exists(picture));
        const auto failure = writer.failure();
        CHECK(failure && failure->path == folder / L"photos.ini");
        CHECK(failure && failure->error == ERROR_ACCESS_DENIED);
    }  // the writer gives up, and the removal with it
    CHECK(std::filesystem::exists(picture));
    CHECK(win::ReadTextFile(folder / L"photos.ini") == L"old");
    CHECK(!std::filesystem::exists(folder / L"photos.ini.tmp"));
}

TEST(FailedWriteIsTriedAgainAndThenTheRemovalFollows) {
    const ScratchFolder folder;
    const auto picture = folder / L"00001.jpg";
    CHECK(win::WriteTextFileAtomic(picture, L"picture"));
    LockedFile list(folder / L"photos.ini");
    win::AsyncFileWriter writer(kQuiet);
    writer.WriteText(folder / L"photos.ini", L"new");
    writer.Remove(picture, folder / L"photos.ini");
    CHECK(WaitForFailure(writer));
    Sleep(50);  // for more attempts
    CHECK(std::filesystem::exists(picture));

    list.Unlock();
    // It comes back to the text by itself: nothing else is queued.
    const ULONGLONG deadline = GetTickCount64() + 10000;
    while (std::filesystem::exists(picture) && GetTickCount64() < deadline) {
        Sleep(5);
    }
    CHECK(!std::filesystem::exists(picture));
    CHECK(win::ReadTextFile(folder / L"photos.ini") == L"new");
    CHECK(writer.Flush());
    CHECK(!writer.failure() && !writer.lastingFailure());
}

TEST(NewestTextIsWrittenAfterAFailure) {
    const ScratchFolder folder;
    LockedFile list(folder / L"photos.ini");
    win::AsyncFileWriter writer(kQuiet);
    writer.WriteText(folder / L"photos.ini", L"first");
    CHECK(WaitForFailure(writer));
    for (int i = 1; i <= 5; ++i) {
        writer.WriteText(folder / L"photos.ini", std::to_wstring(i));
        Sleep(5);  // some of them while the one before is being tried
    }
    list.Unlock();
    CHECK(writer.Flush());
    CHECK(win::ReadTextFile(folder / L"photos.ini") == L"5");
}

TEST(OnlyWhatDependsOnAFailedWriteWaits) {
    const ScratchFolder folder;
    for (const wchar_t* name : {L"1.jpg", L"2.jpg", L"3.jpg"}) {
        CHECK(win::WriteTextFileAtomic(folder / name, L"picture"));
    }
    LockedFile list(folder / L"photos.ini");
    win::AsyncFileWriter writer(kQuiet);
    writer.Remove(folder / L"1.jpg", folder / L"photos.ini");  // before the list changes
    writer.WriteText(folder / L"photos.ini", L"new");
    writer.Remove(folder / L"2.jpg", folder / L"photos.ini");
    writer.WriteText(folder / L"2.jpg", L"again");  // has to wait for the removal
    writer.WriteText(folder / L"options.ini", L"options");
    writer.Remove(folder / L"3.jpg", folder / L"options.ini");
    CHECK(!writer.Flush(100ms));
    CHECK(!std::filesystem::exists(folder / L"1.jpg"));
    CHECK(win::ReadTextFile(folder / L"2.jpg") == L"picture");
    CHECK(win::ReadTextFile(folder / L"options.ini") == L"options");
    CHECK(!std::filesystem::exists(folder / L"3.jpg"));

    list.Unlock();
    CHECK(writer.Flush());
    CHECK(win::ReadTextFile(folder / L"photos.ini") == L"new");
    CHECK(win::ReadTextFile(folder / L"2.jpg") == L"again");
}

// The list stays locked to the end, so a Flush that waited for the failure would never return:
// that it returns at all is the check. It waits for the long text however long writing it
// takes, so it has no time limit here. In the coverage job on a runner of CI it once took more
// than ten seconds.
TEST(FlushWaitsForSlowWorkButNotForAFailure) {
    const ScratchFolder folder;
    const LockedFile list(folder / L"photos.ini");
    win::AsyncFileWriter writer(kQuiet);
    writer.WriteText(folder / L"photos.ini", L"new");
    writer.WriteText(folder / L"busy.ini", LongText());
    CHECK(!writer.Flush(1ms));
    // Longer than its patience, but it does not fail.
    CHECK(win::ReadTextFile(folder / L"busy.ini").value_or(L"").size() == LongText().size());
}

TEST(OnlyAFailureThatLastsIsReported) {
    const ScratchFolder folder;
    const HWND window =
        CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    {
        LockedFile list(folder / L"photos.ini");
        win::AsyncFileWriter writer({10ms, 600ms});
        writer.SetNotification(window, kTroubleMessage);
        writer.WriteText(folder / L"photos.ini", L"short");
        CHECK(WaitForFailure(writer));
        CHECK(!writer.lastingFailure());
        list.Unlock();
        CHECK(writer.Flush());
        CHECK(MessagesWithin(window, 900) == 0);
    }
    {
        LockedFile list(folder / L"photos.ini");
        win::AsyncFileWriter writer({10ms, 200ms});
        writer.SetNotification(window, kTroubleMessage);
        writer.WriteText(folder / L"photos.ini", L"long");
        CHECK(MessageArrives(window));
        const auto failure = writer.lastingFailure();
        CHECK(failure && failure->path == folder / L"photos.ini");
        CHECK(failure && failure->error == ERROR_ACCESS_DENIED);
        // Once, however often it fails. It is tried every 200 ms now.
        CHECK(MessagesWithin(window, 700) == 0);
        CHECK(writer.lastingFailure().has_value());

        list.Unlock();
        CHECK(MessageArrives(window));  // the failure is over
        CHECK(!writer.lastingFailure() && !writer.failure());
        CHECK(win::ReadTextFile(folder / L"photos.ini") == L"long");
        CHECK(MessagesWithin(window, 300) == 0);
    }
    DestroyWindow(window);
}

TEST(WriterFinishesItsQueueWhenDestroyed) {
    const ScratchFolder folder;
    {
        win::AsyncFileWriter writer;
        writer.WriteText(folder / L"busy.ini", LongText());
        writer.WriteText(folder / L"options.ini", L"last words");
    }
    CHECK(win::ReadTextFile(folder / L"options.ini") == L"last words");
}

// Would hang if Flush waited for work that never comes.
TEST(FlushOfAnIdleWriterReturns) {
    win::AsyncFileWriter writer;
    writer.Flush();
    writer.Flush();
}
