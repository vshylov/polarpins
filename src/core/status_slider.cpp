// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/status_slider.hpp"

#include <algorithm>

#include "core/scaling.hpp"

namespace polarpins::core {
namespace {

// Logical pixels.
constexpr int kTrackLength = 96;
constexpr int kTrackThickness = 4;
constexpr int kThumbSize = 16;
constexpr int kSmallerMark = 8;
constexpr int kLargerMark = 13;
constexpr int kMarkGap = 14;  // from a mark to the end of the track
constexpr int kMarkReach = 4;
constexpr int kSliderInset = 14;  // from the right edge of the bar

// A box of the given height centered on centerY, between left and right.
ScreenRect Band(int left, int right, int centerY, int height) {
    const int top = centerY - height / 2;
    return {left, top, right, top + height};
}

ScreenRect Inflated(const ScreenRect& rect, int amount) {
    return {rect.left - amount, rect.top - amount, rect.right + amount, rect.bottom + amount};
}

bool Contains(const ScreenRect& rect, ScreenPoint point) {
    return point.x >= rect.left && point.x < rect.right && point.y >= rect.top &&
           point.y < rect.bottom;
}

}  // namespace

StatusSliderLayout LayoutStatusSlider(const ScreenRect& client, int hairline, int dpi) {
    const auto px = [dpi](int logical) { return ScaleForDpi(logical, dpi); };
    StatusSliderLayout layout;
    layout.centerY = (client.top + client.bottom + hairline) / 2;
    layout.thumbSize = px(kThumbSize);
    layout.markReach = px(kMarkReach);
    const int right = client.right - px(kSliderInset);
    layout.larger = Band(right - px(kLargerMark), right, layout.centerY, px(kLargerMark));
    const int trackRight = layout.larger.left - px(kMarkGap);
    const int trackLeft = trackRight - px(kTrackLength);
    layout.track = Band(trackLeft, trackRight, layout.centerY, px(kTrackThickness));
    const int smallerRight = trackLeft - px(kMarkGap);
    layout.smaller =
        Band(smallerRight - px(kSmallerMark), smallerRight, layout.centerY, px(kSmallerMark));
    layout.all = {layout.smaller.left - px(kStatusTextInset), client.top, client.right,
                  client.bottom};
    return layout;
}

int SliderThumbCenter(const StatusSliderLayout& layout, int count, int position) {
    if (count < 2) {
        return layout.track.left;
    }
    return layout.track.left + MulDivRounded(layout.track.width(), position, count - 1);
}

int SliderPositionAt(const StatusSliderLayout& layout, int count, int x) {
    const int length = layout.track.width();
    if (count < 2 || length <= 0) {
        return 0;
    }
    return std::clamp(MulDivRounded(x - layout.track.left, count - 1, length), 0, count - 1);
}

ScreenRect SliderThumbRect(const StatusSliderLayout& layout, int count, int position, int size) {
    const int left = SliderThumbCenter(layout, count, position) - size / 2;
    return Band(left, left + size, layout.centerY, size);
}

SliderPart HitStatusSlider(const StatusSliderLayout& layout, ScreenPoint point) {
    if (Contains(Inflated(layout.smaller, layout.markReach), point)) {
        return SliderPart::Smaller;
    }
    if (Contains(Inflated(layout.larger, layout.markReach), point)) {
        return SliderPart::Larger;
    }
    if (point.x >= layout.track.left - layout.thumbSize / 2 &&
        point.x <= layout.track.right + layout.thumbSize / 2) {
        return SliderPart::Track;
    }
    return SliderPart::None;
}

bool IsOverSliderThumb(const StatusSliderLayout& layout, int count, int position,
                       ScreenPoint point) {
    return Contains(SliderThumbRect(layout, count, position, layout.thumbSize + layout.markReach),
                    point);
}

}  // namespace polarpins::core
