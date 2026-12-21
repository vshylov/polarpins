// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/background_task.hpp"

#include <utility>

#include "win/failure.hpp"

namespace polarpins::win {

BackgroundTask::BackgroundTask(HWND notifyWindow, UINT notifyMessage, Work work)
    : notifyWindow_(notifyWindow), notifyMessage_(notifyMessage) {
    // The thread starts last, when everything it uses is there. What the work throws ends the
    // work, and whoever started it asks for that.
    thread_ = StartThread([this, work = std::move(work)] { Run(work); });
}

void BackgroundTask::Run(const Work& work) noexcept {
    try {
        work(*this);
    } catch (...) {
        // Never empty, so that it tells of a failure.
        failure_ = DescribeException();
    }
    finished_ = true;
    PostMessageW(notifyWindow_, notifyMessage_, 0, 0);
}

BackgroundTask::~BackgroundTask() {
    Stop();
}

void BackgroundTask::Stop() {
    Cancel();
    if (thread_.joinable()) {
        thread_.join();
    }
}

void BackgroundTask::Report(int done, int total) {
    bool announce = false;
    {
        const std::lock_guard lock(mutex_);
        progress_ = {done, total};
        announce = !std::exchange(announced_, true);
    }
    if (announce) {
        PostMessageW(notifyWindow_, notifyMessage_, 0, 0);
    }
}

BackgroundTask::Progress BackgroundTask::TakeProgress() {
    const std::lock_guard lock(mutex_);
    announced_ = false;
    return progress_;
}

}  // namespace polarpins::win
