// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <optional>

#include "core/pixel_buffer.hpp"

namespace polarpins::ui {

// A menu as the program draws it for a picture.
struct MenuPicture {
    core::PixelBuffer pixels;  // opaque, without the shadow and the round corners
    COLORREF edge = 0;         // the line of one pixel around it, which has square corners there
    // The middle of the item that the pointer is on, in the picture: nothing if it is on none.
    std::optional<POINT> pointed;
};

// A picture of a menu of Windows 11 that is open, without opening one: an open menu takes the
// mouse and the keyboard of its thread, and a window of the class of menus draws nothing
// unless a menu is open. So the program draws the items itself, where core::LayOutMenu puts
// them at this scale, in the font of the menus and in the colors that such a menu has: light,
// dark as the palette of the program is, or those of a contrast theme. See decision 0116.
//
// The item of the command `pointed` is marked as the one under the pointer: 0 marks none.
// Empty pixels if Windows gives no picture to draw into.
MenuPicture DrawMenu(HMENU menu, UINT pointed, UINT dpi);

}  // namespace polarpins::ui
