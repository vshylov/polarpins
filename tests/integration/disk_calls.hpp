// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>

namespace polarpins::test {

// While one of these lives, it notes which files the code asks Windows to write to disk at
// once (FlushFileBuffers) and which it moves (MoveFileExW), in the order of the calls. No test
// can cut the power. What a test can see is that a file was on disk before it got the name
// under which the program keeps it. That goes for every thread, so a test has one of these at
// a time. It puts functions of its own into the import table of the test program, so what
// Windows does for itself, as in WIC or CopyFileW, is not seen here.
class DiskCalls {
public:
    DiskCalls();
    ~DiskCalls();
    DiskCalls(const DiskCalls&) = delete;
    DiskCalls& operator=(const DiskCalls&) = delete;

    // Whether the file that has this name now got it in a safe way: it was flushed, then
    // moved to the name, and the move did not return before the name was on disk too.
    bool WasOnDiskBeforeItsName(const std::filesystem::path& path) const;

    // Whether the file that has this name now was flushed at all, under any name.
    bool WasFlushed(const std::filesystem::path& path) const;
};

// While one of these lives, what the code writes to one file waits for as long as the test
// holds it, as it would for a disk that has stopped answering, or takes a while each time, as
// on a slow one. It stands in for WriteFile in the import table of the test program, through
// which the standard library writes too, so a test has one of these at a time. What comes on
// the thread that made this is never held, since nobody could let it go: it is only counted.
class HeldWrites {
public:
    // The file need not be there yet.
    explicit HeldWrites(std::filesystem::path file);
    // Lets go what waits.
    ~HeldWrites();
    HeldWrites(const HeldWrites&) = delete;
    HeldWrites& operator=(const HeldWrites&) = delete;

    // From now on, what is written to the file waits.
    void Hold();
    // What waits goes on, and what comes later does not wait.
    void LetGo();
    // From now on, each time the file is written to takes this much longer.
    void Delay(unsigned milliseconds);

    // Waits until something that another thread writes to the file is being held, or takes
    // its while.
    bool WaitForOne(unsigned milliseconds) const;
    // How many times the file was written to on the thread that made this, and on others.
    int onItsThread() const;
    int onOtherThreads() const;
};

}  // namespace polarpins::test
