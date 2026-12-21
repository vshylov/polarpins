// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/window_placement.hpp"

namespace polarpins::core {

inline constexpr int kMaxHue = 359;
inline constexpr int kMaxSaturation = 255;
inline constexpr int kMaxValue = 255;

// The field of a color chooser where one hue is spread out: saturation grows
// to the right, value towards the top. Its right and bottom edges belong to
// it, so the pointer can reach both ends of either scale.
struct SaturationValue {
    int saturation = 0;
    int value = 0;

    bool operator==(const SaturationValue&) const = default;
};

// What the point chooses. A point outside the field chooses what the nearest
// point of the field does.
SaturationValue SaturationValueAt(const ScreenRect& field, ScreenPoint point);

// Where the mark of the chosen saturation and value stands.
ScreenPoint PointOfSaturationValue(const ScreenRect& field, int saturation, int value);

// The bar with all the hues from left to right, and the middle of its thumb.
int HueAt(const ScreenRect& bar, int x);
int XOfHue(const ScreenRect& bar, int hue);

}  // namespace polarpins::core
