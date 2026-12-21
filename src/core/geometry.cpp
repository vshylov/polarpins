// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/geometry.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace polarpins::core {
namespace {

constexpr double kDegreesToRadians = std::numbers::pi / 180.0;

}  // namespace

RectF Inflated(const RectF& rect, float amount) {
    return {rect.x - amount, rect.y - amount, rect.width + amount * 2, rect.height + amount * 2};
}

PointF RotatePoint(float angleDegrees, PointF point, PointF origin) {
    const double radians = angleDegrees * kDegreesToRadians;
    const double sine = std::sin(radians);
    const double cosine = std::cos(radians);
    const double x = point.x - origin.x;
    const double y = point.y - origin.y;
    return {static_cast<float>(x * cosine - y * sine + origin.x),
            static_cast<float>(y * cosine + x * sine + origin.y)};
}

float NormalizeAngle(float degrees) {
    double value = std::fmod(static_cast<double>(degrees), 360.0);
    if (value < 0) {
        value += 360.0;
    }
    const float result = static_cast<float>(value);
    return result >= 360.0f ? 0.0f : result;
}

double PolarAngle(double originX, double originY, double x, double y) {
    return (std::atan2(originY - y, originX - x) + std::numbers::pi) / kDegreesToRadians;
}

double PolarRadius(double originX, double originY, double x, double y) {
    return std::hypot(x - originX, y - originY);
}

bool PointInPolygon(PointF point, std::span<const PointF> polygon) {
    bool inside = false;
    const size_t count = polygon.size();
    for (size_t i = 0; i < count; ++i) {
        const PointF& a = polygon[i];
        const PointF& b = polygon[(i + 1) % count];
        const bool crosses = (a.y <= point.y && point.y < b.y) || (b.y <= point.y && point.y < a.y);
        if (crosses && point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x) {
            inside = !inside;
        }
    }
    return inside;
}

namespace {

// Whether the line through one of the edges has the two polygons on opposite sides.
bool SeparatedByAnEdgeOf(const PhotoPolygon& edges, const PhotoPolygon& other) {
    const auto extent = [](const PhotoPolygon& polygon, double axisX, double axisY) {
        double low = polygon[0].x * axisX + polygon[0].y * axisY;
        double high = low;
        for (const PointF& point : polygon) {
            const double position = point.x * axisX + point.y * axisY;
            low = std::min(low, position);
            high = std::max(high, position);
        }
        return std::pair{low, high};
    };
    for (size_t i = 0; i < edges.size(); ++i) {
        const PointF& a = edges[i];
        const PointF& b = edges[(i + 1) % edges.size()];
        const double axisX = static_cast<double>(b.y) - a.y;
        const double axisY = static_cast<double>(a.x) - b.x;
        if (axisX == 0 && axisY == 0) {
            continue;
        }
        const auto [low, high] = extent(edges, axisX, axisY);
        const auto [otherLow, otherHigh] = extent(other, axisX, axisY);
        if (high <= otherLow || otherHigh <= low) {
            return true;
        }
    }
    return false;
}

}  // namespace

bool PolygonsIntersect(const PhotoPolygon& first, const PhotoPolygon& second) {
    // Two convex shapes are apart exactly when an edge of one of them separates them.
    return !SeparatedByAnEdgeOf(first, second) && !SeparatedByAnEdgeOf(second, first);
}

}  // namespace polarpins::core
