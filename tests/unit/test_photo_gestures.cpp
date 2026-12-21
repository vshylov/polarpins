// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo_gestures.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

PhotoPlacement Placement(float side, float angle = 0) {
    PhotoPlacement placement;
    placement.centerX = 1000;
    placement.centerY = 500;
    placement.sideLength = side;
    placement.angle = angle;
    return placement;
}

PhotoLayout LayoutOf(const PhotoPlacement& placement) {
    return ComputePhotoLayout(placement, PhotoStyle{}, 1.0f, 1.0f);
}

// How far the grip is from the center along the photo's own horizontal axis.
float GripDistance(const PhotoPlacement& placement) {
    const PhotoLayout layout = LayoutOf(placement);
    return layout.gripPoint.x - layout.center.x;
}

}  // namespace

TEST(GripDragWithoutMovingKeepsThePhoto) {
    const PhotoPlacement placement = Placement(250, 30);
    const PhotoLayout layout = LayoutOf(placement);
    const GripDrag drag = BeginGripDrag(placement, layout, 1180, 420);
    const auto result = ContinueGripDrag(drag, placement, layout, 1180, 420, 0);
    CHECK(result.has_value());
    CHECK_NEAR(result->angle, 30, 1e-3);
    CHECK_NEAR(result->sideLength, 250, 1e-3);
    CHECK(result->centerX == placement.centerX && result->centerY == placement.centerY);
}

TEST(GripDragTurnsWithThePointer) {
    const PhotoPlacement placement = Placement(250, 10);
    const PhotoLayout layout = LayoutOf(placement);
    // From the right of the center to below it is a quarter turn clockwise on the screen.
    const GripDrag drag = BeginGripDrag(placement, layout, 1200, 500);
    const auto turned = ContinueGripDrag(drag, placement, layout, 1000, 700, 0);
    CHECK(turned.has_value());
    CHECK_NEAR(turned->angle, 100, 1e-3);
    CHECK_NEAR(turned->sideLength, 250, 1e-3);
    // A turn past the start wraps around.
    const auto back = ContinueGripDrag(drag, placement, layout, 1000, 300, 0);
    CHECK_NEAR(back->angle, 280, 1e-3);
}

TEST(GripDragScalesWithTheDistanceFromTheCenter) {
    const PhotoPlacement placement = Placement(200);
    const PhotoLayout layout = LayoutOf(placement);
    // The pointer grabbed the photo a little outside the grip.
    const double start = GripDistance(placement) + 10;
    const GripDrag drag = BeginGripDrag(placement, layout, 1000 + start, 500);
    const auto larger = ContinueGripDrag(drag, placement, layout, 1000 + start * 1.5, 500, 0);
    CHECK_NEAR(larger->sideLength, 300, 1e-2);
    const auto smaller = ContinueGripDrag(drag, placement, layout, 1000 + start * 0.5, 500, 0);
    CHECK_NEAR(smaller->sideLength, 100, 1e-2);
}

TEST(GripDragKeepsTheSizeWithinLimits) {
    const PhotoPlacement placement = Placement(200);
    const PhotoLayout layout = LayoutOf(placement);
    const double start = GripDistance(placement);
    const GripDrag drag = BeginGripDrag(placement, layout, 1000 + start, 500);
    CHECK_NEAR(ContinueGripDrag(drag, placement, layout, 1000 + start * 3, 500, 400)->sideLength,
               400, 1e-3);
    CHECK_NEAR(ContinueGripDrag(drag, placement, layout, 1000 + start * 0.1, 500, 400)->sideLength,
               kMinSideLength, 1e-3);
}

TEST(GripDragNeedsDistanceFromTheCenter) {
    const PhotoPlacement placement = Placement(200);
    const PhotoLayout layout = LayoutOf(placement);
    // Grabbed right at the center, the pointer gives no scale to compare with.
    const GripDrag drag = BeginGripDrag(placement, layout, 1000, 500);
    CHECK(!ContinueGripDrag(drag, placement, layout, 1100, 500, 0).has_value());
}

TEST(WheelTurnsThePhotoInSteps) {
    const PhotoPlacement placement = Placement(250, 5);
    CHECK_NEAR(RollWheel(placement, WheelGesture::Turn, 120, 0).angle, 355, 1e-3);
    CHECK_NEAR(RollWheel(placement, WheelGesture::Turn, -120, 0).angle, 15, 1e-3);
    // The size of the turn does not matter, only its direction.
    CHECK_NEAR(RollWheel(placement, WheelGesture::Turn, 30, 0).angle, 355, 1e-3);
    CHECK(RollWheel(placement, WheelGesture::Turn, 120, 0).sideLength == 250);
}

TEST(WheelResizesThePhotoWithinLimits) {
    CHECK_NEAR(RollWheel(Placement(250), WheelGesture::Resize, 120, 0).sideLength, 270, 1e-3);
    CHECK_NEAR(RollWheel(Placement(250), WheelGesture::Resize, -120, 0).sideLength, 230, 1e-3);
    CHECK_NEAR(RollWheel(Placement(390), WheelGesture::Resize, 120, 400).sideLength, 400, 1e-3);
    CHECK_NEAR(RollWheel(Placement(80), WheelGesture::Resize, -120, 0).sideLength, kMinSideLength,
               1e-3);
    CHECK(RollWheel(Placement(250, 40), WheelGesture::Resize, 120, 0).angle == 40);
}

TEST(WheelWithoutATurnChangesNothing) {
    const PhotoPlacement placement = Placement(250, 40);
    CHECK(RollWheel(placement, WheelGesture::Turn, 0, 0).angle == 40);
    CHECK(RollWheel(placement, WheelGesture::Resize, 0, 0).sideLength == 250);
}
