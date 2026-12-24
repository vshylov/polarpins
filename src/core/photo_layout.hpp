// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/geometry.hpp"
#include "core/photo.hpp"
#include "core/window_placement.hpp"

namespace polarpins::core {

// Logical pixels around the grip's disc that the window keeps for the disc's
// rim and its shadow, wherever the photo's edge puts the grip. One of them is
// to spare, so that the shadow fades out before the window ends.
inline constexpr float kGripHalo = 5.0f;

// Logical pixels of the edge that is drawn around a frame: a dark line, and a
// light one of the same width inside it.
inline constexpr float kFrameEdge = 1.0f;

// The width and the height of a photo without its shadow, in the unit of the
// side length that they are worked out from.
struct PhotoSize {
    float width = 0;
    float height = 0;
};

// The side length is the width of a photo whose picture is wider than high, and
// the height of any other. The shadow is not a part of it: it lies around the
// photo, so that another shadow leaves the photo as large as it is.
PhotoSize ComputePhotoSize(float sideLength, const PhotoStyle& style, float pictureAspect);

// All values are physical pixels. Rectangles and points are relative to the
// photo window's top-left corner and describe the photo before rotation,
// unless stated otherwise.
struct PhotoLayout {
    int originX = 0;  // window position, screen coordinates
    int originY = 0;  // window position, screen coordinates
    int width = 0;
    int height = 0;
    float scale = 1;
    float frame = 0;
    float bottom = 0;
    float shadow = 0;
    float gripRadius = 0;
    RectF shadowRect;      // the photo, and half of the shadow's width around it
    RectF backgroundRect;  // the photo itself: its frame, or its picture without one
    RectF pictureRect;
    RectF textRect;
    PointF center;
    PointF gripPoint;
    PhotoPolygon innerPolygon;  // rotated, window coordinates
    PhotoPolygon outerPolygon;  // rotated, screen coordinates
};

PhotoLayout ComputePhotoLayout(const PhotoPlacement& placement, const PhotoStyle& style,
                               float pictureAspect, float scale);

// The photo window on the screen.
inline ScreenRect WindowRectOf(const PhotoLayout& layout) {
    return {layout.originX, layout.originY, layout.originX + layout.width,
            layout.originY + layout.height};
}

// The point is in window coordinates.
bool HitGrip(const PhotoLayout& layout, float angle, PointF point);
bool HitPhoto(const PhotoLayout& layout, PointF point);

// Whether a finger that comes down at the point means the grip. A finger is far less exact than
// a pointer, and hides what it is on: the grip is its within 22 logical pixels of the middle of
// the disc, where a pointer has the 9 of the disc itself. That is the target of 44 across which
// the handles of the Crop Board have for a finger. It is never more than a quarter of the
// shorter side of the photo, so that a finger can still move a small one.
bool GripIsUnderFinger(const PhotoLayout& layout, float angle, PointF point);

}  // namespace polarpins::core
