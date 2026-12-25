// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <cmath>
#include <cstring>

#include "render/gdiplus.hpp"
#include "render/handle.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/layer_bitmap.hpp"

using namespace polarpins;

namespace {

constexpr int kSide = 64;
constexpr float kMiddle = 32;
constexpr float kRadius = 10;

// A handle in the middle of an empty picture, premultiplied BGRA.
core::PixelBuffer Draw(float dotRadius, float scale, const render::HandleColors& colors) {
    win::LayerBitmap layer;
    CHECK(layer.Resize(kSide, kSide));
    layer.Clear();
    {
        Gdiplus::Bitmap canvas(kSide, kSide, kSide * 4, PixelFormat32bppPARGB,
                               static_cast<BYTE*>(layer.bits()));
        Gdiplus::Graphics graphics(&canvas);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        render::DrawHandle(graphics, {kMiddle, kMiddle}, kRadius, dotRadius, scale, colors);
    }
    core::PixelBuffer pixels = test::SolidPicture(kSide, kSide, 0);
    std::memcpy(pixels.pixels.data(), layer.bits(), pixels.pixels.size() * 4);
    return pixels;
}

// The pixel at a distance from the handle's middle, straight in a direction.
std::uint32_t At(const core::PixelBuffer& pixels, float dx, float dy) {
    return test::PixelAt(pixels, static_cast<int>(std::floor(kMiddle + dx)),
                         static_cast<int>(std::floor(kMiddle + dy)));
}

int Alpha(std::uint32_t pixel) {
    return test::Channel(pixel, 3);
}

}  // namespace

TEST(HandleIsALightDiscWithADarkRim) {
    const core::PixelBuffer handle = Draw(0, 1, render::HandleColors{});
    CHECK(At(handle, 0, 0) == test::kWhite);
    CHECK(At(handle, kRadius - 2, 0) == test::kWhite);
    CHECK(At(handle, 0, -(kRadius - 2)) == test::kWhite);
    // The rim is a logical pixel of translucent black around the disc. Above
    // the handle the shadow adds next to nothing to it.
    const std::uint32_t rim = At(handle, 0, -(kRadius + 0.5f));
    CHECK(Alpha(rim) > 60 && Alpha(rim) < 140);
    CHECK(test::Channel(rim, 2) == 0 && test::Channel(rim, 1) == 0 && test::Channel(rim, 0) == 0);
}

TEST(HandleCastsASoftShadowDownwards) {
    const core::PixelBuffer handle = Draw(0, 1, render::HandleColors{});
    // Past the rim: a little shadow below, less on the sides, none above.
    const int below = Alpha(At(handle, 0, kRadius + 2.5f));
    const int beside = Alpha(At(handle, kRadius + 2.5f, 0));
    const int above = Alpha(At(handle, 0, -(kRadius + 2.5f)));
    CHECK(below > beside && beside > above);
    CHECK(below > 15 && below < 90);
    // Nothing is painted further than the rim and the reach of the shadow.
    const float outside = kRadius + render::kHandleRim + render::kHandleShadowReach;
    for (int y = 0; y < kSide; ++y) {
        for (int x = 0; x < kSide; ++x) {
            const float distance = std::hypot(x + 0.5f - kMiddle, y + 0.5f - kMiddle);
            if (distance > outside + 0.75f) {
                CHECK(test::PixelAt(handle, x, y) == test::kClear);
            }
        }
    }
}

TEST(HandleGrowsWithTheScaleOfTheScreen) {
    const core::PixelBuffer handle = Draw(0, 2, render::HandleColors{});
    // The rim is two pixels now, and the shadow reaches twice as far.
    const std::uint32_t rim = At(handle, 0, -(kRadius + 1.5f));
    CHECK(Alpha(rim) > 60 && Alpha(rim) < 140);
    CHECK(Alpha(At(handle, 0, kRadius + 6.5f)) > 0);
    CHECK(Alpha(At(handle, 0, kRadius + 9.5f)) == 0);
}

TEST(HandleShowsItsDotInTheAccentColor) {
    const render::HandleColors colors;
    const std::uint32_t accent =
        0xFF000000u | (colors.dot.r << 16) | (colors.dot.g << 8) | colors.dot.b;
    const core::PixelBuffer handle = Draw(4, 1, colors);
    CHECK(At(handle, 0, 0) == accent);
    CHECK(At(handle, 2.5f, 0) == accent);
    CHECK(At(handle, 6, 0) == test::kWhite);
}

TEST(HandleDotFollowsTheState) {
    const float idle = render::HandleDotRadius(9, render::HandleState::Idle);
    const float hot = render::HandleDotRadius(9, render::HandleState::Hot);
    const float dragged = render::HandleDotRadius(9, render::HandleState::Dragged);
    // The sizes of a slider's dot in a thumb of 18 pixels.
    CHECK_NEAR(idle, 5, 1e-4);
    CHECK_NEAR(hot, 6, 1e-4);
    CHECK_NEAR(dragged, 4, 1e-4);
}

// A high contrast theme has its own colors and no half-tones.
TEST(HandleTakesItsColorsFromThePalette) {
    ui::chrome::Palette palette;
    palette.control = RGB(0, 95, 184);
    palette.handle = palette.control;
    const render::HandleColors usual = ui::chrome::HandleColorsOf(palette);
    CHECK((usual.dot == core::Color{255, 0, 95, 184}));
    CHECK((usual.disc == core::Color{255, 255, 255, 255}));
    CHECK(usual.rim.a < 255 && usual.shadowAlpha > 0);

    palette.highContrast = true;
    palette.control = RGB(26, 235, 255);
    palette.handle = palette.control;
    palette.text = RGB(255, 255, 255);
    const render::HandleColors contrast = ui::chrome::HandleColorsOf(palette);
    CHECK((contrast.dot == core::Color{255, 26, 235, 255}));
    CHECK((contrast.rim == core::Color{255, 255, 255, 255}));
    const COLORREF window = GetSysColor(COLOR_WINDOW);
    CHECK((contrast.disc ==
           core::Color{255, GetRValue(window), GetGValue(window), GetBValue(window)}));
    CHECK(contrast.shadowAlpha == 0);

    const core::PixelBuffer handle = Draw(0, 1, contrast);
    // The rim is solid, but for the smoothing of its outer edge, and there is
    // no shadow.
    const std::uint32_t rim = At(handle, 0, -(kRadius + 0.5f));
    CHECK(Alpha(rim) > 170);
    CHECK(test::Channel(rim, 2) == Alpha(rim) && test::Channel(rim, 0) == Alpha(rim));
    CHECK(Alpha(At(handle, 0, kRadius + 2.5f)) == 0);
}
