// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

namespace polarpins::win {

// One piece of work on a thread of its own, for what takes too long for the
// UI thread. The window gets the message when the work has got further and
// when it is done.
class BackgroundTask {
public:
    using Work = std::function<void(BackgroundTask& task)>;

    struct Progress {
        int done = 0;
        int total = 0;  // 0 until the work knows it
    };

    BackgroundTask(HWND notifyWindow, UINT notifyMessage, Work work);
    // Cancels the work and waits for its end.
    ~BackgroundTask();
    BackgroundTask(const BackgroundTask&) = delete;
    BackgroundTask& operator=(const BackgroundTask&) = delete;

    // Asks the work to stop. It may still go on to its end.
    void Cancel() { canceled_ = true; }
    // Asks the work to stop and waits for its end.
    void Stop();

    // For the work itself.
    bool canceled() const { return canceled_; }
    void Report(int done, int total);

    // For the window. Call TakeProgress for every message: until then no
    // further progress is announced, so a quick task cannot flood the window.
    Progress TakeProgress();
    bool finished() const { return finished_; }
    // What the work threw, which ended it, or nothing. Whatever the work was to give, it has
    // not given. Ask only once the work is finished.
    const std::string& failure() const { return failure_; }

private:
    void Run(const Work& work) noexcept;

    HWND notifyWindow_;
    UINT notifyMessage_;
    std::atomic<bool> canceled_{false};
    std::string failure_;  // written by the work's thread before finished_, read after it
    std::atomic<bool> finished_{false};
    std::mutex mutex_;
    Progress progress_;       // guarded by the mutex
    bool announced_ = false;  // so is this
    std::thread thread_;
};

}  // namespace polarpins::win
