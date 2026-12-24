// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/desktop.hpp"

#include <shellscalingapi.h>

#include <cmath>
#include <cwchar>

namespace polarpins::win {
namespace {

constexpr wchar_t kDefViewClass[] = L"SHELLDLL_DefView";

BOOL CALLBACK FindDefViewInWorker(HWND window, LPARAM result) {
    wchar_t className[32]{};
    if (GetClassNameW(window, className, 32) && std::wcscmp(className, L"WorkerW") == 0) {
        if (HWND defView = FindWindowExW(window, nullptr, kDefViewClass, nullptr)) {
            *reinterpret_cast<HWND*>(result) = defView;
            return FALSE;
        }
    }
    return TRUE;
}

HWND FindDefView() {
    // Windows 11 24H2 and later keep the view directly inside Progman.
    if (HWND shell = GetShellWindow()) {
        if (HWND defView = FindWindowExW(shell, nullptr, kDefViewClass, nullptr)) {
            return defView;
        }
    }
    // Earlier versions may move it into a top-level WorkerW.
    HWND defView = nullptr;
    EnumWindows(FindDefViewInWorker, reinterpret_cast<LPARAM>(&defView));
    return defView;
}

core::MonitorBounds BoundsOf(HMONITOR monitor) {
    core::MonitorBounds bounds;
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info)) {
        return bounds;
    }
    // The name comes with the rest. The one of the monitor itself, which EnumDisplayDevices
    // gives, took 140 microseconds there, and a dragged photo asks on every move of the mouse.
    bounds.device = info.szDevice;
    bounds.x = info.rcMonitor.left;
    bounds.y = info.rcMonitor.top;
    bounds.width = info.rcMonitor.right - info.rcMonitor.left;
    bounds.height = info.rcMonitor.bottom - info.rcMonitor.top;

    UINT dpiX = USER_DEFAULT_SCREEN_DPI;
    UINT dpiY = USER_DEFAULT_SCREEN_DPI;
    if (SUCCEEDED(GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpiX, &dpiY))) {
        bounds.scale = static_cast<float>(dpiX) / USER_DEFAULT_SCREEN_DPI;
    }
    return bounds;
}

BOOL CALLBACK CollectMonitor(HMONITOR monitor, HDC, LPRECT, LPARAM result) {
    reinterpret_cast<std::vector<core::MonitorBounds>*>(result)->push_back(BoundsOf(monitor));
    return TRUE;
}

}  // namespace

HWND FindDesktopRoot() {
    const HWND defView = FindDefView();
    return defView ? GetAncestor(defView, GA_ROOT) : nullptr;
}

bool DesktopWatch::Start(HWND window, UINT message) {
    Stop();
    window_ = window;
    message_ = message;
    // Of all processes: Explorer may be another one tomorrow. A window seldom gets another parent.
    hook_ = SetWinEventHook(EVENT_OBJECT_PARENTCHANGE, EVENT_OBJECT_PARENTCHANGE, nullptr, &OnEvent,
                            0, 0, WINEVENT_OUTOFCONTEXT);
    return hook_ != nullptr;
}

void DesktopWatch::Stop() {
    if (hook_) {
        UnhookWinEvent(hook_);
        hook_ = nullptr;
    }
}

void CALLBACK DesktopWatch::OnEvent(HWINEVENTHOOK, DWORD, HWND window, LONG object, LONG, DWORD,
                                    DWORD) noexcept {
    wchar_t className[32]{};
    if (object == OBJID_WINDOW && GetClassNameW(window, className, 32) &&
        std::wcscmp(className, kDefViewClass) == 0) {
        PostMessageW(window_, message_, 0, 0);
    }
}

std::vector<core::MonitorBounds> EnumerateMonitors() {
    std::vector<core::MonitorBounds> monitors;
    EnumDisplayMonitors(nullptr, nullptr, CollectMonitor, reinterpret_cast<LPARAM>(&monitors));
    return monitors;
}

std::vector<core::ScreenRect> EnumerateWorkAreas() {
    std::vector<core::ScreenRect> areas;
    EnumDisplayMonitors(
        nullptr, nullptr,
        [](HMONITOR monitor, HDC, LPRECT, LPARAM result) -> BOOL {
            MONITORINFO info{sizeof(info)};
            if (GetMonitorInfoW(monitor, &info)) {
                reinterpret_cast<std::vector<core::ScreenRect>*>(result)->push_back(
                    {info.rcWork.left, info.rcWork.top, info.rcWork.right, info.rcWork.bottom});
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&areas));
    return areas;
}

core::MonitorBounds MonitorBoundsAt(double x, double y) {
    const POINT point{static_cast<LONG>(std::floor(x)), static_cast<LONG>(std::floor(y))};
    return BoundsOf(MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST));
}

core::MonitorBounds PrimaryMonitor() {
    // The origin of the screen is the corner of the primary monitor.
    return BoundsOf(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));
}

}  // namespace polarpins::win
