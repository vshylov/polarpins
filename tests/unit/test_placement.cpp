// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <numbers>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "core/photo_layout.hpp"
#include "core/placement.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

PhotoPlacement At(double x, double y, float side = 300, float angle = 0) {
    PhotoPlacement placement;
    placement.centerX = x;
    placement.centerY = y;
    placement.sideLength = side;
    placement.angle = angle;
    return placement;
}

const MonitorBounds kWide{0, 0, 2560, 1440, 1.25f};
const MonitorBounds kFullHd{0, 0, 1920, 1080, 1.0f};

// A smaller monitor at 100% on the left of the primary one at 125%, as on the
// machine where moving photos between monitors was tried.
const MonitorBounds kLeft{-1920, 0, 1920, 1080, 1.0f};

const std::wstring kWideName = L"\\\\.\\DISPLAY1";
const std::wstring kLeftName = L"\\\\.\\DISPLAY2";
const MonitorBounds kNamedWide{0, 0, 2560, 1440, 1.25f, kWideName};
const MonitorBounds kNamedLeft{-1920, 0, 1920, 1080, 1.0f, kLeftName};

// What a session has for its monitors while nobody is connected to it. In 2026-12 the one
// monitor of a Remote Desktop session came back so, with its place, size and scale, and the
// two monitors above left one as wide as both, which begins at 0 and not at -1920. The tests
// also take one of another size.
const MonitorBounds kStandInAlike{0, 0, 2560, 1440, 1.25f, std::wstring(kDisconnectedMonitor)};
const MonitorBounds kStandInOfTwo{0, 0, 4480, 1440, 1.25f, std::wstring(kDisconnectedMonitor)};
const MonitorBounds kStandInSmall{0, 0, 1024, 768, 1.0f, std::wstring(kDisconnectedMonitor)};

// The photo after a change of the monitors, as a photo window follows it.
PlacementOnMonitor Through(PlacementOnMonitor photo, std::span<const MonitorBounds> monitors,
                           bool adapt) {
    const MonitorBounds target =
        ChooseMonitor(photo.monitor, photo.placement.centerX, photo.placement.centerY, monitors);
    photo.placement = AdaptPlacement(photo.placement, photo.monitor, target, adapt);
    photo.monitor = target;
    return photo;
}

// To the last bit: a photo that comes back to its monitor has not been measured anew.
bool SamePlace(const PhotoPlacement& a, const PhotoPlacement& b) {
    return a.centerX == b.centerX && a.centerY == b.centerY && a.sideLength == b.sideLength &&
           a.angle == b.angle;
}

// As Windows finds a monitor: the one with the point, else the nearest.
MonitorBounds MonitorAt(double x, double y) {
    const std::vector<MonitorBounds> monitors{kWide, kLeft};
    for (const MonitorBounds& monitor : monitors) {
        if (monitor.Contains(x, y)) {
            return monitor;
        }
    }
    return ChooseMonitor(MonitorBounds{}, x, y, monitors);
}

// Without the taskbar of 48 logical pixels at the bottom of each monitor.
const ScreenRect kWideWork{0, 0, 2560, 1380};
const ScreenRect kLeftWork{-1920, 0, 0, 1032};
const std::vector<ScreenRect> kWorkAreas{kWideWork, kLeftWork};

// The photo that is added on top of the one on the wide monitor, with so many before it.
PhotoPlacement AddedTo(const PhotoPlacement& base, int index) {
    return MakeInheritedPlacement(base, index, kWideWork, kWide.scale);
}

// How far the photo is turned from upright, below zero if it is counterclockwise.
float FromUpright(const PhotoPlacement& photo) {
    return photo.angle > 180 ? photo.angle - 360 : photo.angle;
}

PhotoPolygon OutlineOf(const PhotoPlacement& placement, float scale) {
    return ComputePhotoLayout(placement, PhotoStyle{}, 1.5f, scale).outerPolygon;
}

PointF TopCenterOf(const PhotoPlacement& placement, float scale) {
    return OutlineOf(placement, scale)[1];
}

PlacementOnMonitor Drop(const PlacementOnMonitor& photo, PointF point, bool adapt,
                        std::span<const ScreenRect> workAreas = kWorkAreas) {
    return PlaceTopCenterAt(photo, point, adapt, workAreas, OutlineOf, MonitorAt);
}

// Whether the whole outline lies in the area, give or take what rounding may add.
bool OutlineInside(const PlacementOnMonitor& photo, const ScreenRect& area) {
    constexpr float kSlack = 0.01f;
    for (const PointF& point : OutlineOf(photo.placement, photo.monitor.scale)) {
        if (point.x < area.left - kSlack || point.x > area.right + kSlack ||
            point.y < area.top - kSlack || point.y > area.bottom + kSlack) {
            return false;
        }
    }
    return true;
}

}  // namespace

TEST(MaxSideIsThirdOfLogicalShortSide) {
    CHECK_NEAR(MaxSideLengthFor(kWide), 384, 1e-3);
    CHECK_NEAR(MaxSideLengthFor(kFullHd), 360, 1e-3);
    CHECK_NEAR(MaxSideLengthFor(MonitorBounds{}), 0, 1e-6);
}

TEST(AdaptKeepsRelativePositionAndSize) {
    const PhotoPlacement moved = AdaptPlacement(At(1280, 720, 288), kWide, kFullHd, true);
    CHECK_NEAR(moved.centerX, 960, 1e-6);
    CHECK_NEAR(moved.centerY, 540, 1e-6);
    CHECK_NEAR(moved.sideLength, 288 * (1080.0 / 1152.0), 1e-3);
    CHECK_NEAR(moved.maxSideLength, 360, 1e-3);
}

TEST(AdaptWithoutResolutionKeepsLogicalOffset) {
    const PhotoPlacement moved = AdaptPlacement(At(1000, 500, 200), kWide, kFullHd, false);
    CHECK_NEAR(moved.centerX, 800, 1e-6);
    CHECK_NEAR(moved.centerY, 400, 1e-6);
    CHECK_NEAR(moved.sideLength, 200, 1e-3);
}

TEST(ChangingOnlyScaleKeepsPhotoInPlace) {
    const MonitorBounds rescaled{0, 0, 2560, 1440, 1.5f};
    const PhotoPlacement moved = AdaptPlacement(At(1000, 500, 300), kWide, rescaled, true);
    CHECK_NEAR(moved.centerX, 1000, 1e-6);
    CHECK_NEAR(moved.centerY, 500, 1e-6);
    // The same number of physical pixels: 300 * 1.25 == 250 * 1.5.
    CHECK_NEAR(moved.sideLength * rescaled.scale, 300 * kWide.scale, 1e-3);
}

TEST(AdaptClampsToNewMaximum) {
    const MonitorBounds small{0, 0, 800, 600, 1.0f};
    const PhotoPlacement moved = AdaptPlacement(At(100, 100, 350), kFullHd, small, false);
    CHECK_NEAR(moved.sideLength, 200, 1e-3);
}

TEST(AdaptToSameMonitorChangesNothing) {
    const PhotoPlacement moved = AdaptPlacement(At(123.5, 456.25, 300, 17), kWide, kWide, true);
    CHECK_NEAR(moved.centerX, 123.5, 1e-9);
    CHECK_NEAR(moved.centerY, 456.25, 1e-9);
    CHECK_NEAR(moved.sideLength, 300, 1e-6);
    CHECK_NEAR(moved.angle, 17, 1e-6);
}

TEST(ChooseMonitorPrefersSameOrigin) {
    const std::vector<MonitorBounds> monitors{{0, 0, 1920, 1080, 1}, {1920, 0, 2560, 1440, 1.25f}};
    const MonitorBounds previous{1920, 0, 1920, 1080, 1};
    CHECK((ChooseMonitor(previous, 100, 100, monitors) == monitors[1]));
}

TEST(ChooseMonitorFallsBackToNearest) {
    const std::vector<MonitorBounds> monitors{{0, 0, 1920, 1080, 1}, {1920, 0, 2560, 1440, 1.25f}};
    const MonitorBounds unplugged{-1920, 0, 1920, 1080, 1};
    CHECK((ChooseMonitor(unplugged, -500, 500, monitors) == monitors[0]));
    CHECK((ChooseMonitor(MonitorBounds{}, 3000, 500, monitors) == monitors[1]));
}

TEST(ChooseMonitorWithoutMonitorsKeepsPrevious) {
    CHECK((ChooseMonitor(kWide, 10, 10, {}) == kWide));
}

TEST(ChooseMonitorKnowsItByItsName) {
    // The monitor on the left has been made the primary one. Each keeps its name, and the
    // new primary one now lies where the old one did.
    const std::vector<MonitorBounds> monitors{{0, 0, 1920, 1080, 1.0f, kLeftName},
                                              {1920, 0, 2560, 1440, 1.25f, kWideName}};
    CHECK((ChooseMonitor(kNamedWide, 1280, 720, monitors) == monitors[1]));
    CHECK((ChooseMonitor(kNamedLeft, -960, 540, monitors) == monitors[0]));
}

TEST(ChooseMonitorOfAMissingNameTakesTheOneOfTheSameOrigin) {
    // The primary monitor has been unplugged, and the other one has taken its place.
    const std::vector<MonitorBounds> monitors{{0, 0, 1920, 1080, 1.0f, kLeftName}};
    CHECK((ChooseMonitor(kNamedWide, 1280, 720, monitors) == monitors[0]));
}

TEST(PhotoStaysOnItsMonitorWhenAnotherBecomesThePrimaryOne) {
    const std::vector<MonitorBounds> monitors{{0, 0, 1920, 1080, 1.0f, kLeftName},
                                              {1920, 0, 2560, 1440, 1.25f, kWideName}};
    for (const bool adapt : {true, false}) {
        const MonitorBounds target = ChooseMonitor(kNamedWide, 1000, 500, monitors);
        const PhotoPlacement moved =
            AdaptPlacement(At(1000, 500, 300, 10), kNamedWide, target, adapt);
        CHECK_NEAR(moved.centerX, 2920, 1e-6);
        CHECK_NEAR(moved.centerY, 500, 1e-6);
        CHECK_NEAR(moved.sideLength, 300, 1e-4);
        CHECK_NEAR(moved.angle, 10, 1e-6);
    }
}

TEST(MonitorThatOnlyGetsItsNameChangesNothing) {
    // A profile saved before the names were kept has none, and the monitor it finds has one.
    // Dividing by its size and multiplying again would change the size by a little.
    const PhotoPlacement placement = At(1234.567, 456.789, 255.1f, 17);
    for (const bool adapt : {true, false}) {
        const PhotoPlacement moved = AdaptPlacement(placement, kWide, kNamedWide, adapt);
        CHECK(moved.centerX == placement.centerX && moved.centerY == placement.centerY);
        CHECK(moved.sideLength == placement.sideLength);
        const PhotoPlacement resized = ResizeForMonitor(placement, kWide, kNamedWide, adapt);
        CHECK(resized.sideLength == placement.sideLength);
    }
}

TEST(DisconnectedSessionIsKnownByItsMonitor) {
    CHECK(IsDisconnected(std::vector<MonitorBounds>{kStandInAlike}));
    CHECK(IsDisconnected(std::vector<MonitorBounds>{kStandInOfTwo}));
    CHECK(IsDisconnected(std::vector<MonitorBounds>{kStandInSmall}));
    CHECK(!IsDisconnected(std::vector<MonitorBounds>{kNamedWide, kNamedLeft}));
    CHECK(!IsDisconnected(std::vector<MonitorBounds>{kNamedWide, kStandInSmall}));
    // A monitor of a profile that kept no names, and no monitor at all.
    CHECK(!IsDisconnected(std::vector<MonitorBounds>{kWide}));
    CHECK(!IsDisconnected({}));
}

TEST(NewPhotoTakesTheMonitorThatWindowsHasThere) {
    // On whichever monitors the other photos are.
    CHECK((MonitorForNewPhoto(kNamedLeft, -900, 500, std::vector<MonitorBounds>{kNamedWide}) ==
           kNamedLeft));
    CHECK((MonitorForNewPhoto(kNamedLeft, -900, 500, {}) == kNamedLeft));
}

TEST(NewPhotoTakesTheMonitorOfTheOthersInADisconnectedSession) {
    const std::vector<MonitorBounds> both{kNamedWide, kNamedLeft};
    const std::vector<MonitorBounds> wide{MonitorBounds{}, kNamedWide};
    for (const MonitorBounds& standIn : {kStandInAlike, kStandInOfTwo, kStandInSmall}) {
        const std::wstring what = std::format(L"a stand-in {} wide", standIn.width);
        CHECK_FOR((MonitorForNewPhoto(standIn, 2000, 700, both) == kNamedWide), what);
        CHECK_FOR((MonitorForNewPhoto(standIn, -900, 500, both) == kNamedLeft), what);
        // A little beside the monitor of all the photos, as the place of a new one may be.
        CHECK_FOR((MonitorForNewPhoto(standIn, -60, 500, wide) == kNamedWide), what);
        // Nothing to go by.
        CHECK_FOR((MonitorForNewPhoto(standIn, 100, 100, {}) == standIn), what);
        CHECK_FOR((MonitorForNewPhoto(standIn, 100, 100, std::vector<MonitorBounds>(2)) == standIn),
                  what);
    }
}

// The limits are far from the screens that there are: none of them may count as none.
TEST(ScreensThatThereAreCouldBeScreens) {
    for (const MonitorBounds& screen :
         {kWide, kFullHd, kLeft, kNamedWide, kNamedLeft, kStandInAlike, kStandInOfTwo,
          kStandInSmall, MonitorBounds{0, 0, 320, 240, 1.0f}, MonitorBounds{0, 0, 800, 348, 1.0f},
          MonitorBounds{-1080, -400, 1080, 1920, 1.5f}, MonitorBounds{0, 0, 3840, 2160, 3.0f},
          MonitorBounds{7680, 0, 7680, 4320, 5.0f}, MonitorBounds{0, 0, 15360, 8640, 5.0f},
          MonitorBounds{-32768, -32768, 1920, 1080, 1.0f},
          MonitorBounds{30847, 31687, 1920, 1080, 1.0f}}) {
        CHECK_FOR(CouldBeAScreen(screen),
                  std::format(L"{} by {} at {}", screen.width, screen.height, screen.scale));
    }
}

TEST(MonitorWithNumbersBeyondTheLimitsCouldBeNoScreen) {
    const MonitorBounds least{-kFarthestMonitorOrigin, -kFarthestMonitorOrigin,
                              kSmallestMonitorSide, kSmallestMonitorSide, kSmallestMonitorScale};
    const MonitorBounds most{kFarthestMonitorOrigin, kFarthestMonitorOrigin, kLargestMonitorSide,
                             kLargestMonitorSide, kLargestMonitorScale};
    CHECK(CouldBeAScreen(least));
    CHECK(CouldBeAScreen(most));
    // One step beyond with each number in turn.
    const auto with = [](MonitorBounds monitor, auto change) {
        change(monitor);
        return monitor;
    };
    CHECK(!CouldBeAScreen(with(least, [](MonitorBounds& m) { --m.x; })));
    CHECK(!CouldBeAScreen(with(least, [](MonitorBounds& m) { --m.y; })));
    CHECK(!CouldBeAScreen(with(least, [](MonitorBounds& m) { --m.width; })));
    CHECK(!CouldBeAScreen(with(least, [](MonitorBounds& m) { --m.height; })));
    CHECK(!CouldBeAScreen(with(least, [](MonitorBounds& m) { m.scale = 0.499f; })));
    CHECK(!CouldBeAScreen(with(most, [](MonitorBounds& m) { ++m.x; })));
    CHECK(!CouldBeAScreen(with(most, [](MonitorBounds& m) { ++m.y; })));
    CHECK(!CouldBeAScreen(with(most, [](MonitorBounds& m) { ++m.width; })));
    CHECK(!CouldBeAScreen(with(most, [](MonitorBounds& m) { ++m.height; })));
    CHECK(!CouldBeAScreen(with(most, [](MonitorBounds& m) { m.scale = 10.01f; })));

    // No monitor is none, and so is one whose numbers are no numbers of a screen at all.
    CHECK(!CouldBeAScreen(MonitorBounds{}));
    for (const MonitorBounds& none :
         {MonitorBounds{0, 0, 1, 1, 1e9f}, MonitorBounds{0, 0, 1'000'000'000, 1'000'000'000, 1.0f},
          MonitorBounds{0, 0, 2560, 1440, 1e-40f}, MonitorBounds{0, 0, 2560, 1440, 500.0f},
          MonitorBounds{0, 0, 2560, 1440, 0.0f}, MonitorBounds{0, 0, 2560, 1440, -2.0f},
          MonitorBounds{0, 0, 2560, 1440, std::numeric_limits<float>::quiet_NaN()},
          MonitorBounds{0, 0, 2560, 1440, std::numeric_limits<float>::infinity()},
          MonitorBounds{0, 0, -2560, 1440, 1.0f}, MonitorBounds{0, 0, 2560, 0, 1.0f},
          MonitorBounds{std::numeric_limits<int>::min(), 0, 2560, 1440, 1.0f},
          MonitorBounds{0, std::numeric_limits<int>::max(), 2560, 1440, 1.0f},
          MonitorBounds{0, 0, std::numeric_limits<int>::max(), 1440, 1.0f},
          MonitorBounds{0, 0, 2560, std::numeric_limits<int>::min(), 1.0f}}) {
        CHECK_FOR(!CouldBeAScreen(none),
                  std::format(L"{} by {} at {}", none.width, none.height, none.scale));
    }
}

TEST(PhotosComeBackFromADisconnectedSessionAsTheyWere) {
    // A closed Remote Desktop connection takes every monitor away. The photos took the one that
    // Windows gives instead for theirs: those of the monitor on the left came back on the
    // primary one, and large photos came back smaller.
    const std::vector<MonitorBounds> real{kNamedWide, kNamedLeft};
    // The monitors of a Remote Desktop session come back under other names.
    const std::vector<MonitorBounds> renamed{{0, 0, 2560, 1440, 1.25f, L"\\\\.\\DISPLAY17"},
                                             {-1920, 0, 1920, 1080, 1.0f, L"\\\\.\\DISPLAY18"}};
    for (const MonitorBounds& standIn : {kStandInAlike, kStandInOfTwo, kStandInSmall}) {
        const std::vector<MonitorBounds> disconnected{standIn};
        for (const bool adapt : {true, false}) {
            for (const PlacementOnMonitor& photo :
                 {PlacementOnMonitor{At(2300, 1300, 380, 20), kNamedWide},
                  PlacementOnMonitor{At(-1500.25, 900.5, 300, 340), kNamedLeft},
                  PlacementOnMonitor{At(640, 360, kMinSideLength), kNamedWide},
                  // From a profile of a version that kept no names.
                  PlacementOnMonitor{At(-200, 1000, 333.3f, 5), kLeft}}) {
                const std::wstring what =
                    std::format(L"a stand-in {} wide, adapt {}, the photo at {}, {}", standIn.width,
                                adapt, photo.placement.centerX, photo.placement.centerY);
                // Nothing changes meanwhile, so nothing is saved: a program that starts or
                // is closed then finds its photos as they were, too.
                const PlacementOnMonitor away = Through(photo, disconnected, adapt);
                CHECK_FOR(away.monitor == photo.monitor, what);
                CHECK_FOR(SamePlace(away.placement, photo.placement), what);

                const bool onTheLeft = photo.monitor.x < 0;
                for (const std::vector<MonitorBounds>& monitors : {real, renamed}) {
                    const PlacementOnMonitor back = Through(away, monitors, adapt);
                    CHECK_FOR(back.monitor == monitors[onTheLeft ? 1 : 0], what);
                    CHECK_FOR(SamePlace(back.placement, photo.placement), what);
                }
            }
        }
    }
}

// The files of one drop come one after another, and the connection may be closed meanwhile. The
// photos that came after that were measured on the stand-in, and when the monitors were back,
// they lay far from the photo that they had been dropped on, or were larger than it.
TEST(PhotosAddedOnAnotherOneInADisconnectedSessionStayAroundIt) {
    const std::vector<MonitorBounds> real{kNamedWide, kNamedLeft};
    for (const MonitorBounds& standIn : {kStandInAlike, kStandInOfTwo, kStandInSmall}) {
        const std::vector<MonitorBounds> disconnected{standIn};
        const std::vector<ScreenRect> workAreas{{0, 0, standIn.width, standIn.height - 60}};
        for (const bool adapt : {true, false}) {
            for (const PlacementOnMonitor& below :
                 {PlacementOnMonitor{At(1900, 700, 300, 5), kNamedWide},
                  PlacementOnMonitor{At(2460, 100, 300, 5), kNamedWide},
                  PlacementOnMonitor{At(-900, 500, 300, 5), kNamedLeft}}) {
                const std::vector<MonitorBounds> ofPhotos{below.monitor};
                const auto monitorAt = [&](const PhotoPlacement& place) {
                    return MonitorForNewPhoto(standIn, place.centerX, place.centerY, ofPhotos);
                };
                for (int index = 0; index < 70; ++index) {
                    const std::wstring what =
                        std::format(L"photo {} at {}, a stand-in {} wide, adapt {}", index,
                                    below.placement.centerX, standIn.width, adapt);
                    const MonitorBounds monitor = monitorAt(below.placement);
                    PlacementOnMonitor added;
                    added.placement = MakeInheritedPlacement(
                        below.placement, index, WorkAreaOf(monitor, workAreas), monitor.scale);
                    added.monitor = monitorAt(added.placement);
                    const PlacementOnMonitor back =
                        Through(Through(added, disconnected, adapt), real, adapt);
                    CHECK_FOR(back.monitor == below.monitor, what);
                    CHECK_FOR(SamePlace(back.placement, added.placement), what);
                    CHECK_FOR(back.placement.sideLength == below.placement.sideLength, what);
                    CHECK_FOR(back.monitor.Contains(back.placement.centerX, back.placement.centerY),
                              what);
                    CHECK_FOR(std::hypot(back.placement.centerX - below.placement.centerX,
                                         back.placement.centerY - below.placement.centerY) <=
                                  0.65 * 300 * below.monitor.scale,
                              what);
                }
            }
        }
    }
}

TEST(PhotoWithoutAMonitorTakesTheOneOfADisconnectedSession) {
    // A photo from a file that names no monitor has none to keep.
    const std::vector<MonitorBounds> disconnected{kStandInSmall};
    CHECK((ChooseMonitor(MonitorBounds{}, 100, 100, disconnected) == kStandInSmall));
}

TEST(PhotoMadeInADisconnectedSessionFindsTheMonitorOfItsOrigin) {
    // Whatever puts a photo on the desktop then measures it on the monitor that is there.
    const std::vector<MonitorBounds> real{kNamedLeft, kNamedWide};
    for (const bool adapt : {true, false}) {
        const PlacementOnMonitor made{At(1000, 500, 250, 15), kStandInAlike};
        const PlacementOnMonitor still =
            Through(made, std::vector<MonitorBounds>{kStandInAlike}, adapt);
        CHECK(still.monitor == kStandInAlike);
        const PlacementOnMonitor back = Through(still, real, adapt);
        CHECK(back.monitor == kNamedWide);
        CHECK(SamePlace(back.placement, made.placement));
    }
}

TEST(PhotoMovedToAnotherMonitorTakesItsLimit) {
    const PhotoPlacement big = At(100, 100, 380, 20);
    PhotoPlacement moved = ResizeForMonitor(big, kWide, kLeft, false);
    CHECK_NEAR(moved.sideLength, 360, 1e-3);
    CHECK_NEAR(moved.maxSideLength, 360, 1e-3);
    CHECK_NEAR(moved.centerX, 100, 1e-9);
    CHECK_NEAR(moved.angle, 20, 1e-6);
    // Relative to the shorter side: 1080 logical pixels there, 1152 here.
    moved = ResizeForMonitor(big, kWide, kLeft, true);
    CHECK_NEAR(moved.sideLength, 380 * 1080.0 / 1152.0, 1e-3);
    CHECK_NEAR(ResizeForMonitor(moved, kLeft, kWide, true).sideLength, 380, 1e-3);

    // On the same monitor nothing changes.
    CHECK_NEAR(ResizeForMonitor(At(0, 0, 500), kLeft, kLeft, false).sideLength, 500, 1e-6);
}

TEST(CenterMovesOntoTheMonitorByAsLittleAsItTakes) {
    PhotoPlacement moved = MoveCenterOnto(At(12.5, 300, 250, 30), kLeft);
    CHECK(MonitorAt(moved.centerX, moved.centerY) == kLeft);
    CHECK(moved.centerX > -1 && moved.centerX < 0);
    CHECK_NEAR(moved.centerY, 300, 1e-9);
    CHECK_NEAR(moved.sideLength, 250, 1e-6);
    CHECK_NEAR(moved.angle, 30, 1e-6);

    moved = MoveCenterOnto(At(-2500, -40), kLeft);
    CHECK_NEAR(moved.centerX, -1920, 1e-9);
    CHECK_NEAR(moved.centerY, 0, 1e-9);
    // A center on the monitor stays, and without a monitor nothing moves.
    CHECK_NEAR(MoveCenterOnto(At(-700, 500), kLeft).centerX, -700, 1e-9);
    CHECK_NEAR(MoveCenterOnto(At(-2500, 500), MonitorBounds{}).centerX, -2500, 1e-9);
}

TEST(DroppedPhotoHangsFromThePoint) {
    for (const bool adapt : {false, true}) {
        const PlacementOnMonitor photo{At(1280, 700, 380, 30), kWide};
        const PlacementOnMonitor left = Drop(photo, {-960, 300}, adapt);
        CHECK(left.monitor == kLeft);
        CHECK_NEAR(left.placement.sideLength, adapt ? 380 * 1080.0 / 1152.0 : 360, 1e-3);
        PointF top = TopCenterOf(left.placement, left.monitor.scale);
        CHECK_NEAR(top.x, -960, 1e-2);
        CHECK_NEAR(top.y, 300, 1e-2);

        const PlacementOnMonitor back = Drop(left, {1500, 200}, adapt);
        CHECK(back.monitor == kWide);
        top = TopCenterOf(back.placement, back.monitor.scale);
        CHECK_NEAR(top.x, 1500, 1e-2);
        CHECK_NEAR(top.y, 200, 1e-2);
    }
}

TEST(PhotoDroppedAtTheEdgeStaysOnTheMonitorOfItsSize) {
    // The size for the other monitor moves the center of a turned photo sideways, at
    // times back over the edge. The photo then stood on one monitor with the size and
    // the scale of the other, also after a restart.
    int moved = 0;
    for (const float angle : {0.0f, 30.0f, 90.0f, 160.0f, 300.0f}) {
        // An upright photo lies on whole pixels, so its edge may be half a pixel from the point.
        const float exact = std::fmod(angle, 90.0f) == 0 ? 0.51f : 1e-2f;
        for (const bool adapt : {false, true}) {
            for (const PlacementOnMonitor& photo :
                 {PlacementOnMonitor{At(800, 700, 300, angle), kWide},
                  PlacementOnMonitor{At(-800, 700, 300, angle), kLeft}}) {
                for (int x = -250; x <= 250; ++x) {
                    const PointF point{static_cast<float>(x), 500};
                    const PlacementOnMonitor dropped = Drop(photo, point, adapt);
                    const std::wstring what = std::format(L"angle {}, adapt {}, from x {}, to x {}",
                                                          angle, adapt, photo.placement.centerX, x);
                    CHECK_FOR((MonitorAt(dropped.placement.centerX, dropped.placement.centerY) ==
                               dropped.monitor),
                              what);
                    CHECK_FOR(
                        (dropped.placement.sideLength ==
                         ResizeForMonitor(photo.placement, photo.monitor, dropped.monitor, adapt)
                             .sideLength),
                        what);
                    // It moves sideways from the point, and only by a little.
                    const PointF top = TopCenterOf(dropped.placement, dropped.monitor.scale);
                    CHECK_FOR(std::abs(top.y - point.y) < exact, what);
                    CHECK_FOR(std::abs(top.x - point.x) < 60, what);
                    if (std::abs(top.x - point.x) >= exact) {
                        ++moved;
                    }
                }
            }
        }
    }
    CHECK(moved > 0);
}

TEST(WorkAreaIsTheOneOnTheMonitor) {
    CHECK((WorkAreaOf(kLeft, kWorkAreas) == kLeftWork));
    CHECK((WorkAreaOf(kWide, kWorkAreas) == kWideWork));
    // Without one, the whole monitor.
    CHECK(
        (WorkAreaOf(kFullHd, std::vector<ScreenRect>{kLeftWork}) == ScreenRect{0, 0, 1920, 1080}));
}

TEST(BoundsHoldTheWholeOutline) {
    const std::vector<PointF> outline{{10.5f, -3.2f}, {20, 7.9f}, {-4.1f, 2}};
    CHECK((BoundsOf(outline) == ScreenRect{-5, -4, 20, 8}));
    // An edge on a pixel boundary does not take the next pixel for a rounding error.
    const std::vector<PointF> exact{{-0.001f, 9.999f}, {30.001f, 40}};
    CHECK((BoundsOf(exact) == ScreenRect{0, 10, 30, 40}));
    CHECK((BoundsOf(std::vector<PointF>{}) == ScreenRect{}));
}

TEST(PhotoOnTheScreenStaysWhereItIs) {
    CHECK((ShiftOntoScreen({100, 100, 400, 400}, kWideWork, kWorkAreas) == ScreenPoint{}));
    CHECK((ShiftOntoScreen(kLeftWork, kLeftWork, kWorkAreas) == ScreenPoint{}));
    // Across the edge between the monitors, where both show it.
    CHECK((ShiftOntoScreen({-150, 300, 150, 600}, kWideWork, kWorkAreas) == ScreenPoint{}));
    CHECK((ShiftOntoScreen({-150, 300, 150, 600}, kLeftWork, kWorkAreas) == ScreenPoint{}));
    // Without work areas nothing is known.
    CHECK((ShiftOntoScreen({-500, -500, -100, -100}, kWideWork, {}) == ScreenPoint{}));
}

TEST(PhotoBeyondTheScreenMovesOntoItByAsLittleAsItTakes) {
    CHECK((ShiftOntoScreen({100, -250, 400, 50}, kWideWork, kWorkAreas) == ScreenPoint{0, 250}));
    CHECK((ShiftOntoScreen({2400, 1300, 2700, 1600}, kWideWork, kWorkAreas) ==
           ScreenPoint{-140, -220}));
    // Under the taskbar of the monitor on the left, and beyond its far side.
    CHECK(
        (ShiftOntoScreen({-1000, 900, -700, 1200}, kLeftWork, kWorkAreas) == ScreenPoint{0, -168}));
    CHECK((ShiftOntoScreen({-2000, 100, -1700, 400}, kLeftWork, kWorkAreas) == ScreenPoint{80, 0}));
    // A photo larger than the work area is centered on it.
    CHECK((ShiftOntoScreen({-50, -50, 450, 150}, {0, 0, 300, 200},
                           std::vector<ScreenRect>{{0, 0, 300, 200}}) == ScreenPoint{-50, 50}));
}

TEST(PhotoAcrossTheEdgeMovesOffTheMonitorThatCannotShowIt) {
    // The monitor on the left is shorter, and its part of the photo would be cut off below.
    CHECK((ShiftOntoScreen({-150, 900, 150, 1200}, kWideWork, kWorkAreas) == ScreenPoint{150, 0}));
    // Beyond the top of both: down, and still on both.
    CHECK((ShiftOntoScreen({-150, -100, 150, 200}, kWideWork, kWorkAreas) == ScreenPoint{0, 100}));
    CHECK((ShiftOntoScreen({-150, -100, 150, 200}, kLeftWork, kWorkAreas) == ScreenPoint{0, 100}));
    // A monitor that goes on below the primary one shows the part on the left only where it
    // was. Moving up out of the taskbar takes that part beyond it, so the photo moves right, too.
    const ScreenRect lower{-1920, 1300, 0, 2380};
    const std::vector<ScreenRect> areas{kWideWork, lower};
    CHECK((ShiftOntoScreen({-150, 1300, 150, 1450}, kWideWork, areas) == ScreenPoint{150, -70}));
}

TEST(TurnedPhotoDroppedNearTheEdgeOfTheScreenLiesOnIt) {
    // Turned by more than 90 degrees, a photo hangs up from the point, and dropped near the top
    // of the screen it lay almost wholly beyond it.
    const std::vector<PointF> points{{1280, 10}, {2550, 10},  {2550, 1370},  {1280, 1370},
                                     {-960, 10}, {-1910, 10}, {-1910, 1025}, {-960, 1025}};
    int moved = 0;
    for (const float angle : {0.0f, 45.0f, 120.0f, 160.0f, 200.0f, 270.0f, 330.0f}) {
        for (const bool adapt : {false, true}) {
            for (const PointF point : points) {
                const PlacementOnMonitor photo{At(1280, 700, 300, angle), kWide};
                const PlacementOnMonitor dropped = Drop(photo, point, adapt);
                const PlacementOnMonitor free = Drop(photo, point, adapt, {});
                const std::wstring what = std::format(L"angle {}, adapt {}, point {}, {}", angle,
                                                      adapt, point.x, point.y);
                const ScreenRect area = WorkAreaOf(dropped.monitor, kWorkAreas);
                CHECK_FOR((dropped.monitor == free.monitor), what);
                CHECK_FOR(dropped.placement.sideLength == free.placement.sideLength, what);
                CHECK_FOR(OutlineInside(dropped, area), what);

                // By as little as it takes: a photo that moved touches the edge it came from.
                const ScreenRect bounds =
                    BoundsOf(OutlineOf(dropped.placement, dropped.monitor.scale));
                const double dx = dropped.placement.centerX - free.placement.centerX;
                const double dy = dropped.placement.centerY - free.placement.centerY;
                CHECK_FOR(dx == 0 || bounds.left == (dx > 0 ? area.left : bounds.left), what);
                CHECK_FOR(dx == 0 || bounds.right == (dx < 0 ? area.right : bounds.right), what);
                CHECK_FOR(dy == 0 || bounds.top == (dy > 0 ? area.top : bounds.top), what);
                CHECK_FOR(dy == 0 || bounds.bottom == (dy < 0 ? area.bottom : bounds.bottom), what);
                if (OutlineInside(free, area)) {
                    CHECK_FOR(dx == 0 && dy == 0, what);
                } else {
                    ++moved;
                }
            }
        }
    }
    CHECK(moved > 0);
}

TEST(PhotoDroppedAtTheTopOfTheEdgeBetweenMonitorsStaysOnBoth) {
    // Both monitors start at the top, so across the edge the whole width is on the screen
    // down to the taskbar of the shorter one.
    const ScreenRect both{-1920, 0, 2560, 1032};
    for (const float angle : {120.0f, 160.0f, 200.0f}) {
        for (const float x : {-40.0f, 0.0f, 40.0f}) {
            const PlacementOnMonitor dropped =
                Drop({At(1280, 700, 300, angle), kWide}, {x, 10}, true);
            const std::wstring what = std::format(L"angle {}, x {}", angle, x);
            CHECK_FOR(OutlineInside(dropped, both), what);
            CHECK_FOR(!OutlineInside(dropped, kWideWork) && !OutlineInside(dropped, kLeftWork),
                      what);
            CHECK_FOR((MonitorAt(dropped.placement.centerX, dropped.placement.centerY) ==
                       dropped.monitor),
                      what);
        }
    }
}

TEST(PhotoDroppedLowAtTheEdgeBetweenMonitorsMovesOntoTheTallerOne) {
    // The monitor on the left ends higher, and would cut off the part of the photo on it.
    const PlacementOnMonitor dropped = Drop({At(1280, 700, 300, 0), kWide}, {20, 1000}, false);
    CHECK(dropped.monitor == kWide);
    CHECK(OutlineInside(dropped, kWideWork));
    CHECK(BoundsOf(OutlineOf(dropped.placement, dropped.monitor.scale)).left == 0);
}

TEST(FirstNewPhotoIsNearMonitorCenter) {
    std::mt19937 random(1);
    const PhotoPlacement placement = MakeNewPlacement({}, kWide, random);
    const int spread = 1440 / 5;
    CHECK(std::abs(placement.centerX - 1280) <= spread);
    CHECK(std::abs(placement.centerY - 720) <= spread);
    CHECK_NEAR(placement.sideLength, kDefaultSideLength, 1e-3);
    CHECK(placement.angle >= 0 && placement.angle < 360);
}

TEST(NewPhotoStaysBetweenDefaultAndAverageSize) {
    std::mt19937 random(7);
    const std::vector<PhotoPlacement> existing{At(1000, 500, 350), At(1200, 700, 350)};
    for (int i = 0; i < 50; ++i) {
        const PhotoPlacement placement = MakeNewPlacement(existing, kWide, random);
        CHECK(placement.sideLength >= kDefaultSideLength && placement.sideLength <= 350);
        CHECK(std::abs(placement.centerX - 1100) <= 1440 / 5);
    }
}

TEST(NewPhotoAngleAveragesAcrossZero) {
    std::mt19937 random(3);
    const std::vector<PhotoPlacement> existing{At(0, 0, 250, 350), At(0, 0, 250, 10)};
    for (int i = 0; i < 50; ++i) {
        const float angle = MakeNewPlacement(existing, kWide, random).angle;
        CHECK(angle <= 45 || angle >= 315);
    }
}

TEST(InheritedPhotosFanOutFromBase) {
    for (int index = 0; index < 4; ++index) {
        const PhotoPlacement first = AddedTo(At(100, 200, 300, 10), index);
        CHECK(first.centerX == 100 && first.centerY == 200);
        CHECK_NEAR(first.sideLength, 300, 1e-6);
        CHECK_NEAR(FromUpright(first), 7 - 3 * index, 1e-4);
        CHECK_NEAR(FromUpright(AddedTo(At(100, 200, 300, 350), index)), -7 + 3 * index, 1e-4);
    }
}

// It has the place and the size of the one below. At the same angle it would cover that one
// exactly, and seem to have taken its place.
TEST(InheritedPhotoNeverCoversItsBaseExactly) {
    CHECK_NEAR(AddedTo(At(100, 200, 300, 10), 0).angle, 7, 1e-4);
    CHECK_NEAR(AddedTo(At(100, 200, 300, 350), 0).angle, 353, 1e-4);
    // An upright one, and then one that is added to the photo that has just been added.
    const PhotoPlacement added = AddedTo(At(100, 200, 300, 0), 0);
    CHECK_NEAR(added.angle, 357, 1e-4);
    CHECK_NEAR(AddedTo(added, 0).angle, 0, 1e-4);
}

// Each lay three degrees further than the one before, so the thirtieth lay on its side and the
// sixtieth upside down.
TEST(NoneOfManyInheritedPhotosIsTurnedOver) {
    for (const float angle : {0.0f, 6.0f, 12.0f, 40.0f, 90.0f, 179.0f, 180.0f, 270.0f, 350.0f}) {
        const PhotoPlacement base = At(1280, 700, 300, angle);
        const float most = std::max(std::abs(FromUpright(base)), 12.0f);
        for (int index = 0; index < 500; ++index) {
            const PhotoPlacement added = AddedTo(base, index);
            const std::wstring which = std::format(L"{} on {}", index, angle);
            CHECK_FOR(std::abs(FromUpright(added)) <= most + 1e-3, which);
            // One that the user has turned far stays the measure: the others lie about as it does.
            CHECK_FOR(std::abs(NormalizeAngle(added.angle - angle + 180) - 180) <= 24 + 1e-3,
                      which);
            CHECK_FOR(added.angle >= 0 && added.angle < 360, which);
        }
    }
}

// Whoever adds photos to the top one of a heap again and again gets no heap that leans more and
// more.
TEST(HeapsOnHeapsDoNotLeanMoreAndMore) {
    for (const int count : {5, 6, 7, 20, 70}) {
        PhotoPlacement top = At(1280, 700, 300, 12);
        for (int round = 0; round < 50; ++round) {
            top = AddedTo(top, count - 1);
            CHECK_FOR(std::abs(FromUpright(top)) <= 12 + 1e-3, std::to_wstring(count));
        }
    }
}

// The more there are, the wider they lie, so that some of each can be seen. The heap stops
// growing at about a hundred: a thousand photos would cover the desktop otherwise.
TEST(HeapOfInheritedPhotosGrowsWithTheirNumber) {
    const PhotoPlacement base = At(1280, 700, 300, 6);
    const float scale = 1.25f;
    const auto widest = [&](int count) {
        double distance = 0;
        for (int index = 0; index < count; ++index) {
            const PhotoPlacement added =
                MakeInheritedPlacement(base, index, {0, 0, 2560, 1440}, scale);
            distance = std::max(
                distance, std::hypot(added.centerX - base.centerX, added.centerY - base.centerY));
            CHECK(added.sideLength == base.sideLength);
        }
        return distance / (base.sideLength * scale);
    };
    CHECK(widest(4) == 0);
    CHECK(widest(5) > 0 && widest(5) < 0.1);
    CHECK(widest(20) > 0.2 && widest(20) < 0.3);
    CHECK(widest(70) > 0.4 && widest(70) < 0.55);
    CHECK(widest(100) < 0.65);
    CHECK(widest(1000) < 0.65);
}

// Photos of one size that lie alike hide each other, and the heap looks like fewer than it has.
TEST(NoTwoInheritedPhotosLieAlike) {
    const PhotoPlacement base = At(1280, 700, 300, 6);
    std::vector<PhotoPlacement> all{base};
    for (int index = 0; index < 300; ++index) {
        const PhotoPlacement added = AddedTo(base, index);
        for (const PhotoPlacement& other : all) {
            // A corner of it moves by so much on the screen if it is turned by one degree.
            const double corner = 300 * 1.25 / 2 * std::numbers::pi / 180;
            const double apart =
                std::hypot(added.centerX - other.centerX, added.centerY - other.centerY) +
                std::abs(FromUpright(added) - FromUpright(other)) * corner;
            CHECK_FOR(apart > 3, std::to_wstring(index));
        }
        all.push_back(added);
    }
}

// Photos on one side of the heap are not all turned in one direction.
TEST(TurnsInAHeapDoNotFollowThePlaces) {
    const PhotoPlacement base = At(1280, 700, 300, 0);
    // To the left, to the right, above and below, and there counterclockwise and clockwise.
    int turned[4][2]{};
    for (int index = 4; index < 100; ++index) {
        const PhotoPlacement added = AddedTo(base, index);
        const int direction = FromUpright(added) < 0 ? 0 : 1;
        ++turned[added.centerX < base.centerX ? 0 : 1][direction];
        ++turned[added.centerY < base.centerY ? 2 : 3][direction];
    }
    for (const auto& side : turned) {
        CHECK(side[0] >= 16 && side[1] >= 16);
    }
}

// At the edge of the screen the heap grows the other way. The photo below may lie beyond the
// edge, and no other goes further out than it.
TEST(HeapOfInheritedPhotosStaysOnTheScreen) {
    // A photo reaches so far from its center if it is square and turned by 45 degrees.
    const double half = std::hypot(300.0, 300.0) * kWide.scale / 2;
    for (const double x : {-50.0, 10.0, 150.0, 1280.0, 2400.0, 2560.0, 2700.0}) {
        for (const double y : {-50.0, 10.0, 150.0, 700.0, 1300.0, 1440.0, 1500.0}) {
            const PhotoPlacement base = At(x, y, 300, 6);
            const double left = std::min(x, kWideWork.left + half);
            const double right = std::max(x, kWideWork.right - half);
            const double top = std::min(y, kWideWork.top + half);
            const double bottom = std::max(y, kWideWork.bottom - half);
            double widest = 0;
            int inLine = 0;
            for (int index = 4; index < 200; ++index) {
                const PhotoPlacement added = AddedTo(base, index);
                const std::wstring which = std::format(L"{} at {}, {}", index, x, y);
                CHECK_FOR(added.centerX >= left && added.centerX <= right, which);
                CHECK_FOR(added.centerY >= top && added.centerY <= bottom, which);
                widest = std::max(widest, std::hypot(added.centerX - x, added.centerY - y));
                inLine += added.centerX == left || added.centerX == right || added.centerY == top ||
                                  added.centerY == bottom
                              ? 1
                              : 0;
            }
            // For that it neither becomes a pile in one place nor a row along the edge.
            CHECK_FOR(widest > 0.4 * 300 * kWide.scale, std::format(L"{}, {}", x, y));
            CHECK_FOR(inLine == 0, std::format(L"{}, {}", x, y));
        }
    }
}

// There may be no monitor for a moment, and a photo of an old profile can be larger than its
// monitor. The photos then lie on the one below.
TEST(InheritedPhotosWithoutRoomStayWhereTheirBaseIs) {
    const PhotoPlacement base = At(500, 400, 300, 6);
    for (const ScreenRect& area : {ScreenRect{}, ScreenRect{450, 350, 550, 450}}) {
        for (int index = 0; index < 200; ++index) {
            const PhotoPlacement added = MakeInheritedPlacement(base, index, area, 1);
            CHECK(std::isfinite(added.centerX) && std::isfinite(added.centerY));
            CHECK(std::hypot(added.centerX - 500, added.centerY - 400) <= 0.65 * 300 * 1.5);
        }
    }
}

namespace {

// The turn from one angle to the other the shorter way, below zero if it is counterclockwise.
float TurnFrom(float from, float to) {
    return std::fmod(to - from + 540.0f, 360.0f) - 180.0f;
}

}  // namespace

TEST(RandomizeTurnsEveryPhotoALittleEitherWay) {
    std::mt19937 random(5);
    int counterclockwise = 0;
    int clockwise = 0;
    float least = 360;
    float most = 0;
    for (const float angle : {0.0f, 3.0f, 357.0f, 180.0f}) {
        for (int i = 0; i < 500; ++i) {
            const float turned = RandomlyTurned(angle, random);
            CHECK(turned >= 0 && turned < 360);
            const float turn = TurnFrom(angle, turned);
            CHECK_FOR(std::abs(turn) >= 2 - 1e-3f && std::abs(turn) <= 6 + 1e-3f,
                      std::format(L"{} by {}", angle, turn));
            (turn < 0 ? counterclockwise : clockwise) += 1;
            least = std::min(least, std::abs(turn));
            most = std::max(most, std::abs(turn));
        }
    }
    CHECK(counterclockwise > 800 && clockwise > 800);
    CHECK(least < 2.1f && most > 5.9f);
}

TEST(RandomizeResizesEveryPhotoALittleEitherWay) {
    std::mt19937 random(6);
    int smaller = 0;
    int larger = 0;
    for (const float limit : {400.0f, 0.0f}) {
        for (int i = 0; i < 500; ++i) {
            const float change = RandomlyResized(250, limit, random) / 250 - 1;
            CHECK_FOR(std::abs(change) >= 0.04f - 1e-5f && std::abs(change) <= 0.10f + 1e-5f,
                      std::format(L"{}", change));
            (change < 0 ? smaller : larger) += 1;
        }
    }
    CHECK(smaller > 400 && larger > 400);
}

TEST(RandomizeResizesTheOtherWayAtTheLimitsOfTheSize) {
    std::mt19937 random(8);
    for (int i = 0; i < 200; ++i) {
        const float fromLargest = RandomlyResized(300, 300, random);
        CHECK(fromLargest >= 270 - 1e-3f && fromLargest <= 288 + 1e-3f);
        const float fromSmallest = RandomlyResized(kMinSideLength, 300, random);
        CHECK(fromSmallest >= kMinSideLength * 1.04f - 1e-3f &&
              fromSmallest <= kMinSideLength * 1.10f + 1e-3f);
        // A photo of an old profile may be larger than its monitor allows, and a monitor may be
        // too small for the least size.
        CHECK_NEAR(RandomlyResized(400, 300, random), 300, 1e-3);
        CHECK_NEAR(RandomlyResized(kMinSideLength, 50, random), kMinSideLength, 1e-3);
    }
}

TEST(RandomizeMovesEveryPhotoALittleInAnyDirection) {
    std::mt19937 random(9);
    const ScreenRect photo{1000, 500, 1300, 800};
    int quarters[4]{};
    // Without a work area, as there may be no monitor for a moment, it moves all the same.
    for (const ScreenRect& area : {kWideWork, ScreenRect{}}) {
        for (int i = 0; i < 500; ++i) {
            const ScreenPoint shift = RandomShift(photo, 300, area, random);
            // 12 to 30 pixels, with each axis rounded to whole ones.
            const double distance = std::hypot(shift.x, shift.y);
            CHECK_FOR(distance >= 11.3 && distance <= 30.7, std::format(L"{}", distance));
            ++quarters[(shift.x < 0 ? 1 : 0) + (shift.y < 0 ? 2 : 0)];
        }
    }
    for (const int count : quarters) {
        CHECK(count > 150);
    }
}

// So a photo on the screen stays there, and a photo on none comes no further out. One that is
// longer than the work area may not move along that axis.
TEST(RandomizeMovesAPhotoNoFurtherBeyondTheWorkArea) {
    std::mt19937 random(10);
    const auto beyond = [](const ScreenRect& photo, const ScreenRect& area) {
        return std::pair{
            std::max(area.left - photo.left, 0) + std::max(photo.right - area.right, 0),
            std::max(area.top - photo.top, 0) + std::max(photo.bottom - area.bottom, 0)};
    };
    const struct {
        ScreenRect photo;
        ScreenRect area;
    } cases[] = {
        {{0, 0, 300, 300}, kWideWork},          {{2260, 1080, 2560, 1380}, kWideWork},
        {{1000, 0, 1300, 300}, kWideWork},      {{2255, 500, 2555, 800}, kWideWork},
        {{-100, 500, 200, 800}, kWideWork},     {{-100'300, 1300, -100'000, 1600}, kWideWork},
        {{-10, 20, 120, 80}, {0, 0, 100, 100}},
    };
    for (const auto& [photo, area] : cases) {
        const auto before = beyond(photo, area);
        for (int i = 0; i < 200; ++i) {
            const ScreenPoint shift = RandomShift(photo, 300, area, random);
            const ScreenRect moved{photo.left + shift.x, photo.top + shift.y, photo.right + shift.x,
                                   photo.bottom + shift.y};
            const auto after = beyond(moved, area);
            const std::wstring which =
                std::format(L"{}, {} by {}, {}", photo.left, photo.top, shift.x, shift.y);
            CHECK_FOR(after.first <= before.first && after.second <= before.second, which);
            if (photo.width() < area.width()) {
                CHECK_FOR(std::hypot(shift.x, shift.y) >= 11.3, which);
            }
        }
    }
}
