// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "win/handles.hpp"

namespace polarpins::win {

// The icon of the program on the title bar and on the taskbar button of one window, in the
// sizes for the scale of the window. LoadIconMetric would give the sizes for the scale at which
// the program started. When a scale changes, neither the title bar nor the taskbar asks for
// another picture: they stretch the one they have, which blurs it, so the window has to be
// given new ones.
//
// The class of the window gets an icon as well, for the taskbar. That asks a window that has just
// opened for its icon, and waits half a second. If the thread of the window is busy for longer,
// the button has the icon of the class from then on, and without one the icon that Windows gives
// a program that has none. All windows of a class share its icon, so it has the sizes for the
// scale of the first one.
class WindowIcons {
public:
    // The resource of the program that every window takes its icon from. Until it is set,
    // Give does nothing.
    static void SetSource(HMODULE program, int id);

    // Gives the window a small and a big icon for this scale, loaded anew. Windows tells the
    // taskbar to fetch the icon of the button again only when the window gets another
    // picture, so even at the same scale the pictures are new ones. Returns false, and the
    // window keeps what it has, if they cannot be loaded.
    bool Give(HWND window, UINT dpi);

private:
    UniqueIcon small_;
    UniqueIcon big_;
};

}  // namespace polarpins::win
