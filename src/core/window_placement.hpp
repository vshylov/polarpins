// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>
#include <span>

namespace polarpins::core {

struct ScreenRect {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

    int width() const { return right - left; }
    int height() const { return bottom - top; }

    bool operator==(const ScreenRect&) const = default;
};

struct ScreenPoint {
    int x = 0;
    int y = 0;

    bool operator==(const ScreenPoint&) const = default;
};

// The smallest rectangle that holds all of them, or nothing for none.
std::optional<ScreenRect> UnionOf(std::span<const ScreenRect> rects);

// Where a window of the given size goes when centered in the outer rectangle.
ScreenPoint CenterIn(const ScreenRect& outer, int width, int height);

// Where a window goes next to the inner rectangle: on the side with the most
// free space, and always inside the outer rectangle.
ScreenPoint PlaceBeside(const ScreenRect& outer, const ScreenRect& inner, int width, int height);

}  // namespace polarpins::core
