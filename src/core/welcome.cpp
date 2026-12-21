// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/welcome.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/photo_layout.hpp"

namespace polarpins::core {
namespace {

// The fan was tried by eye: the photos stand close, the outer ones touch their neighbors,
// none hides much of another, and they lean to both sides.
constexpr std::array<WelcomePhoto, kWelcomePictureCount> kPhotos = {{
    {168, 126, -1.72f, 0.07f, -8},  // warm evening
    {126, 168, -0.87f, -0.03f, 5},  // iceberg
    {126, 126, 0.0f, 0.04f, -2},    // polar night
    {126, 168, 0.88f, -0.01f, -5},  // lighthouse
    {189, 126, 1.74f, 0.09f, 7},    // cabin
}};

// Logical pixels.
constexpr int kMargin = 16;  // stays free at every edge of the work area
constexpr int kGap = 24;     // between the photos and the window
// Where the photos stop giving way and the window starts to, and where the
// window stops: there it still shows a whole row of photos.
constexpr int kComfortableSide = 180;
constexpr int kComfortableManagerHeight = 360;
// The least of both: on a screen that low, something has to give.
constexpr int kLeastSide = static_cast<int>(kMinSideLength);
constexpr int kLeastManagerHeight = 240;

struct Extent {
    float left = 0;
    float top = 0;
    float right = 0;
    float bottom = 0;
};

// The room that the fan takes around its middle, for photos with a side length of 1. Its
// shadows are left out: they are a few pixels wide, and the margins have room for them.
Extent FanExtent(const PhotoStyle& style) {
    Extent fan;
    for (const WelcomePhoto& photo : kPhotos) {
        const PhotoSize size = ComputePhotoSize(1, style, photo.Aspect());
        const double radians = photo.angle * std::numbers::pi / 180.0;
        const float cosine = static_cast<float>(std::abs(std::cos(radians)));
        const float sine = static_cast<float>(std::abs(std::sin(radians)));
        const float reach = (size.width * cosine + size.height * sine) / 2;
        const float rise = (size.width * sine + size.height * cosine) / 2;
        fan.left = std::min(fan.left, photo.offsetX - reach);
        fan.right = std::max(fan.right, photo.offsetX + reach);
        fan.top = std::min(fan.top, photo.offsetY - rise);
        fan.bottom = std::max(fan.bottom, photo.offsetY + rise);
    }
    return fan;
}

}  // namespace

std::span<const WelcomePhoto, kWelcomePictureCount> WelcomePhotos() {
    return kPhotos;
}

WelcomeLayout MakeWelcomeLayout(const MonitorBounds& monitor, const ScreenRect& workArea,
                                const PhotoStyle& style, int managerWidth, int managerHeight) {
    const float scale = monitor.scale > 0 ? monitor.scale : 1;
    const int roomWidth =
        static_cast<int>(static_cast<float>(workArea.width()) / scale) - kMargin * 2;
    const int roomHeight =
        static_cast<int>(static_cast<float>(workArea.height()) / scale) - kMargin * 2;
    const Extent fan = FanExtent(style);
    const float fanWidth = fan.right - fan.left;
    const float fanHeight = fan.bottom - fan.top;
    const auto heightOf = [fanHeight](int side) {
        return static_cast<int>(std::ceil(static_cast<float>(side) * fanHeight));
    };
    const auto sideFor = [fanHeight](int height) {
        return static_cast<int>(std::floor(static_cast<float>(height) / fanHeight));
    };

    // Whole logical pixels: the numbers end up in the profile, where people read them.
    const float maxSide = MaxSideLengthFor(monitor);
    const float widest = std::min(ClampSideLength(kDefaultSideLength, maxSide),
                                  static_cast<float>(roomWidth) / fanWidth);
    int side = std::max(static_cast<int>(widest), kLeastSide);
    int window = std::max(managerHeight, 1);
    // On a screen too low for both, they give way by turns.
    const int room = roomHeight - kGap;
    side = std::clamp(sideFor(room - window), std::min(side, kComfortableSide), side);
    window = std::clamp(room - heightOf(side), std::min(window, kComfortableManagerHeight), window);
    side = std::clamp(sideFor(room - window), std::min(side, kLeastSide), side);
    window = std::clamp(room - heightOf(side), std::min(window, kLeastManagerHeight), window);

    WelcomeLayout layout;
    layout.managerWidth = std::clamp(roomWidth, 1, std::max(managerWidth, 1));
    layout.managerHeight = window;

    // Both in the middle. What does not fit even now hangs over the lower edge, and the
    // title bar of the window stays in reach.
    const int photos = heightOf(side);
    const int spare = std::max(0, room - photos - window);
    const double middle = workArea.left + workArea.width() / 2.0;
    const double top = workArea.top + (kMargin + spare / 2.0) * scale;
    const double unit = static_cast<double>(side) * scale;
    const double fanX = middle - (fan.left + fan.right) / 2.0 * unit;
    const double fanY = top - fan.top * unit;
    for (size_t i = 0; i < kPhotos.size(); ++i) {
        PhotoPlacement& placement = layout.photos[i];
        placement.centerX = fanX + kPhotos[i].offsetX * unit;
        placement.centerY = fanY + kPhotos[i].offsetY * unit;
        placement.sideLength = static_cast<float>(side);
        placement.maxSideLength = maxSide;
        placement.angle = NormalizeAngle(kPhotos[i].angle);
    }

    const int width =
        static_cast<int>(std::lround(static_cast<float>(layout.managerWidth) * scale));
    const int height =
        static_cast<int>(std::lround(static_cast<float>(layout.managerHeight) * scale));
    layout.manager.left = static_cast<int>(std::lround(middle - width / 2.0));
    layout.manager.top =
        static_cast<int>(std::lround(top + static_cast<double>(photos + kGap) * scale));
    layout.manager.right = layout.manager.left + width;
    layout.manager.bottom = layout.manager.top + height;
    return layout;
}

}  // namespace polarpins::core
