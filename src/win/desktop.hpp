// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <vector>

#include "core/placement.hpp"
#include "core/window_placement.hpp"

namespace polarpins::win {

// The top-level window that holds the desktop icons. Photo windows are owned
// by it: that keeps them visible on Win+D. On Windows 11 build 26300 a layered
// child of this window is not composited at all, so children are not an option.
// Returns nullptr while Explorer is not running.
HWND FindDesktopRoot();

// Posts a message to a window of this thread whenever FindDesktopRoot may have another answer
// though Explorer runs on: when the view with the icons has gone into another window. Explorer of
// Windows 10 moves it each time that Win+D shows the desktop, and back when a window is opened
// again, and raises the window that has it over all that the other one owns. What Windows tells of
// it comes with the messages of this thread, some milliseconds later. Only one at a time.
class DesktopWatch {
public:
    DesktopWatch() = default;
    ~DesktopWatch() { Stop(); }
    DesktopWatch(const DesktopWatch&) = delete;
    DesktopWatch& operator=(const DesktopWatch&) = delete;

    // False if Windows does not tell it.
    bool Start(HWND window, UINT message);
    void Stop();

private:
    static void CALLBACK OnEvent(HWINEVENTHOOK hook, DWORD event, HWND window, LONG object,
                                 LONG child, DWORD thread, DWORD time) noexcept;

    // Windows hands nothing of the program's own to OnEvent.
    static inline HWND window_ = nullptr;
    static inline UINT message_ = 0;
    HWINEVENTHOOK hook_ = nullptr;
};

std::vector<core::MonitorBounds> EnumerateMonitors();
std::vector<core::ScreenRect> EnumerateWorkAreas();

// The monitor containing the point, or the nearest one.
core::MonitorBounds MonitorBoundsAt(double x, double y);

// The monitor that Windows calls the main display: the one with the taskbar's
// clock, where a new program opens.
core::MonitorBounds PrimaryMonitor();

}  // namespace polarpins::win
