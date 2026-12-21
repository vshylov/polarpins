// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/color.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace polarpins::core {
namespace {

// Halves are rounded to even.
int RoundToInt(double value) {
    return static_cast<int>(std::lrint(value));
}

std::uint8_t ToByte(double unit) {
    return static_cast<std::uint8_t>(std::clamp(RoundToInt(unit * 255), 0, 255));
}

}  // namespace

Hsv ToHsv(Color color) {
    const double r = color.r / 255.0;
    const double g = color.g / 255.0;
    const double b = color.b / 255.0;
    const double low = std::min({r, g, b});
    const double high = std::max({r, g, b});
    const double delta = high - low;

    double hue = 0;
    double saturation = 0;
    if (high != 0 && delta != 0) {
        saturation = delta / high;
        if (r == high) {
            hue = (g - b) / delta;
        } else if (g == high) {
            hue = 2 + (b - r) / delta;
        } else {
            hue = 4 + (r - g) / delta;
        }
    }
    hue *= 60;
    if (hue < 0) {
        hue += 360;
    }
    return {RoundToInt(hue), RoundToInt(saturation * 255), RoundToInt(high * 255)};
}

Color FromHsv(const Hsv& hsv, std::uint8_t alpha) {
    const double hue = std::fmod(static_cast<double>(hsv.hue), 359.0);
    const double s = hsv.saturation / 255.0;
    const double v = hsv.value / 255.0;

    double r = v;
    double g = v;
    double b = v;
    if (s != 0) {
        const double position = hue / 60;
        const int sector = static_cast<int>(std::floor(position));
        const double fraction = position - sector;
        const double p = v * (1 - s);
        const double q = v * (1 - s * fraction);
        const double t = v * (1 - s * (1 - fraction));
        // clang-format off: a table, with a sector of the hues in each line
        switch (sector) {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            default: r = v; g = p; b = q; break;
        }
        // clang-format on
    }
    return {alpha, ToByte(r), ToByte(g), ToByte(b)};
}

Color WithAlpha(std::uint8_t alpha, Color color) {
    color.a = alpha;
    return color;
}

Color Shade(Color color, int amount) {
    Hsv hsv = ToHsv(color);
    hsv.value = std::clamp(hsv.value - amount, 0, 255);
    return FromHsv(hsv, color.a);
}

Color ShadeApart(Color color, int amount) {
    // The usual weights of red, green and blue in how bright a color looks.
    const int brightness = (color.r * 299 + color.g * 587 + color.b * 114) / 1000;
    return brightness < 128 ? Shade(color, -amount * 2) : Shade(color, amount);
}

double RelativeLuminance(Color color) {
    const auto linear = [](std::uint8_t channel) {
        const double unit = channel / 255.0;
        return unit <= 0.04045 ? unit / 12.92 : std::pow((unit + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.r) + 0.7152 * linear(color.g) + 0.0722 * linear(color.b);
}

double ContrastRatio(Color a, Color b) {
    const double first = RelativeLuminance(a);
    const double second = RelativeLuminance(b);
    return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}

Color InkOn(Color fill) {
    constexpr double kLeastContrast = 3.0;
    constexpr Color kWhite{255, 255, 255, 255};
    constexpr Color kBlack{255, 0, 0, 0};
    return ContrastRatio(fill, kWhite) >= kLeastContrast ? kWhite : kBlack;
}

Color ClearerInkOn(Color fill, Color first, Color second) {
    return ContrastRatio(fill, second) > ContrastRatio(fill, first) ? second : first;
}

GradientColors MakeGradientColors(Color color, int offset) {
    Hsv high = ToHsv(color);
    Hsv low = high;
    int lightAdd = 0;
    int darkAdd = 0;

    // When one side hits the limit, the other side takes over the remainder.
    if (high.value + offset <= 255) {
        high.value += offset;
    } else {
        darkAdd = 255 - (high.value + offset);
        high.value = 255;
    }
    if (low.value - offset > 0) {
        low.value -= offset;
    } else {
        lightAdd = offset - low.value;
        low.value = 0;
    }
    high.value = std::clamp(high.value + lightAdd, 0, 255);
    low.value = std::clamp(low.value + darkAdd, 0, 255);

    return {FromHsv(high, color.a), FromHsv(low, color.a)};
}

int ParseClampedInt(std::wstring_view text, int minimum, int maximum) {
    bool hasDigits = false;
    long long value = 0;
    for (const wchar_t c : text) {
        if (c < L'0' || c > L'9') {
            break;
        }
        hasDigits = true;
        value = std::min<long long>(value * 10 + (c - L'0'), maximum);
    }
    return hasDigits ? std::clamp(static_cast<int>(value), minimum, maximum) : minimum;
}

std::wstring ColorToHex(Color color) {
    return std::format(L"#{:02X}{:02X}{:02X}", color.r, color.g, color.b);
}

std::optional<Color> ParseHexColor(std::wstring_view text) {
    constexpr std::wstring_view kBlanks = L" \t";
    const size_t first = text.find_first_not_of(kBlanks);
    if (first == std::wstring_view::npos) {
        return std::nullopt;
    }
    text = text.substr(first, text.find_last_not_of(kBlanks) - first + 1);
    if (text.front() == L'#') {
        text.remove_prefix(1);
    }
    if (text.size() != 3 && text.size() != 6) {
        return std::nullopt;
    }
    int digits[6]{};
    for (size_t i = 0; i < text.size(); ++i) {
        const wchar_t c = text[i];
        if (c >= L'0' && c <= L'9') {
            digits[i] = c - L'0';
        } else if (c >= L'a' && c <= L'f') {
            digits[i] = c - L'a' + 10;
        } else if (c >= L'A' && c <= L'F') {
            digits[i] = c - L'A' + 10;
        } else {
            return std::nullopt;
        }
    }
    const auto byte = [](int high, int low) { return static_cast<std::uint8_t>(high * 16 + low); };
    if (text.size() == 3) {
        // Each digit of the short form stands for two of the same.
        return Color{255, byte(digits[0], digits[0]), byte(digits[1], digits[1]),
                     byte(digits[2], digits[2])};
    }
    return Color{255, byte(digits[0], digits[1]), byte(digits[2], digits[3]),
                 byte(digits[4], digits[5])};
}

}  // namespace polarpins::core
