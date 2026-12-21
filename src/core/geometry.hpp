// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <array>
#include <span>

namespace polarpins::core {

struct PointF {
    float x = 0;
    float y = 0;
};

struct RectF {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;

    float right() const { return x + width; }
    float bottom() const { return y + height; }
};

// Corners of a photo plus the middle of its top edge, clockwise from top-left.
// Always convex.
using PhotoPolygon = std::array<PointF, 5>;

// A negative amount shrinks the rectangle.
RectF Inflated(const RectF& rect, float amount);

PointF RotatePoint(float angleDegrees, PointF point, PointF origin);

// Maps any angle to [0, 360).
float NormalizeAngle(float degrees);

// Direction from origin to the point, in degrees, in (0, 360].
double PolarAngle(double originX, double originY, double x, double y);
double PolarRadius(double originX, double originY, double x, double y);

bool PointInPolygon(PointF point, std::span<const PointF> polygon);
// Whether the two photos cover a common area. Looking for a point of one
// polygon inside the other would not be enough: photos can be crossed so that
// no such point exists. Touching edges do not count.
bool PolygonsIntersect(const PhotoPolygon& first, const PhotoPolygon& second);

}  // namespace polarpins::core
