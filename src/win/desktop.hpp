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

std::vector<core::MonitorBounds> EnumerateMonitors();
std::vector<core::ScreenRect> EnumerateWorkAreas();

// The monitor containing the point, or the nearest one.
core::MonitorBounds MonitorBoundsAt(double x, double y);

// The monitor that Windows calls the main display: the one with the taskbar's
// clock, where a new program opens.
core::MonitorBounds PrimaryMonitor();

}  // namespace polarpins::win
