// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cmath>

#include "core/color.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(GrayHasNoHueOrSaturation) {
    CHECK((ToHsv({255, 235, 235, 235}) == Hsv{0, 0, 235}));
}

TEST(PrimaryColorsToHsv) {
    CHECK((ToHsv({255, 255, 0, 0}) == Hsv{0, 255, 255}));
    CHECK((ToHsv({255, 0, 255, 0}) == Hsv{120, 255, 255}));
    CHECK((ToHsv({255, 0, 0, 255}) == Hsv{240, 255, 255}));
}

TEST(HsvRoundTripKeepsPrimaryColors) {
    const Color colors[] = {
        {255, 255, 0, 0}, {255, 0, 255, 0}, {255, 0, 0, 255}, {255, 90, 90, 90}};
    for (const Color& color : colors) {
        CHECK(FromHsv(ToHsv(color)) == color);
    }
}

TEST(ShadeDarkensLightensAndClamps) {
    CHECK((Shade({255, 200, 200, 200}, 15) == Color{255, 185, 185, 185}));
    CHECK((Shade({255, 200, 200, 200}, -15) == Color{255, 215, 215, 215}));
    CHECK((Shade({255, 10, 10, 10}, 50) == Color{255, 0, 0, 0}));
    CHECK((Shade({255, 250, 250, 250}, -50) == Color{255, 255, 255, 255}));
}

TEST(ShadeApartDarkensLightColors) {
    CHECK((ShadeApart({255, 240, 240, 240}, 15) == Shade({255, 240, 240, 240}, 15)));
    CHECK((ShadeApart({255, 255, 250, 239}, 25) == Shade({255, 255, 250, 239}, 25)));
}

TEST(ShadeApartLightensDarkColorsTwiceAsFar) {
    CHECK((ShadeApart({255, 0, 0, 0}, 15) == Color{255, 30, 30, 30}));
    CHECK((ShadeApart({255, 32, 32, 32}, 25) == Color{255, 82, 82, 82}));
    CHECK((ShadeApart({255, 30, 30, 30}, 120) == Color{255, 255, 255, 255}));
    // Blue looks dark although its largest channel is at the top.
    CHECK(ShadeApart({255, 0, 0, 200}, 20).b == 240);
}

TEST(ContrastRunsFromOneToTwentyOne) {
    const Color black{255, 0, 0, 0};
    const Color white{255, 255, 255, 255};
    CHECK(RelativeLuminance(black) == 0.0);
    CHECK(std::abs(RelativeLuminance(white) - 1.0) < 1e-9);
    CHECK(std::abs(ContrastRatio(black, white) - 21.0) < 1e-9);
    CHECK(ContrastRatio(white, black) == ContrastRatio(black, white));
    CHECK(std::abs(ContrastRatio({255, 0, 120, 212}, {255, 0, 120, 212}) - 1.0) < 1e-9);
    // Green looks far brighter than blue of the same strength.
    CHECK(RelativeLuminance({255, 0, 200, 0}) > RelativeLuminance({255, 0, 0, 200}) * 5);
    // Opacity is not brightness.
    CHECK(RelativeLuminance({0, 90, 90, 90}) == RelativeLuminance({255, 90, 90, 90}));
}

TEST(InkOnAFillIsWhiteUnlessTheFillIsTooLight) {
    const Color white{255, 255, 255, 255};
    const Color black{255, 0, 0, 0};
    // The darker shade of the blue accent of Windows 11, and its own blue.
    CHECK(InkOn({255, 0, 103, 192}) == white);
    CHECK(InkOn({255, 0, 95, 184}) == white);
    // Orange is light, but white still stands out on it enough.
    CHECK(InkOn({255, 202, 80, 16}) == white);
    // Yellow and light gray are too light for white.
    CHECK(InkOn({255, 255, 185, 0}) == black);
    CHECK(InkOn({255, 220, 220, 220}) == black);
    // White stays down to a contrast of 3:1, which a gray of 148 still has and one of 150 has not.
    CHECK(InkOn({255, 148, 148, 148}) == white);
    CHECK(InkOn({255, 150, 150, 150}) == black);
}

TEST(ClearerInkIsTheOneThatStandsOutMoreOnTheFill) {
    // The contrast themes "Desert" and "Night sky" of Windows 11: the highlight
    // that fills a selected item, and the colors of the text and of the
    // background. In both, the text is the one that is lost on the highlight.
    const Color brown{255, 144, 57, 9};
    const Color nearBlack{255, 32, 32, 32};
    const Color cream{255, 255, 250, 239};
    CHECK(ClearerInkOn(brown, nearBlack, cream) == cream);
    CHECK(ClearerInkOn(brown, cream, nearBlack) == cream);
    const Color lilac{255, 214, 180, 253};
    const Color yellow{255, 255, 238, 50};
    const Color black{255, 0, 0, 0};
    CHECK(ClearerInkOn(lilac, yellow, black) == black);
    CHECK(ClearerInkOn(lilac, black, yellow) == black);
    // The first, when neither stands out more.
    CHECK(ClearerInkOn(brown, cream, cream) == cream);
    CHECK(ClearerInkOn({255, 128, 128, 128}, {255, 90, 90, 90}, {0, 90, 90, 90}) ==
          (Color{255, 90, 90, 90}));
}

TEST(ShadeKeepsAlpha) {
    CHECK(Shade({40, 200, 200, 200}, 5).a == 40);
}

TEST(GradientAroundDefaultFrameColor) {
    const GradientColors colors = MakeGradientColors({255, 235, 235, 235}, 5);
    CHECK((colors.light == Color{255, 240, 240, 240}));
    CHECK((colors.dark == Color{255, 230, 230, 230}));
}

TEST(GradientNearWhiteShiftsRemainderToDark) {
    const GradientColors colors = MakeGradientColors({255, 253, 253, 253}, 5);
    CHECK((colors.light == Color{255, 255, 255, 255}));
    CHECK((colors.dark == Color{255, 245, 245, 245}));
}

TEST(GradientNearBlackShiftsRemainderToLight) {
    const GradientColors colors = MakeGradientColors({255, 2, 2, 2}, 5);
    CHECK((colors.light == Color{255, 10, 10, 10}));
    CHECK((colors.dark == Color{255, 0, 0, 0}));
}

TEST(ParseClampedIntHandlesUserInput) {
    CHECK(ParseClampedInt(L"", 0, 255) == 0);
    CHECK(ParseClampedInt(L"abc", 3, 255) == 3);
    CHECK(ParseClampedInt(L"128", 0, 255) == 128);
    CHECK(ParseClampedInt(L"999", 0, 255) == 255);
    CHECK(ParseClampedInt(L"99999999999999999999", 0, 359) == 359);
    CHECK(ParseClampedInt(L"1", 5, 255) == 5);
}

namespace {

constexpr Color kBlack{255, 0, 0, 0};
constexpr Color kWhite{255, 255, 255, 255};
constexpr Color kBlue{255, 43, 108, 196};
constexpr Color kRose{255, 200, 90, 120};

}  // namespace

TEST(HexColorIsWrittenTheWebWay) {
    CHECK(ColorToHex(kBlue) == L"#2B6CC4");
    CHECK(ColorToHex(kBlack) == L"#000000");
    CHECK(ColorToHex({10, 255, 0, 171}) == L"#FF00AB");  // opacity is left out
}

TEST(HexColorIsReadInItsUsualForms) {
    CHECK(ParseHexColor(L"#2B6CC4") == kBlue);
    CHECK(ParseHexColor(L"2b6cc4") == kBlue);
    CHECK(ParseHexColor(L"  #2B6cC4 \t") == kBlue);
    CHECK((ParseHexColor(L"#fa0") == Color{255, 255, 170, 0}));
    CHECK(ParseHexColor(L"FFF") == kWhite);
    for (const Color color : {kBlack, kWhite, kBlue, kRose}) {
        CHECK(ParseHexColor(ColorToHex(color)) == color);
    }
}

TEST(HexColorRejectsEverythingElse) {
    for (const wchar_t* text : {L"", L"   ", L"#", L"#12", L"#1234", L"#12345", L"#1234567",
                                L"#12345G", L"12 34 56", L"##123456", L"0x123456", L"blue"}) {
        CHECK_FOR(!ParseHexColor(text), text);
    }
}
