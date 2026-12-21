// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/recent_colors.hpp"

#include <algorithm>

namespace polarpins::core {
namespace {

// Black, white, the frame's own gray and paper, then a few inks.
constexpr Color kStockColors[kQuickColorCount] = {
    {255, 0, 0, 0},     {255, 255, 255, 255}, {255, 235, 235, 235}, {255, 244, 236, 216},
    {255, 180, 85, 45}, {255, 43, 108, 196},  {255, 59, 125, 58},   {255, 107, 79, 160},
};

constexpr std::wstring_view kSeparators = L" ,;\t";

bool Holds(std::span<const Color> colors, Color color) {
    return std::ranges::find(colors, color) != colors.end();
}

}  // namespace

void RememberColor(std::vector<Color>& recent, Color color) {
    color.a = 255;
    std::erase(recent, color);
    recent.insert(recent.begin(), color);
    if (recent.size() > kQuickColorCount) {
        recent.resize(kQuickColorCount);
    }
}

std::vector<Color> QuickColors(std::span<const Color> recent) {
    std::vector<Color> colors(
        recent.begin(),
        recent.begin() + static_cast<std::ptrdiff_t>(std::min(recent.size(), kQuickColorCount)));
    for (const Color stock : kStockColors) {
        if (colors.size() == kQuickColorCount) {
            break;
        }
        if (!Holds(colors, stock)) {
            colors.push_back(stock);
        }
    }
    return colors;
}

std::wstring FormatColorList(std::span<const Color> colors) {
    std::wstring text;
    for (const Color color : colors) {
        if (!text.empty()) {
            text += L' ';
        }
        text += ColorToHex(color).substr(1);  // without the '#'
    }
    return text;
}

std::vector<Color> ParseColorList(std::wstring_view text) {
    std::vector<Color> colors;
    size_t start = text.find_first_not_of(kSeparators);
    while (start != std::wstring_view::npos && colors.size() < kQuickColorCount) {
        const size_t end = text.find_first_of(kSeparators, start);
        const std::wstring_view word = text.substr(start, end - start);
        // Only the full form: three digits here are more likely damage than a color.
        const std::optional<Color> color = ParseHexColor(word);
        if (color && word.size() >= 6 && !Holds(colors, *color)) {
            colors.push_back(*color);
        }
        start = end == std::wstring_view::npos ? end : text.find_first_not_of(kSeparators, end);
    }
    return colors;
}

}  // namespace polarpins::core
