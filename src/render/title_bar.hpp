// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <string>

#include "core/pixel_buffer.hpp"
#include "core/window_look.hpp"

namespace polarpins::render {

// What a title bar shows, and in which colors.
struct TitleBar {
    std::wstring title;
    HICON icon = nullptr;     // the small one of the window, or none
    std::wstring font;        // the family of the title, as Windows has it for title bars
    bool canMinimize = true;  // a button that cannot be pressed has a pale symbol
    bool canMaximize = true;
    bool contrast = false;  // the buttons are boxes, as a contrast theme has them
    COLORREF ground = 0;
    COLORREF text = 0;
    COLORREF symbol = 0;
    COLORREF paleSymbol = 0;
    COLORREF box = 0;  // of a button, with a contrast theme
};

// Draws the title bar of a window as Windows 11 draws it on the screen: the icon, the title
// and the symbols of the buttons, where core::LayOutTitleBar has put them for a bar of this
// size. Windows draws a title bar only for a window that is on the screen, and the pictures of
// the help are of windows that are not (ui/window_picture.hpp).
//
// The pixels are opaque. Empty if Windows gives no picture to draw into. The thread needs COM
// for the title, which DirectWrite lays out as it does for Windows: without it the bar has no
// title.
core::PixelBuffer DrawTitleBar(int width, int height, unsigned dpi,
                               const core::TitleBarParts& parts, const TitleBar& bar);

}  // namespace polarpins::render
