// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/logger.hpp"

#include <windows.h>

#include <filesystem>
#include <format>
#include <fstream>

#include "win/failure.hpp"
#include "win/file_io.hpp"

namespace polarpins::win {

// The whole path: a cut one would put the log beside the program's folder.
Logger::Logger() : Logger(ExecutablePath().replace_extension(L".log")) {}

Logger::Logger(const std::filesystem::path& file) {
    // The thread opens the file too, so that the one that makes the log does not wait for the
    // disk either. It starts last, when everything it uses is there.
    thread_ = StartThread([this, file] { ThreadMain(file); });
}

Logger::~Logger() {
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    wake_.notify_one();
    thread_.join();
}

void Logger::Write(const std::string& message) {
    // The time of what has happened, not of when the disk got to it.
    SYSTEMTIME time{};
    GetLocalTime(&time);
    const std::string line = std::format("{:02}:{:02}:{:02}.{:03} {}\n", time.wHour, time.wMinute,
                                         time.wSecond, time.wMilliseconds, message);
    {
        const std::lock_guard lock(mutex_);
        waiting_ += line;
    }
    wake_.notify_one();
}

bool Logger::Flush(std::chrono::milliseconds patience) {
    std::unique_lock lock(mutex_);
    return idle_.wait_for(lock, patience, [this] { return waiting_.empty() && !writing_; });
}

void Logger::ThreadMain(const std::filesystem::path& path) {
    // Stays closed if the folder of the program cannot be written to. The lines then go nowhere.
    std::ofstream file(path, std::ios::trunc);
    std::string lines;
    std::unique_lock lock(mutex_);
    while (true) {
        wake_.wait(lock, [this] { return !waiting_.empty() || stopping_; });
        if (waiting_.empty()) {
            return;  // the log ends, and has written everything
        }
        // Everything that has come by now goes to the file at once. Nobody waits for the mutex
        // while the disk is busy.
        lines.clear();
        lines.swap(waiting_);
        writing_ = true;
        lock.unlock();

        file << lines;
        file.flush();

        lock.lock();
        writing_ = false;
        idle_.notify_all();
    }
}

}  // namespace polarpins::win
