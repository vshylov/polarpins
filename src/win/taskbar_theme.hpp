// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <string>

namespace polarpins::win {

// Where Windows keeps its choice between the light and the dark mode.
inline constexpr wchar_t kPersonalizeKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";

// Whether a color is light enough to take dark ink.
bool IsLightColor(COLORREF color);

// Whether the taskbar is light, so that a glyph beside the clock has to be
// dark. The taskbar follows the mode of Windows, which the applications need
// not share, and under a contrast theme it has the window color of the theme.
bool TaskbarIsLight(const std::wstring& keyPath = kPersonalizeKey);

// Whether Windows has its applications in the dark mode, which is the other half of the same
// choice: under Personalization > Colors, "Choose your mode". A Windows that has no such
// choice yet has them light.
bool AppsAreDark(const std::wstring& keyPath = kPersonalizeKey);

// The scale of the taskbar that has the notification area, which is the scale of its
// monitor. Without a taskbar, such as on another desktop, the scale of the primary monitor.
UINT TaskbarDpi();

// Whether the taskbar is there and takes a message at once. One that is busy keeps whoever
// gives it an icon waiting for seconds.
bool TaskbarAnswers();

// The message that Explorer sends every top-level window when it has made its taskbar: after it
// has restarted, and on Windows 10 also after a change of the display scale, when the icons of
// the notification area are still there. Either way, the taskbar takes pictures again.
UINT TaskbarCreatedMessage();

}  // namespace polarpins::win
