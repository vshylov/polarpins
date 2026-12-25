// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::win {

// What Windows draws of a window of the program, in its dark colors or in its usual ones.
// Windows documents a way for the title bar alone. The rest is what its own programs and many
// others do, and where it does not work, that part stays light: see decision 0112.

// The title bar. Whether it has changed: the frame is drawn again then, if the window shows.
// Windows 10 before version 1809 has no dark title bar.
bool UseDarkTitleBar(HWND window, bool dark);

// The menus of the whole program, those of the menu bars as well as those of a photo and of
// the icon in the notification area: dark whatever the mode of Windows is, or as Windows has
// them without being asked. It calls two functions that uxtheme.dll exports by number alone,
// 135 and 136, and so only from Windows 10 version 1903, where they are what they are today.
// Whether Windows was asked.
bool UseDarkMenus(bool dark);

// The scroll bars of a window, and a window that Windows draws whole with its theme, as a hint:
// in the theme of a dark window of Explorer, or in the one they have otherwise, by its name.
void UseDarkTheme(HWND window, bool dark, const wchar_t* usual = nullptr);

}  // namespace polarpins::win
