// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <utility>

#include "core/photo_layout.hpp"
#include "core/photo_style.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// An upright photo is moved onto whole pixels. A turned one shows the formulas as they are.
constexpr float kTurned = 10;

PhotoPlacement Placement(float side, float angle = 0) {
    PhotoPlacement placement;
    placement.centerX = 1000;
    placement.centerY = 500;
    placement.sideLength = side;
    placement.angle = angle;
    return placement;
}

struct Box {
    double left;
    double top;
    double right;
    double bottom;
};

// Where a rectangle of the layout lies on the screen once the photo is turned:
// its edges, if the angle is a right one.
Box OnScreen(const PhotoLayout& layout, const RectF& rect, float angle) {
    const PointF first = RotatePoint(angle, {rect.x, rect.y}, layout.center);
    const PointF second = RotatePoint(angle, {rect.right(), rect.bottom()}, layout.center);
    return {layout.originX + static_cast<double>(std::min(first.x, second.x)),
            layout.originY + static_cast<double>(std::min(first.y, second.y)),
            layout.originX + static_cast<double>(std::max(first.x, second.x)),
            layout.originY + static_cast<double>(std::max(first.y, second.y))};
}

bool Near(double a, double b, double tolerance = 2e-3) {
    return std::abs(a - b) <= tolerance;
}

bool SamePlace(const Box& a, const Box& b) {
    return Near(a.left, b.left) && Near(a.top, b.top) && Near(a.right, b.right) &&
           Near(a.bottom, b.bottom);
}

bool IsWhole(double value) {
    return Near(value, std::round(value));
}

}  // namespace

// Reference values are worked out by hand. The formulas are those of TPhoto, but for
// the shadow: TPhoto took it out of the side length, and here it lies around the photo.
TEST(LandscapeLayoutFollowsItsFormulas) {
    const PhotoLayout layout =
        ComputePhotoLayout(Placement(312, kTurned), PhotoStyle{}, 1.5f, 1.0f);
    CHECK_NEAR(layout.frame, 18.72, 1e-3);
    CHECK_NEAR(layout.bottom, 35.568, 1e-3);
    CHECK_NEAR(layout.backgroundRect.width, 312, 1e-3);
    CHECK_NEAR(layout.backgroundRect.height, 256.048, 1e-2);
    CHECK_NEAR(layout.shadowRect.width, 320, 1e-3);
    CHECK_NEAR(layout.shadowRect.height, 264.048, 1e-2);
    CHECK_NEAR(layout.pictureRect.width, 274.56, 1e-2);
    CHECK_NEAR(layout.pictureRect.height, 183.04, 1e-2);
}

TEST(PortraitLayoutKeepsHeightAsSide) {
    const PhotoLayout layout =
        ComputePhotoLayout(Placement(300, kTurned), PhotoStyle{}, 0.75f, 1.0f);
    CHECK_NEAR(layout.backgroundRect.height, 300, 1e-3);
    CHECK(layout.backgroundRect.width < layout.backgroundRect.height);
    CHECK_NEAR(layout.pictureRect.width / layout.pictureRect.height, 0.75, 1e-3);
}

// The shadow is not a part of the size, and every side of a photo grows with
// its side length alone: "make same size" relies on both.
TEST(PhotoSizeFollowsTheSideLengthAlone) {
    PhotoStyle wide;
    wide.shadowWidth = kMaxShadowWidth;
    PhotoStyle narrow;
    narrow.shadowWidth = kMinShadowWidth;
    for (const float aspect : {0.3f, 0.75f, 1.0f, 1.5f, 3.0f}) {
        const std::wstring what = std::format(L"aspect {}", aspect);
        const PhotoSize size = ComputePhotoSize(200, wide, aspect);
        const PhotoSize other = ComputePhotoSize(200, narrow, aspect);
        CHECK_FOR(size.width == other.width && size.height == other.height, what);
        CHECK_FOR(Near(aspect > 1 ? size.width : size.height, 200), what);
        const PhotoSize twice = ComputePhotoSize(400, wide, aspect);
        CHECK_FOR(Near(twice.width, size.width * 2) && Near(twice.height, size.height * 2), what);
        // The layout has that size, times the scale.
        const PhotoLayout layout = ComputePhotoLayout(Placement(200, kTurned), wide, aspect, 1.5f);
        CHECK_FOR(Near(layout.backgroundRect.width, size.width * 1.5) &&
                      Near(layout.backgroundRect.height, size.height * 1.5),
                  what);
    }
}

// Once the side length counted the shadow, and a wider shadow made the photo
// smaller. Now only the shadow grows, around a photo that stays as it is.
TEST(ShadowLeavesThePhotoWhereItIsAndAsLargeAsItIs) {
    for (const float scale : {1.0f, 1.25f, 2.0f}) {
        for (const float angle : {0.0f, 33.0f, 90.0f}) {
            // A whole side and a whole center put an edge exactly between two pixels.
            for (const float side : {208.0f, 250.3f}) {
                for (const double fraction : {0.0, 0.5, 0.3}) {
                    PhotoPlacement placement = Placement(side, angle);
                    placement.centerX += fraction;
                    placement.centerY += fraction;
                    PhotoStyle style;
                    style.shadowWidth = 0;
                    const PhotoLayout bare = ComputePhotoLayout(placement, style, 1.5f, scale);
                    for (int shadow = kMinShadowWidth; shadow <= kMaxShadowWidth; ++shadow) {
                        style.shadowWidth = shadow;
                        const PhotoLayout layout =
                            ComputePhotoLayout(placement, style, 1.5f, scale);
                        const std::wstring what =
                            std::format(L"scale {}, angle {}, side {}, center +{}, shadow {}",
                                        scale, angle, side, fraction, shadow);
                        CHECK_FOR(
                            Near(layout.backgroundRect.width, bare.backgroundRect.width) &&
                                Near(layout.backgroundRect.height, bare.backgroundRect.height),
                            what);
                        CHECK_FOR(SamePlace(OnScreen(layout, layout.backgroundRect, angle),
                                            OnScreen(bare, bare.backgroundRect, angle)),
                                  what);
                        CHECK_FOR(SamePlace(OnScreen(layout, layout.pictureRect, angle),
                                            OnScreen(bare, bare.pictureRect, angle)),
                                  what);
                        CHECK_FOR(SamePlace(OnScreen(layout, layout.textRect, angle),
                                            OnScreen(bare, bare.textRect, angle)),
                                  what);

                        // Half of the shadow's width lies on every side, inside the window.
                        const float half = static_cast<float>(shadow) * scale / 2;
                        const RectF& paper = layout.backgroundRect;
                        CHECK_FOR(Near(layout.shadowRect.x, paper.x - half) &&
                                      Near(layout.shadowRect.y, paper.y - half) &&
                                      Near(layout.shadowRect.right(), paper.right() + half) &&
                                      Near(layout.shadowRect.bottom(), paper.bottom() + half),
                                  what);
                        const RectF& cast = layout.shadowRect;
                        const PointF corners[] = {{cast.x, cast.y},
                                                  {cast.right(), cast.y},
                                                  {cast.right(), cast.bottom()},
                                                  {cast.x, cast.bottom()}};
                        for (const PointF corner : corners) {
                            const PointF turned = RotatePoint(angle, corner, layout.center);
                            CHECK_FOR(turned.x >= 0 && turned.y >= 0 &&
                                          turned.x <= static_cast<float>(layout.width) &&
                                          turned.y <= static_cast<float>(layout.height),
                                      what);
                        }
                    }
                }
            }
        }
    }
}

// The edge of a frame is a dark line with a light one inside it. With the line
// between them inside a pixel, the two mixed there: the edge showed on one
// side and not on another, and came and went with the size of the shadow.
TEST(UprightPhotoHasTheLineOfItsEdgeOnWholePixels) {
    PhotoStyle frameless;
    frameless.frameWidth = 0;
    for (const bool framed : {true, false}) {
        const PhotoStyle style = framed ? PhotoStyle{} : frameless;
        for (const float scale : {1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f}) {
            // A photo without a frame has only its own edge.
            const double line = framed ? kFrameEdge * scale / 2.0 : 0.0;
            for (const float angle : {0.0f, 90.0f, 180.0f, 270.0f}) {
                for (const float side : {72.0f, 200.7f, 208.0f, 311.3f}) {
                    for (const double fraction : {0.0, 0.3, 0.5}) {
                        for (const float aspect : {1.5f, 0.75f}) {
                            PhotoPlacement placement = Placement(side, angle);
                            placement.centerX += fraction;
                            placement.centerY -= fraction;
                            const PhotoLayout layout =
                                ComputePhotoLayout(placement, style, aspect, scale);
                            const std::wstring what = std::format(
                                L"{}, scale {}, angle {}, side {}, center +{}, aspect {}",
                                framed ? L"framed" : L"frameless", scale, angle, side, fraction,
                                aspect);
                            const Box box = OnScreen(layout, layout.backgroundRect, angle);
                            CHECK_FOR(IsWhole(box.left - line) && IsWhole(box.right + line) &&
                                          IsWhole(box.top - line) && IsWhole(box.bottom + line),
                                      what);

                            // It is the photo of that size around that center, and no
                            // edge of it is more than half a pixel from its place.
                            PhotoSize size = ComputePhotoSize(side * scale, style, aspect);
                            // The frame keeps its widths around the picture, which fills
                            // the room that is left, a pixel wider or higher at most.
                            const RectF& paper = layout.backgroundRect;
                            const RectF& picture = layout.pictureRect;
                            CHECK_FOR(
                                Near(picture.x - paper.x, layout.frame, 1e-2) &&
                                    Near(paper.right() - picture.right(), layout.frame, 1e-2) &&
                                    Near(picture.y - paper.y, layout.frame, 1e-2) &&
                                    Near(paper.bottom() - picture.bottom(),
                                         layout.frame + layout.bottom, 1e-2),
                                what);
                            CHECK_FOR(
                                Near(picture.width, size.width - layout.frame * 2, 1.01) &&
                                    Near(picture.height,
                                         size.height - layout.frame * 2 - layout.bottom, 1.01),
                                what);
                            if (angle == 90 || angle == 270) {
                                std::swap(size.width, size.height);
                            }
                            const double reach = 0.5 + 2e-3;
                            CHECK_FOR(
                                Near(box.left, placement.centerX - size.width / 2, reach) &&
                                    Near(box.right, placement.centerX + size.width / 2, reach) &&
                                    Near(box.top, placement.centerY - size.height / 2, reach) &&
                                    Near(box.bottom, placement.centerY + size.height / 2, reach),
                                what);
                        }
                    }
                }
            }
        }
    }
}

// Its edges are smoothed along their whole length, and it turns around its center.
TEST(TurnedPhotoIsNotMovedOntoPixels) {
    for (const float angle : {0.5f, 33.0f, 89.5f, 200.0f}) {
        PhotoPlacement placement = Placement(200.7f, angle);
        placement.centerX += 0.3;
        const PhotoLayout layout = ComputePhotoLayout(placement, PhotoStyle{}, 1.5f, 1.25f);
        const std::wstring what = std::format(L"angle {}", angle);
        const RectF& paper = layout.backgroundRect;
        const PhotoSize size = ComputePhotoSize(200.7f * 1.25f, PhotoStyle{}, 1.5f);
        CHECK_FOR(Near(paper.width, size.width) && Near(paper.height, size.height), what);
        CHECK_FOR(Near(paper.x + paper.width / 2, layout.center.x) &&
                      Near(paper.y + paper.height / 2, layout.center.y),
                  what);
    }
}

TEST(ExtremeAspectKeepsPictureProportions) {
    for (float aspect : {0.25f, 3.0f}) {
        const PhotoLayout layout = ComputePhotoLayout(Placement(300), PhotoStyle{}, aspect, 1.0f);
        CHECK_NEAR(layout.pictureRect.width / layout.pictureRect.height, aspect, 1e-3);
        CHECK(layout.pictureRect.x >= layout.backgroundRect.x);
        CHECK(layout.pictureRect.right() <= layout.backgroundRect.right() + 0.01f);
        CHECK(layout.pictureRect.y >= layout.backgroundRect.y);
    }
}

TEST(FramelessPictureFillsBackground) {
    PhotoStyle style;
    style.frameWidth = 0;
    const PhotoLayout layout = ComputePhotoLayout(Placement(300), style, 1.5f, 1.0f);
    CHECK_NEAR(layout.pictureRect.width, layout.backgroundRect.width, 1e-4);
    CHECK_NEAR(layout.pictureRect.height, layout.backgroundRect.height, 1e-4);
}

TEST(LayoutScalesProportionallyWithDpi) {
    const PhotoLayout base = ComputePhotoLayout(Placement(312, kTurned), PhotoStyle{}, 1.5f, 1.0f);
    const PhotoLayout scaled =
        ComputePhotoLayout(Placement(312, kTurned), PhotoStyle{}, 1.5f, 1.25f);
    CHECK_NEAR(scaled.frame, base.frame * 1.25, 1e-3);
    CHECK_NEAR(scaled.shadow, base.shadow * 1.25, 1e-3);
    CHECK_NEAR(scaled.gripRadius, base.gripRadius * 1.25, 1e-3);
    CHECK_NEAR(scaled.shadowRect.width, base.shadowRect.width * 1.25, 1e-2);
    CHECK_NEAR(scaled.pictureRect.height, base.pictureRect.height * 1.25, 1e-2);
}

// If it grew with the width of the frame, the grips of a small photo and of a
// large one would look like a mistake side by side.
TEST(GripHasOneSizeOnEveryPhoto) {
    PhotoStyle frameless;
    frameless.frameWidth = 0;
    PhotoStyle wide;
    wide.frameWidth = 12;
    for (const PhotoStyle& style : {PhotoStyle{}, frameless, wide}) {
        for (const float side : {72.0f, 312.0f, 900.0f}) {
            CHECK_NEAR(ComputePhotoLayout(Placement(side), style, 1.5f, 1.0f).gripRadius, 9, 1e-3);
            CHECK_NEAR(ComputePhotoLayout(Placement(side), style, 1.5f, 2.0f).gripRadius, 18, 1e-3);
        }
    }
}

TEST(WindowCenterMatchesPlacement) {
    PhotoPlacement placement = Placement(312, 33);
    placement.centerX = 1000.4;
    placement.centerY = 500.7;
    const PhotoLayout layout = ComputePhotoLayout(placement, PhotoStyle{}, 1.5f, 1.25f);
    CHECK_NEAR(layout.originX + layout.center.x, placement.centerX, 1e-3);
    CHECK_NEAR(layout.originY + layout.center.y, placement.centerY, 1e-3);
    CHECK(layout.center.x <= static_cast<float>(layout.width));
    CHECK(layout.center.y <= static_cast<float>(layout.height));
}

TEST(RotatedPhotoFitsInsideWindow) {
    for (float angle : {0.f, 17.f, 45.f, 90.f, 133.f, 271.f}) {
        const PhotoLayout layout =
            ComputePhotoLayout(Placement(312, angle), PhotoStyle{}, 1.5f, 1.25f);
        for (const PointF& point : layout.innerPolygon) {
            CHECK(point.x >= 0 && point.x <= static_cast<float>(layout.width));
            CHECK(point.y >= 0 && point.y <= static_cast<float>(layout.height));
        }
    }
}

TEST(OuterPolygonIsInnerPolygonInScreenCoordinates) {
    const PhotoLayout layout = ComputePhotoLayout(Placement(312, 20), PhotoStyle{}, 1.5f, 1.0f);
    for (size_t i = 0; i < layout.innerPolygon.size(); ++i) {
        CHECK_NEAR(layout.outerPolygon[i].x, layout.innerPolygon[i].x + layout.originX, 1e-2);
        CHECK_NEAR(layout.outerPolygon[i].y, layout.innerPolygon[i].y + layout.originY, 1e-2);
    }
}

TEST(GripFollowsRotation) {
    const float angle = 90;
    const PhotoLayout layout = ComputePhotoLayout(Placement(312, angle), PhotoStyle{}, 1.5f, 1.0f);
    const float distance = layout.gripPoint.x - layout.center.x;
    const PointF expected{layout.center.x, layout.center.y + distance};
    CHECK(HitGrip(layout, angle, expected));
    CHECK(!HitGrip(layout, angle, layout.center));
    CHECK(!HitGrip(layout, angle, layout.gripPoint));
}

// A finger comes down beside the grip more often than on its disc of 9. Within 22 of its middle
// the finger means the grip, on the photo and beyond its edge, at any scale.
TEST(FingerTakesTheGripFromBesideIt) {
    for (const float scale : {1.0f, 2.0f}) {
        const float angle = 30;
        const PhotoLayout layout =
            ComputePhotoLayout(Placement(312, angle), PhotoStyle{}, 1.5f, scale);
        const PointF grip = RotatePoint(angle, layout.gripPoint, layout.center);
        // Along the line from the middle of the photo through the grip.
        const auto length =
            static_cast<float>(PolarRadius(layout.center.x, layout.center.y, grip.x, grip.y));
        const auto at = [&](float fromGrip) {
            const float part = (length + fromGrip * scale) / length;
            return PointF{layout.center.x + (grip.x - layout.center.x) * part,
                          layout.center.y + (grip.y - layout.center.y) * part};
        };
        CHECK(HitGrip(layout, angle, at(-8)));
        CHECK(!HitGrip(layout, angle, at(-10)));
        CHECK(GripIsUnderFinger(layout, angle, at(-10)));
        CHECK(GripIsUnderFinger(layout, angle, at(-21)));
        CHECK(!GripIsUnderFinger(layout, angle, at(-23)));
        CHECK(GripIsUnderFinger(layout, angle, at(21)));
        CHECK(!GripIsUnderFinger(layout, angle, at(23)));
        CHECK(!GripIsUnderFinger(layout, angle, layout.center));
        // And along the edge of the photo.
        const PointF up = RotatePoint(angle, {layout.gripPoint.x, layout.gripPoint.y - 20 * scale},
                                      layout.center);
        CHECK(!HitGrip(layout, angle, up));
        CHECK(GripIsUnderFinger(layout, angle, up));
    }
}

// The smallest photo is 72 long, and may be half as wide: a finger must find room on it that
// moves it. The grip is its within a quarter of the shorter side then, and never within less
// than the disc that a pointer has.
TEST(FingerLeavesRoomToMoveASmallPhoto) {
    PhotoStyle style;
    style.frameWidth = 0;
    const PhotoLayout layout = ComputePhotoLayout(Placement(72, 0), style, 1.0f, 1.0f);
    CHECK_NEAR(layout.backgroundRect.width, 72, 0.5);
    const PointF grip = layout.gripPoint;
    CHECK(GripIsUnderFinger(layout, 0, {grip.x - 17, grip.y}));
    CHECK(!GripIsUnderFinger(layout, 0, {grip.x - 19, grip.y}));
    CHECK(!GripIsUnderFinger(layout, 0, layout.center));

    // A photo that is narrower still: a quarter of it is less than the disc.
    const PhotoLayout narrow = ComputePhotoLayout(Placement(72, 0), style, 0.5f, 1.0f);
    CHECK(narrow.backgroundRect.width < 40);
    CHECK(GripIsUnderFinger(narrow, 0, {narrow.gripPoint.x - 8, narrow.gripPoint.y}));
    CHECK(!GripIsUnderFinger(narrow, 0, {narrow.gripPoint.x - 10, narrow.gripPoint.y}));
}

// The grip's rim and its shadow reach beyond its disc, and the window must
// hold them wherever the photo's edge puts the grip, even with no shadow of
// the photo's own around it.
TEST(WindowKeepsRoomAroundTheGrip) {
    PhotoStyle style;
    style.shadowWidth = 0;
    const float scale = 1.5f;
    for (float angle : {0.f, 17.f, 90.f, 180.f, 271.f}) {
        PhotoPlacement placement = Placement(200, angle);
        placement.centerX = 1000.4;
        placement.centerY = 500.7;
        const PhotoLayout layout = ComputePhotoLayout(placement, style, 1.5f, scale);
        const PointF grip = RotatePoint(angle, layout.gripPoint, layout.center);
        const float room = layout.gripRadius + kGripHalo * scale - 0.01f;
        CHECK(grip.x >= room && grip.x <= static_cast<float>(layout.width) - room);
        CHECK(grip.y >= room && grip.y <= static_cast<float>(layout.height) - room);
    }
}

TEST(HitPhotoCoversBodyButNotCorners) {
    const PhotoLayout layout = ComputePhotoLayout(Placement(312, 30), PhotoStyle{}, 1.5f, 1.0f);
    CHECK(HitPhoto(layout, layout.center));
    CHECK(!HitPhoto(layout, {1, 1}));
}

TEST(CaptionSitsInBottomFrame) {
    const PhotoLayout layout = ComputePhotoLayout(Placement(312), PhotoStyle{}, 1.5f, 1.0f);
    CHECK(layout.textRect.y >= layout.pictureRect.bottom() - 0.01f);
    CHECK(layout.textRect.bottom() <= layout.backgroundRect.bottom() + 0.01f);
    CHECK_NEAR(layout.textRect.width, layout.pictureRect.width, 1e-2);
}

TEST(WindowRectCoversTheLayout) {
    const PhotoLayout layout = ComputePhotoLayout(Placement(250, 30), PhotoStyle{}, 1.5f, 1.25f);
    const ScreenRect rect = WindowRectOf(layout);
    CHECK(rect.left == layout.originX && rect.top == layout.originY);
    CHECK(rect.width() == layout.width && rect.height() == layout.height);
    for (const PointF corner : layout.outerPolygon) {
        CHECK(corner.x >= rect.left && corner.x <= rect.right);
        CHECK(corner.y >= rect.top && corner.y <= rect.bottom);
    }
}
