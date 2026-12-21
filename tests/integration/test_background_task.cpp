// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <atomic>
#include <memory>
#include <stdexcept>

#include "test_framework.hpp"
#include "win/background_task.hpp"

using namespace polarpins;
using win::BackgroundTask;

namespace {

constexpr UINT kTaskMessage = WM_APP + 9;
constexpr DWORD kWaitMs = 20000;

// A hidden window that the task reports to.
class TaskWindow {
public:
    TaskWindow()
        : window_(CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr,
                                  nullptr)) {}
    ~TaskWindow() { DestroyWindow(window_); }
    TaskWindow(const TaskWindow&) = delete;
    TaskWindow& operator=(const TaskWindow&) = delete;

    HWND get() const { return window_; }

    bool TakeMessage() {
        MSG message;
        return PeekMessageW(&message, window_, kTaskMessage, kTaskMessage, PM_REMOVE) != FALSE;
    }
    // False if there is no message for a long time.
    bool WaitForMessage() {
        const ULONGLONG deadline = GetTickCount64() + kWaitMs;
        while (!TakeMessage()) {
            if (GetTickCount64() > deadline) {
                return false;
            }
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_POSTMESSAGE);
        }
        return true;
    }

private:
    HWND window_;
};

class Event {
public:
    Event() : event_(CreateEventW(nullptr, TRUE, FALSE, nullptr)) {}
    ~Event() { CloseHandle(event_); }
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;

    void Set() { SetEvent(event_); }
    bool Wait() { return WaitForSingleObject(event_, kWaitMs) == WAIT_OBJECT_0; }

private:
    HANDLE event_;
};

}  // namespace

TEST(BackgroundTaskTellsWhenItIsDone) {
    TaskWindow window;
    const DWORD caller = GetCurrentThreadId();
    DWORD worker = caller;
    BackgroundTask task(window.get(), kTaskMessage,
                        [&worker](BackgroundTask&) { worker = GetCurrentThreadId(); });
    CHECK(window.WaitForMessage());
    CHECK(task.finished());
    CHECK(worker != caller);
    CHECK(task.TakeProgress().total == 0);
    CHECK(!window.TakeMessage());
}

// What the work throws ended the program. It ends the work, and the task says so.
TEST(BackgroundTaskThatThrowsIsDoneAndTellsWhatWasThrown) {
    TaskWindow window;
    BackgroundTask task(window.get(), kTaskMessage,
                        [](BackgroundTask&) { throw std::runtime_error("made up"); });
    CHECK(window.WaitForMessage());
    CHECK(task.finished());
    CHECK(task.failure().starts_with("made up ("));
    CHECK(!window.TakeMessage());

    BackgroundTask quiet(window.get(), kTaskMessage, [](BackgroundTask&) {});
    CHECK(window.WaitForMessage());
    quiet.Stop();
    CHECK(quiet.finished() && quiet.failure().empty());
    quiet.Stop();  // a second time is harmless
}

TEST(BackgroundTaskAnnouncesProgressOnceUntilItIsTaken) {
    TaskWindow window;
    Event reported;
    Event taken;
    BackgroundTask task(window.get(), kTaskMessage, [&](BackgroundTask& self) {
        for (int i = 0; i <= 100; ++i) {
            self.Report(i, 200);
        }
        reported.Set();
        taken.Wait();
        self.Report(150, 200);
    });
    CHECK(reported.Wait());
    CHECK(window.TakeMessage());
    CHECK(!window.TakeMessage());
    CHECK(!task.finished());
    const BackgroundTask::Progress progress = task.TakeProgress();
    CHECK(progress.done == 100 && progress.total == 200);

    taken.Set();
    CHECK(window.WaitForMessage());
    while (!task.finished()) {
        CHECK(window.WaitForMessage());
    }
    CHECK(task.TakeProgress().done == 150);
}

TEST(BackgroundTaskIsCanceledAndWaitedForWhenItGoes) {
    TaskWindow window;
    Event started;
    std::atomic<bool> ended = false;
    {
        BackgroundTask task(window.get(), kTaskMessage, [&](BackgroundTask& self) {
            started.Set();
            while (!self.canceled()) {
                Sleep(1);
            }
            Sleep(20);
            ended = true;
        });
        CHECK(started.Wait());
        CHECK(!task.canceled());
    }
    CHECK(ended);
}
