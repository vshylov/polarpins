// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/wheel_grab.hpp"

#include <windowsx.h>

namespace polarpins::win {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.WheelGrab";
// The mouse goes through a window that is fully transparent.
constexpr BYTE kLeastAlpha = 1;
// A window without the focus is not told that a key is released.
constexpr UINT_PTR kWatchTimer = 1;
constexpr UINT kWatchIntervalMs = 100;

bool IsKeyHeld(int key) {
    return GetAsyncKeyState(key) < 0;
}

POINT PointerPosition() {
    POINT point{};
    GetCursorPos(&point);
    return point;
}

}  // namespace

WheelGrab::WheelGrab() : WheelGrab({&IsKeyHeld, &PointerPosition}) {}

void WheelGrab::Take(HWND window, int key, POINT center, int reach) {
    if (!input_.isKeyHeld(key) || (!active() && !Create())) {
        Release();
        return;
    }
    window_ = window;
    key_ = key;
    SetWindowPos(hwnd(), HWND_TOPMOST, center.x - reach, center.y - reach, 2 * reach + 1,
                 2 * reach + 1, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

bool WheelGrab::Create() {
    return RegisterWindowClass(kClassName, 0, LoadCursorW(nullptr, IDC_ARROW)) &&
           CreateNative(kClassName,
                        WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST,
                        WS_POPUP, nullptr) &&
           SetLayeredWindowAttributes(hwnd(), 0, kLeastAlpha, LWA_ALPHA) &&
           SetTimer(hwnd(), kWatchTimer, kWatchIntervalMs, nullptr) != 0;
}

bool WheelGrab::IsNeeded() const {
    RECT bounds{};
    return input_.isKeyHeld(key_) && GetWindowRect(hwnd(), &bounds) &&
           PtInRect(&bounds, input_.pointer());
}

LRESULT WheelGrab::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_MOUSEWHEEL:
            // The position is on the screen, so it suits any window. Posted,
            // because the other window may end this one.
            PostMessageW(window_, message, wParam, lParam);
            return 0;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
            PassPress(message, wParam, lParam);
            return 0;
        case WM_TIMER:
            if (!IsNeeded()) {
                Release();
            }
            return 0;
        default:
            return Window::OnMessage(message, wParam, lParam);
    }
}

// A press is meant for what is under this window, most likely a photo. Only
// the windows of this thread can be given one that another window has got.
void WheelGrab::PassPress(UINT message, WPARAM wParam, LPARAM lParam) {
    POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    ClientToScreen(hwnd(), &point);
    Release();
    const HWND below = WindowFromPoint(point);
    if (below && GetWindowThreadProcessId(below, nullptr) == GetCurrentThreadId()) {
        ScreenToClient(below, &point);
        PostMessageW(below, message, wParam, MAKELPARAM(point.x, point.y));
    }
}

}  // namespace polarpins::win
