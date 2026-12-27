// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "core/pixel_buffer.hpp"

namespace polarpins::ui {

// Pictures of windows of the program that are not on the screen: the help shows the program
// with them, in the language, the colors and the display scale that it has now.
//
// A window is told to stay hidden before it opens (TopLevelWindow::KeepHidden). It is made
// and laid out as ever, and then draws itself into a picture when it is asked to (WM_PRINT),
// with its menu bar and all its controls, as it would on the screen. So nothing appears, no
// window is taken from the foreground and none loses the keyboard. What Windows draws only for
// a window on the screen is drawn here: the title bar, the round corners, the line around the
// window and its shadow, all as Windows 11 has them. See decision 0116.

// The window as the screen shows it while it is the active one, with its shadow around it.
// Empty if Windows gives no picture to draw into.
core::PixelBuffer PictureOfWindow(HWND window);

// A part of a child of such a window, given in the child's own pixels, as the window draws
// it: nothing of the frame. Empty for a part that the window does not have.
core::PixelBuffer PictureOfPart(HWND window, HWND child, RECT part);

// Lets the window be larger than its screen, as at a large display scale some have to be to
// show everything in them.
void AllowAnySize(HWND window);

// Makes the window high enough for its scrolled child to have nothing to scroll.
void GrowUntilNothingScrolls(HWND window);

// Draws the arrow of Windows with its tip at the point, whatever pointers the user has
// chosen. False if Windows does not have its file.
bool DrawPointer(core::PixelBuffer& target, POINT tip, float scale);

}  // namespace polarpins::ui
