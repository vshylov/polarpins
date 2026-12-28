// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "win/layer_bitmap.hpp"

namespace polarpins::win {

// What a window has on the screen from the moment on at which it can be seen, until it and its
// controls have painted themselves.
//
// Windows begins to show a window, with its movement, before anything is painted in it, and what
// is not painted is white. The window leaves the places of its controls out when it paints, and
// the controls paint one after another. So on a slower computer a window opened with white boxes
// in it, which the dark colors made plain to see. A window draws itself into this picture while
// it still is hidden, with its controls, and the picture is there first. See decision 0122.
class FirstPicture {
public:
    // The ground is the color that the window has where there is no picture of it.
    FirstPicture(HWND window, COLORREF ground) : window_(window), ground_(ground) {}

    // Has the window and its controls draw themselves as they are laid out now, hidden or not.
    void Take();
    // Whether there is a picture, and the window still has the size that it had for it.
    bool Fits() const;
    // Puts the picture, or else the ground, into the window, over its controls as well.
    void Show() const;
    // The same, with the ground in the frame of the window, but only the first time that it is
    // called while the window is visible.
    void ShowOnce();

private:
    void FillFrame() const;

    HWND window_;
    COLORREF ground_;
    LayerBitmap picture_;  // of the client area
    bool shown_ = false;
};

}  // namespace polarpins::win
