// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/window_look.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace polarpins::core {
namespace {

struct TitleRow {
    unsigned dpi;
    TitleBarLook look;
};

// clang-format off: a table, one scale in each line
// Measured in Windows Sandbox on Windows 11, build 26300, in sessions that began at the scale.
constexpr std::array<TitleRow, 8> kTitles{{
    //      icon      text          symbols                       contrast
    //      left size left base size side top close max  min alone line close max  min alone w   h  top alone
    { 96, { 9, 16, 31, 20, 12, 10, 10, 29,  75, 120, 21, 5,  52,  44,  45,  39,  9,  8, 11, 28}},
    {120, {10, 20, 37, 25, 15, 12, 13, 37,  96, 154, 28, 5,  66,  57,  58,  50, 11, 10, 13, 35}},
    {144, {13, 24, 46, 29, 18, 15, 15, 44, 115, 184, 34, 7,  78,  68,  69,  59, 13, 12, 16, 42}},
    {168, {14, 28, 52, 35, 21, 15, 19, 50, 131, 212, 38, 7,  90,  79,  80,  69, 13, 12, 20, 47}},
    {192, {15, 32, 58, 39, 24, 20, 19, 59, 152, 243, 45, 9, 103,  90,  92,  78, 16, 14, 22, 54}},
    {216, {16, 36, 64, 43, 27, 20, 22, 65, 171, 276, 50, 9, 117, 103, 105,  89, 16, 14, 25, 60}},
    {240, {19, 40, 73, 48, 30, 20, 26, 72, 189, 304, 55, 9, 129, 114, 116,  98, 16, 14, 29, 66}},
    {288, {21, 48, 85, 57, 36, 20, 32, 83, 221, 358, 63, 9, 153, 135, 138, 116, 16, 14, 35, 76}},
}};

struct MenuRow {
    unsigned dpi;
    int itemHeight;
    int separatorHeight;
    int separatorLine;
    int highlightInset;
    int separatorInset;
    int textLeft;
    int textRight;
    // With a contrast theme, where they differ: Windows draws such a menu without the parts
    // of its visual style.
    int contrastItemHeight;
    int contrastSeparatorHeight;
    int contrastSeparatorLine;
    int contrastTextLeft;
};

constexpr std::array<MenuRow, 8> kMenus{{
    { 96, 22,  9, 4,  6,  9,  38,  60, 22,  6, 2, 38},
    {120, 26, 11, 5,  7, 11,  45,  68, 26,  8, 3, 45},
    {144, 35, 11, 5,  8, 13,  56,  76, 35,  8, 3, 56},
    {168, 38, 13, 6,  8, 13,  58,  82, 38, 10, 4, 58},
    {192, 44, 13, 6,  9, 15,  69,  92, 44, 10, 4, 69},
    {216, 47, 15, 7, 10, 17,  74, 100, 47, 12, 5, 74},
    {240, 56, 15, 7, 11, 19,  86, 111, 51, 12, 5, 78},
    {288, 66, 17, 8, 12, 21, 100, 126, 60, 14, 6, 84},
}};
// clang-format on

// The frame of a menu, which has the same pixels at every scale.
constexpr int kMenuFrame = 3;
// Between the boxes of the buttons of a contrast theme.
constexpr int kBoxGap = 2;

// The row of a table for the scale that is nearest, and how much larger this one is.
template <typename Rows>
const auto& Nearest(const Rows& rows, unsigned dpi, float& larger) {
    const auto* nearest = &rows.front();
    for (const auto& row : rows) {
        if (std::abs(static_cast<int>(row.dpi) - static_cast<int>(dpi)) <
            std::abs(static_cast<int>(nearest->dpi) - static_cast<int>(dpi))) {
            nearest = &row;
        }
    }
    larger = static_cast<float>(std::max(dpi, 1u)) / static_cast<float>(nearest->dpi);
    return *nearest;
}

int Made(int value, float larger) {
    return static_cast<int>(std::lround(static_cast<float>(value) * larger));
}

}  // namespace

TitleBarLook TitleBarLookFor(unsigned dpi) {
    float larger = 1;
    TitleBarLook look = Nearest(kTitles, dpi, larger).look;
    if (larger != 1) {
        for (int* value : {&look.iconLeft,
                           &look.iconSize,
                           &look.textLeft,
                           &look.textBaseline,
                           &look.textSize,
                           &look.symbolSize,
                           &look.symbolTop,
                           &look.closeFromRight,
                           &look.maximizeFromRight,
                           &look.minimizeFromRight,
                           &look.closeAloneFromRight,
                           &look.minimizeLine,
                           &look.closeBox,
                           &look.maximizeBox,
                           &look.minimizeBox,
                           &look.closeAloneBox,
                           &look.boxSymbolWidth,
                           &look.boxSymbolHeight,
                           &look.boxSymbolTop,
                           &look.closeAloneBoxSymbolFromRight}) {
            *value = Made(*value, larger);
        }
    }
    return look;
}

int FrameLineFor(unsigned dpi) {
    // One pixel up to 125%, two up to 225%, three from 250% on.
    return std::max(1, static_cast<int>(dpi + 48) / 96);
}

TitleBarParts LayOutTitleBar(int width, int height, unsigned dpi, int border, TitleButtons buttons,
                             bool contrast) {
    const TitleBarLook look = TitleBarLookFor(dpi);
    const int line = FrameLineFor(dpi);
    // A contrast theme shows the whole frame, so its bar begins that much earlier, and the icon
    // and the title are as far from the window's edge as ever.
    const int shown = contrast ? std::max(border - line, 0) : 0;
    TitleBarParts parts;
    parts.icon = {look.iconLeft + shown, (height - look.iconSize) / 2, look.iconSize,
                  look.iconSize};
    parts.textLeft = look.textLeft + shown;
    parts.textBaseline = look.textBaseline;
    parts.textRight = width - line;
    if (buttons == TitleButtons::None) {
        return parts;
    }
    const bool alone = buttons == TitleButtons::Close;
    if (!contrast) {
        const auto symbol = [&](int fromRight) {
            return PixelRect{width - fromRight, look.symbolTop, look.symbolSize, look.symbolSize};
        };
        parts.close.symbol = symbol(alone ? look.closeAloneFromRight : look.closeFromRight);
        parts.textRight = parts.close.symbol.x;
        if (!alone) {
            parts.maximize.symbol = symbol(look.maximizeFromRight);
            parts.minimize.symbol = symbol(look.minimizeFromRight);
            parts.textRight = parts.minimize.symbol.x;
        }
        // The title keeps as far from the symbols as they are from each other's boxes.
        parts.textRight -= look.symbolSize;
        return parts;
    }

    // The boxes stand between the line at the top and the last row of the bar.
    const int top = std::max(2, line);
    const int boxHeight = std::max(height - 1 - top, 0);
    const auto symbolIn = [&](int left, int boxWidth) {
        return PixelRect{left + (boxWidth - look.boxSymbolWidth) / 2, look.boxSymbolTop,
                         look.boxSymbolWidth, look.boxSymbolHeight};
    };
    int right = width - line;
    const int closeWidth = alone ? look.closeAloneBox : look.closeBox;
    parts.close.box = {right - closeWidth, top, closeWidth, boxHeight};
    // Its symbol is in the middle of the button, which ends where the border of the window
    // begins. That of a window with this button alone is where it was measured.
    parts.close.symbol = symbolIn(parts.close.box.x, std::max(closeWidth - border, 0));
    if (alone) {
        parts.close.symbol.x = width - look.closeAloneBoxSymbolFromRight;
    }
    right = parts.close.box.x - kBoxGap;
    if (!alone) {
        parts.maximize.box = {right - look.maximizeBox, top, look.maximizeBox, boxHeight};
        parts.maximize.symbol = symbolIn(parts.maximize.box.x, look.maximizeBox);
        right = parts.maximize.box.x - kBoxGap;
        parts.minimize.box = {right - look.minimizeBox, top, look.minimizeBox, boxHeight};
        parts.minimize.symbol = symbolIn(parts.minimize.box.x, look.minimizeBox);
        right = parts.minimize.box.x - kBoxGap;
    }
    parts.textRight = right - look.textLeft / 3;
    return parts;
}

std::vector<std::uint8_t> TitleSymbolMask(TitleSymbol symbol, int side, int minimizeLine) {
    if (side < 1) {
        return {};
    }
    std::vector<std::uint8_t> mask(static_cast<size_t>(side) * static_cast<size_t>(side), 0);
    const auto at = [&](int x, int y) -> std::uint8_t& {
        return mask[static_cast<size_t>(y) * static_cast<size_t>(side) + static_cast<size_t>(x)];
    };
    if (symbol == TitleSymbol::Minimize) {
        // Whole rows, also where the strokes of the others have parts of a pixel.
        const int first = std::clamp(minimizeLine, 0, side - 1);
        const int last = std::min(first + std::max(side / 10, 1), side);
        for (int y = first; y < last; ++y) {
            for (int x = 0; x < side; ++x) {
                at(x, y) = 255;
            }
        }
        return mask;
    }

    // As measured on the symbols of Windows: a little more than a tenth of the side.
    const float size = static_cast<float>(side);
    const float stroke = size * 0.105f;
    const float radius = size * 0.135f;  // of the corners of the square
    const auto inRounded = [](float x, float y, float inset, float extent, float corner) {
        // The distance from the rectangle that is the square without its corners' rounding.
        const float low = inset + corner;
        const float high = extent - inset - corner;
        const float dx = std::max({low - x, x - high, 0.0f});
        const float dy = std::max({low - y, y - high, 0.0f});
        return x >= inset && x <= extent - inset && y >= inset && y <= extent - inset &&
               dx * dx + dy * dy <= corner * corner;
    };
    constexpr int kSamples = 8;               // in each direction, for every pixel
    const float half = stroke * 0.70710678f;  // of a stroke of the cross, along a row
    for (int y = 0; y < side; ++y) {
        for (int x = 0; x < side; ++x) {
            int covered = 0;
            for (int j = 0; j < kSamples; ++j) {
                for (int i = 0; i < kSamples; ++i) {
                    const float px =
                        static_cast<float>(x) + (static_cast<float>(i) + 0.5f) / kSamples;
                    const float py =
                        static_cast<float>(y) + (static_cast<float>(j) + 0.5f) / kSamples;
                    if (symbol == TitleSymbol::Close) {
                        const bool onCross =
                            std::abs(px - py) <= half || std::abs(px + py - size) <= half;
                        covered += onCross ? 1 : 0;
                    } else {
                        const bool onLine =
                            inRounded(px, py, 0, size, radius) &&
                            !inRounded(px, py, stroke, size, std::max(radius - stroke, 0.0f));
                        covered += onLine ? 1 : 0;
                    }
                }
            }
            at(x, y) = static_cast<std::uint8_t>(covered * 255 / (kSamples * kSamples));
        }
    }
    return mask;
}

MenuLook MenuLookFor(unsigned dpi, bool contrast) {
    float larger = 1;
    const MenuRow& row = Nearest(kMenus, dpi, larger);
    MenuLook look;
    look.frame = kMenuFrame;
    look.itemHeight = Made(contrast ? row.contrastItemHeight : row.itemHeight, larger);
    look.separatorHeight =
        Made(contrast ? row.contrastSeparatorHeight : row.separatorHeight, larger);
    look.separatorLine = Made(contrast ? row.contrastSeparatorLine : row.separatorLine, larger);
    look.highlightInset = Made(row.highlightInset, larger);
    look.separatorInset = Made(row.separatorInset, larger);
    look.textLeft = Made(contrast ? row.contrastTextLeft : row.textLeft, larger);
    look.textRight = Made(row.textRight, larger);
    return look;
}

MenuParts LayOutMenu(std::span<const int> textWidths, const MenuLook& look) {
    MenuParts parts;
    int widest = 0;
    for (const int width : textWidths) {
        widest = std::max(widest, width);
    }
    parts.width = look.textLeft + widest + look.textRight;
    int top = look.frame;
    parts.items.reserve(textWidths.size());
    for (const int width : textWidths) {
        MenuItemPlace place;
        place.textLeft = look.textLeft;
        if (width < 0) {
            place.item = {0, top, parts.width, look.separatorHeight};
            place.line = {look.separatorInset, top + look.separatorLine,
                          std::max(parts.width - 2 * look.separatorInset, 0), 1};
        } else {
            place.item = {0, top, parts.width, look.itemHeight};
            place.highlight = {look.highlightInset, top,
                               std::max(parts.width - 2 * look.highlightInset, 0), look.itemHeight};
        }
        top += place.item.height;
        parts.items.push_back(place);
    }
    parts.height = top + look.frame;
    return parts;
}

}  // namespace polarpins::core
