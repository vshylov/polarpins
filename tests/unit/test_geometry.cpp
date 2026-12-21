// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/geometry.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(RotatePointQuarterTurnIsClockwiseOnScreen) {
    const PointF rotated = RotatePoint(90, {1, 0}, {0, 0});
    CHECK_NEAR(rotated.x, 0, 1e-5);
    CHECK_NEAR(rotated.y, 1, 1e-5);
}

TEST(RotatePointAroundOrigin) {
    const PointF rotated = RotatePoint(180, {12, 10}, {10, 10});
    CHECK_NEAR(rotated.x, 8, 1e-5);
    CHECK_NEAR(rotated.y, 10, 1e-5);
}

TEST(NormalizeAngleWrapsIntoRange) {
    CHECK_NEAR(NormalizeAngle(-10), 350, 1e-4);
    CHECK_NEAR(NormalizeAngle(370), 10, 1e-4);
    CHECK_NEAR(NormalizeAngle(360), 0, 1e-4);
    CHECK_NEAR(NormalizeAngle(-720), 0, 1e-4);
    CHECK(NormalizeAngle(-1e-7f) < 360.0f);
}

TEST(PolarAngleIsMeasuredClockwiseFromTheRight) {
    CHECK_NEAR(PolarAngle(0, 0, 0, 1), 90, 1e-9);
    CHECK_NEAR(PolarAngle(0, 0, -1, 0), 180, 1e-9);
    CHECK_NEAR(PolarAngle(0, 0, 0, -1), 270, 1e-9);
    CHECK_NEAR(PolarAngle(0, 0, 1, 0), 360, 1e-9);
}

TEST(InflatedGrowsAndShrinks) {
    const RectF grown = Inflated({10, 20, 30, 40}, 2);
    CHECK_NEAR(grown.x, 8, 1e-6);
    CHECK_NEAR(grown.y, 18, 1e-6);
    CHECK_NEAR(grown.width, 34, 1e-6);
    CHECK_NEAR(grown.height, 44, 1e-6);
    const RectF shrunk = Inflated({10, 20, 30, 40}, -2);
    CHECK_NEAR(shrunk.x, 12, 1e-6);
    CHECK_NEAR(shrunk.width, 26, 1e-6);
}

static PhotoPolygon Box(float left, float top, float right, float bottom) {
    return {PointF{left, top}, PointF{(left + right) / 2, top}, PointF{right, top},
            PointF{right, bottom}, PointF{left, bottom}};
}

TEST(PointInPolygonInsideAndOutside) {
    const PhotoPolygon box = Box(0, 0, 10, 10);
    CHECK(PointInPolygon({5, 5}, box));
    CHECK(!PointInPolygon({15, 5}, box));
    CHECK(!PointInPolygon({5, -1}, box));
}

TEST(PolygonsIntersectWhenOverlapping) {
    CHECK(PolygonsIntersect(Box(0, 0, 10, 10), Box(5, 5, 15, 15)));
    CHECK(!PolygonsIntersect(Box(0, 0, 10, 10), Box(20, 20, 30, 30)));
}

TEST(PolygonsIntersectWhenOneContainsTheOther) {
    CHECK(PolygonsIntersect(Box(0, 0, 100, 100), Box(40, 40, 60, 60)));
}

TEST(PolygonsIntersectWhenCrossedLikePlus) {
    CHECK(PolygonsIntersect(Box(-10, -2, 10, 2), Box(-2, -10, 2, 10)));
}

TEST(PolygonsIntersectWhenCrossedWithoutAnyPointInside) {
    // Off-center, so that not even the middle of a top edge is inside the other one.
    CHECK(PolygonsIntersect(Box(-10, -2, 10, 2), Box(4, -10, 8, 10)));
    CHECK(PolygonsIntersect(Box(4, -10, 8, 10), Box(-10, -2, 10, 2)));
}

TEST(PolygonsIntersectWhenCrossedDiagonally) {
    PhotoPolygon bar = Box(-20, -2, 20, 2);
    PhotoPolygon tilted = bar;
    for (PointF& point : tilted) {
        point = RotatePoint(60, point, {8, 0});
    }
    CHECK(PolygonsIntersect(bar, tilted));
}

TEST(PolygonsDoNotIntersectWhenOnlyBoundingBoxesOverlap) {
    // Two tilted bars side by side: each one's corners fall inside the other's bounding box.
    PhotoPolygon first = Box(-30, -3, 30, 3);
    PhotoPolygon second = Box(-30, 9, 30, 15);
    for (PointF& point : first) {
        point = RotatePoint(45, point, {0, 0});
    }
    for (PointF& point : second) {
        point = RotatePoint(45, point, {0, 0});
    }
    CHECK(!PolygonsIntersect(first, second));
}

TEST(PolygonsDoNotIntersectWhenOnlyTouching) {
    CHECK(!PolygonsIntersect(Box(0, 0, 10, 10), Box(10, 0, 20, 10)));
}
