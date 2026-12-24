// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cmath>
#include <vector>

#include "core/crop_view.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

CropView MakeView(int imageWidth, int imageHeight, double zoom, int viewWidth, int viewHeight,
                  int scrollX = 0, int scrollY = 0) {
    return {imageWidth, imageHeight, zoom, scrollX, scrollY, viewWidth, viewHeight};
}

}  // namespace

TEST(SmallPictureIsCenteredInTheView) {
    CHECK((MakeView(200, 100, 1, 400, 300).ImageRect() == ScreenRect{100, 100, 300, 200}));
}

TEST(LargePictureIsScrolled) {
    CHECK((MakeView(1000, 500, 1, 400, 300, 50, 20).ImageRect() == ScreenRect{-50, -20, 950, 480}));
}

TEST(ZoomedSizeIsTruncated) {
    const CropView view = MakeView(333, 101, 0.5, 400, 300);
    CHECK(view.ZoomedWidth() == 166);
    CHECK(view.ZoomedHeight() == 50);
}

TEST(SelectionMapsToTheZoomedPicture) {
    // 500x250 on screen, centered at 50, 75.
    const CropView view = MakeView(1000, 500, 0.5, 600, 400);
    CHECK((view.ToClient(PixelRect{100, 50, 200, 100}) == ScreenRect{100, 100, 200, 150}));
    CHECK((view.ToClient(PixelRect{0, 0, 1000, 500}) == view.ImageRect()));
}

// The line around the selection would tremble on one side while the other
// side is dragged.
TEST(EdgeOfTheSelectionStaysWhileTheOppositeOneMoves) {
    const CropView view = MakeView(300, 400, 0.7425, 600, 400);
    const ScreenRect before = view.ToClient(PixelRect{75, 100, 150, 200});
    for (int moved = 0; moved < 40; ++moved) {
        const ScreenRect after =
            view.ToClient(PixelRect{75 + moved, 100 + moved, 150 - moved, 200 - moved});
        CHECK(after.right == before.right && after.bottom == before.bottom);
    }
}

TEST(SelectionWithoutAPictureIsEmpty) {
    const ScreenRect rect = MakeView(0, 0, 1, 400, 300).ToClient(PixelRect{10, 10, 50, 50});
    CHECK(rect.width() == 0 && rect.height() == 0);
}

TEST(ClientPointsMapBackToThePicture) {
    const CropView view = MakeView(1000, 500, 0.5, 600, 400);
    const PointF corner = view.ToImage({50, 75});
    CHECK_NEAR(corner.x, 0, 0.001);
    CHECK_NEAR(corner.y, 0, 0.001);
    const PointF inside = view.ToImage({100, 100});
    CHECK_NEAR(inside.x, 100, 0.001);
    CHECK_NEAR(inside.y, 50, 0.001);
    const PointF end = view.ToImage({550, 325});
    CHECK_NEAR(end.x, 1000, 0.001);
    CHECK_NEAR(end.y, 500, 0.001);
}

TEST(PictureBelowOnePixelStillMapsToFinitePoints) {
    const PointF point = MakeView(50, 50, kMinCropZoom, 400, 300).ToImage({10, 10});
    CHECK(std::isfinite(point.x) && std::isfinite(point.y));
    CHECK((MakeView(0, 0, 1, 400, 300).ToImage({10, 10}).x == 0));
}

TEST(ZoomKeepsTheMiddleOfTheView) {
    const CropView before = MakeView(1000, 1000, 1, 400, 400, 300, 300);
    const CropView after = ZoomAroundCenter(before, 2);
    CHECK(after.zoom == 2);
    CHECK(after.scrollX == 800 && after.scrollY == 800);
    const PointF middleBefore = before.ToImage({200, 200});
    const PointF middleAfter = after.ToImage({200, 200});
    CHECK_NEAR(middleAfter.x, middleBefore.x, 0.001);
    CHECK_NEAR(middleAfter.y, middleBefore.y, 0.001);
}

TEST(ZoomStopsAtTheSmallestZoom) {
    CHECK(ZoomAroundCenter(MakeView(1000, 1000, 1, 400, 400), 0).zoom == kMinCropZoom);
    CHECK(ZoomAround(MakeView(1000, 1000, 1, 400, 400), 0, {10, 10}, {10, 10}).zoom ==
          kMinCropZoom);
}

// Two fingers on the picture: what is under them stays under them.
TEST(ZoomAroundKeepsThePointOfThePictureUnderTheFingers) {
    const CropView before = MakeView(1000, 800, 1, 400, 300, 200, 100);
    const ScreenPoint fingers{100, 50};
    const PointF under = before.ToImage(fingers);

    // They spread and stay where they are.
    const CropView twice = ZoomAround(before, 2, fingers, fingers);
    CHECK(twice.zoom == 2);
    CHECK((twice.scrollX == 500 && twice.scrollY == 250));
    CHECK_NEAR(twice.ToImage(fingers).x, under.x, 0.5);
    CHECK_NEAR(twice.ToImage(fingers).y, under.y, 0.5);

    // They move together, and the picture goes along.
    const ScreenPoint moved{130, 30};
    const CropView dragged = ZoomAround(before, 1, fingers, moved);
    CHECK(dragged.zoom == 1);
    CHECK((dragged.scrollX == 170 && dragged.scrollY == 120));
    CHECK_NEAR(dragged.ToImage(moved).x, under.x, 0.5);
    CHECK_NEAR(dragged.ToImage(moved).y, under.y, 0.5);

    // Both at once, as fingers do.
    const CropView both = ZoomAround(before, 0.5, fingers, moved);
    CHECK_NEAR(both.ToImage(moved).x, under.x, 1.0);
    CHECK_NEAR(both.ToImage(moved).y, under.y, 1.0);
}

// A picture smaller than the view lies in its middle, and does so no longer once it is zoomed
// beyond the view.
TEST(ZoomAroundTakesAPictureOutOfTheMiddleOfTheView) {
    const CropView small = MakeView(200, 100, 1, 400, 300);
    const ScreenPoint fingers{150, 120};
    const PointF under = small.ToImage(fingers);
    CHECK_NEAR(under.x, 50, 0.001);
    CHECK_NEAR(under.y, 20, 0.001);
    const CropView zoomed = ZoomAround(small, 4, fingers, fingers);
    CHECK_NEAR(zoomed.ToImage(fingers).x, under.x, 0.5);
    CHECK_NEAR(zoomed.ToImage(fingers).y, under.y, 0.5);
    // Still smaller than the view one way: the scroll position there is clamped by the caller.
    const CropView wide = ZoomAround(small, 2.5, fingers, fingers);
    CHECK_NEAR(wide.ToImage(fingers).x, under.x, 0.5);
}

TEST(ScrollRevealsOnlyPointsOutsideTheView) {
    const CropView view = MakeView(1000, 1000, 1, 400, 300);
    CHECK((ScrollToReveal(view, {200, 150}) == ScreenPoint{0, 0}));
    CHECK((ScrollToReveal(view, {400, 300}) == ScreenPoint{0, 0}));
    CHECK((ScrollToReveal(view, {-10, 50}) == ScreenPoint{-10, 0}));
    CHECK((ScrollToReveal(view, {50, -20}) == ScreenPoint{0, -20}));
    CHECK((ScrollToReveal(view, {410, 330}) == ScreenPoint{10, 30}));
}

TEST(HandlesSitOnTheSelectionEdges) {
    const CropView view = MakeView(1000, 1000, 1, 1000, 1000);
    const ScreenRect selection{100, 200, 300, 400};
    CHECK(
        (CropHandleRect(view, selection, CropHandle::TopLeft, 6) == ScreenRect{97, 197, 103, 203}));
    CHECK((CropHandleRect(view, selection, CropHandle::TopCenter, 6) ==
           ScreenRect{197, 197, 203, 203}));
    CHECK((CropHandleRect(view, selection, CropHandle::MiddleRight, 6) ==
           ScreenRect{297, 297, 303, 303}));
    CHECK((CropHandleRect(view, selection, CropHandle::BottomRight, 6) ==
           ScreenRect{297, 397, 303, 403}));
}

TEST(HandlesStayInsideThePicture) {
    const CropView view = MakeView(1000, 1000, 1, 1000, 1000);
    const ScreenRect whole = view.ImageRect();
    CHECK((CropHandleRect(view, whole, CropHandle::TopLeft, 6) == ScreenRect{0, 0, 6, 6}));
    CHECK((CropHandleRect(view, whole, CropHandle::BottomRight, 6) ==
           ScreenRect{994, 994, 1000, 1000}));
}

// A handle lies on the edge of the selection, half of it outside, also where
// that edge is the picture's own: the view shows room around a small picture.
TEST(HandlesOfASmallPictureReachIntoTheRoomAroundIt) {
    const CropView view = MakeView(200, 100, 1, 400, 300);
    const ScreenRect whole = view.ImageRect();
    CHECK((whole == ScreenRect{100, 100, 300, 200}));
    CHECK((CropHandleRect(view, whole, CropHandle::TopLeft, 14) == ScreenRect{93, 93, 107, 107}));
    CHECK((CropHandleRect(view, whole, CropHandle::BottomRight, 14) ==
           ScreenRect{293, 193, 307, 207}));
}

TEST(HandlesStayInsideTheView) {
    // Three pixels of room on every side, less than half a handle.
    const CropView view = MakeView(394, 294, 1, 400, 300);
    const ScreenRect whole = view.ImageRect();
    CHECK((CropHandleRect(view, whole, CropHandle::TopLeft, 14) == ScreenRect{0, 0, 14, 14}));
    CHECK((CropHandleRect(view, whole, CropHandle::BottomRight, 14) ==
           ScreenRect{386, 286, 400, 300}));
}

TEST(HandlesOfAScrolledPictureStayInsideIt) {
    // Wider than the view and scrolled, but not as tall: -50..950 by 100..200.
    const CropView view = MakeView(1000, 100, 1, 400, 300, 50, 0);
    const ScreenRect whole = view.ImageRect();
    CHECK((CropHandleRect(view, whole, CropHandle::TopLeft, 14) == ScreenRect{-50, 93, -36, 107}));
    CHECK((CropHandleRect(view, whole, CropHandle::BottomRight, 14) ==
           ScreenRect{936, 193, 950, 207}));
}

TEST(HandleTargetIsLargerThanTheBox) {
    const CropView view = MakeView(1000, 1000, 1, 1000, 1000);
    const ScreenRect selection{100, 200, 300, 400};
    // The top-left box is 97..103, its target 96..104 without the far edges.
    CHECK(CropHandleAt(view, selection, {96, 196}, 6, 1) == CropHandle::TopLeft);
    CHECK(CropHandleAt(view, selection, {103, 203}, 6, 1) == CropHandle::TopLeft);
    CHECK(CropHandleAt(view, selection, {95, 196}, 6, 1) == CropHandle::None);
    CHECK(CropHandleAt(view, selection, {104, 204}, 6, 1) == CropHandle::None);
    CHECK(CropHandleAt(view, selection, {200, 300}, 6, 1) == CropHandle::None);
    CHECK(CropHandleAt(view, selection, {300, 400}, 6, 1) == CropHandle::BottomRight);
}

TEST(LastHandleWinsOnATinySelection) {
    const CropView view = MakeView(1000, 1000, 1, 1000, 1000);
    CHECK(CropHandleAt(view, {100, 100, 102, 102}, {100, 100}, 6, 1) == CropHandle::BottomRight);
}

TEST(HandleHasItsPlaceOnTheEdgeOfTheSelection) {
    const ScreenRect selection{100, 200, 300, 400};
    CHECK((CropHandlePlace(selection, CropHandle::TopLeft) == ScreenPoint{100, 200}));
    CHECK((CropHandlePlace(selection, CropHandle::TopCenter) == ScreenPoint{200, 200}));
    CHECK((CropHandlePlace(selection, CropHandle::MiddleRight) == ScreenPoint{300, 300}));
    CHECK((CropHandlePlace(selection, CropHandle::BottomLeft) == ScreenPoint{100, 400}));
    CHECK((CropHandlePlace(selection, CropHandle::BottomRight) == ScreenPoint{300, 400}));
}

// A finger comes down near a handle more often than on it. Its target is the box of 14 with
// 15 more on each side: 22 from the place of the handle, where a pointer has 7.
TEST(FingerTakesAHandleFromFartherAwayThanAPointer) {
    const CropView view = MakeView(1000, 1000, 1, 1000, 1000);
    const ScreenRect selection{100, 200, 300, 400};
    // Inside the selection, where a pointer would move it.
    CHECK(CropHandleAt(view, selection, {118, 218}, 14, 0) == CropHandle::None);
    CHECK(CropHandleUnderFinger(view, selection, {118, 218}, 14, 15) == CropHandle::TopLeft);
    CHECK(CropHandleUnderFinger(view, selection, {121, 221}, 14, 15) == CropHandle::TopLeft);
    CHECK(CropHandleUnderFinger(view, selection, {122, 222}, 14, 15) == CropHandle::None);
    // Outside it, where a pointer would begin another selection.
    CHECK(CropHandleUnderFinger(view, selection, {80, 180}, 14, 15) == CropHandle::TopLeft);
    CHECK(CropHandleUnderFinger(view, selection, {78, 178}, 14, 15) == CropHandle::TopLeft);
    CHECK(CropHandleUnderFinger(view, selection, {77, 178}, 14, 15) == CropHandle::None);
    CHECK(CropHandleUnderFinger(view, selection, {320, 300}, 14, 15) == CropHandle::MiddleRight);
    CHECK(CropHandleUnderFinger(view, selection, {200, 385}, 14, 15) == CropHandle::BottomCenter);
    // Far from every handle.
    CHECK(CropHandleUnderFinger(view, selection, {200, 300}, 14, 15) == CropHandle::None);
    CHECK(CropHandleUnderFinger(view, selection, {150, 205}, 14, 15) == CropHandle::None);
    CHECK(CropHandleUnderFinger(view, selection, {500, 500}, 14, 15) == CropHandle::None);
}

// Where the targets of two handles overlap, the finger means the one that it is nearer to.
TEST(FingerTakesTheNearerOfTwoHandles) {
    const CropView view = MakeView(1000, 1000, 1, 1000, 1000);
    // The corners are 60 apart, and the middles of the sides lie 30 from them.
    const ScreenRect selection{100, 100, 160, 160};
    CHECK(CropHandleUnderFinger(view, selection, {112, 90}, 14, 15) == CropHandle::TopLeft);
    CHECK(CropHandleUnderFinger(view, selection, {118, 90}, 14, 15) == CropHandle::TopCenter);
    CHECK(CropHandleUnderFinger(view, selection, {148, 90}, 14, 15) == CropHandle::TopRight);
    CHECK(CropHandleUnderFinger(view, selection, {170, 128}, 14, 15) == CropHandle::MiddleRight);
    // As far from two of them, it is the later one, as under a pointer.
    CHECK(CropHandleUnderFinger(view, selection, {115, 90}, 14, 15) == CropHandle::TopCenter);
}

// With the whole reach, the targets would cover a small selection, and a finger could not move
// it. Inside the selection they end a quarter of its shorter side from the edge.
TEST(FingerCanStillMoveASmallSelection) {
    const CropView view = MakeView(1000, 1000, 1, 1000, 1000);
    const ScreenRect selection{100, 100, 180, 160};  // 80 by 60: the targets reach 15 into it
    CHECK(CropHandleUnderFinger(view, selection, {114, 114}, 14, 15) == CropHandle::TopLeft);
    CHECK(CropHandleUnderFinger(view, selection, {115, 115}, 14, 15) == CropHandle::None);
    CHECK(CropHandleUnderFinger(view, selection, {140, 130}, 14, 15) == CropHandle::None);
    CHECK(CropHandleUnderFinger(view, selection, {140, 114}, 14, 15) == CropHandle::TopCenter);
    CHECK(CropHandleUnderFinger(view, selection, {165, 145}, 14, 15) == CropHandle::BottomRight);
    // Outside it the reach is whole.
    CHECK(CropHandleUnderFinger(view, selection, {80, 80}, 14, 15) == CropHandle::TopLeft);
    // A selection too small for that keeps the boxes that a pointer has.
    const ScreenRect tiny{100, 100, 120, 120};
    CHECK(CropHandleUnderFinger(view, tiny, {102, 102}, 14, 15) == CropHandle::TopLeft);
    CHECK(CropHandleUnderFinger(view, tiny, {110, 110}, 14, 15) == CropHandle::None);
    CHECK(CropHandleUnderFinger(view, tiny, {90, 90}, 14, 15) == CropHandle::TopLeft);
}

TEST(CropBoardHeightFollowsThePicture) {
    CHECK(CropBoardClientHeight(4.0 / 3, 640, 800) == 480);
    CHECK(CropBoardClientHeight(4, 640, 800) == 320);    // at least half the width
    CHECK(CropBoardClientHeight(1, 640, 200) == 320);    // even past the limit
    CHECK(CropBoardClientHeight(0.5, 640, 800) == 768);  // at most 1.2 times the width
    CHECK(CropBoardClientHeight(0.5, 640, 600) == 600);
}

TEST(GridOfThirdsLiesAsFarFromBothEdges) {
    const std::vector<ScreenRect> lines = CropGridLines(CropGrid::Thirds, {10, 20, 310, 170}, 1);
    CHECK(lines.size() == 4);
    if (lines.size() == 4) {
        // 100 pixels before the first vertical line and after the second.
        CHECK((lines[0] == ScreenRect{110, 20, 111, 170}));
        CHECK((lines[1] == ScreenRect{209, 20, 210, 170}));
        CHECK((lines[2] == ScreenRect{10, 70, 310, 71}));
        CHECK((lines[3] == ScreenRect{10, 119, 310, 120}));
    }
}

TEST(GridOfTheGoldenRatioDividesAtAbout0382) {
    const std::vector<ScreenRect> lines =
        CropGridLines(CropGrid::GoldenRatio, {10, 20, 310, 170}, 1);
    CHECK(lines.size() == 4);
    if (lines.size() == 4) {
        CHECK((lines[0] == ScreenRect{124, 20, 125, 170}));  // 300 × 0.382 = 114.6
        CHECK((lines[1] == ScreenRect{195, 20, 196, 170}));
        CHECK((lines[2] == ScreenRect{10, 77, 310, 78}));  // 150 × 0.382 = 57.3
        CHECK((lines[3] == ScreenRect{10, 112, 310, 113}));
    }
}

TEST(GridLineThickerThanAPixelIsCenteredOnItsPlace) {
    const std::vector<ScreenRect> lines = CropGridLines(CropGrid::Thirds, {0, 0, 300, 300}, 2);
    CHECK(lines.size() == 4);
    if (lines.size() == 4) {
        CHECK((lines[0] == ScreenRect{99, 0, 101, 300}));
        CHECK((lines[1] == ScreenRect{199, 0, 201, 300}));
    }
}

TEST(GridHasNoLinesWhenOffOrWithoutRoom) {
    CHECK(CropGridLines(CropGrid::Off, {0, 0, 300, 300}, 1).empty());
    CHECK(CropGridLines(CropGrid::Thirds, {10, 10, 10, 300}, 1).empty());
    CHECK(CropGridLines(CropGrid::Thirds, {0, 0, 300, 300}, 0).empty());
}

TEST(GridFromTheProfileIsOffUnlessKnown) {
    CHECK(CropGridFrom(0) == CropGrid::Off);
    CHECK(CropGridFrom(1) == CropGrid::Thirds);
    CHECK(CropGridFrom(2) == CropGrid::GoldenRatio);
    CHECK(CropGridFrom(3) == CropGrid::Off);
    CHECK(CropGridFrom(-1) == CropGrid::Off);
}
