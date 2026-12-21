// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cstdint>
#include <vector>

#include "core/blur.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

PixelBuffer Filled(int width, int height, std::uint32_t pixel) {
    PixelBuffer image;
    image.width = width;
    image.height = height;
    image.pixels.assign(static_cast<size_t>(width) * height, pixel);
    return image;
}

std::uint32_t& At(PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

int Blue(std::uint32_t pixel) {
    return static_cast<int>(pixel & 255);
}

int Alpha(std::uint32_t pixel) {
    return static_cast<int>(pixel >> 24);
}

}  // namespace

TEST(Blur_OneColorStaysAsItIs) {
    PixelBuffer image = Filled(9, 7, 0x80402010);
    BlurPixels(image, 3);
    for (const std::uint32_t pixel : image.pixels) {
        CHECK(pixel == 0x80402010);
    }
}

TEST(Blur_RadiusBelowOneChangesNothing) {
    PixelBuffer image = Filled(5, 5, 0);
    At(image, 2, 2) = 0xFFFFFFFF;
    const std::vector<std::uint32_t> before = image.pixels;
    BlurPixels(image, 0);
    CHECK(image.pixels == before);
    BlurPixels(image, -2);
    CHECK(image.pixels == before);
}

TEST(Blur_DotSpreadsEvenlyToAllSides) {
    PixelBuffer image = Filled(41, 41, 0);
    At(image, 20, 20) = 0xFFFFFFFF;
    BlurPixels(image, 2);

    // The middle is the brightest, and it fades the same way to every side. Rows are
    // averaged before columns, so across and down may differ by the rounding.
    const int middle = Blue(At(image, 20, 20));
    CHECK(middle > 0);
    CHECK(middle < 255);
    for (int distance = 1; distance <= 6; ++distance) {
        const int right = Blue(At(image, 20 + distance, 20));
        const int below = Blue(At(image, 20, 20 + distance));
        CHECK(right == Blue(At(image, 20 - distance, 20)));
        CHECK(below == Blue(At(image, 20, 20 - distance)));
        CHECK_NEAR(right, below, 1);
        CHECK(right <= Blue(At(image, 20 + distance - 1, 20)));
    }
    // Three times a radius of 2 reaches 6 pixels, and no further.
    CHECK(At(image, 27, 20) == 0);
    CHECK(At(image, 20, 13) == 0);
    // Every channel the same, the opacity too: the pixels are premultiplied.
    CHECK(Alpha(At(image, 21, 20)) == Blue(At(image, 21, 20)));
    CHECK(((At(image, 21, 20) >> 8) & 255) == (At(image, 21, 20) & 255));
    CHECK(((At(image, 21, 20) >> 16) & 255) == (At(image, 21, 20) & 255));
}

TEST(Blur_ChannelsDoNotMix) {
    PixelBuffer image = Filled(15, 15, 0xFF000000);
    At(image, 7, 7) = 0xFF00FF00;  // green only
    BlurPixels(image, 1);
    for (const std::uint32_t pixel : image.pixels) {
        CHECK((pixel & 0x00FF00FF) == 0);
        CHECK(Alpha(pixel) == 255);
    }
    CHECK(((At(image, 7, 7) >> 8) & 255) > 0);
}

TEST(Blur_EdgeCountsForWhatLiesBeyondIt) {
    // White on the left half, nothing on the right one.
    PixelBuffer image = Filled(40, 3, 0);
    for (int y = 0; y < 3; ++y) {
        for (int x = 0; x < 20; ++x) {
            At(image, x, y) = 0xFFFFFFFF;
        }
    }
    BlurPixels(image, 4);
    // Far from the border between them, both halves are what they were, up to their edges:
    // an image that ended in nothing would be darker at its left edge.
    CHECK(At(image, 0, 0) == 0xFFFFFFFF);
    CHECK(At(image, 0, 2) == 0xFFFFFFFF);
    CHECK(At(image, 39, 1) == 0);
    // And at the border, one runs into the other, as wide as a Gaussian blur whose standard
    // deviation is the radius and a half: 84 % of the white is left that far from the border.
    CHECK_NEAR(Blue(At(image, 15, 1)), 215, 6);
    CHECK_NEAR(Blue(At(image, 19, 1)) + Blue(At(image, 20, 1)), 255, 2);
    CHECK(Blue(At(image, 16, 1)) > Blue(At(image, 19, 1)));
    CHECK(Blue(At(image, 19, 1)) > Blue(At(image, 22, 1)));
}

TEST(Blur_RadiusLargerThanTheImage) {
    PixelBuffer image = Filled(3, 2, 0);
    At(image, 0, 0) = 0xFF0000FF;
    BlurPixels(image, 10);
    // Mostly edge pixels are counted then, but it is still an average of what was there.
    for (const std::uint32_t pixel : image.pixels) {
        CHECK(Alpha(pixel) == Blue(pixel));
        CHECK((pixel & 0x00FFFF00) == 0);
    }
    CHECK(Blue(At(image, 0, 0)) > Blue(At(image, 2, 1)));
}

TEST(Blur_EmptyOrBrokenImageIsLeftAlone) {
    PixelBuffer empty;
    BlurPixels(empty, 3);
    CHECK(empty.pixels.empty());

    // The size says more pixels than there are.
    PixelBuffer broken = Filled(2, 2, 0x11223344);
    broken.width = 5;
    BlurPixels(broken, 1);
    CHECK(broken.pixels.size() == 4);
    CHECK(broken.pixels[0] == 0x11223344);
}
