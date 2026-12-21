// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include "ui/toolkit/chrome.hpp"

namespace polarpins::ui {

// Logical pixels. A check box is higher than its box and starts a little
// before it, because the mark of the keyboard focus goes around the box and
// the caption together and needs room inside the control.
inline constexpr int kCheckBoxSide = 16;
inline constexpr int kCheckBoxPadding = 4;
inline constexpr int kCheckBoxGap = 8;   // between the box and the caption
inline constexpr int kCheckBoxTail = 6;  // after the caption, which has no margin of its own
inline constexpr int kCheckBoxHeight = kCheckBoxSide + kCheckBoxPadding * 2;

// The width of a check box whose caption is as wide as given.
constexpr int CheckBoxWidth(int captionWidth) {
    return kCheckBoxPadding + kCheckBoxSide + kCheckBoxGap + captionWidth + kCheckBoxTail;
}

enum class CheckMark { None, Check, Dash };  // the dash is the third state

struct CheckBoxStatus {
    CheckMark mark = CheckMark::None;
    bool hot = false;
    bool pressed = false;
    bool disabled = false;
};

// Paints the box with its mark as shapes, so that it is sharp at any display
// scale: the system's own picture is a bitmap that it stretches. `behind` is
// the color around the box.
void PaintCheckBoxMark(HDC dc, const RECT& box, const CheckBoxStatus& status, COLORREF behind,
                       const chrome::Palette& palette, UINT dpi);

// Paints a check box for NM_CUSTOMDRAW: the box, the caption, and around both
// the focus ring of the program's other controls in place of the system's
// dotted rectangle. The background comes from the parent's answer to
// WM_CTLCOLORBTN.
LRESULT DrawCheckBox(const NMCUSTOMDRAW& draw, const chrome::Palette& palette);

}  // namespace polarpins::ui
