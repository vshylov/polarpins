// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cstdint>
#include <vector>

#include "core/icon_scaling.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// An opaque gray pixel.
std::uint32_t Gray(std::uint32_t level) {
    return 0xFF000000u | (level << 16) | (level << 8) | level;
}

PixelBuffer Filled(int width, int height, std::uint32_t pixel) {
    return {width, height, std::vector<std::uint32_t>(static_cast<size_t>(width) * height, pixel)};
}

bool AllEqual(const PixelBuffer& image, std::uint32_t pixel) {
    for (const std::uint32_t value : image.pixels) {
        if (value != pixel) {
            return false;
        }
    }
    return !image.pixels.empty();
}

}  // namespace

TEST(IconSameSizeIsUnchanged) {
    const PixelBuffer source{2, 1, {Gray(10), 0x80402010u}};
    const PixelBuffer result = ResampleIcon(source, 2, 1);
    CHECK(result.width == 2 && result.height == 1);
    CHECK(result.pixels == source.pixels);
}

TEST(IconHalvingAveragesBlocks) {
    // Each 2x2 block holds 0, 0, 255, 255 or a single level.
    const PixelBuffer source{
        4, 2, {Gray(0), Gray(255), Gray(100), Gray(100), Gray(255), Gray(0), Gray(100), Gray(100)}};
    const PixelBuffer result = ResampleIcon(source, 2, 1);
    CHECK(result.width == 2 && result.height == 1);
    CHECK(result.pixels == (std::vector<std::uint32_t>{Gray(128), Gray(100)}));
}

TEST(IconPlainColorStaysPlainAtAnySize) {
    const std::uint32_t pixel = 0xC0604020u;  // premultiplied, semi-transparent
    for (const int size : {12, 16, 20, 24, 28, 40, 48, 64}) {
        const PixelBuffer result = ResampleIcon(Filled(32, 32, pixel), size, size);
        CHECK(result.width == size && result.height == size);
        CHECK(AllEqual(result, pixel));
    }
}

TEST(IconWholeGrowthRepeatsPixels) {
    const PixelBuffer source{2, 1, {Gray(0), Gray(255)}};
    const PixelBuffer result = ResampleIcon(source, 4, 2);
    CHECK(result.pixels == (std::vector<std::uint32_t>{Gray(0), Gray(0), Gray(255), Gray(255),
                                                       Gray(0), Gray(0), Gray(255), Gray(255)}));
}

TEST(IconFractionalGrowthKeepsEdgesSharp) {
    // Repeated to 0 0 255 255, then shrunk to three pixels: only the middle one mixes.
    const PixelBuffer source{2, 1, {Gray(0), Gray(255)}};
    const PixelBuffer result = ResampleIcon(source, 3, 1);
    CHECK(result.width == 3 && result.height == 1);
    CHECK(result.pixels[0] == Gray(0));
    CHECK(result.pixels[2] == Gray(255));
    // Half and half: 127.5 may round either way.
    CHECK(result.pixels[1] >> 24 == 0xFF);
    CHECK_NEAR(result.pixels[1] & 0xFF, 127.5, 0.5);
}

TEST(IconShrinkingKeepsColorWithinAlpha) {
    PixelBuffer source = Filled(32, 32, 0);
    for (size_t i = 0; i < source.pixels.size(); ++i) {
        const std::uint32_t alpha = static_cast<std::uint32_t>(i * 7 % 256);
        source.pixels[i] = (alpha << 24) | (alpha << 16) | ((alpha / 2) << 8) | alpha;
    }
    for (const int size : {20, 24, 28}) {
        const PixelBuffer result = ResampleIcon(source, size, size);
        for (const std::uint32_t pixel : result.pixels) {
            const std::uint32_t alpha = pixel >> 24;
            CHECK(((pixel >> 16) & 0xFF) <= alpha && ((pixel >> 8) & 0xFF) <= alpha &&
                  (pixel & 0xFF) <= alpha);
        }
    }
}

TEST(IconEmptyInputGivesEmptyOutput) {
    CHECK(ResampleIcon({}, 16, 16).empty());
    CHECK(ResampleIcon(Filled(16, 16, Gray(1)), 0, 16).empty());
}

TEST(SilhouetteKeepsOpacityAndTakesColor) {
    // An opaque red pixel, a half transparent white one and an empty one.
    const PixelBuffer source{3, 1, {0xFFFF0000u, 0x80808080u, 0x00000000u}};
    const PixelBuffer result = MakeSilhouette(source, Color{255, 128, 64, 255});
    CHECK(result.width == 3 && result.height == 1);
    CHECK(result.pixels[0] == 0xFF8040FFu);
    CHECK(result.pixels[1] == 0x80402080u);
    CHECK(result.pixels[2] == 0x00000000u);
}
