// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <random>
#include <span>
#include <string>
#include <string_view>
#include <tuple>

#include "core/geometry.hpp"
#include "core/photo.hpp"
#include "core/window_placement.hpp"

namespace polarpins::core {

// A monitor in physical pixels, with its display scale (1.0 at 96 DPI).
struct MonitorBounds {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    float scale = 1;
    // The name that Windows gives the monitor, such as \\.\DISPLAY1, or empty if
    // it is not known. It stays when another monitor becomes the primary one and
    // every origin moves.
    std::wstring device;

    bool operator==(const MonitorBounds&) const = default;

    bool IsValid() const { return width > 0 && height > 0 && scale > 0; }
    // The same place, size and scale, whatever the name.
    bool SameArea(const MonitorBounds& other) const {
        return std::tie(x, y, width, height, scale) ==
               std::tie(other.x, other.y, other.width, other.height, other.scale);
    }
    bool Contains(double px, double py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
    float LogicalShortSide() const {
        return static_cast<float>(width < height ? width : height) / scale;
    }
};

// The name of the one monitor that a session has while nobody is connected to it, as after a
// Remote Desktop connection was closed without a sign-out. Windows gives it in place of all
// the real ones, which come back with the connection, at times under other names.
inline constexpr std::wstring_view kDisconnectedMonitor = L"WinDisc";

// Whether these are the monitors of a session that nobody is connected to.
bool IsDisconnected(std::span<const MonitorBounds> monitors);

// The numbers that a monitor may have. They are far from those of the screens that there
// are, so that none of them is taken for none: a screen of 320 by 240 pixels and one of
// 15,360 by 8,640 are within them, Windows offers scales from 1 to 5, and it keeps the
// places on its virtual screen in 16 bits, so that none is beyond 32,767 there.
inline constexpr int kSmallestMonitorSide = 200;
inline constexpr int kLargestMonitorSide = 32767;
inline constexpr float kSmallestMonitorScale = 0.5f;
inline constexpr float kLargestMonitorScale = 10;
inline constexpr int kFarthestMonitorOrigin = 1'000'000;

// Whether a screen could be this monitor. The monitor of a photo may come from a file, and a
// list that someone else has made, or a damaged one, can give it any numbers: a side of one
// pixel, a scale of a billion. The place and the size of a photo are reckoned from its
// monitor, so one that no screen could be counts as none when it is read (decision 0054).
bool CouldBeAScreen(const MonitorBounds& monitor);

// Photos may not grow beyond a third of the monitor's shorter side.
float MaxSideLengthFor(const MonitorBounds& monitor);

// The side length that looks the same on the other monitor.
float AdaptSideLength(float sideLength, const MonitorBounds& from, const MonitorBounds& to);

// Moves a photo to another monitor or to a changed one. With adaptToResolution
// the photo keeps its relative position and size on the screen. Without it, it
// keeps its offset and size in logical pixels.
PhotoPlacement AdaptPlacement(const PhotoPlacement& placement, const MonitorBounds& from,
                              const MonitorBounds& to, bool adaptToResolution);

// The monitor a photo belongs to now: the one with the same name, else the one
// with the same origin, else the one containing the point, else the nearest.
// Returns previous if none exist, and also while the session is disconnected:
// nobody sees the photo then, and it is to find its own monitor again afterwards.
MonitorBounds ChooseMonitor(const MonitorBounds& previous, double x, double y,
                            std::span<const MonitorBounds> monitors);

// The monitor for a new photo that is put at the point: found, the one that Windows has there.
// While nobody is connected to the session, Windows finds only the stand-in there. The photo
// then takes one of those that the photos around it keep (ofPhotos): the one with the point,
// or the nearest. Among no photos it takes the stand-in (decision 0080).
MonitorBounds MonitorForNewPhoto(const MonitorBounds& found, double x, double y,
                                 std::span<const MonitorBounds> ofPhotos);

// The size of a photo that has been moved from one monitor to another, where it
// stays. With adaptToResolution it keeps its size relative to the monitor. It is
// never larger than the new monitor allows.
PhotoPlacement ResizeForMonitor(const PhotoPlacement& placement, const MonitorBounds& from,
                                const MonitorBounds& to, bool adaptToResolution);

// The placement moved by as little as it takes to have its center on the monitor.
PhotoPlacement MoveCenterOnto(const PhotoPlacement& placement, const MonitorBounds& monitor);

// The work area of the monitor: the one of workAreas that lies on it, else the
// whole monitor.
ScreenRect WorkAreaOf(const MonitorBounds& monitor, std::span<const ScreenRect> workAreas);

// The pixels that the outline covers, at least in part.
ScreenRect BoundsOf(std::span<const PointF> outline);

// How far a photo with these bounds has to move to lie on the screen. If the
// work areas hold all of it, as they may across the edge between two monitors,
// it stays. Else it moves into the work area of its own monitor along one axis
// if that is enough, and along both if not. Nothing moves without work areas.
ScreenPoint ShiftOntoScreen(const ScreenRect& photo, const ScreenRect& own,
                            std::span<const ScreenRect> workAreas);

struct PlacementOnMonitor {
    PhotoPlacement placement;
    MonitorBounds monitor;
};

// Puts the middle of the photo's top edge at the point, as dropping the photo
// there does: within half a pixel of it, if the photo is upright and so lies on
// whole pixels. The photo takes the monitor of its center, and the size for it.
// Near the edge between two monitors, the photo may stand a few pixels aside
// so that its center stays on the monitor that it has the size for. Near the
// edge of the screen, it moves onto the screen by as little as it takes.
// monitorAt(x, y) gives the monitor of a point on the screen, or the nearest one,
// and outlineOf(placement, scale) the outline of the photo there, as the
// outerPolygon of its layout: the middle of its top edge is the second point.
template <class OutlineFinder, class MonitorFinder>
PlacementOnMonitor PlaceTopCenterAt(PlacementOnMonitor photo, PointF point, bool adaptToResolution,
                                    std::span<const ScreenRect> workAreas,
                                    const OutlineFinder& outlineOf,
                                    const MonitorFinder& monitorAt) {
    const auto shift = [&] {
        const PointF top = outlineOf(photo.placement, photo.monitor.scale)[1];
        photo.placement.centerX += point.x - top.x;
        photo.placement.centerY += point.y - top.y;
    };
    shift();
    const MonitorBounds monitor = monitorAt(photo.placement.centerX, photo.placement.centerY);
    photo.placement = ResizeForMonitor(photo.placement, photo.monitor, monitor, adaptToResolution);
    photo.monitor = monitor;
    shift();  // the size may have changed with the monitor

    // The new size moves the center of a turned photo sideways, and that can take it back
    // over the edge. Taking the other monitor would only change the size again, so the photo
    // moves by those few pixels instead.
    if (monitorAt(photo.placement.centerX, photo.placement.centerY) != photo.monitor) {
        photo.placement = MoveCenterOnto(photo.placement, photo.monitor);
    }

    // A turned photo hangs sideways or up from the point, and near the edge of the screen most
    // of it could lie beyond. It moves into the work area of its own monitor, so its center
    // stays there.
    const PhotoPolygon outline = outlineOf(photo.placement, photo.monitor.scale);
    const ScreenPoint onScreen =
        ShiftOntoScreen(BoundsOf(outline), WorkAreaOf(photo.monitor, workAreas), workAreas);
    photo.placement.centerX += onScreen.x;
    photo.placement.centerY += onScreen.y;
    return photo;
}

// A placement for a new photo: near the average of the existing ones, or in
// the middle of the monitor if there are none.
PhotoPlacement MakeNewPlacement(std::span<const PhotoPlacement> existing,
                                const MonitorBounds& monitor, std::mt19937& random);

// A placement for a photo added on top of an existing one, the index-th of those that are added
// together, from 0. It has the size of the one below and is turned a little from it, the first
// one too: at the same angle it would cover that photo exactly, and seem to have taken its
// place. The first few are a fan in the place of that photo. The others are a heap around it,
// which becomes wider with their number, and none of them is turned far. The work area and the
// scale are those of the monitor of the photo below: near the edge the heap grows inward.
PhotoPlacement MakeInheritedPlacement(const PhotoPlacement& base, int index,
                                      const ScreenRect& workArea, float scale);

// "Randomize" of the Photo Manager changes each photo a little, by a random amount between a
// least and a most one, either way: every photo changes so that it can be seen, and none far
// (decision 0095).

// The angle turned by 2 to 6 degrees.
float RandomlyTurned(float angle, std::mt19937& random);

// The side 4 to 10 percent longer or shorter. Where the limits of the size leave no room for the
// change one way, it goes the other.
float RandomlyResized(float sideLength, float maxSideLength, std::mt19937& random);

// How far to move a photo with these bounds, in physical pixels: by 4 to 10 percent of its side,
// which is given in physical pixels too, in any direction. Along an axis where that would take it
// further beyond the work area than it lies, it moves the other way, so a photo on the screen
// stays there. Without a work area it moves freely.
ScreenPoint RandomShift(const ScreenRect& photo, float side, const ScreenRect& workArea,
                        std::mt19937& random);

}  // namespace polarpins::core
