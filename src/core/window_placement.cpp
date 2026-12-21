// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/window_placement.hpp"

#include <algorithm>

namespace polarpins::core {
namespace {

// If the window is larger than the outer rectangle, its top-left corner stays visible.
ScreenPoint KeepInside(ScreenPoint point, const ScreenRect& outer, int width, int height) {
    point.x = std::max(std::min(point.x, outer.right - width), outer.left);
    point.y = std::max(std::min(point.y, outer.bottom - height), outer.top);
    return point;
}

}  // namespace

std::optional<ScreenRect> UnionOf(std::span<const ScreenRect> rects) {
    std::optional<ScreenRect> bounds;
    for (const ScreenRect& rect : rects) {
        if (!bounds) {
            bounds = rect;
        } else {
            bounds->left = std::min(bounds->left, rect.left);
            bounds->top = std::min(bounds->top, rect.top);
            bounds->right = std::max(bounds->right, rect.right);
            bounds->bottom = std::max(bounds->bottom, rect.bottom);
        }
    }
    return bounds;
}

ScreenPoint CenterIn(const ScreenRect& outer, int width, int height) {
    return KeepInside(
        {outer.left + (outer.width() - width) / 2, outer.top + (outer.height() - height) / 2},
        outer, width, height);
}

ScreenPoint PlaceBeside(const ScreenRect& outer, const ScreenRect& inner, int width, int height) {
    const int gapLeft = inner.left - outer.left - width;
    const int gapTop = inner.top - outer.top - height;
    const int gapRight = outer.right - inner.right - width;
    const int gapBottom = outer.bottom - inner.bottom - height;
    const int largest = std::max({gapLeft, gapTop, gapRight, gapBottom});

    ScreenPoint point;
    if (largest == gapLeft || largest == gapRight) {
        point.x = largest == gapLeft ? inner.left - width : inner.right;
        point.y = inner.top + (inner.height() - height) / 2;
    } else {
        point.y = largest == gapTop ? inner.top - height : inner.bottom;
        point.x = inner.left + (inner.width() - width) / 2;
    }
    return KeepInside(point, outer, width, height);
}

}  // namespace polarpins::core
