// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/taskbar_theme.hpp"

#include <shellscalingapi.h>

namespace polarpins::win {
namespace {

// How long TaskbarAnswers waits. A taskbar that has nothing else to do answers in far less.
constexpr UINT kTaskbarPatienceMs = 50;

}  // namespace

bool IsLightColor(COLORREF color) {
    return GetRValue(color) * 299 + GetGValue(color) * 587 + GetBValue(color) * 114 >= 128 * 1000;
}

bool TaskbarIsLight(const std::wstring& keyPath) {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
        (contrast.dwFlags & HCF_HIGHCONTRASTON) != 0) {
        return IsLightColor(GetSysColor(COLOR_WINDOW));
    }
    // A Windows that has no such value yet has a dark taskbar.
    DWORD light = 0;
    DWORD size = sizeof(light);
    return RegGetValueW(HKEY_CURRENT_USER, keyPath.c_str(), L"SystemUsesLightTheme",
                        RRF_RT_REG_DWORD, nullptr, &light, &size) == ERROR_SUCCESS &&
           light != 0;
}

bool AppsAreDark(const std::wstring& keyPath) {
    DWORD light = 1;
    DWORD size = sizeof(light);
    return RegGetValueW(HKEY_CURRENT_USER, keyPath.c_str(), L"AppsUseLightTheme", RRF_RT_REG_DWORD,
                        nullptr, &light, &size) == ERROR_SUCCESS &&
           light == 0;
}

UINT TaskbarDpi() {
    // The notification area is on the taskbar of the primary monitor, unless the user has
    // moved that taskbar elsewhere. FindWindow looks only on the desktop of this thread.
    const HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    const HMONITOR monitor = taskbar ? MonitorFromWindow(taskbar, MONITOR_DEFAULTTOPRIMARY)
                                     : MonitorFromPoint(POINT{}, MONITOR_DEFAULTTOPRIMARY);
    UINT dpiX = 0;
    UINT dpiY = 0;
    if (FAILED(GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpiX, &dpiY))) {
        return GetDpiForSystem();
    }
    return dpiX;
}

bool TaskbarAnswers() {
    const HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    DWORD_PTR answer = 0;
    return taskbar && SendMessageTimeoutW(taskbar, WM_NULL, 0, 0, SMTO_ABORTIFHUNG,
                                          kTaskbarPatienceMs, &answer) != 0;
}

UINT TaskbarCreatedMessage() {
    static const UINT message = RegisterWindowMessageW(L"TaskbarCreated");
    return message;
}

}  // namespace polarpins::win
