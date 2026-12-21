// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <array>
#include <span>

#include "core/photo.hpp"
#include "core/placement.hpp"
#include "core/window_placement.hpp"

namespace polarpins::core {

// What a new profile starts with, so that the first start of the program shows
// something: five photos in a fan in the middle of the screen, and the Photo
// Manager below them. The program draws their pictures itself: see
// render/welcome_pictures.hpp.

// The pictures from left to right, which is also their order in the Photo
// Manager.
enum class WelcomePicture { WarmEvening, Iceberg, PolarNight, Lighthouse, Cabin };

inline constexpr int kWelcomePictureCount = 5;

struct WelcomePhoto {
    // The picture is drawn in units of its own, this many wide and high.
    int unitsWide = 0;
    int unitsHigh = 0;
    // The center of the photo from the middle of the fan, in side lengths.
    float offsetX = 0;
    float offsetY = 0;
    float angle = 0;  // degrees, clockwise

    float Aspect() const { return static_cast<float>(unitsWide) / static_cast<float>(unitsHigh); }
};

// In the order of WelcomePicture.
std::span<const WelcomePhoto, kWelcomePictureCount> WelcomePhotos();

// The pictures from the bottom photo to the top one: the outer photos lie
// under the inner ones, and the polar night of the program's icon on top.
inline constexpr std::array<WelcomePicture, kWelcomePictureCount> kWelcomeStack = {
    WelcomePicture::WarmEvening, WelcomePicture::Cabin, WelcomePicture::Iceberg,
    WelcomePicture::Lighthouse, WelcomePicture::PolarNight};

struct WelcomeLayout {
    // In the order of WelcomePicture.
    std::array<PhotoPlacement, kWelcomePictureCount> photos;
    // The Photo Manager: its place in physical pixels, and the size that it is
    // opened with, in logical ones.
    ScreenRect manager;
    int managerWidth = 0;
    int managerHeight = 0;
};

// The photos and the Photo Manager in the middle of the work area of a monitor,
// the photos above the window. On a screen that is too low for both, the photos
// become smaller first, then the window lower, and neither more than it takes.
// The window is given with the size that it would have otherwise, in logical
// pixels, and the photos with the style that they get.
WelcomeLayout MakeWelcomeLayout(const MonitorBounds& monitor, const ScreenRect& workArea,
                                const PhotoStyle& style, int managerWidth, int managerHeight);

}  // namespace polarpins::core
