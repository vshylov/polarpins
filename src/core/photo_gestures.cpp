// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo_gestures.hpp"

#include "core/geometry.hpp"

namespace polarpins::core {
namespace {

constexpr double kMinGrabDistance = 1;
constexpr float kWheelAngleStep = 10;
constexpr float kWheelSideStep = 20;

double GripDistance(const PhotoLayout& layout) {
    return layout.gripPoint.x - layout.center.x;
}

}  // namespace

GripDrag BeginGripDrag(const PhotoPlacement& placement, const PhotoLayout& layout, double x,
                       double y) {
    GripDrag drag;
    drag.angle = 360.0 + placement.angle - PolarAngle(placement.centerX, placement.centerY, x, y);
    drag.offset = PolarRadius(placement.centerX, placement.centerY, x, y) - GripDistance(layout);
    return drag;
}

std::optional<PhotoPlacement> ContinueGripDrag(const GripDrag& drag,
                                               const PhotoPlacement& placement,
                                               const PhotoLayout& layout, double x, double y,
                                               float maxSideLength) {
    const double reference = GripDistance(layout) + drag.offset;
    if (reference < kMinGrabDistance) {
        return std::nullopt;
    }
    const double distance = PolarRadius(placement.centerX, placement.centerY, x, y);
    const double angle = PolarAngle(placement.centerX, placement.centerY, x, y) + drag.angle;
    PhotoPlacement result = placement;
    result.angle = NormalizeAngle(static_cast<float>(angle));
    result.sideLength = ClampSideLength(
        static_cast<float>(placement.sideLength * distance / reference), maxSideLength);
    return result;
}

PhotoPlacement RollWheel(const PhotoPlacement& placement, WheelGesture gesture, int delta,
                         float maxSideLength) {
    PhotoPlacement result = placement;
    if (delta == 0) {
        return result;
    }
    const float direction = delta > 0 ? 1.0f : -1.0f;
    if (gesture == WheelGesture::Turn) {
        result.angle = NormalizeAngle(placement.angle - direction * kWheelAngleStep);
    } else {
        result.sideLength =
            ClampSideLength(placement.sideLength + direction * kWheelSideStep, maxSideLength);
    }
    return result;
}

}  // namespace polarpins::core
