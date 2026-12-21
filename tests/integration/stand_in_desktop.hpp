// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <condition_variable>
#include <mutex>
#include <thread>

namespace polarpins::test {

// The windows of Explorer that the program looks for on a desktop (win::FindDesktopRoot): the
// view with the icons, SHELLDLL_DefView, inside a top-level WorkerW. A hidden desktop has no
// Explorer, so the program finds none there, and its photos get no windows. While this is
// there, the desktop of the thread that made it has such a pair, and the program takes its
// top-level window for the owner of the photos.
//
// As those of Explorer, the windows belong to another thread than the photos, one that answers
// its messages all the time. When they go, the windows that they owned stay without an owner
// and are told nothing, as when Explorer ends.
//
// It is not Explorer. A test with it shows what the program does with its own windows, and
// not that they stay when Win+D shows the desktop, or that they lie under the windows of
// other programs. A person has to see that.
class StandInDesktop {
public:
    StandInDesktop() { Return(); }
    ~StandInDesktop() { Leave(); }
    StandInDesktop(const StandInDesktop&) = delete;
    StandInDesktop& operator=(const StandInDesktop&) = delete;

    // The top-level window, or nothing while there is none.
    HWND root() const { return root_; }

    // As when Explorer ends.
    void Leave() {
        if (!thread_.joinable()) {
            return;
        }
        const HANDLE thread = thread_.native_handle();
        PostThreadMessageW(GetThreadId(thread), WM_QUIT, 0, 0);
        // Windows may ask the windows of this thread something while those of the other go.
        while (MsgWaitForMultipleObjects(1, &thread, FALSE, INFINITE, QS_SENDMESSAGE) !=
               WAIT_OBJECT_0) {
            MSG message{};
            PeekMessageW(&message, nullptr, 0, 0, PM_NOREMOVE);  // answers what was sent
        }
        thread_.join();
        root_ = nullptr;
    }

    // As when Explorer has started again: the desktop has another window now.
    void Return() {
        Leave();
        made_ = false;
        const HDESK desktop = GetThreadDesktop(GetCurrentThreadId());
        thread_ = std::thread([this, desktop] { Serve(desktop); });
        std::unique_lock lock(mutex_);
        ready_.wait(lock, [this] { return made_; });
    }

private:
    void Serve(HDESK desktop) {
        HWND root = nullptr;
        if (SetThreadDesktop(desktop)) {
            const HINSTANCE instance = GetModuleHandleW(nullptr);
            for (const wchar_t* name : {L"WorkerW", L"SHELLDLL_DefView"}) {
                WNDCLASSW windowClass{};
                windowClass.lpfnWndProc = DefWindowProcW;
                windowClass.hInstance = instance;
                windowClass.lpszClassName = name;
                RegisterClassW(&windowClass);  // the test program has it from the second time on
            }
            root = CreateWindowExW(WS_EX_TOOLWINDOW, L"WorkerW", L"", WS_POPUP, 0, 0, 10, 10,
                                   nullptr, nullptr, instance, nullptr);
            if (root) {
                CreateWindowExW(0, L"SHELLDLL_DefView", L"", WS_CHILD, 0, 0, 10, 10, root, nullptr,
                                instance, nullptr);
            }
        }
        // Before the first message is asked for, so that the thread has a queue for WM_QUIT.
        MSG message{};
        PeekMessageW(&message, nullptr, 0, 0, PM_NOREMOVE);
        {
            const std::lock_guard lock(mutex_);
            root_ = root;
            made_ = true;
        }
        ready_.notify_one();
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            DispatchMessageW(&message);
        }
        if (root) {
            DestroyWindow(root);
        }
    }

    std::mutex mutex_;
    std::condition_variable ready_;
    bool made_ = false;  // the thread has made its windows, or could not
    HWND root_ = nullptr;
    std::thread thread_;
};

}  // namespace polarpins::test
