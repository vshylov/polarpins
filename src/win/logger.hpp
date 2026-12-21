// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

namespace polarpins::win {

// Writes a small diagnostic log next to the executable, on a thread of its own. Most lines are
// asked for on the thread of the photo windows, which share their input queue with Explorer:
// that thread must never wait for the disk, and a log is no reason to.
class Logger {
public:
    Logger();
    // For tests, which have no program file of their own to write beside.
    explicit Logger(const std::filesystem::path& file);
    // Writes what is left, however long the disk takes, and ends the thread.
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    // On any thread: an exception that ends the program is written from the thread that it
    // has come to the end of. The line gets its time here and waits for the thread of the log,
    // so this returns at once.
    void Write(const std::string& message);

    // Waits until every line asked for so far is in the file, but no longer than this, since
    // a disk may never answer. False if a line is still waiting then. For a program that ends
    // without the destructor: after an exception, or when Windows shuts down.
    bool Flush(std::chrono::milliseconds patience);

private:
    void ThreadMain(const std::filesystem::path& path);

    std::mutex mutex_;
    std::condition_variable wake_;  // there are lines, or the log ends
    std::condition_variable idle_;  // nothing waits, and nothing is being written
    // The three below are guarded by the mutex.
    std::string waiting_;  // whole lines, in the order they were asked for
    bool writing_ = false;
    bool stopping_ = false;
    std::thread thread_;
};

}  // namespace polarpins::win
