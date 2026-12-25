// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "ui/toolkit/chrome.hpp"

namespace polarpins::ui {

// What the frame of an edit field shows at the moment.
struct EditBoxFrame {
    COLORREF behind = 0;  // around the rounded corners
    COLORREF field = 0;   // the background of the text
    bool disabled = false;
    bool focused = false;
    // A part of the field that has another color, as the arrow of a list with a field has
    // under the pointer. Empty for a field of one color.
    RECT toned{};
    COLORREF tone = 0;
};

// Paints the frame over the whole rectangle of a field, as shapes, so that it
// is sharp at any display scale: the field in its color with a rounded
// outline, and the line along the bottom that the state calls for. A toned
// part is round where the field is, and lies under the outline and the line.
void PaintEditBoxFrame(HDC dc, const RECT& bounds, const EditBoxFrame& frame,
                       const chrome::Palette& palette, UINT dpi);

// Gives a single-line edit field the frame of the program's own controls in
// place of the border that the system draws: the rounded outline of a
// drop-down list around the field's own background, and along the bottom the
// line of a text field, a dark hairline while the field rests and a thicker
// one in the control color while it has the keyboard. A disabled field has
// the outline alone.
//
// The frame is the non-client area of the control. The text keeps its distance
// from the sides and stands in the middle of the height, as it does in a
// list, and a press anywhere on the frame goes to the text. What shows behind
// the rounded corners comes from the parent's answer to WM_CTLCOLORSTATIC.
// With a high contrast theme the control has the border of the system.
void StyleEditBox(HWND edit);

}  // namespace polarpins::ui
