// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/dark_mode.hpp"

#include <dwmapi.h>
#include <uxtheme.h>

namespace polarpins::win {
namespace {

// Version 1903 of Windows 10. From it on, number 135 of uxtheme.dll takes a mode. In version
// 1809 it took a yes or a no, and before that the number belonged to something else.
constexpr DWORD kFirstBuildWithAppModes = 18362;
constexpr DWORD kFirstBuildOfWindows11 = 22000;

bool WindowsIsAtLeast(DWORD build) {
    OSVERSIONINFOEXW wanted{sizeof(wanted)};
    wanted.dwMajorVersion = 10;
    wanted.dwBuildNumber = build;
    DWORDLONG conditions = 0;
    VER_SET_CONDITION(conditions, VER_MAJORVERSION, VER_GREATER_EQUAL);
    VER_SET_CONDITION(conditions, VER_BUILDNUMBER, VER_GREATER_EQUAL);
    return VerifyVersionInfoW(&wanted, VER_MAJORVERSION | VER_BUILDNUMBER, conditions) != FALSE;
}

// Windows 10 draws the title bar of the active window anew only when it hears that the window is
// active or not: whatever else is asked of the frame, the bar keeps its color until another window
// comes to the front. So it is told both, one right after the other. The window itself hears
// nothing of it, and with -1 the menu bar and the rest of the frame are left as they are.
void DrawActiveTitleBarAnew(HWND window) {
    WINDOWINFO info{sizeof(info)};
    if (WindowsIsAtLeast(kFirstBuildOfWindows11) || !GetWindowInfo(window, &info) ||
        !(info.dwWindowStatus & WS_ACTIVECAPTION)) {
        return;
    }
    DefWindowProcW(window, WM_NCACTIVATE, FALSE, -1);
    DefWindowProcW(window, WM_NCACTIVATE, TRUE, -1);
}

// A function that uxtheme.dll exports by number alone.
template <typename Function>
Function ByNumber(WORD number) {
    static const HMODULE theme =
        LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return theme ? reinterpret_cast<Function>(GetProcAddress(theme, MAKEINTRESOURCEA(number)))
                 : nullptr;
}

}  // namespace

bool UseDarkTitleBar(HWND window, bool dark) {
    // Windows 10 took the same value under the number before this one until version 2004.
    constexpr DWORD kEarlierAttribute = DWMWA_USE_IMMERSIVE_DARK_MODE - 1;
    BOOL now = FALSE;
    if (SUCCEEDED(
            DwmGetWindowAttribute(window, DWMWA_USE_IMMERSIVE_DARK_MODE, &now, sizeof(now))) &&
        (now != FALSE) == dark) {
        return false;
    }
    const BOOL wanted = dark;
    if (FAILED(DwmSetWindowAttribute(window, DWMWA_USE_IMMERSIVE_DARK_MODE, &wanted,
                                     sizeof(wanted))) &&
        FAILED(DwmSetWindowAttribute(window, kEarlierAttribute, &wanted, sizeof(wanted)))) {
        return false;
    }
    if (IsWindowVisible(window)) {
        // The frame takes the color when it is drawn anew.
        SetWindowPos(window, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        DrawActiveTitleBarAnew(window);
    }
    return true;
}

bool UseDarkMenus(bool dark) {
    // What number 135 takes: 0 leaves the menus as Windows has them for a program that asks
    // for nothing, which is light, and 2 makes them dark whatever the mode of Windows is.
    constexpr int kAsEver = 0;
    constexpr int kAlwaysDark = 2;
    using SetPreferredAppMode = int(WINAPI*)(int);
    using FlushMenuThemes = void(WINAPI*)();
    if (!WindowsIsAtLeast(kFirstBuildWithAppModes)) {
        return false;
    }
    const auto setMode = ByNumber<SetPreferredAppMode>(135);
    const auto flush = ByNumber<FlushMenuThemes>(136);
    if (!setMode || !flush) {
        return false;
    }
    setMode(dark ? kAlwaysDark : kAsEver);
    // Without it, the menus keep the look they had when the first window was made.
    flush();
    return true;
}

void UseDarkTheme(HWND window, bool dark, const wchar_t* usual) {
    if (window) {
        SetWindowTheme(window, dark ? L"DarkMode_Explorer" : usual, nullptr);
    }
}

}  // namespace polarpins::win
