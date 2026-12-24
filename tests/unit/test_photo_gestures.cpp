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

// Two fingers on a photo at (1000, 500), beside each other at its middle.
TEST(TwoFingersThatSpreadMakeAPhotoLarger) {
    const TwoFingerDrag drag = BeginTwoFingerDrag(Placement(200, 30), {960, 500}, {1040, 500});
    const PhotoPlacement larger = ContinueTwoFingerDrag(drag, {940, 500}, {1060, 500}, 1000);
    CHECK_NEAR(larger.sideLength, 300, 0.01);
    CHECK_NEAR(larger.angle, 30, 0.01);
    CHECK_NEAR(larger.centerX, 1000, 0.01);
    CHECK_NEAR(larger.centerY, 500, 0.01);
    const PhotoPlacement smaller = ContinueTwoFingerDrag(drag, {970, 500}, {1030, 500}, 1000);
    CHECK_NEAR(smaller.sideLength, 150, 0.01);
    // Not beyond the largest size, and not below the smallest.
    CHECK(ContinueTwoFingerDrag(drag, {900, 500}, {1100, 500}, 360).sideLength == 360);
    CHECK(ContinueTwoFingerDrag(drag, {995, 500}, {1005, 500}, 360).sideLength == kMinSideLength);
    // Fingers that have not moved change nothing.
    const PhotoPlacement same = ContinueTwoFingerDrag(drag, {960, 500}, {1040, 500}, 1000);
    CHECK_NEAR(same.sideLength, 200, 0.001);
    CHECK_NEAR(same.angle, 30, 0.001);
}

TEST(TwoFingersThatTurnTurnAPhoto) {
    const TwoFingerDrag drag = BeginTwoFingerDrag(Placement(200, 30), {960, 500}, {1040, 500});
    // The second finger goes from the right of the first to below it: a quarter, clockwise.
    const PhotoPlacement turned = ContinueTwoFingerDrag(drag, {1000, 460}, {1000, 540}, 1000);
    CHECK_NEAR(turned.angle, 120, 0.01);
    CHECK_NEAR(turned.sideLength, 200, 0.01);
    CHECK_NEAR(turned.centerX, 1000, 0.01);
    CHECK_NEAR(turned.centerY, 500, 0.01);
    // The other way, past zero.
    const PhotoPlacement back = ContinueTwoFingerDrag(drag, {1000, 540}, {1000, 460}, 1000);
    CHECK_NEAR(back.angle, 300, 0.01);
}

TEST(TwoFingersTakeAPhotoAlong) {
    const TwoFingerDrag drag = BeginTwoFingerDrag(Placement(200, 30), {960, 500}, {1040, 500});
    const PhotoPlacement moved = ContinueTwoFingerDrag(drag, {1010, 520}, {1090, 520}, 1000);
    CHECK_NEAR(moved.centerX, 1050, 0.01);
    CHECK_NEAR(moved.centerY, 520, 0.01);
    CHECK_NEAR(moved.sideLength, 200, 0.01);
    CHECK_NEAR(moved.angle, 30, 0.01);
}

// The fingers are beside the middle of the photo, which is 60 to the left of their middle and
// 30 above it. Twice as far apart and a quarter turned, it is 60 to the right and 120 above.
TEST(WhatWasBetweenTwoFingersStaysBetweenThem) {
    const TwoFingerDrag drag = BeginTwoFingerDrag(Placement(100), {1020, 530}, {1100, 530});
    const PhotoPlacement changed = ContinueTwoFingerDrag(drag, {1060, 450}, {1060, 610}, 1000);
    CHECK_NEAR(changed.sideLength, 200, 0.01);
    CHECK_NEAR(changed.angle, 90, 0.01);
    CHECK_NEAR(changed.centerX, 1060 + 60, 0.01);
    CHECK_NEAR(changed.centerY, 530 - 120, 0.01);
    // A photo that cannot grow that much stays under the fingers by the size that it has.
    const PhotoPlacement held = ContinueTwoFingerDrag(drag, {1060, 450}, {1060, 610}, 150);
    CHECK_NEAR(held.sideLength, 150, 0.01);
    CHECK_NEAR(held.centerX, 1060 + 45, 0.01);
    CHECK_NEAR(held.centerY, 530 - 90, 0.01);
}

// Two fingers at nearly one place have no direction and no distance to speak of.
TEST(TwoFingersAtOnePlaceOnlyMoveAPhoto) {
    const TwoFingerDrag drag = BeginTwoFingerDrag(Placement(200, 30), {1000, 500}, {1004, 500});
    const PhotoPlacement moved = ContinueTwoFingerDrag(drag, {1100, 500}, {1100, 620}, 1000);
    CHECK_NEAR(moved.sideLength, 200, 0.01);
    CHECK_NEAR(moved.angle, 30, 0.01);
    CHECK_NEAR(moved.centerX, 1000 + 98, 0.01);
    CHECK_NEAR(moved.centerY, 500 + 60, 0.01);
    // Nor do fingers that come to one place.
    const TwoFingerDrag apart = BeginTwoFingerDrag(Placement(200, 30), {960, 500}, {1040, 500});
    const PhotoPlacement together = ContinueTwoFingerDrag(apart, {1000, 500}, {1002, 500}, 1000);
    CHECK_NEAR(together.sideLength, 200, 0.01);
    CHECK_NEAR(together.angle, 30, 0.01);
}

// A photo of 200 logical pixels at 150% is 300 pixels long, and its corners are no farther than
// 212 pixels from its middle: half a pixel there is a turn by 0.135 degrees.
TEST(PhotoStaysAsItIsForWhatWouldChangeItByLessThanHalfAPixel) {
    const PhotoPlacement current = Placement(200, 30);
    PhotoPlacement asked = current;
    asked.sideLength = 200.3f;  // 0.45 pixels at 150%
    asked.angle = 30.12f;
    asked.centerX += 0.4;
    asked.centerY -= 0.4;
    const PhotoPlacement steady = SteadyPlacement(current, asked, 1.5f);
    CHECK(steady.sideLength == current.sideLength);
    CHECK(steady.angle == current.angle);
    CHECK(steady.centerX == current.centerX && steady.centerY == current.centerY);
}

TEST(PhotoTakesWhatChangesItByHalfAPixelOrMore) {
    const PhotoPlacement current = Placement(200, 30);
    PhotoPlacement asked = current;
    asked.sideLength = 200.4f;  // 0.6 pixels at 150%, 0.4 at 100%
    CHECK(SteadyPlacement(current, asked, 1.5f).sideLength == asked.sideLength);
    CHECK(SteadyPlacement(current, asked, 1.0f).sideLength == current.sideLength);

    asked = current;
    asked.angle = 30.15f;
    CHECK(SteadyPlacement(current, asked, 1.5f).angle == asked.angle);
    // Around the full circle too.
    PhotoPlacement nearZero = current;
    nearZero.angle = 359.95f;
    asked = nearZero;
    asked.angle = 0.02f;
    CHECK(SteadyPlacement(nearZero, asked, 1.5f).angle == nearZero.angle);
    asked.angle = 0.2f;
    CHECK(SteadyPlacement(nearZero, asked, 1.5f).angle == asked.angle);

    // One of the two directions is enough for the place, and each of the three stands for
    // itself.
    asked = current;
    asked.centerY += 0.5;
    asked.centerX += 0.1;
    const PhotoPlacement moved = SteadyPlacement(current, asked, 1.5f);
    CHECK(moved.centerY == asked.centerY && moved.centerX == asked.centerX);
    CHECK(moved.sideLength == current.sideLength && moved.angle == current.angle);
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
