// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "core/geometry.hpp"
#include "core/photo_layout.hpp"
#include "core/welcome.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

constexpr int kManagerWidth = 620;
constexpr int kManagerHeight = 460;
// Logical pixels, as the layout keeps them.
constexpr int kMargin = 16;
constexpr int kGap = 24;

const MonitorBounds kFullHd{0, 0, 1920, 1080, 1.0f};
// Without the taskbar of 48 logical pixels at the bottom.
const ScreenRect kFullHdWork{0, 0, 1920, 1032};

using Outlines = std::array<PhotoPolygon, kWelcomePictureCount>;

Outlines OutlinesOf(const WelcomeLayout& layout, const PhotoStyle& style, float scale) {
    Outlines outlines;
    for (size_t i = 0; i < outlines.size(); ++i) {
        outlines[i] =
            ComputePhotoLayout(layout.photos[i], style, WelcomePhotos()[i].Aspect(), scale)
                .outerPolygon;
    }
    return outlines;
}

// The pixels that the photos cover together, without their shadows.
ScreenRect FanOf(const WelcomeLayout& layout, const PhotoStyle& style, float scale) {
    std::vector<ScreenRect> bounds;
    for (const PhotoPolygon& outline : OutlinesOf(layout, style, scale)) {
        bounds.push_back(BoundsOf(outline));
    }
    return UnionOf(bounds).value_or(ScreenRect{});
}

bool Holds(const ScreenRect& outer, const ScreenRect& inner) {
    return inner.left >= outer.left && inner.top >= outer.top && inner.right <= outer.right &&
           inner.bottom <= outer.bottom;
}

float SideOf(const WelcomeLayout& layout) {
    return layout.photos[0].sideLength;
}

// What every layout on a screen with room for it has to be like: the photos over the window
// with the gap between them, both in the middle of the work area, and a margin at its edges.
void CheckFits(const WelcomeLayout& layout, const MonitorBounds& monitor, const ScreenRect& work,
               const PhotoStyle& style = {}) {
    const float scale = monitor.scale;
    const ScreenRect fan = FanOf(layout, style, scale);
    const int margin = static_cast<int>(std::floor(kMargin * scale));
    const ScreenRect room{work.left + margin, work.top + margin, work.right - margin,
                          work.bottom - margin};
    CHECK(Holds(room, fan));
    CHECK(Holds(room, layout.manager));

    // A pixel or two of rounding: the outlines are rounded outwards.
    CHECK_NEAR(layout.manager.top - fan.bottom, kGap * scale, 2);
    CHECK_NEAR(fan.top - work.top, work.bottom - layout.manager.bottom, 3);
    CHECK_NEAR((fan.left + fan.right) / 2.0, (work.left + work.right) / 2.0, 1.5);
    CHECK_NEAR((layout.manager.left + layout.manager.right) / 2.0, (work.left + work.right) / 2.0,
               1);

    CHECK_NEAR(layout.manager.width(), layout.managerWidth * scale, 0.5);
    CHECK_NEAR(layout.manager.height(), layout.managerHeight * scale, 0.5);
    for (const PhotoPlacement& photo : layout.photos) {
        CHECK(photo.sideLength == SideOf(layout));
        CHECK(photo.sideLength == std::floor(photo.sideLength));
        CHECK(photo.sideLength >= kMinSideLength);
        CHECK(photo.maxSideLength == MaxSideLengthFor(monitor));
    }
}

WelcomeLayout LayoutOn(const MonitorBounds& monitor, const ScreenRect& work,
                       const PhotoStyle& style = {}) {
    return MakeWelcomeLayout(monitor, work, style, kManagerWidth, kManagerHeight);
}

}  // namespace

TEST(Welcome_FivePicturesAndEachOnceInTheStack) {
    CHECK(WelcomePhotos().size() == 5);
    for (int picture = 0; picture < kWelcomePictureCount; ++picture) {
        CHECK(std::ranges::count(kWelcomeStack, static_cast<WelcomePicture>(picture)) == 1);
    }
    // The picture of the program's icon lies on top.
    CHECK(kWelcomeStack.back() == WelcomePicture::PolarNight);
    for (const WelcomePhoto& photo : WelcomePhotos()) {
        CHECK(IsAcceptableShape(photo.unitsWide, photo.unitsHigh));
    }
}

TEST(Welcome_PicturesGoFromLeftToRight) {
    const WelcomeLayout layout = LayoutOn(kFullHd, kFullHdWork);
    for (size_t i = 1; i < layout.photos.size(); ++i) {
        CHECK(layout.photos[i].centerX > layout.photos[i - 1].centerX);
    }
    CHECK(WelcomePhotos()[static_cast<size_t>(WelcomePicture::PolarNight)].offsetX == 0);
}

TEST(Welcome_UsualScreenHasRoomForTheUsualSizes) {
    const WelcomeLayout layout = LayoutOn(kFullHd, kFullHdWork);
    CHECK(SideOf(layout) == kDefaultSideLength);
    CHECK(layout.managerWidth == kManagerWidth);
    CHECK(layout.managerHeight == kManagerHeight);
    CHECK(layout.manager.width() == 620);
    CHECK(layout.manager.height() == 460);
    CheckFits(layout, kFullHd, kFullHdWork);
}

TEST(Welcome_DisplayScaleCountsInPhysicalPixels) {
    const MonitorBounds monitor{0, 0, 2560, 1440, 1.25f};
    const ScreenRect work{0, 0, 2560, 1380};
    const WelcomeLayout layout = LayoutOn(monitor, work);
    // The sizes are logical, the places physical.
    CHECK(SideOf(layout) == kDefaultSideLength);
    CHECK(layout.managerWidth == kManagerWidth);
    CHECK(layout.managerHeight == kManagerHeight);
    CHECK(layout.manager.width() == 775);
    CHECK(layout.manager.height() == 575);
    CheckFits(layout, monitor, work);

    // The same fan as at 100 %, a quarter larger.
    const ScreenRect plain = FanOf(LayoutOn(kFullHd, kFullHdWork), PhotoStyle{}, 1.0f);
    const ScreenRect scaled = FanOf(layout, PhotoStyle{}, 1.25f);
    CHECK_NEAR(scaled.width(), plain.width() * 1.25, 2);
    CHECK_NEAR(scaled.height(), plain.height() * 1.25, 2);
}

TEST(Welcome_MiddleOfTheWorkAreaNotOfTheMonitor) {
    // A taskbar at the left edge and a bar of another program at the top.
    const ScreenRect work{72, 40, 1920, 1080};
    const WelcomeLayout layout = LayoutOn(kFullHd, work);
    CheckFits(layout, kFullHd, work);
    CHECK_NEAR(layout.photos[static_cast<size_t>(WelcomePicture::PolarNight)].centerX, 996, 12);
}

TEST(Welcome_PhotosTogetherStandInTheMiddleNotTheMiddleOne) {
    // The photos at the two ends differ in shape and in angle, so the one in the middle is not
    // in the middle of them all. A large screen at 300% shows that in pixels.
    const MonitorBounds monitor{0, 0, 7680, 4320, 3.0f};
    const ScreenRect work{0, 0, 7680, 4176};
    const WelcomeLayout layout = LayoutOn(monitor, work);
    CHECK(SideOf(layout) == kDefaultSideLength);
    CheckFits(layout, monitor, work);
    const ScreenRect fan = FanOf(layout, {}, monitor.scale);
    CHECK_NEAR(fan.left - work.left, work.right - fan.right, 2);
    const PhotoPlacement& middleOne =
        layout.photos[static_cast<size_t>(WelcomePicture::PolarNight)];
    CHECK(std::abs(middleOne.centerX - 3840) > 2);
}

TEST(Welcome_LowScreenMakesThePhotosSmallerFirst) {
    const MonitorBounds monitor{0, 0, 1280, 800, 1.0f};
    const ScreenRect work{0, 0, 1280, 752};
    const WelcomeLayout layout = LayoutOn(monitor, work);
    CHECK(SideOf(layout) < kDefaultSideLength);
    CHECK(SideOf(layout) > 180);
    CHECK(layout.managerHeight == kManagerHeight);
    CheckFits(layout, monitor, work);

    // No smaller than it takes: the margins are all that is left.
    const ScreenRect fan = FanOf(layout, PhotoStyle{}, 1.0f);
    CHECK(fan.top - work.top <= kMargin + 2);
}

TEST(Welcome_LowerScreenMakesTheWindowLowerToo) {
    // 1920 x 1080 at 150 %.
    const MonitorBounds monitor{0, 0, 1920, 1080, 1.5f};
    const ScreenRect work{0, 0, 1920, 1008};
    const WelcomeLayout layout = LayoutOn(monitor, work);
    CHECK(SideOf(layout) == 180);
    CHECK(layout.managerHeight < kManagerHeight);
    CHECK(layout.managerHeight > 360);
    CHECK(layout.managerWidth == kManagerWidth);
    CheckFits(layout, monitor, work);
}

TEST(Welcome_StillLowerScreenTakesMoreFromThePhotos) {
    // 1920 x 1080 at 175 %.
    const MonitorBounds monitor{0, 0, 1920, 1080, 1.75f};
    const ScreenRect work{0, 0, 1920, 996};
    const WelcomeLayout layout = LayoutOn(monitor, work);
    CHECK(SideOf(layout) < 180);
    CHECK(SideOf(layout) > kMinSideLength);
    CHECK(layout.managerHeight == 360);
    CheckFits(layout, monitor, work);
}

TEST(Welcome_ScreenTooLowForBothKeepsTheLeastOfThem) {
    const MonitorBounds monitor{0, 0, 800, 348, 1.0f};
    const ScreenRect work{0, 0, 800, 300};
    const WelcomeLayout layout = LayoutOn(monitor, work);
    CHECK(SideOf(layout) == kMinSideLength);
    CHECK(layout.managerHeight == 240);
    // The photos start at the top, and the window hangs over the lower edge.
    const ScreenRect fan = FanOf(layout, PhotoStyle{}, 1.0f);
    CHECK_NEAR(fan.top, kMargin, 1);
    CHECK_NEAR(layout.manager.top - fan.bottom, kGap, 2);
    CHECK(layout.manager.bottom > work.bottom);
}

TEST(Welcome_NarrowScreenMakesThePhotosSmaller) {
    // A monitor on its side.
    const MonitorBounds monitor{0, 0, 1080, 1920, 1.0f};
    const ScreenRect work{0, 0, 1080, 1872};
    const WelcomeLayout layout = LayoutOn(monitor, work);
    CHECK(SideOf(layout) < kDefaultSideLength);
    CHECK(SideOf(layout) > 200);
    CHECK(layout.managerHeight == kManagerHeight);
    CheckFits(layout, monitor, work);
    const ScreenRect fan = FanOf(layout, PhotoStyle{}, 1.0f);
    CHECK(fan.left - work.left <= kMargin + 4);  // as wide as the screen allows

    // The window is no wider than the screen either.
    const MonitorBounds slim{0, 0, 560, 1200, 1.0f};
    const ScreenRect slimWork{0, 0, 560, 1152};
    const WelcomeLayout narrow = LayoutOn(slim, slimWork);
    CHECK(narrow.managerWidth == 560 - kMargin * 2);
    CheckFits(narrow, slim, slimWork);
}

TEST(Welcome_SmallMonitorLimitsTheSideAsForAnyPhoto) {
    // A third of the shorter side of the monitor is less than the usual size here.
    const MonitorBounds monitor{0, 0, 2400, 600, 1.0f};
    const ScreenRect work{0, 0, 2400, 2000};  // more room than the monitor: only the limit counts
    const WelcomeLayout layout = LayoutOn(monitor, work);
    CHECK(SideOf(layout) == 200);
    CHECK(layout.photos[0].maxSideLength == 200);
}

TEST(Welcome_PhotosStandCloseAndNoneIsHidden) {
    for (const float scale : {1.0f, 1.5f}) {
        const MonitorBounds monitor{0, 0, 1920, 1080, scale};
        const WelcomeLayout layout = LayoutOn(monitor, kFullHdWork);
        const Outlines outlines = OutlinesOf(layout, PhotoStyle{}, scale);
        // Neighbors touch or nearly do, and only neighbors.
        const float near = SideOf(layout) * scale * 0.1f;
        for (size_t i = 0; i + 1 < outlines.size(); ++i) {
            CHECK(BoundsOf(outlines[i + 1]).left - BoundsOf(outlines[i]).right < near);
        }
        for (size_t i = 0; i + 2 < outlines.size(); ++i) {
            CHECK(!PolygonsIntersect(outlines[i], outlines[i + 2]));
        }
        // The middle of every photo stays in sight, whatever lies on it.
        for (size_t lower = 0; lower < kWelcomeStack.size(); ++lower) {
            const size_t under = static_cast<size_t>(kWelcomeStack[lower]);
            const PointF middle{static_cast<float>(layout.photos[under].centerX),
                                static_cast<float>(layout.photos[under].centerY)};
            for (size_t upper = lower + 1; upper < kWelcomeStack.size(); ++upper) {
                const size_t over = static_cast<size_t>(kWelcomeStack[upper]);
                CHECK(!PointInPolygon(middle, outlines[over]));
            }
        }
    }
}

TEST(Welcome_PhotosLeanBothWays) {
    const WelcomeLayout layout = LayoutOn(kFullHd, kFullHdWork);
    int left = 0;
    int right = 0;
    for (const PhotoPlacement& photo : layout.photos) {
        // As the profile keeps an angle: from 0 up to 360.
        CHECK(photo.angle >= 0);
        CHECK(photo.angle < 360);
        CHECK(photo.angle != 0);
        (photo.angle > 180 ? left : right) += 1;
    }
    CHECK(left >= 2);
    CHECK(right >= 2);
}

TEST(Welcome_OtherStyleFitsToo) {
    PhotoStyle bare;
    bare.frameWidth = 0;
    CheckFits(LayoutOn(kFullHd, kFullHdWork, bare), kFullHd, kFullHdWork, bare);

    PhotoStyle wide;
    wide.frameWidth = 12;
    const MonitorBounds monitor{0, 0, 1366, 768, 1.0f};
    const ScreenRect work{0, 0, 1366, 720};
    CheckFits(LayoutOn(monitor, work, wide), monitor, work, wide);
}

TEST(Welcome_OtherSizeOfTheWindow) {
    const WelcomeLayout layout = MakeWelcomeLayout(kFullHd, kFullHdWork, PhotoStyle{}, 900, 300);
    CHECK(layout.managerWidth == 900);
    CHECK(layout.managerHeight == 300);
    CheckFits(layout, kFullHd, kFullHdWork);

    // A size that makes no sense does no harm.
    const WelcomeLayout broken = MakeWelcomeLayout(kFullHd, kFullHdWork, PhotoStyle{}, 0, -5);
    CHECK(broken.managerWidth == 1);
    CHECK(broken.managerHeight == 1);
    CHECK(SideOf(broken) == kDefaultSideLength);
}

TEST(Welcome_MonitorThatIsNotKnown) {
    // No size and no scale: the work area alone has to do.
    MonitorBounds unknown;
    unknown.scale = 0;
    const WelcomeLayout layout = LayoutOn(unknown, kFullHdWork);
    CHECK(SideOf(layout) == kDefaultSideLength);
    CHECK(layout.photos[0].maxSideLength == 0);
    CHECK(layout.manager.width() == kManagerWidth);
    CHECK(Holds(kFullHdWork, layout.manager));
    CHECK(Holds(kFullHdWork, FanOf(layout, PhotoStyle{}, 1.0f)));
}
