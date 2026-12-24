// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/crop_model.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// A 3x2 picture with a different value in every pixel:
//   1 2 3
//   4 5 6
PixelBuffer MakePicture() {
    PixelBuffer image;
    image.width = 3;
    image.height = 2;
    image.pixels = {1, 2, 3, 4, 5, 6};
    return image;
}

}  // namespace

TEST(RotateRightMovesPixels) {
    const PixelBuffer result = ApplyTransform(MakePicture(), PictureTransform::RotateRight);
    CHECK(result.width == 2 && result.height == 3);
    CHECK((result.pixels == std::vector<std::uint32_t>{4, 1, 5, 2, 6, 3}));
}

TEST(RotateLeftMovesPixels) {
    const PixelBuffer result = ApplyTransform(MakePicture(), PictureTransform::RotateLeft);
    CHECK(result.width == 2 && result.height == 3);
    CHECK((result.pixels == std::vector<std::uint32_t>{3, 6, 2, 5, 1, 4}));
}

TEST(FlipsMovePixels) {
    CHECK((ApplyTransform(MakePicture(), PictureTransform::FlipHorizontal).pixels ==
           std::vector<std::uint32_t>{3, 2, 1, 6, 5, 4}));
    CHECK((ApplyTransform(MakePicture(), PictureTransform::FlipVertical).pixels ==
           std::vector<std::uint32_t>{4, 5, 6, 1, 2, 3}));
}

TEST(TransformRectFollowsThePixels) {
    // The pixel with value 2 is at (1, 0) in the source.
    const PixelRect pixel{1, 0, 1, 1};
    const struct {
        PictureTransform transform;
        std::uint32_t value = 2;
    } cases[] = {{PictureTransform::RotateRight},
                 {PictureTransform::RotateLeft},
                 {PictureTransform::FlipHorizontal},
                 {PictureTransform::FlipVertical}};
    for (const auto& item : cases) {
        const PixelBuffer result = ApplyTransform(MakePicture(), item.transform);
        const PixelRect moved = TransformRect(pixel, 3, 2, item.transform);
        CHECK(result.pixels[static_cast<size_t>(moved.y) * result.width + moved.x] == item.value);
    }
}

TEST(FourRightRotationsRestoreTheSelection) {
    CropSelection selection;
    selection.SetImageSize(400, 300);
    selection.SetBounds({10, 20, 100, 50});
    for (int i = 0; i < 4; ++i) {
        selection.Transform(PictureTransform::RotateRight);
    }
    CHECK(selection.imageWidth() == 400 && selection.imageHeight() == 300);
    CHECK((selection.Bounds() == PixelRect{10, 20, 100, 50}));
}

TEST(RotationWithoutSelectionKeepsItEmpty) {
    CropSelection selection;
    selection.SetImageSize(400, 300);
    selection.Transform(PictureTransform::RotateLeft);
    CHECK(!selection.IsCropped());
    CHECK(selection.imageWidth() == 300);
}

TEST(SelectionIsClampedToThePicture) {
    CropSelection selection;
    selection.SetImageSize(100, 80);
    selection.BeginDraw({-20, -10});
    selection.ContinueDraw({50, 500});
    CHECK((selection.Bounds() == PixelRect{0, 0, 50, 80}));
}

TEST(SelectionCanBeDrawnBackwards) {
    CropSelection selection;
    selection.SetImageSize(100, 80);
    selection.BeginDraw({60, 50});
    selection.ContinueDraw({10, 20});
    CHECK((selection.Bounds() == PixelRect{10, 20, 50, 30}));
}

TEST(EmptySelectionMeansWholePicture) {
    CropSelection selection;
    selection.SetImageSize(100, 80);
    selection.BeginDraw({30, 30});
    CHECK(!selection.IsCropped());
    CHECK((selection.Ratio() == CropRatio{}));
}

TEST(RatioRoundTrip) {
    CropSelection selection;
    selection.SetImageSize(1000, 500);
    selection.SetBounds({100, 50, 400, 200});
    const CropRatio ratio = selection.Ratio();
    CHECK_NEAR(ratio.x, 0.1f, 0.0001f);
    CHECK_NEAR(ratio.height, 0.4f, 0.0001f);
    selection.Clear();
    selection.SetRatio(ratio);
    CHECK((selection.Bounds() == PixelRect{100, 50, 400, 200}));
}

TEST(ShapeOfAPhotoIsTheSelectionOrTheWholePicture) {
    CropSelection selection;
    selection.SetImageSize(1000, 200);
    CHECK(!selection.HasAcceptableShape());  // 5:1 without a selection
    selection.SetBounds({100, 0, 800, 200});
    CHECK(selection.HasAcceptableShape());
    selection.SetBounds({100, 0, 801, 200});
    CHECK(!selection.HasAcceptableShape());
    // Drawn as the mouse does: a thin line across a picture that has a fine shape.
    selection.SetImageSize(300, 400);
    CHECK(selection.HasAcceptableShape());
    selection.BeginDraw({10, 100});
    selection.ContinueDraw({290, 150});
    CHECK(!selection.HasAcceptableShape());
    selection.ContinueDraw({290, 170});
    CHECK(selection.HasAcceptableShape());
    // Turning keeps the shape.
    selection.SetBounds({0, 0, 50, 201});
    selection.Transform(PictureTransform::RotateRight);
    CHECK((selection.Bounds() == PixelRect{199, 0, 201, 50}));
    CHECK(!selection.HasAcceptableShape());
    selection.Clear();
    CHECK(selection.HasAcceptableShape());
}

TEST(HandleMovesOnlyItsSides) {
    CropSelection selection;
    selection.SetImageSize(200, 200);
    selection.SetBounds({50, 50, 100, 100});
    selection.BeginHandleDrag();
    selection.DragHandle(CropHandle::MiddleRight, {120, 999});
    CHECK((selection.Bounds() == PixelRect{50, 50, 70, 100}));
    selection.DragHandle(CropHandle::TopLeft, {60, 70});
    CHECK((selection.Bounds() == PixelRect{60, 70, 60, 80}));
}

TEST(HandleCanCrossTheOppositeSide) {
    CropSelection selection;
    selection.SetImageSize(200, 200);
    selection.SetBounds({50, 50, 100, 100});
    selection.BeginHandleDrag();
    selection.DragHandle(CropHandle::MiddleLeft, {180, 0});
    CHECK((selection.Bounds() == PixelRect{150, 50, 30, 100}));
}

TEST(MoveStaysInsidePicture) {
    CropSelection selection;
    selection.SetImageSize(200, 100);
    selection.SetBounds({10, 10, 50, 50});
    selection.MoveBy(-100, 500);
    CHECK((selection.Bounds() == PixelRect{0, 50, 50, 50}));
    selection.MoveBy(1000, -1000);
    CHECK((selection.Bounds() == PixelRect{150, 0, 50, 50}));
}

// A handle may go far outside the picture; the selection ends at its edge, and
// that is what moves afterwards.
TEST(MoveAfterAHandleWentOutsideKeepsTheSize) {
    CropSelection selection;
    selection.SetImageSize(200, 100);
    selection.SetBounds({100, 50, 60, 30});
    selection.BeginHandleDrag();
    selection.DragHandle(CropHandle::BottomRight, {900, 700});
    CHECK((selection.Bounds() == PixelRect{100, 50, 100, 50}));
    selection.MoveBy(-3, -2);
    CHECK((selection.Bounds() == PixelRect{97, 48, 100, 50}));

    selection.SetBounds({100, 50, 60, 30});
    selection.BeginHandleDrag();
    selection.DragHandle(CropHandle::TopLeft, {-900, -700});
    CHECK((selection.Bounds() == PixelRect{0, 0, 160, 80}));
    selection.MoveBy(5, 4);
    CHECK((selection.Bounds() == PixelRect{5, 4, 160, 80}));
}

TEST(MoveAfterDrawingPastTheEdgeKeepsTheSize) {
    CropSelection selection;
    selection.SetImageSize(200, 100);
    selection.BeginDraw({100, 50});
    selection.ContinueDraw({900, 700});
    CHECK((selection.Bounds() == PixelRect{100, 50, 100, 50}));
    selection.MoveBy(-3, -2);
    CHECK((selection.Bounds() == PixelRect{97, 48, 100, 50}));

    selection.BeginDraw({-900, -700});
    selection.ContinueDraw({50, 40});
    CHECK((selection.Bounds() == PixelRect{0, 0, 50, 40}));
    selection.MoveBy(5, 4);
    CHECK((selection.Bounds() == PixelRect{5, 4, 50, 40}));
}

// Half of an odd side is rounded up twice: for where the selection starts and
// for how long it is.
TEST(MoveAfterARoundedRatioKeepsTheSize) {
    CropSelection selection;
    selection.SetImageSize(301, 301);
    selection.SetRatio({0.5f, 0.5f, 0.5f, 0.5f});
    CHECK((selection.Bounds() == PixelRect{151, 151, 150, 150}));
    selection.MoveBy(-1, -1);
    CHECK((selection.Bounds() == PixelRect{150, 150, 150, 150}));
}

TEST(FitZoomUsesTheTighterSide) {
    CHECK_NEAR(static_cast<float>(FitZoom(1000, 500, 530, 900, 15)), 0.5f, 0.0001f);
    CHECK_NEAR(static_cast<float>(FitZoom(500, 1000, 900, 530, 15)), 0.5f, 0.0001f);
}

TEST(FingersZoomByHowFarTheySpread) {
    CHECK_NEAR(ZoomByFingers(0.5, 2), 1.0, 1e-9);
    CHECK_NEAR(ZoomByFingers(2, 0.25), 0.5, 1e-9);
    CHECK(ZoomByFingers(1.5, 1) == 1.5);
    // Not below the smallest zoom, and not beyond the largest for fingers.
    CHECK(ZoomByFingers(0.02, 0.1) == kMinCropZoom);
    CHECK(ZoomByFingers(20, 4) == kMaxFingerZoom);
    // The keys zoom in further. From there, fingers zoom out and not in.
    CHECK(ZoomByFingers(40, 2) == 40);
    CHECK_NEAR(ZoomByFingers(40, 0.5), 20, 1e-9);
    // Fingers of which nothing is known change nothing.
    CHECK(ZoomByFingers(1.5, 0) == 1.5);
    CHECK(ZoomByFingers(1.5, -1) == 1.5);
}

TEST(ZoomByPixelsChangesLongerSide) {
    const double zoom = ZoomByPixels(0.5, 1000, 400, 100);
    CHECK_NEAR(static_cast<float>(1000 * zoom), 600.0f, 0.01f);
    CHECK(ZoomByPixels(0.02, 100, 100, -100) >= kMinCropZoom);
}

TEST(ZoomIsRoundedToTenthsOfAPercent) {
    CHECK(TenthsOfPercent(1) == 1000);
    CHECK(TenthsOfPercent(kMinCropZoom) == 10);
    CHECK(TenthsOfPercent(0.42662) == 427);
    // Not 99 and ten tenths.
    CHECK(TenthsOfPercent(0.99962) == 1000);
}

TEST(MovedSelectionKeepsItsLeadingEdgeInView) {
    // A 100 pixel selection in a 400 pixel view.
    CHECK(CoordinateToKeepInView(300, 320, 280, 380, 400) == 380);  // forward: the far edge
    CHECK(CoordinateToKeepInView(320, 300, 20, 120, 400) == 20);    // back: the near edge
    // A pointer that stays on this axis keeps the near edge.
    CHECK(CoordinateToKeepInView(300, 300, 280, 380, 400) == 280);
}

TEST(SelectionWiderThanTheViewFollowsThePointer) {
    CHECK(CoordinateToKeepInView(300, 320, -50, 350, 400) == 320);
    CHECK(CoordinateToKeepInView(320, 300, -50, 450, 400) == 300);
}
