// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <functional>
#include <utility>

namespace polarpins::test {

// Runs a task from inside a wait that the thread begins after this is made, such as that of a
// window which returns only with its answer. A timer of the thread runs it once, from the
// message loop of that wait, when the loop has nothing else to do. Windows calls the task: a
// REQUIRE that fails in it could not get out, so it has only CHECKs. Only one at a time.
class DuringTheWait {
public:
    explicit DuringTheWait(std::function<void()> task) {
        task_ = std::move(task);
        ran_ = false;
        timer_ = SetTimer(nullptr, 0, USER_TIMER_MINIMUM, &Run);
    }
    ~DuringTheWait() {
        KillTimer(nullptr, timer_);
        task_ = nullptr;
    }
    DuringTheWait(const DuringTheWait&) = delete;
    DuringTheWait& operator=(const DuringTheWait&) = delete;

    // False if nothing has waited: the task is still to run.
    bool ran() const { return ran_; }

private:
    static void CALLBACK Run(HWND, UINT, UINT_PTR timer, DWORD) {
        KillTimer(nullptr, timer);
        ran_ = true;
        if (const std::function<void()> task = std::exchange(task_, nullptr)) {
            task();
        }
    }

    static inline std::function<void()> task_;
    static inline bool ran_ = false;
    UINT_PTR timer_ = 0;
};

}  // namespace polarpins::test
