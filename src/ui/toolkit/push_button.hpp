// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include "ui/toolkit/chrome.hpp"

namespace polarpins::ui {

// Paints a push button for NM_CUSTOMDRAW in the manner of Windows 11: a
// rounded face with a hairline border that is darker along the bottom. The
// main button of a window is filled with the control color. What shows behind
// the rounded corners comes from the parent's answer to WM_CTLCOLORBTN. With a
// high contrast theme the system draws the button itself.
LRESULT DrawPushButton(const NMCUSTOMDRAW& draw, const chrome::Palette& palette, bool isMain);

inline constexpr int kButtonCornerRadius = 4;  // logical pixels

// What a button leaves free at each end of its caption at least, in logical
// pixels. A caption is as long as its translation, so a button is as wide as
// its caption and these margins need, or as wide as buttons usually are. It is
// what the longest caption had before the buttons were measured: the Russian
// one of Defaults, in the 100 pixels that button has.
inline constexpr int kButtonTextMargin = 7;

// The hairline around a resting plain button: black of this opacity, of 255.
// Other controls with the same outline take it from here.
inline constexpr BYTE kButtonEdgeAlpha = 23;

// What changes the look of a control that is pressed like a button.
struct ButtonState {
    bool disabled = false;
    bool pressed = false;
    bool hot = false;
};

// The body of a plain push button in one of its states, for a control that
// answers the pointer the same way, such as the field of a drop-down list:
// the color that fills it on the given background, and the whole of it with
// its border.
COLORREF PlainButtonColor(const ButtonState& state, const chrome::Palette& palette,
                          COLORREF behind);
void PaintPlainButtonBody(HDC dc, const RECT& rect, const ButtonState& state,
                          const chrome::Palette& palette, COLORREF behind, UINT dpi);

}  // namespace polarpins::ui
