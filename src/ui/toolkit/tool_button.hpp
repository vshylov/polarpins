// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include "core/color.hpp"
#include "ui/toolkit/chrome.hpp"

namespace polarpins::ui {

enum class ToolIcon {
    AlignLeft,
    AlignCenter,
    AlignRight,
    Bold,
    Italic,
    Underline,
    ChevronUp,
    ChevronDown,
};

// Paints a flat toolbar-style button for NM_CUSTOMDRAW. The icons are drawn as
// shapes, so they stay sharp at any display scale. A button without a theme
// shows the pointer over it at once when it is set up with TrackHover.
LRESULT DrawToolButton(const NMCUSTOMDRAW& draw, ToolIcon icon, const wchar_t* caption, HFONT font,
                       UINT dpi, core::Color background);

// Where a button stands in a segmented control: a row of buttons side by side
// that share one outline, rounded at its two ends.
enum class SegmentPlace { First, Middle, Last };

// Whether a segment shows the arrow of a list that it can open.
enum class SegmentArrow { None, Shown };

// Paints one button of a segmented control for NM_CUSTOMDRAW, with the icon in
// its middle. A checked button carries a tint of the control color. What lies
// behind the rounded ends comes from the parent, as for a push button. With an
// arrow the icon moves aside for it, and while the list of the segment is
// open the segment stays pressed and keeps the mark of the keyboard focus,
// which the list has taken from it.
LRESULT DrawSegmentButton(const NMCUSTOMDRAW& draw, ToolIcon icon, SegmentPlace place,
                          const chrome::Palette& palette, SegmentArrow arrow = SegmentArrow::None,
                          bool open = false);

// Paints a color field for an owner-drawn button. A button set up with
// TrackHover gets a heavier border under the pointer.
void DrawColorSwatch(const DRAWITEMSTRUCT& item, core::Color color, UINT dpi);

}  // namespace polarpins::ui
