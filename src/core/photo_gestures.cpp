// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo_gestures.hpp"

#include <cmath>
#include <numbers>

#include "core/geometry.hpp"

namespace polarpins::core {
namespace {

constexpr double kMinGrabDistance = 1;
// Nearer to each other than this, two fingers have no direction to speak of.
constexpr double kMinFingerDistance = 8;
// A change on the screen that nobody sees, of a photo that is drawn in whole pixels.
constexpr double kUnseenPixels = 0.5;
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

TwoFingerDrag BeginTwoFingerDrag(const PhotoPlacement& placement, PointF first, PointF second) {
    return {placement, first, second};
}

PhotoPlacement ContinueTwoFingerDrag(const TwoFingerDrag& drag, PointF first, PointF second,
                                     float maxSideLength) {
    const double wasX = static_cast<double>(drag.second.x) - drag.first.x;
    const double wasY = static_cast<double>(drag.second.y) - drag.first.y;
    const double isX = static_cast<double>(second.x) - first.x;
    const double isY = static_cast<double>(second.y) - first.y;
    const double was = std::hypot(wasX, wasY);
    const double is = std::hypot(isX, isY);
    double spread = 1;
    double turn = 0;  // radians, clockwise on the screen
    if (was >= kMinFingerDistance && is >= kMinFingerDistance) {
        spread = is / was;
        turn = std::atan2(isY, isX) - std::atan2(wasY, wasX);
    }

    PhotoPlacement result = drag.placement;
    result.sideLength =
        ClampSideLength(static_cast<float>(drag.placement.sideLength * spread), maxSideLength);
    result.angle =
        NormalizeAngle(drag.placement.angle + static_cast<float>(turn * 180 / std::numbers::pi));
    // What was between the fingers stays there. The photo may be at its largest or its
    // smallest size, so it is the size that it has that counts.
    const double scale = drag.placement.sideLength > 0
                             ? static_cast<double>(result.sideLength) / drag.placement.sideLength
                             : 1.0;
    const double fromX = drag.placement.centerX - (drag.first.x + drag.second.x) / 2.0;
    const double fromY = drag.placement.centerY - (drag.first.y + drag.second.y) / 2.0;
    const double cosine = std::cos(turn);
    const double sine = std::sin(turn);
    result.centerX = (first.x + second.x) / 2.0 + (fromX * cosine - fromY * sine) * scale;
    result.centerY = (first.y + second.y) / 2.0 + (fromX * sine + fromY * cosine) * scale;
    return result;
}

PhotoPlacement SteadyPlacement(const PhotoPlacement& current, const PhotoPlacement& asked,
                               float scale) {
    PhotoPlacement steady = asked;
    if (std::abs(asked.sideLength - current.sideLength) * scale < kUnseenPixels) {
        steady.sideLength = current.sideLength;
    }
    // A corner is no farther from the middle than this, whatever the shape of the photo.
    const double reach = steady.sideLength * scale * std::numbers::sqrt2 / 2;
    const double turn = std::remainder(static_cast<double>(asked.angle) - current.angle, 360.0);
    if (std::abs(turn) * std::numbers::pi / 180 * reach < kUnseenPixels) {
        steady.angle = current.angle;
    }
    if (std::abs(asked.centerX - current.centerX) < kUnseenPixels &&
        std::abs(asked.centerY - current.centerY) < kUnseenPixels) {
        steady.centerX = current.centerX;
        steady.centerY = current.centerY;
    }
    return steady;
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
