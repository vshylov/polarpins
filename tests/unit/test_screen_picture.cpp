// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "core/screen_picture.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

constexpr std::uint32_t kWhite = 0xFFFFFFFF;
constexpr std::uint32_t kBlue = 0xFF0000FF;

std::uint32_t At(const PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

int Alpha(std::uint32_t pixel) {
    return static_cast<int>(pixel >> 24);
}

// 1 2 3
// 4 5 6
PixelBuffer Sample() {
    return {3, 2, {1, 2, 3, 4, 5, 6}};
}

}  // namespace

TEST(BlankPictureHasItsColorEverywhereAndNoPixelWithoutASize) {
    const PixelBuffer blue = BlankPicture(3, 2, kBlue);
    CHECK(blue.width == 3 && blue.height == 2);
    CHECK(blue.pixels == std::vector<std::uint32_t>(6, kBlue));
    CHECK(BlankPicture(4, 1).pixels == std::vector<std::uint32_t>(4, 0u));
    CHECK(BlankPicture(0, 5).empty());
    CHECK(BlankPicture(5, -1).empty());
}

TEST(PictureMadeOpaqueKeepsItsColors) {
    const PixelBuffer opaque = MadeOpaque({2, 1, {0x00123456, 0x80FFFFFF}});
    CHECK(opaque.pixels == (std::vector<std::uint32_t>{0xFF123456, 0xFFFFFFFF}));
}

TEST(CutOutTakesAPartAndNothingOfWhatIsNotInThePicture) {
    const PixelBuffer part = CutOut(Sample(), {1, 0, 2, 2});
    CHECK(part.width == 2 && part.height == 2);
    CHECK(part.pixels == (std::vector<std::uint32_t>{2, 3, 5, 6}));
    CHECK(CutOut(Sample(), {0, 0, 3, 2}).pixels == Sample().pixels);

    CHECK(CutOut(Sample(), {2, 0, 2, 1}).empty());
    CHECK(CutOut(Sample(), {0, 1, 1, 2}).empty());
    CHECK(CutOut(Sample(), {-1, 0, 2, 1}).empty());
    CHECK(CutOut(Sample(), {1, 1, 0, 1}).empty());
    // A part so far to the right that its end does not fit into a number.
    CHECK(CutOut(Sample(), {2147483647, 0, 2, 1}).empty());
}

TEST(DrawingOverMixesByTheOpacityOfWhatIsDrawn) {
    PixelBuffer target = BlankPicture(3, 1, kWhite);
    // Opaque blue, half of a black, and nothing.
    DrawOver(target, {3, 1, {kBlue, 0x80000000, 0}}, 0, 0);
    CHECK(At(target, 0, 0) == kBlue);
    CHECK(At(target, 1, 0) == 0xFF7F7F7F);
    CHECK(At(target, 2, 0) == kWhite);
}

TEST(DrawingOverLeavesOutWhatLiesOutsideTheTarget) {
    PixelBuffer target = BlankPicture(2, 2, kWhite);
    DrawOver(target, BlankPicture(3, 3, kBlue), 1, 1);
    CHECK(target.pixels == (std::vector<std::uint32_t>{kWhite, kWhite, kWhite, kBlue}));
    DrawOver(target, BlankPicture(3, 3, kBlue), -2, -2);
    CHECK(At(target, 0, 0) == kBlue && At(target, 1, 0) == kWhite);
    DrawOver(target, BlankPicture(3, 3, kBlue), 5, 0);
    DrawOver(target, BlankPicture(3, 3, kBlue), 0, -9);
    CHECK(At(target, 1, 0) == kWhite && At(target, 0, 1) == kWhite);
}

TEST(TrimmedPictureHasNoEmptyEdgesAndAWholeSizeInLogicalPixels) {
    // Seven by three pixels of something, away from the corner.
    PixelBuffer image = BlankPicture(20, 12);
    DrawOver(image, BlankPicture(7, 3, kBlue), 4, 5);

    const PixelBuffer same = TrimmedToLogicalPixels(image, 96);
    CHECK(same.width == 7 && same.height == 3);
    CHECK(same.pixels == std::vector<std::uint32_t>(21, kBlue));

    // At 125% four logical pixels are five of the screen, at 150% two are three, at 175% four
    // are seven, and at 200% every size in whole pixels is one in halves.
    const struct {
        unsigned dpi;
        int width;
        int height;
    } cases[] = {{120, 10, 5}, {144, 9, 3}, {168, 7, 7}, {192, 8, 4}, {288, 9, 3}};
    for (const auto& item : cases) {
        const PixelBuffer trimmed = TrimmedToLogicalPixels(image, item.dpi);
        CHECK_FOR(trimmed.width == item.width && trimmed.height == item.height,
                  std::to_wstring(item.dpi));
        // What was there ends in the bottom right corner, as a picture that ends with the
        // taskbar has to, and the rest has nothing.
        CHECK_FOR(At(trimmed, trimmed.width - 1, trimmed.height - 1) == kBlue &&
                      At(trimmed, trimmed.width - 7, trimmed.height - 3) == kBlue,
                  std::to_wstring(item.dpi));
        CHECK_FOR(At(trimmed, 0, 0) == (trimmed.width > 7 || trimmed.height > 3 ? 0u : kBlue),
                  std::to_wstring(item.dpi));
        int filled = 0;
        for (const std::uint32_t pixel : trimmed.pixels) {
            filled += pixel == kBlue ? 1 : 0;
        }
        CHECK_FOR(filled == 21, std::to_wstring(item.dpi));
    }

    CHECK(TrimmedToLogicalPixels(BlankPicture(5, 5), 96).empty());
    CHECK(TrimmedToLogicalPixels({}, 96).empty());
}

TEST(EdgesAreReplacedByWhatLiesBesideThem) {
    // A frame of nothing around a white field with a blue pixel in its corner.
    PixelBuffer image = BlankPicture(6, 5);
    DrawOver(image, BlankPicture(3, 2, kWhite), 2, 1);
    DrawOver(image, BlankPicture(1, 1, kBlue), 2, 1);
    ReplaceEdges(image, {2, 1, 1, 2});
    CHECK(At(image, 0, 1) == kBlue && At(image, 1, 1) == kBlue);
    CHECK(At(image, 5, 1) == kWhite && At(image, 5, 2) == kWhite);
    // The rows above and below repeat the whole row beside them, with its new ends.
    CHECK(At(image, 0, 0) == kBlue && At(image, 3, 0) == kWhite && At(image, 5, 0) == kWhite);
    CHECK(At(image, 0, 3) == kWhite && At(image, 5, 4) == kWhite);

    PixelBuffer small = Sample();
    ReplaceEdges(small, {2, 0, 2, 0});
    CHECK(small.pixels == Sample().pixels);
    ReplaceEdges(small, {0, 1, 0, 1});
    CHECK(small.pixels == Sample().pixels);
    ReplaceEdges(small, {-1, 0, 0, 0});
    CHECK(small.pixels == Sample().pixels);
}

TEST(ShadowLiesAroundAWindowWithRoundCornersAndAnOutline) {
    constexpr int kSide = 60;
    for (const float scale : {1.0f, 1.5f, 2.0f}) {
        const int margin = ShadowMargin(scale);
        CHECK(margin == static_cast<int>(24 * scale));
        const PixelBuffer result =
            WithShadow(BlankPicture(kSide, kSide, kWhite), scale, {static_cast<int>(scale), 0.6f});
        REQUIRE(result.width == kSide + 2 * margin && result.height == kSide + 2 * margin);

        // The middle is the window as it was, and the corner of the picture has nothing.
        CHECK(At(result, margin + kSide / 2, margin + kSide / 2) == kWhite);
        CHECK(At(result, 0, 0) == 0);
        // The corner of the window is cut round: the pixel there is no longer of the window.
        CHECK(Alpha(At(result, margin, margin)) < 128);
        // The line around the window is darker than the window, and as opaque.
        const std::uint32_t edge = At(result, margin + kSide / 2, margin);
        CHECK(Alpha(edge) == 255);
        CHECK((edge & 0xFF) < 0xFF && (edge & 0xFF) > 120);
        // The shadow falls below the window more than above it, and is nothing but black.
        const std::uint32_t below = At(result, margin + kSide / 2, margin + kSide + 2);
        const std::uint32_t above = At(result, margin + kSide / 2, margin - 3);
        CHECK(Alpha(below) > Alpha(above));
        CHECK((below & 0xFFFFFF) == 0 && Alpha(below) > 0 && Alpha(below) <= 70);
    }
    CHECK(WithShadow({}, 1.0f, {}).empty());
}

// The shadow is made for a small window and drawn out: a large window has the corners of the
// small one, and between them every column and every row of its shadow is like the next.
TEST(ShadowOfALargeWindowIsThatOfASmallOneDrawnOut) {
    for (const float scale : {1.0f, 1.75f, 3.0f}) {
        const Outline outline{static_cast<int>(scale), 0.6f};
        const int margin = ShadowMargin(scale);
        // As small as a window can be and still have a middle: see WithShadow.
        const int side = 2 * (static_cast<int>(std::ceil(8 * scale)) + 1 +
                              3 * static_cast<int>(std::lround(5 * scale)) +
                              static_cast<int>(std::lround(6 * scale))) +
                         1;
        const PixelBuffer small = WithShadow(BlankPicture(side, side, kWhite), scale, outline);
        const int width = side + 300;
        const int height = side + 170;
        const PixelBuffer large = WithShadow(BlankPicture(width, height, kWhite), scale, outline);
        REQUIRE(small.width == side + 2 * margin && large.width == width + 2 * margin &&
                large.height == height + 2 * margin);
        const int half = small.width / 2;
        int unlike = 0;
        for (int y = 0; y < large.height; ++y) {
            const int fromY = y < half ? y : y >= large.height - (half + 1) ? y - 170 : half;
            for (int x = 0; x < large.width; ++x) {
                const int fromX = x < half ? x : x >= large.width - (half + 1) ? x - 300 : half;
                unlike += At(large, x, y) != At(small, fromX, fromY) ? 1 : 0;
            }
        }
        CHECK_FOR(unlike == 0, std::to_wstring(scale));
        // And it is a shadow: something below the window, nothing in the corner of the picture.
        CHECK_FOR(Alpha(At(large, large.width / 2, large.height - margin + 2)) > 0 &&
                      At(large, 0, 0) == 0,
                  std::to_wstring(scale));
    }
    // A window that is narrower than its corners together is made as it is.
    const PixelBuffer narrow = WithShadow(BlankPicture(20, 300, kWhite), 1.0f, {1, 0.6f});
    CHECK(narrow.width == 20 + 2 * ShadowMargin(1.0f));
    CHECK(Alpha(At(narrow, narrow.width / 2, 150)) == 255);
}

// Around a corner the line of a window and the edge that a menu draws itself are as strong as
// along a side. The edge of a menu was square, and nothing of it was left where the corner is cut
// round: the contour was darker there than beside it.
TEST(OutlineIsAsStrongAroundACornerAsAlongASide) {
    constexpr int kSide = 200;
    constexpr double kQuarter = 3.14159265358979 / 2;
    for (const float scale : {1.0f, 1.25f, 1.75f, 2.0f, 3.0f}) {
        const int line = std::max(1, static_cast<int>(scale));
        for (const Outline& outline : {Outline{line, 0.6f}, Outline{line, 0.0f, 0xFFFFFFu}}) {
            const PixelBuffer result =
                WithShadow(BlankPicture(kSide, kSide, 0xFF000000), scale, outline);
            // On a black window over a black shadow all the light there is comes from the line.
            const auto light = [&](int x, int y, int width, int height) {
                double sum = 0;
                for (int row = y; row < y + height; ++row) {
                    for (int column = x; column < x + width; ++column) {
                        sum += At(result, column, row) & 0xFF;
                    }
                }
                return sum;
            };
            const int margin = ShadowMargin(scale);
            const double radius = 8.0 * scale;
            const int corner = static_cast<int>(std::ceil(radius));
            const double ofAPixel = light(margin + kSide / 2, margin, 1, corner);
            CHECK_FOR(ofAPixel > 50, std::to_wstring(scale));
            const double thick = outline.edge ? 1.0 : line;
            // The quarter of a circle through the middle of the line, and what is left of the
            // two sides in the pixels that the corner ends in.
            const double expected =
                ofAPixel * (kQuarter * (radius - thick / 2) + 2 * (corner - radius));
            const double found = light(margin, margin, corner, corner);
            CHECK_FOR(std::abs(found / expected - 1) < 0.03,
                      std::to_wstring(scale) + L": " + std::to_wstring(found / expected));
        }
    }
}

TEST(MarqueeHasAnEdgeOfOnePixelAndAThinFill) {
    PixelBuffer image = BlankPicture(8, 6, kWhite);
    DrawMarquee(image, {1, 1, 5, 4});
    CHECK(At(image, 0, 0) == kWhite && At(image, 6, 3) == kWhite);
    CHECK(At(image, 1, 1) == 0xFF0078D7 && At(image, 5, 4) == 0xFF0078D7);
    CHECK(At(image, 3, 1) == 0xFF0078D7 && At(image, 1, 3) == 0xFF0078D7);
    // 70 of 255 parts of the fill over white.
    CHECK(At(image, 3, 3) == 0xFFB9D5F1);

    // A rectangle that reaches out of the picture is drawn as far as the picture goes.
    PixelBuffer cut = BlankPicture(4, 4, kWhite);
    DrawMarquee(cut, {2, 2, 10, 10});
    CHECK(At(cut, 2, 2) == 0xFF0078D7 && At(cut, 3, 3) == 0xFFB9D5F1 && At(cut, 1, 1) == kWhite);
    DrawMarquee(cut, {-3, -3, 2, 2});
    CHECK(At(cut, 0, 0) == kWhite);
}
