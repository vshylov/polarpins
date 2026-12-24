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

// Two fingers on a photo of a touch screen, at places in screen pixels. The photo follows them
// as a paper photo follows two fingers on a table: it is as much larger as they are farther
// apart, turns as the line between them turns, and what was between them stays there.
struct TwoFingerDrag {
    PhotoPlacement placement;  // as the fingers found the photo
    PointF first;
    PointF second;
};

TwoFingerDrag BeginTwoFingerDrag(const PhotoPlacement& placement, PointF first, PointF second);

// The placement with the fingers at these places. Fingers that are, or were, at nearly one
// place tell neither a size nor a direction, and only move the photo.
PhotoPlacement ContinueTwoFingerDrag(const TwoFingerDrag& drag, PointF first, PointF second,
                                     float maxSideLength);

// What a photo takes of the placement that its fingers ask for: all of it, but its size, its
// angle and its place each stay as they are while they would change by less than half a pixel
// on the screen, the angle as a corner of the photo moves. Fingers that rest are never quite
// still for a screen that tells where they are to parts of a pixel, and a photo is drawn in
// whole pixels: it would get a pixel larger and smaller under them. `scale` is that of the
// monitor, for the side in logical pixels.
PhotoPlacement SteadyPlacement(const PhotoPlacement& current, const PhotoPlacement& asked,
                               float scale);

enum class WheelGesture {
    Turn,    // with Ctrl held
    Resize,  // with Shift held
};

// The placement after a turn of the mouse wheel. A turn away from the user
// (a positive delta) turns the photo anticlockwise or makes it larger.
PhotoPlacement RollWheel(const PhotoPlacement& placement, WheelGesture gesture, int delta,
                         float maxSideLength);

}  // namespace polarpins::core
