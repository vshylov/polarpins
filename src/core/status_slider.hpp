// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/window_placement.hpp"

namespace polarpins::core {

// Status bar text starts this far from the left edge and, next to the slider,
// stops this far from it. Logical pixels.
inline constexpr int kStatusTextInset = 12;

// The slider at the right end of a status bar, in the bar's client pixels.
// A slider has count positions, 0 to count - 1, evenly spread along the track.
struct StatusSliderLayout {
    ScreenRect smaller;  // the mark of the lowest position
    ScreenRect track;
    ScreenRect larger;  // the mark of the highest position
    ScreenRect all;     // everything the slider occupies, across the bar's height
    int centerY = 0;    // of the track and the thumb
    int thumbSize = 0;
    int markReach = 0;  // how far around a mark or the thumb the pointer still counts
};

// The bar's top edge is a hairline, so the slider is centered in the rest of it.
StatusSliderLayout LayoutStatusSlider(const ScreenRect& client, int hairline, int dpi);

int SliderThumbCenter(const StatusSliderLayout& layout, int count, int position);

// The position nearest to the point on the track, within the slider's range.
int SliderPositionAt(const StatusSliderLayout& layout, int count, int x);

// A square of the given size centered on the thumb.
ScreenRect SliderThumbRect(const StatusSliderLayout& layout, int count, int position, int size);

enum class SliderPart {
    None,
    Smaller,  // one position down
    Larger,   // one position up
    Track,    // the thumb jumps to the pointer and follows it
};

// What a press at the point does. The track takes presses at any height, and
// half a thumb beyond its ends.
SliderPart HitStatusSlider(const StatusSliderLayout& layout, ScreenPoint point);

bool IsOverSliderThumb(const StatusSliderLayout& layout, int count, int position,
                       ScreenPoint point);

}  // namespace polarpins::core
