// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "disk_calls.hpp"

#include <windows.h>

#include <chrono>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

#include "import_table.hpp"
#include "test_framework.hpp"

namespace {

// A file keeps this number when it gets another name.
struct FileNumber {
    ULONGLONG volume = 0;
    FILE_ID_128 file{};

    bool operator==(const FileNumber& other) const {
        return volume == other.volume && std::memcmp(&file, &other.file, sizeof(file)) == 0;
    }
};

struct Call {
    enum class Kind { Flush, Move };

    Kind kind = Kind::Flush;
    FileNumber file;
    bool writtenThrough = false;  // of a move
};

using FlushFunction = BOOL(WINAPI*)(HANDLE);
using MoveFunction = BOOL(WINAPI*)(LPCWSTR, LPCWSTR, DWORD);

std::mutex g_mutex;
std::vector<Call> g_calls;  // guarded by the mutex
FlushFunction g_flush = nullptr;
MoveFunction g_move = nullptr;

std::optional<FileNumber> NumberOf(HANDLE file) {
    FILE_ID_INFO info{};
    if (!GetFileInformationByHandleEx(file, FileIdInfo, &info, sizeof(info))) {
        return std::nullopt;  // not a file on a disk: a pipe, or the console
    }
    return FileNumber{info.VolumeSerialNumber, info.FileId};
}

std::optional<FileNumber> NumberOf(const std::filesystem::path& path) {
    const HANDLE file = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                    OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return std::nullopt;
    }
    const std::optional<FileNumber> number = NumberOf(file);
    CloseHandle(file);
    return number;
}

void Note(const Call& call) {
    const std::lock_guard lock(g_mutex);
    g_calls.push_back(call);
}

// Only what has worked is noted, and only then: a call that fails leaves its error to the
// code that made it.
BOOL WINAPI NotedFlush(HANDLE file) {
    const std::optional<FileNumber> number = NumberOf(file);
    const BOOL flushed = g_flush(file);
    if (flushed && number) {
        Note({Call::Kind::Flush, *number, false});
    }
    return flushed;
}

BOOL WINAPI NotedMove(LPCWSTR from, LPCWSTR to, DWORD flags) {
    const BOOL moved = g_move(from, to, flags);
    if (moved && to) {
        if (const std::optional<FileNumber> number = NumberOf(std::filesystem::path(to))) {
            Note({Call::Kind::Move, *number, (flags & MOVEFILE_WRITE_THROUGH) != 0});
        }
    }
    return moved;
}

using WriteFunction = BOOL(WINAPI*)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);

// What HeldWrites keeps for the function that stands in for WriteFile.
struct Held {
    std::mutex mutex;
    std::condition_variable changed;
    // Everything below is guarded by the mutex.
    std::filesystem::path file;
    DWORD owner = 0;  // the thread of the test
    bool holding = false;
    DWORD delay = 0;
    int waiting = 0;  // held now
    int byOwner = 0;
    int byOthers = 0;
};

Held g_held;
WriteFunction g_write = nullptr;

// The test program writes what it prints through here as well, and that is no file on a disk.
BOOL WINAPI HeldWrite(HANDLE file, LPCVOID bytes, DWORD count, LPDWORD written,
                      LPOVERLAPPED overlapped) {
    if (const std::optional<FileNumber> number = NumberOf(file)) {
        std::unique_lock lock(g_held.mutex);
        if (number == NumberOf(g_held.file)) {
            if (GetCurrentThreadId() == g_held.owner) {
                ++g_held.byOwner;
            } else {
                ++g_held.byOthers;
                ++g_held.waiting;
                g_held.changed.notify_all();
                g_held.changed.wait(lock, [] { return !g_held.holding; });
                // A slow disk holds what is written as well, only not for long.
                const DWORD delay = g_held.delay;
                lock.unlock();
                if (delay > 0) {
                    Sleep(delay);
                }
                lock.lock();
                --g_held.waiting;
            }
        }
    }
    return g_write(file, bytes, count, written, overlapped);
}

void PutBack() {
    if (g_flush) {
        polarpins::test::ExchangeImport("FlushFileBuffers", reinterpret_cast<void*>(g_flush));
    }
    if (g_move) {
        polarpins::test::ExchangeImport("MoveFileExW", reinterpret_cast<void*>(g_move));
    }
}

}  // namespace

namespace polarpins::test {

DiskCalls::DiskCalls() {
    {
        const std::lock_guard lock(g_mutex);
        g_calls.clear();
    }
    // Another thread may come by at any time, so each function of Windows is known before
    // the one that calls it is in place.
    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    g_flush = reinterpret_cast<FlushFunction>(GetProcAddress(kernel, "FlushFileBuffers"));
    g_move = reinterpret_cast<MoveFunction>(GetProcAddress(kernel, "MoveFileExW"));
    const bool known = g_flush && g_move;
    const bool placed = known &&
                        ExchangeImport("FlushFileBuffers", reinterpret_cast<void*>(&NotedFlush)) &&
                        ExchangeImport("MoveFileExW", reinterpret_cast<void*>(&NotedMove));
    if (!placed) {
        PutBack();
    }
    // Without them nothing is noted, and every check of the test would fail for a reason
    // that it could not tell.
    REQUIRE(placed);
}

DiskCalls::~DiskCalls() {
    PutBack();
}

bool DiskCalls::WasOnDiskBeforeItsName(const std::filesystem::path& path) const {
    const std::optional<FileNumber> number = NumberOf(path);
    if (!number) {
        return false;
    }
    const std::lock_guard lock(g_mutex);
    bool flushed = false;
    bool named = false;
    for (const Call& call : g_calls) {
        if (!(call.file == *number)) {
            continue;
        }
        if (call.kind == Call::Kind::Flush) {
            flushed = true;
        } else {
            // The last move counts: that is how the file came by the name that it has now.
            named = flushed && call.writtenThrough;
        }
    }
    return named;
}

bool DiskCalls::WasFlushed(const std::filesystem::path& path) const {
    const std::optional<FileNumber> number = NumberOf(path);
    if (!number) {
        return false;
    }
    const std::lock_guard lock(g_mutex);
    for (const Call& call : g_calls) {
        if (call.kind == Call::Kind::Flush && call.file == *number) {
            return true;
        }
    }
    return false;
}

HeldWrites::HeldWrites(std::filesystem::path file) {
    {
        const std::lock_guard lock(g_held.mutex);
        g_held.file = std::move(file);
        g_held.owner = GetCurrentThreadId();
        g_held.holding = false;
        g_held.delay = 0;
        g_held.waiting = 0;
        g_held.byOwner = 0;
        g_held.byOthers = 0;
    }
    g_write = reinterpret_cast<WriteFunction>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "WriteFile"));
    // Without it nothing is held, and a test would pass for a program that waits for the disk.
    REQUIRE(g_write && ExchangeImport("WriteFile", reinterpret_cast<void*>(&HeldWrite)));
}

HeldWrites::~HeldWrites() {
    {
        const std::lock_guard lock(g_held.mutex);
        g_held.holding = false;
        g_held.delay = 0;
        g_held.file.clear();
    }
    g_held.changed.notify_all();
    if (g_write) {
        ExchangeImport("WriteFile", reinterpret_cast<void*>(g_write));
    }
}

void HeldWrites::Hold() {
    const std::lock_guard lock(g_held.mutex);
    g_held.holding = true;
}

void HeldWrites::LetGo() {
    {
        const std::lock_guard lock(g_held.mutex);
        g_held.holding = false;
    }
    g_held.changed.notify_all();
}

void HeldWrites::Delay(unsigned milliseconds) {
    const std::lock_guard lock(g_held.mutex);
    g_held.delay = milliseconds;
}

bool HeldWrites::WaitForOne(unsigned milliseconds) const {
    std::unique_lock lock(g_held.mutex);
    return g_held.changed.wait_for(lock, std::chrono::milliseconds(milliseconds),
                                   [] { return g_held.waiting > 0; });
}

int HeldWrites::onItsThread() const {
    const std::lock_guard lock(g_held.mutex);
    return g_held.byOwner;
}

int HeldWrites::onOtherThreads() const {
    const std::lock_guard lock(g_held.mutex);
    return g_held.byOthers;
}

}  // namespace polarpins::test
