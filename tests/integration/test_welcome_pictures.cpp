// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

#include "core/photo.hpp"
#include "core/welcome.hpp"
#include "render/welcome_pictures.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"

using namespace polarpins;
using core::WelcomePicture;

namespace {

constexpr WelcomePicture kPictures[] = {WelcomePicture::WarmEvening, WelcomePicture::Iceberg,
                                        WelcomePicture::PolarNight, WelcomePicture::Lighthouse,
                                        WelcomePicture::Cabin};

const core::WelcomePhoto& PhotoOf(WelcomePicture picture) {
    return core::WelcomePhotos()[static_cast<size_t>(picture)];
}

std::wstring NameOf(WelcomePicture picture) {
    return L"picture " + std::to_wstring(static_cast<int>(picture));
}

// A picture, and its pixels at places given in the units that it is drawn in.
struct Drawn {
    WelcomePicture picture;
    core::PixelBuffer pixels;

    std::uint32_t At(float x, float y) const {
        const float unit =
            static_cast<float>(pixels.width) / static_cast<float>(PhotoOf(picture).unitsWide);
        return test::PixelAt(pixels, static_cast<int>(std::floor(x * unit)),
                             static_cast<int>(std::floor(y * unit)));
    }
    int Red(float x, float y) const { return test::Channel(At(x, y), 2); }
    int Green(float x, float y) const { return test::Channel(At(x, y), 1); }
    int Blue(float x, float y) const { return test::Channel(At(x, y), 0); }
};

Drawn Draw(WelcomePicture picture, int longerSide = 640) {
    return {picture, render::DrawWelcomePicture(picture, longerSide)};
}

// The color of a flat shape, 0xRRGGBB as the drawings give it.
bool Shows(const Drawn& drawn, float x, float y, std::uint32_t rgb) {
    return test::CloseTo(drawn.At(x, y), 0xFF000000 | rgb, 4);
}

}  // namespace

TEST(WelcomePictures_HaveTheShapeThatTheLayoutCountsOn) {
    for (const WelcomePicture picture : kPictures) {
        const core::PixelBuffer pixels = render::DrawWelcomePicture(picture, 640);
        CHECK_FOR(std::max(pixels.width, pixels.height) == 640, NameOf(picture));
        CHECK_FOR(pixels.pixels.size() == static_cast<size_t>(pixels.width) * pixels.height,
                  NameOf(picture));
        const core::WelcomePhoto& photo = PhotoOf(picture);
        CHECK_FOR(std::abs(pixels.width * photo.unitsHigh - pixels.height * photo.unitsWide) <=
                      std::max(photo.unitsWide, photo.unitsHigh),
                  NameOf(picture));
        CHECK_FOR(core::IsAcceptableShape(pixels.width, pixels.height), NameOf(picture));
    }
}

TEST(WelcomePictures_AreDrawnAllOver) {
    for (const WelcomePicture picture : kPictures) {
        const core::PixelBuffer pixels = render::DrawWelcomePicture(picture, 320);
        // The picture starts black, and no scene has black in it.
        const bool opaque = std::ranges::all_of(
            pixels.pixels, [](std::uint32_t pixel) { return (pixel >> 24) == 255; });
        const bool full = std::ranges::none_of(
            pixels.pixels, [](std::uint32_t pixel) { return pixel == test::kBlack; });
        CHECK_FOR(opaque, NameOf(picture));
        CHECK_FOR(full, NameOf(picture));
    }
}

TEST(WelcomePictures_ComeOutTheSameEveryTime) {
    for (const WelcomePicture picture : kPictures) {
        const core::PixelBuffer first = render::DrawWelcomePicture(picture, 320);
        const core::PixelBuffer second = render::DrawWelcomePicture(picture, 320);
        CHECK_FOR(!first.empty() && first.pixels == second.pixels, NameOf(picture));
    }
}

TEST(WelcomePictures_NoTwoAreAlike) {
    for (size_t i = 0; i < std::size(kPictures); ++i) {
        for (size_t j = i + 1; j < std::size(kPictures); ++j) {
            CHECK(render::DrawWelcomePicture(kPictures[i], 64).pixels !=
                  render::DrawWelcomePicture(kPictures[j], 64).pixels);
        }
    }
}

// A shape whose path could not be read is not drawn at all, so every scene is asked for some
// of its shapes: each of these places lies well inside one.
TEST(WelcomePictures_WarmEveningShowsItsShapes) {
    const Drawn drawn = Draw(WelcomePicture::WarmEvening);
    CHECK(Shows(drawn, 98, 74, 0xFFF4C9));   // the sun
    CHECK(Shows(drawn, 10, 76, 0x8A2F63));   // the headland
    CHECK(Shows(drawn, 14, 69, 0x8A2F63));   // which bulges: its edge is a curve
    CHECK(Shows(drawn, 160, 82, 0xB8456F));  // the far shore
    CHECK(Shows(drawn, 142, 91, 0x5A2159));  // the hull of the boat
    CHECK(Shows(drawn, 145, 84, 0x8A2F63));  // its sail
    CHECK(Shows(drawn, 20, 122, 0x4A1B47));  // the shore in front
    // A glint of the sun on the water, which shows through it a little.
    CHECK(drawn.Red(98, 98.6f) > 230 && drawn.Green(98, 98.6f) > 150);
    // The sky is yellow at the top and red at the horizon.
    CHECK(drawn.Green(5, 2) > drawn.Green(5, 60) + 60);
}

TEST(WelcomePictures_IcebergShowsItsShapes) {
    const Drawn drawn = Draw(WelcomePicture::Iceberg);
    CHECK(Shows(drawn, 97, 25, 0xFFFFFF));      // the sun
    CHECK(Shows(drawn, 55, 80, 0xF4F9FF));      // the lit side
    CHECK(Shows(drawn, 38, 80, 0xD8E8F9));      // its darker foot
    CHECK(Shows(drawn, 57, 45, 0xFFFFFF));      // its brightest face
    CHECK(Shows(drawn, 80, 80, 0x9DBFE6));      // the shaded side
    CHECK(Shows(drawn, 95, 90, 0x84A9D8));      // its foot
    CHECK(Shows(drawn, 99, 123.5f, 0xE2453B));  // the boat
    CHECK(Shows(drawn, 20, 138, 0xF4F9FF));     // a floe
    CHECK(Shows(drawn, 10, 92.5f, 0xEAF5FD));   // the ice at the horizon
    // The water is darker at the bottom.
    CHECK(drawn.Blue(4, 100) > drawn.Blue(4, 166) + 15);
}

TEST(WelcomePictures_PolarNightShowsItsShapes) {
    const Drawn drawn = Draw(WelcomePicture::PolarNight);
    CHECK(Shows(drawn, 99, 15, 0xFFFFFF));    // the Pole Star
    CHECK(Shows(drawn, 30, 110, 0xF4F9FF));   // the lit side of the near peak
    CHECK(Shows(drawn, 75, 105, 0x9DBFE6));   // its shaded side
    CHECK(Shows(drawn, 110, 110, 0x84A9D8));  // the shaded side of the far peak
    CHECK(Shows(drawn, 10, 100, 0x1A4886));   // the far range
    CHECK(drawn.Red(60, 124) > 190);          // the snow in front
    // Its edge is two curves, the second going on as the first one ends: a straight edge,
    // or a curve with a kink, would leave the far peak in sight here.
    CHECK(drawn.Red(110, 112.5f) > 225);
    // The bright edge of the northern lights is green on a dark sky.
    CHECK(drawn.Green(66, 51) > 170);
    CHECK(drawn.Green(66, 51) > drawn.Red(66, 51) + 20);
    CHECK(drawn.Green(120, 70) < 110);
}

TEST(WelcomePictures_LighthouseShowsItsShapes) {
    const Drawn drawn = Draw(WelcomePicture::Lighthouse);
    CHECK(Shows(drawn, 58, 95, 0xF7F2FA));    // the tower
    CHECK(Shows(drawn, 68, 95, 0xD5C9E8));    // its shaded half
    CHECK(Shows(drawn, 58, 80, 0xE2453B));    // a red band
    CHECK(Shows(drawn, 67, 106, 0xB52D29));   // the other one, in the shade
    CHECK(Shows(drawn, 58, 52, 0xFFEDB0));    // the lantern
    CHECK(Shows(drawn, 59, 44, 0xE2453B));    // its roof
    CHECK(Shows(drawn, 63, 121, 0x2B1E57));   // the door
    CHECK(Shows(drawn, 80, 150, 0x2B1E57));   // the rock
    CHECK(Shows(drawn, 45, 138, 0x40307A));   // its lit side
    CHECK(Shows(drawn, 115, 121, 0x6A3F97));  // the far shore
    // A beam is lighter than the sky above it.
    CHECK(drawn.Green(20, 40) > drawn.Green(20, 12) + 30);
}

TEST(WelcomePictures_CabinShowsItsShapes) {
    const Drawn drawn = Draw(WelcomePicture::Cabin);
    CHECK(Shows(drawn, 150, 24, 0xFFF8E6));                        // the moon
    CHECK(Shows(drawn, 87, 88, 0xDA3830));                         // the wall
    CHECK(Shows(drawn, 119, 88, 0xB52D29));                        // its shaded half
    CHECK(Shows(drawn, 93.5f, 100, 0x6B1F2B));                     // the door
    CHECK(Shows(drawn, 105.5f, 93, 0xFFD06C));                     // the light in the window
    CHECK(Shows(drawn, 104, 80, 0x6B1F2B));                        // the roof
    CHECK(Shows(drawn, 104, 68, 0xFFFFFF));                        // the snow on it
    CHECK(Shows(drawn, 116.5f, 75, 0x6B1F2B));                     // the chimney
    CHECK(Shows(drawn, 92, 70, 0x4A4699));                         // the range
    CHECK(Shows(drawn, 56, 59, 0xF3B7BC));                         // the snow on a top
    CHECK(Shows(drawn, 160, 80, 0x1F4A78));                        // a fir, the lit half
    CHECK(Shows(drawn, 166, 80, 0x143457));                        // and the shaded one
    CHECK(drawn.Red(10, 122) > 190 && drawn.Blue(10, 122) > 230);  // the snow in front
}

// The light around the sun of the warm evening is a disc that has been blurred. Along a row
// above the horizon, where the sky has one color, it has to fade evenly: the edge of a disc
// that was not blurred would be a step.
TEST(WelcomePictures_SoftShapesHaveNoEdge) {
    const Drawn drawn = Draw(WelcomePicture::WarmEvening);
    const float unit = 640.0f / 168;
    const int row = static_cast<int>(68 * unit);
    const int from = static_cast<int>(119 * unit);
    const int to = static_cast<int>(160 * unit);
    int largestStep = 0;
    for (int x = from; x < to; ++x) {
        const int step = std::abs(test::Channel(test::PixelAt(drawn.pixels, x + 1, row), 0) -
                                  test::Channel(test::PixelAt(drawn.pixels, x, row), 0));
        largestStep = std::max(largestStep, step);
    }
    CHECK(largestStep <= 3);
    // And the light is there: nearer to the sun, the sky is lighter.
    CHECK(test::Channel(test::PixelAt(drawn.pixels, from, row), 0) >
          test::Channel(test::PixelAt(drawn.pixels, to, row), 0) + 15);
}

TEST(WelcomePictures_AnySizeFromOnePixelUp) {
    for (const int side : {1, 2, 16, 1280}) {
        const core::PixelBuffer pixels = render::DrawWelcomePicture(WelcomePicture::Cabin, side);
        CHECK(pixels.width == side);
        CHECK(pixels.height == std::max(1, static_cast<int>(std::lround(side * 126 / 189.0))));
        CHECK(pixels.pixels.size() == static_cast<size_t>(pixels.width) * pixels.height);
    }
    // At the size that the first start asks for, the details are sharp: the window of the
    // cabin has its bars.
    const Drawn large = Draw(WelcomePicture::Cabin, 1280);
    CHECK(Shows(large, 108.5f, 93, 0x6B1F2B));
    CHECK(Shows(large, 106, 95.5f, 0x6B1F2B));
}

TEST(WelcomePictures_NothingForWhatCannotBeDrawn) {
    CHECK(render::DrawWelcomePicture(static_cast<WelcomePicture>(5), 320).empty());
    CHECK(render::DrawWelcomePicture(static_cast<WelcomePicture>(-1), 320).empty());
    CHECK(render::DrawWelcomePicture(WelcomePicture::PolarNight, 0).empty());
    CHECK(render::DrawWelcomePicture(WelcomePicture::PolarNight, -640).empty());
}

TEST(SamplePicture_IsDrawnSquareAndOpaque) {
    const core::PixelBuffer sample = render::DrawSamplePicture(64);
    CHECK(sample.width == 64 && sample.height == 64);
    CHECK(sample.pixels.size() == 64u * 64u);
    // Dark polar sky at the top, light snow hill at the bottom.
    CHECK(test::Channel(test::PixelAt(sample, 4, 4), 2) < 60);
    CHECK(test::Channel(test::PixelAt(sample, 32, 60), 2) > 180);
    CHECK(render::DrawSamplePicture(0).empty());
    CHECK(render::DrawSamplePicture(-16).empty());
}
