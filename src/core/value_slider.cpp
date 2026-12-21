// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/value_slider.hpp"

#include <algorithm>

#include "core/scaling.hpp"

namespace polarpins::core {
namespace {

// Logical pixels.
constexpr int kTrackThickness = 4;

// Where the center of the thumb is at the lowest value, and how far it travels.
int TravelStart(const ValueSliderLayout& layout) {
    return layout.track.left + layout.thumbSize / 2;
}

int TravelLength(const ValueSliderLayout& layout) {
    return std::max(layout.track.width() - layout.thumbSize, 0);
}

}  // namespace

ValueSliderLayout LayoutValueSlider(const ScreenRect& client, int dpi) {
    ValueSliderLayout layout;
    layout.centerY = (client.top + client.bottom) / 2;
    layout.thumbSize = ScaleForDpi(kValueSliderThumb, dpi);
    // The thumb is centered to a whole pixel, so the smaller of the two gaps
    // around it is the half rounded down.
    const int room = std::max((client.height() - layout.thumbSize) / 2, 0);
    layout.focusReach = std::min(ScaleForDpi(kValueSliderFocusReach, dpi), room);
    const int thickness = ScaleForDpi(kTrackThickness, dpi);
    const int top = layout.centerY - thickness / 2;
    layout.track = {client.left + layout.focusReach, top, client.right - layout.focusReach,
                    top + thickness};
    return layout;
}

int ValueSliderThumbCenter(const ValueSliderLayout& layout, int minimum, int maximum, int value) {
    if (maximum <= minimum) {
        return TravelStart(layout);
    }
    const int steps = std::clamp(value, minimum, maximum) - minimum;
    return TravelStart(layout) + MulDivRounded(TravelLength(layout), steps, maximum - minimum);
}

int ValueSliderValueAt(const ValueSliderLayout& layout, int minimum, int maximum, int x) {
    const int length = TravelLength(layout);
    if (maximum <= minimum || length <= 0) {
        return minimum;
    }
    const int steps = MulDivRounded(x - TravelStart(layout), maximum - minimum, length);
    return minimum + std::clamp(steps, 0, maximum - minimum);
}

ScreenRect ValueSliderThumbRect(const ValueSliderLayout& layout, int minimum, int maximum,
                                int value, int size) {
    const int left = ValueSliderThumbCenter(layout, minimum, maximum, value) - size / 2;
    const int top = layout.centerY - size / 2;
    return {left, top, left + size, top + size};
}

bool IsOverValueSliderThumb(const ValueSliderLayout& layout, int minimum, int maximum, int value,
                            ScreenPoint point) {
    const ScreenRect thumb =
        ValueSliderThumbRect(layout, minimum, maximum, value, layout.thumbSize);
    return point.x >= thumb.left && point.x < thumb.right && point.y >= thumb.top &&
           point.y < thumb.bottom;
}

}  // namespace polarpins::core
