// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/placement.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <numbers>
#include <vector>

#include "core/geometry.hpp"

namespace polarpins::core {
namespace {

constexpr float kMaxSideFraction = 1.0f / 3.0f;
constexpr int kPositionSpreadDivisor = 5;
constexpr int kAngleSpread = 45;
constexpr float kInheritedAngleStep = 3;
// So many of the photos that are added together are fanned out. The others are a heap, and no
// photo of it is turned further than the last one of the fan.
constexpr int kFanPhotos = 4;
constexpr float kHeapTurn = kFanPhotos * kInheritedAngleStep;
// How far from the middle the first photo of the heap lies, in sides. The distance grows with
// the root of the number, so the heap is as dense at its edge as in its middle.
constexpr double kHeapGrowth = 0.06;
// After so many the heap does not become wider anymore: the next ones begin near the middle again.
constexpr int kHeapLayer = 100;

// "Randomize": the least change can be seen on a single photo, and with the most the photos still
// lie about as the user has put them. Resizing and moving count in parts of the side.
constexpr float kLeastRandomTurn = 2;
constexpr float kMostRandomTurn = 6;
constexpr float kLeastRandomResize = 0.04f;
constexpr float kMostRandomResize = 0.10f;
constexpr double kLeastRandomShift = 0.04;
constexpr double kMostRandomShift = 0.10;

// Uniform in [0, range), and 0 for an empty range.
int RandomBelow(std::mt19937& random, int range) {
    if (range <= 0) {
        return 0;
    }
    return std::uniform_int_distribution<int>(0, range - 1)(random);
}

template <class Number>
Number RandomBetween(std::mt19937& random, Number least, Number most) {
    return std::uniform_real_distribution<Number>(least, most)(random);
}

bool RandomlyTrue(std::mt19937& random) {
    return std::bernoulli_distribution(0.5)(random);
}

// How far [low, high) reaches beyond [areaLow, areaHigh), on both ends together.
int Overhang(int low, int high, int areaLow, int areaHigh) {
    return std::max(areaLow - low, 0) + std::max(high - areaHigh, 0);
}

// The shift along one axis, the other way if it would take [low, high) further out, and none if
// both would. Only a range longer than the area can be taken further out both ways.
int ShiftWithin(int shift, int low, int high, int areaLow, int areaHigh) {
    const int overhang = Overhang(low, high, areaLow, areaHigh);
    if (Overhang(low + shift, high + shift, areaLow, areaHigh) <= overhang) {
        return shift;
    }
    if (Overhang(low - shift, high - shift, areaLow, areaHigh) <= overhang) {
        return -shift;
    }
    return 0;
}

double DistanceSquared(const MonitorBounds& monitor, double x, double y) {
    const double dx = std::max({monitor.x - x, 0.0, x - (monitor.x + monitor.width)});
    const double dy = std::max({monitor.y - y, 0.0, y - (monitor.y + monitor.height)});
    return dx * dx + dy * dy;
}

std::int64_t AreaOf(const ScreenRect& rect) {
    return rect.width() > 0 && rect.height() > 0
               ? static_cast<std::int64_t>(rect.width()) * rect.height()
               : 0;
}

// Whether the work areas hold all of the rectangle. They never overlap, as monitors do not.
bool Holds(std::span<const ScreenRect> workAreas, const ScreenRect& rect) {
    std::int64_t held = 0;
    for (const ScreenRect& area : workAreas) {
        held += AreaOf({std::max(area.left, rect.left), std::max(area.top, rect.top),
                        std::min(area.right, rect.right), std::min(area.bottom, rect.bottom)});
    }
    return held >= AreaOf(rect);
}

// How far [low, high) has to move to lie in [areaLow, areaHigh), or to have the same middle if
// it is longer.
int ShiftInto(int low, int high, int areaLow, int areaHigh) {
    if (high - low > areaHigh - areaLow) {
        return (areaLow + areaHigh - low - high) / 2;
    }
    if (low < areaLow) {
        return areaLow - low;
    }
    return high > areaHigh ? areaHigh - high : 0;
}

double FractionOf(double value) {
    return value - std::floor(value);
}

// What would go beyond an end of the room is turned back there, and comes to lie as far inside as
// it would have gone out. If there is no room for that, it stays at the other end.
double TurnBackInside(double at, double low, double high) {
    if (at < low) {
        at = 2 * low - at;
    } else if (at > high) {
        at = 2 * high - at;
    }
    return std::clamp(at, low, high);
}

}  // namespace

float MaxSideLengthFor(const MonitorBounds& monitor) {
    return monitor.IsValid() ? monitor.LogicalShortSide() * kMaxSideFraction : 0;
}

float AdaptSideLength(float sideLength, const MonitorBounds& from, const MonitorBounds& to) {
    if (!from.IsValid() || !to.IsValid()) {
        return sideLength;
    }
    return sideLength * to.LogicalShortSide() / from.LogicalShortSide();
}

PhotoPlacement AdaptPlacement(const PhotoPlacement& placement, const MonitorBounds& from,
                              const MonitorBounds& to, bool adaptToResolution) {
    PhotoPlacement result = placement;
    if (from.IsValid() && to.IsValid() && !from.SameArea(to)) {
        if (adaptToResolution) {
            result.centerX = to.x + (placement.centerX - from.x) / from.width * to.width;
            result.centerY = to.y + (placement.centerY - from.y) / from.height * to.height;
            result.sideLength = AdaptSideLength(placement.sideLength, from, to);
        } else {
            result.centerX = to.x + (placement.centerX - from.x) / from.scale * to.scale;
            result.centerY = to.y + (placement.centerY - from.y) / from.scale * to.scale;
        }
    }
    result.maxSideLength = MaxSideLengthFor(to);
    result.sideLength = ClampSideLength(result.sideLength, result.maxSideLength);
    return result;
}

bool IsDisconnected(std::span<const MonitorBounds> monitors) {
    return !monitors.empty() && std::ranges::all_of(monitors, [](const MonitorBounds& monitor) {
        return monitor.device == kDisconnectedMonitor;
    });
}

bool CouldBeAScreen(const MonitorBounds& monitor) {
    const auto isSide = [](int side) {
        return side >= kSmallestMonitorSide && side <= kLargestMonitorSide;
    };
    const auto isNear = [](int origin) {
        return origin >= -kFarthestMonitorOrigin && origin <= kFarthestMonitorOrigin;
    };
    // A scale that is not a number is within no limits.
    return isSide(monitor.width) && isSide(monitor.height) &&
           monitor.scale >= kSmallestMonitorScale && monitor.scale <= kLargestMonitorScale &&
           isNear(monitor.x) && isNear(monitor.y);
}

MonitorBounds ChooseMonitor(const MonitorBounds& previous, double x, double y,
                            std::span<const MonitorBounds> monitors) {
    if (monitors.empty()) {
        return previous;
    }
    // The monitor of a disconnected session stands in for all the real ones. A photo that took
    // it for its own would come back on the primary monitor, whichever it had been on, and
    // with the size for another screen. One that has no monitor yet takes what there is.
    if (previous.IsValid() && IsDisconnected(monitors)) {
        return previous;
    }
    if (!previous.device.empty()) {
        for (const MonitorBounds& monitor : monitors) {
            if (monitor.device == previous.device) {
                return monitor;
            }
        }
    }
    // Without the name, as in a profile of an older version or once the monitor is gone. The
    // origin finds a monitor that has a new size, and the primary one after it has changed.
    if (previous.IsValid()) {
        for (const MonitorBounds& monitor : monitors) {
            if (monitor.x == previous.x && monitor.y == previous.y) {
                return monitor;
            }
        }
    }
    const MonitorBounds* nearest = &monitors.front();
    double best = std::numeric_limits<double>::max();
    for (const MonitorBounds& monitor : monitors) {
        const double distance = DistanceSquared(monitor, x, y);
        if (distance < best) {
            best = distance;
            nearest = &monitor;
        }
    }
    return *nearest;
}

MonitorBounds MonitorForNewPhoto(const MonitorBounds& found, double x, double y,
                                 std::span<const MonitorBounds> ofPhotos) {
    if (!IsDisconnected(std::span(&found, 1))) {
        return found;
    }
    std::vector<MonitorBounds> kept;
    std::ranges::copy_if(ofPhotos, std::back_inserter(kept), &MonitorBounds::IsValid);
    return kept.empty() ? found : ChooseMonitor(MonitorBounds{}, x, y, kept);
}

PhotoPlacement ResizeForMonitor(const PhotoPlacement& placement, const MonitorBounds& from,
                                const MonitorBounds& to, bool adaptToResolution) {
    if (from.SameArea(to)) {
        return placement;
    }
    PhotoPlacement result = placement;
    if (adaptToResolution) {
        result.sideLength = AdaptSideLength(placement.sideLength, from, to);
    }
    result.maxSideLength = MaxSideLengthFor(to);
    result.sideLength = ClampSideLength(result.sideLength, result.maxSideLength);
    return result;
}

PhotoPlacement MoveCenterOnto(const PhotoPlacement& placement, const MonitorBounds& monitor) {
    if (!monitor.IsValid()) {
        return placement;
    }
    constexpr double kInside = 0.5;  // the last pixel of the monitor still counts as its own
    PhotoPlacement result = placement;
    result.centerX = std::clamp(placement.centerX, static_cast<double>(monitor.x),
                                monitor.x + monitor.width - kInside);
    result.centerY = std::clamp(placement.centerY, static_cast<double>(monitor.y),
                                monitor.y + monitor.height - kInside);
    return result;
}

ScreenRect WorkAreaOf(const MonitorBounds& monitor, std::span<const ScreenRect> workAreas) {
    const ScreenRect whole{monitor.x, monitor.y, monitor.x + monitor.width,
                           monitor.y + monitor.height};
    for (const ScreenRect& area : workAreas) {
        if (area.left >= whole.left && area.top >= whole.top && area.right <= whole.right &&
            area.bottom <= whole.bottom) {
            return area;
        }
    }
    return whole;
}

ScreenRect BoundsOf(std::span<const PointF> outline) {
    if (outline.empty()) {
        return {};
    }
    // Rounding errors may put an edge that lies on a pixel boundary a little beyond it.
    constexpr float kSlack = 0.01f;
    float left = outline.front().x;
    float top = outline.front().y;
    float right = left;
    float bottom = top;
    for (const PointF& point : outline) {
        left = std::min(left, point.x);
        top = std::min(top, point.y);
        right = std::max(right, point.x);
        bottom = std::max(bottom, point.y);
    }
    return {static_cast<int>(std::floor(left + kSlack)), static_cast<int>(std::floor(top + kSlack)),
            static_cast<int>(std::ceil(right - kSlack)),
            static_cast<int>(std::ceil(bottom - kSlack))};
}

ScreenPoint ShiftOntoScreen(const ScreenRect& photo, const ScreenRect& own,
                            std::span<const ScreenRect> workAreas) {
    if (workAreas.empty()) {
        return {};
    }
    const ScreenPoint inside{ShiftInto(photo.left, photo.right, own.left, own.right),
                             ShiftInto(photo.top, photo.bottom, own.top, own.bottom)};
    // Along one axis first: across the edge between two monitors that may be enough, and the
    // photo stays on both.
    const ScreenPoint candidates[] = {{0, 0}, {inside.x, 0}, {0, inside.y}};
    const auto length = [](const ScreenPoint& shift) {
        return std::abs(shift.x) + std::abs(shift.y);
    };
    const ScreenPoint* best = nullptr;
    for (const ScreenPoint& shift : candidates) {
        const ScreenRect moved{photo.left + shift.x, photo.top + shift.y, photo.right + shift.x,
                               photo.bottom + shift.y};
        if (Holds(workAreas, moved) && (!best || length(shift) < length(*best))) {
            best = &shift;
        }
    }
    return best ? *best : inside;
}

PhotoPlacement MakeNewPlacement(std::span<const PhotoPlacement> existing,
                                const MonitorBounds& monitor, std::mt19937& random) {
    PhotoPlacement result;
    result.centerX = monitor.x + monitor.width / 2.0;
    result.centerY = monitor.y + monitor.height / 2.0;

    float side = 0;
    float angle = 0;
    if (!existing.empty()) {
        double sumX = 0;
        double sumY = 0;
        double sumSide = 0;
        double sumAngle = 0;
        for (const PhotoPlacement& placement : existing) {
            sumX += placement.centerX;
            sumY += placement.centerY;
            sumSide += placement.sideLength;
            sumAngle += placement.angle > 180 ? placement.angle - 360 : placement.angle;
        }
        const double count = static_cast<double>(existing.size());
        result.centerX = sumX / count;
        result.centerY = sumY / count;
        side = static_cast<float>(sumSide / count);
        angle = static_cast<float>(sumAngle / count);
    }

    const int spread = std::min(monitor.width, monitor.height) / kPositionSpreadDivisor;
    result.centerX += RandomBelow(random, spread) - RandomBelow(random, spread);
    result.centerY += RandomBelow(random, spread) - RandomBelow(random, spread);

    // Somewhere between the default size and the average one.
    if (side <= 0) {
        side = kDefaultSideLength;
    }
    const float delta = side - kDefaultSideLength;
    const int offset = RandomBelow(random, static_cast<int>(std::abs(delta)));
    result.sideLength = kDefaultSideLength + static_cast<float>(delta < 0 ? -offset : offset);

    result.angle = NormalizeAngle(angle + static_cast<float>(RandomBelow(random, kAngleSpread) -
                                                             RandomBelow(random, kAngleSpread)));
    result.maxSideLength = MaxSideLengthFor(monitor);
    result.sideLength = ClampSideLength(result.sideLength, result.maxSideLength);
    return result;
}

PhotoPlacement MakeInheritedPlacement(const PhotoPlacement& base, int index,
                                      const ScreenRect& workArea, float scale) {
    PhotoPlacement result = base;
    const float toUpright = base.angle < 180 ? -1.0f : 1.0f;
    if (index < kFanPhotos) {
        result.angle = NormalizeAngle(base.angle + toUpright * kInheritedAngleStep *
                                                       static_cast<float>(index + 1));
        return result;
    }

    // Multiples of an irrational number, without their whole part, lie evenly and never repeat,
    // and those that follow each other are far apart. The golden ratio does so for the places, as
    // for the seeds of a sunflower. The turns need another one: with the same, all the photos on
    // one side of the heap would be turned alike.
    const int number = index - kFanPhotos + 1;
    const double turn = 2 * FractionOf(0.5 + number * std::numbers::sqrt2) - 1;
    const double direction = 2 * std::numbers::pi * FractionOf(number * std::numbers::phi);

    // The heap lies about a little more upright than the photo below, if that is turned. So no
    // photo is turned further than that one or than kHeapTurn, and heaps that are put on heaps
    // do not lean more and more.
    const float fromUpright = std::min(base.angle, 360 - base.angle);
    result.angle = NormalizeAngle(base.angle + toUpright * (std::min(fromUpright, kHeapTurn) +
                                                            kHeapTurn * static_cast<float>(turn)));

    const double side = static_cast<double>(base.sideLength) * scale;
    const double distance = kHeapGrowth * std::sqrt(1 + (number - 1) % kHeapLayer) * side;
    // A photo reaches no further from its center than half the diagonal of a square, however it
    // is turned. The one below may lie further out than that allows, and is the end then.
    const double reach = side * std::numbers::sqrt2 / 2;
    result.centerX = TurnBackInside(base.centerX + distance * std::cos(direction),
                                    std::min(base.centerX, workArea.left + reach),
                                    std::max(base.centerX, workArea.right - reach));
    result.centerY = TurnBackInside(base.centerY + distance * std::sin(direction),
                                    std::min(base.centerY, workArea.top + reach),
                                    std::max(base.centerY, workArea.bottom - reach));
    return result;
}

float RandomlyTurned(float angle, std::mt19937& random) {
    const float turn = RandomBetween(random, kLeastRandomTurn, kMostRandomTurn);
    return NormalizeAngle(RandomlyTrue(random) ? angle + turn : angle - turn);
}

float RandomlyResized(float sideLength, float maxSideLength, std::mt19937& random) {
    const float change = sideLength * RandomBetween(random, kLeastRandomResize, kMostRandomResize);
    const bool larger = RandomlyTrue(random);
    const float wanted = larger ? sideLength + change : sideLength - change;
    if (wanted >= kMinSideLength && (maxSideLength <= 0 || wanted <= maxSideLength)) {
        return wanted;
    }
    return ClampSideLength(larger ? sideLength - change : sideLength + change, maxSideLength);
}

ScreenPoint RandomShift(const ScreenRect& photo, float side, const ScreenRect& workArea,
                        std::mt19937& random) {
    const double distance = side * RandomBetween(random, kLeastRandomShift, kMostRandomShift);
    const double direction = RandomBetween(random, 0.0, 2 * std::numbers::pi);
    ScreenPoint shift{static_cast<int>(std::lround(distance * std::cos(direction))),
                      static_cast<int>(std::lround(distance * std::sin(direction)))};
    if (workArea.width() > 0 && workArea.height() > 0) {
        shift.x = ShiftWithin(shift.x, photo.left, photo.right, workArea.left, workArea.right);
        shift.y = ShiftWithin(shift.y, photo.top, photo.bottom, workArea.top, workArea.bottom);
    }
    return shift;
}

}  // namespace polarpins::core
