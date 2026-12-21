// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "core/pixel_buffer.hpp"

namespace polarpins::shots {

// A desktop of its own for the windows of the program. They are drawn there
// like any others, with the frame of Windows, and yet never appear in front of
// the user or take the focus. The display scale is that of the main monitor.
class Stage {
public:
    // Moves the calling thread there, which must not have had a window yet.
    Stage();
    ~Stage();
    Stage(const Stage&) = delete;
    Stage& operator=(const Stage&) = delete;

    UINT dpi() const { return dpi_; }
    float scale() const { return static_cast<float>(dpi_) / USER_DEFAULT_SCREEN_DPI; }
    int Px(int logical) const {
        return MulDiv(logical, static_cast<int>(dpi_), USER_DEFAULT_SCREEN_DPI);
    }

    // A window as it looks on the screen while it is active, with its shadow.
    core::PixelBuffer Capture(HWND window) const;

    // A part of a window's child, in the child's own pixels.
    core::PixelBuffer CapturePart(HWND window, HWND child, RECT part) const;

private:
    core::PixelBuffer CaptureAll(HWND window) const;

    HWND keeper_ = nullptr;
    UINT dpi_ = USER_DEFAULT_SCREEN_DPI;
};

// Lets the windows of the thread handle their messages for a while.
void Settle(int milliseconds);

// What PrintWindow gives for a window as it is now.
core::PixelBuffer Print(HWND window, UINT flags);

// How thick a line DWM draws around a window or a menu, in pixels. It grows
// with the display scale.
int LineAround(HWND window);

// Lets the window be larger than the screen, as at a high display scale some
// have to be to show everything in them.
void AllowAnySize(HWND window);

// Makes the window high enough for its scrolled child to have nothing to scroll.
void GrowUntilNothingScrolls(HWND window);

}  // namespace polarpins::shots
