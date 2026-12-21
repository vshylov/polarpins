// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace polarpins::core {

struct Color {
    std::uint8_t a = 255;
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    bool operator==(const Color&) const = default;
};

struct Hsv {
    int hue = 0;         // 0..360
    int saturation = 0;  // 0..255
    int value = 0;       // 0..255

    bool operator==(const Hsv&) const = default;
};

struct GradientColors {
    Color light;
    Color dark;
};

Hsv ToHsv(Color color);
Color FromHsv(const Hsv& hsv, std::uint8_t alpha = 255);
Color WithAlpha(std::uint8_t alpha, Color color);

// Lowers the HSV value by amount. A negative amount lightens the color.
Color Shade(Color color, int amount);

// A shade that stands apart from the color: darker if the color is light,
// lighter if it is dark. For bands, borders and marks over a background that
// the theme chooses. The eye tells dark tones apart worse than light ones, so
// a dark color moves twice as far.
Color ShadeApart(Color color, int amount);

// How bright the color looks, 0 for black to 1 for white: its relative
// luminance, as the guidelines for accessible content define it.
double RelativeLuminance(Color color);

// How far apart two colors stand in brightness: 1 for the same, up to 21 for
// black and white. Opacity is left out.
double ContrastRatio(Color a, Color b);

// The ink for text and marks on a fill: white, as Windows puts it on its
// accent color, unless the fill is too light for white to stand out, at less
// than the 3:1 that a control needs. Then black, which stands out far more.
Color InkOn(Color fill);

// The one of two inks that stands out more on a fill, by its contrast with it.
// The first, if both stand out alike.
Color ClearerInkOn(Color fill, Color first, Color second);

// A pair of colors around the given one, used for the frame's subtle gradient.
GradientColors MakeGradientColors(Color color, int offset);

// The number typed into a color field. Text without digits gives minimum.
int ParseClampedInt(std::wstring_view text, int minimum, int maximum);

// "#RRGGBB", the way a color is written on the web. Opacity is left out.
std::wstring ColorToHex(Color color);

// Reads RRGGBB or the short RGB, in either case of the letters, with or
// without the '#' and with blanks around. The color is opaque.
std::optional<Color> ParseHexColor(std::wstring_view text);

}  // namespace polarpins::core
