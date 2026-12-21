// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/async_file_writer.hpp"

#include <algorithm>
#include <ranges>
#include <set>
#include <utility>

#include "win/failure.hpp"
#include "win/file_io.hpp"

namespace polarpins::win {

AsyncFileWriter::AsyncFileWriter(WriterTiming timing) : timing_(timing) {
    // The thread starts last, when everything it uses is there. Without it the profile is not
    // saved any more, so what is thrown there ends the program.
    thread_ = StartThread([this] { ThreadMain(); });
}

AsyncFileWriter::~AsyncFileWriter() {
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
        RetryNow();
    }
    wake_.notify_one();
    thread_.join();
}

void AsyncFileWriter::SetNotification(HWND window, UINT message) {
    const std::lock_guard lock(mutex_);
    notifyWindow_ = window;
    notifyMessage_ = message;
}

void AsyncFileWriter::WriteText(std::filesystem::path path, std::wstring text) {
    {
        const std::lock_guard lock(mutex_);
        // Only the last queued operation on the file may take the new text:
        // giving it to an earlier write would move it before a later removal.
        const auto last =
            std::find_if(operations_.rbegin(), operations_.rend(),
                         [&path](const auto& entry) { return entry.second.path == path; });
        if (last != operations_.rend() && last->second.text) {
            last->second.text = std::move(text);
        } else {
            Add({std::move(path), std::move(text)});
        }
    }
    wake_.notify_one();
}

void AsyncFileWriter::Remove(std::filesystem::path path, std::filesystem::path after) {
    {
        const std::lock_guard lock(mutex_);
        Add({std::move(path), std::nullopt, std::move(after)});
    }
    wake_.notify_one();
}

std::optional<WriteFailure> AsyncFileWriter::failure() const {
    const std::lock_guard lock(mutex_);
    return failure_;
}

std::optional<WriteFailure> AsyncFileWriter::lastingFailure() const {
    const std::lock_guard lock(mutex_);
    return reported_ ? failure_ : std::nullopt;
}

bool AsyncFileWriter::Flush(std::chrono::milliseconds patience) {
    std::unique_lock lock(mutex_);
    const auto done = [this] { return operations_.empty() && !busy_; };
    ++flushing_;
    RetryNow();
    wake_.notify_one();
    idle_.wait_for(lock, patience, done);
    // Work that does not fail is waited for, and so is an attempt under way.
    idle_.wait(lock, [this, &done] { return done() || waiting_; });
    --flushing_;
    return done();
}

// The functions below are called with the mutex held.
void AsyncFileWriter::Add(Operation&& operation) {
    operations_.try_emplace(nextOrder_++, std::move(operation));
    waiting_ = false;
}

void AsyncFileWriter::RetryNow() {
    for (Operation& operation : operations_ | std::views::values) {
        operation.tryAt = {};
    }
    waiting_ = false;
}

void AsyncFileWriter::Notify() const {
    if (notifyWindow_) {
        PostMessageW(notifyWindow_, notifyMessage_, 0, 0);
    }
}

// The first operation that need not wait for another one.
AsyncFileWriter::Operations::iterator AsyncFileWriter::NextOperation(Clock::time_point now) {
    std::set<std::filesystem::path> held;  // files with an earlier operation that has to wait
    for (auto it = operations_.begin(); it != operations_.end(); ++it) {
        const Operation& operation = it->second;
        if (operation.tryAt <= now && !held.contains(operation.path) &&
            !held.contains(operation.after)) {
            return it;
        }
        held.insert(operation.path);
    }
    return operations_.end();
}

void AsyncFileWriter::UpdateFailure(Clock::time_point now) {
    const bool failing =
        std::ranges::any_of(operations_, [](const auto& entry) { return entry.second.failed; });
    if (!failing) {
        failure_.reset();
        if (std::exchange(reported_, false)) {
            Notify();
        }
    } else if (!reported_ && now - failingSince_ >= timing_.report) {
        reported_ = true;
        Notify();
    }
}

void AsyncFileWriter::WaitForWork(std::unique_lock<std::mutex>& lock, Clock::time_point now) {
    waiting_ = true;
    idle_.notify_all();
    std::optional<Clock::time_point> until;
    if (failure_ && !reported_) {
        until = failingSince_ + timing_.report;
    }
    for (const Operation& operation : operations_ | std::views::values) {
        if (operation.tryAt > now) {
            until = until ? std::min(*until, operation.tryAt) : operation.tryAt;
        }
    }
    if (until) {
        wake_.wait_until(lock, *until);
    } else {
        wake_.wait(lock);
    }
    waiting_ = false;
}

void AsyncFileWriter::ThreadMain() {
    std::unique_lock lock(mutex_);
    while (true) {
        const Clock::time_point now = Clock::now();
        UpdateFailure(now);
        const auto next = NextOperation(now);
        if (next == operations_.end()) {
            if (stopping_) {
                return;  // everything has been done, or tried for the last time
            }
            WaitForWork(lock, now);
            continue;
        }
        Operations::node_type node = operations_.extract(next);
        Operation& operation = node.mapped();
        busy_ = true;
        lock.unlock();

        DWORD error = ERROR_SUCCESS;
        if (!operation.text) {
            DeleteFileW(operation.path.c_str());
        } else if (!WriteTextFileAtomic(operation.path, *operation.text)) {
            error = GetLastError();
            operation.failed = true;
        } else {
            operation.failed = false;
        }

        lock.lock();
        busy_ = false;
        if (operation.failed) {
            const Clock::time_point failedAt = Clock::now();
            if (!failure_) {
                failingSince_ = failedAt;
            }
            failure_ = WriteFailure{operation.path, error};
            const bool slowly = reported_ && flushing_ == 0;
            operation.tryAt = stopping_ ? Clock::time_point::max()
                                        : failedAt + (slowly ? timing_.report : timing_.retry);
            operations_.insert(std::move(node));
        }
    }
}

}  // namespace polarpins::win
