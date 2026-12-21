// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/window_placement.hpp"

namespace polarpins::core {

// Logical pixels. The control is larger than the track and the thumb it shows,
// because the mark of the keyboard focus needs room around the thumb. One pixel
// more on each side is spare: at a fractional scale the thumb, the reach and
// the height are rounded each on its own, and their sum may exceed the height.
inline constexpr int kValueSliderThumb = 18;
inline constexpr int kValueSliderFocusReach = 4;
inline constexpr int kValueSliderHeight = kValueSliderThumb + (kValueSliderFocusReach + 1) * 2;

// A slider in a dialog, in the control's client pixels: a track across the
// control and a round thumb that stays within the ends of the track. The value
// runs from minimum to maximum in whole steps.
struct ValueSliderLayout {
    ScreenRect track;
    int centerY = 0;  // of the track and the thumb
    int thumbSize = 0;
    int focusReach = 0;  // how far the mark of the keyboard focus goes beyond the thumb
};

// The track ends short of the control's edges by the reach of the focus mark,
// so the mark fits around the thumb at either end. In a control too low for
// the whole reach the mark comes closer to the thumb instead of being cut.
ValueSliderLayout LayoutValueSlider(const ScreenRect& client, int dpi);

int ValueSliderThumbCenter(const ValueSliderLayout& layout, int minimum, int maximum, int value);

// The value whose thumb position is nearest to the point, within the range.
int ValueSliderValueAt(const ValueSliderLayout& layout, int minimum, int maximum, int x);

// A square of the given size centered on the thumb.
ScreenRect ValueSliderThumbRect(const ValueSliderLayout& layout, int minimum, int maximum,
                                int value, int size);

bool IsOverValueSliderThumb(const ValueSliderLayout& layout, int minimum, int maximum, int value,
                            ScreenPoint point);

}  // namespace polarpins::core
