// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>

#include "core/photo.hpp"
#include "core/photo_layout.hpp"

namespace polarpins::core {

// Turning and resizing a photo by its grip. Pointer positions are screen pixels.
// The photo turns with the pointer around its center, and its size follows the
// pointer's distance from the center.
struct GripDrag {
    double angle = 0;   // from the pointer's direction to the photo's angle, plus 360
    double offset = 0;  // from the grip's distance from the center to the pointer's
};

GripDrag BeginGripDrag(const PhotoPlacement& placement, const PhotoLayout& layout, double x,
                       double y);

// The placement with the pointer at the point. The layout is the photo's
// current one. Empty while the pointer is too close to the center to tell a size.
std::optional<PhotoPlacement> ContinueGripDrag(const GripDrag& drag,
                                               const PhotoPlacement& placement,
                                               const PhotoLayout& layout, double x, double y,
                                               float maxSideLength);

enum class WheelGesture {
    Turn,    // with Ctrl held
    Resize,  // with Shift held
};

// The placement after a turn of the mouse wheel. A turn away from the user
// (a positive delta) turns the photo anticlockwise or makes it larger.
PhotoPlacement RollWheel(const PhotoPlacement& placement, WheelGesture gesture, int delta,
                         float maxSideLength);

}  // namespace polarpins::core
