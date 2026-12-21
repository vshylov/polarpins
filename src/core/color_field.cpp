// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/color_field.hpp"

#include <algorithm>

#include "core/scaling.hpp"

namespace polarpins::core {
namespace {

// The place of the offset on a scale from 0 to maximum laid along the length.
int ScaleValue(int offset, int length, int maximum) {
    if (length <= 0) {
        return 0;
    }
    return MulDivRounded(std::clamp(offset, 0, length), maximum, length);
}

int ScaleOffset(int value, int length, int maximum) {
    return MulDivRounded(std::clamp(value, 0, maximum), std::max(length, 0), maximum);
}

}  // namespace

SaturationValue SaturationValueAt(const ScreenRect& field, ScreenPoint point) {
    return {ScaleValue(point.x - field.left, field.width(), kMaxSaturation),
            kMaxValue - ScaleValue(point.y - field.top, field.height(), kMaxValue)};
}

ScreenPoint PointOfSaturationValue(const ScreenRect& field, int saturation, int value) {
    return {field.left + ScaleOffset(saturation, field.width(), kMaxSaturation),
            field.top + ScaleOffset(kMaxValue - value, field.height(), kMaxValue)};
}

int HueAt(const ScreenRect& bar, int x) {
    return ScaleValue(x - bar.left, bar.width(), kMaxHue);
}

int XOfHue(const ScreenRect& bar, int hue) {
    return bar.left + ScaleOffset(hue, bar.width(), kMaxHue);
}

}  // namespace polarpins::core
