// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::app {

// The messages that the program itself sends to its main window, the one of Application: from
// its other windows, its threads and its menus. They are here, and not in the source file of
// that window, for the smoke tests: those post some of them to a program that they have
// started, to do there what a click would do, and so they take the numbers from this list.
inline constexpr UINT kTrayMessage = WM_APP + 1;
// wParam: the ui::Command, lParam: photo id or 0
inline constexpr UINT kDeferredCommandMessage = WM_APP + 2;
// wParam: 0 from the loader, which has new results, and kRestOfLoaderResults from the window
// itself, which has not handled all that it has taken
inline constexpr UINT kLoaderMessage = WM_APP + 3;
inline constexpr WPARAM kRestOfLoaderResults = 1;
inline constexpr UINT kShadingMessage = WM_APP + 4;
inline constexpr UINT kPurgeMessage = WM_APP + 5;
inline constexpr UINT kManagerSyncMessage = WM_APP + 6;
inline constexpr UINT kHelpClosedMessage = WM_APP + 7;
inline constexpr UINT kBackupMessage = WM_APP + 8;
inline constexpr UINT kSaveTroubleMessage = WM_APP + 9;
inline constexpr UINT kOpenProfileMessage = WM_APP + 10;
// wParam: photo id, lParam: where on the screen, as in the messages of the mouse
inline constexpr UINT kPhotoMenuMessage = WM_APP + 11;
// Photos that have changed together wait to be drawn.
inline constexpr UINT kDrawingMessage = WM_APP + 12;
// The icons of the desktop have gone into another window: see win::DesktopWatch.
inline constexpr UINT kDesktopMovedMessage = WM_APP + 13;

// What a second start of the program posts to the copy that runs, which then shows its Photo
// Manager. Windows gives it its number by this name: the copy may be of another version, where a
// number of the list above could be another message. One that does not know the name does nothing.
inline UINT SecondStartMessage() {
    static const UINT message = RegisterWindowMessageW(L"PolarPins.SecondStart");
    return message;
}

}  // namespace polarpins::app
