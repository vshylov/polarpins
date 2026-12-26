// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cstdint>
#include <string>
#include <vector>

#include "core/window_look.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// The scales that Windows offers, as dots to the inch.
constexpr unsigned kScales[] = {96, 120, 144, 168, 192, 216, 240, 288};

bool Inside(const PixelRect& inner, const PixelRect& outer) {
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

// The menu of the notification icon in English: the widths of its texts at 100%, with the
// separators between them.
const std::vector<int> kTrayMenu = {93, -1, 68, 71, -1, 92, 64, -1, 80, 44, 26, -1, 20};

}  // namespace

TEST(FrameLineGrowsWithTheScale) {
    CHECK(FrameLineFor(96) == 1);
    CHECK(FrameLineFor(120) == 1);
    CHECK(FrameLineFor(144) == 2);
    CHECK(FrameLineFor(216) == 2);
    CHECK(FrameLineFor(240) == 3);
    CHECK(FrameLineFor(288) == 3);
    CHECK(FrameLineFor(0) == 1);
}

TEST(TitleBarHasItsPartsWhereWindowsPutsThem) {
    // The Photo Manager at 100%: a bar of 506 by 31 pixels in a window whose frame is 8 wide.
    const TitleBarParts parts = LayOutTitleBar(506, 31, 96, 8, TitleButtons::All, false);
    CHECK(parts.icon == (PixelRect{9, 7, 16, 16}));
    CHECK(parts.textLeft == 31 && parts.textBaseline == 20);
    CHECK(parts.close.symbol == (PixelRect{477, 10, 10, 10}));
    CHECK(parts.maximize.symbol == (PixelRect{431, 10, 10, 10}));
    CHECK(parts.minimize.symbol == (PixelRect{386, 10, 10, 10}));
    CHECK(parts.textRight == 376);
    // Without a contrast theme no button has a box.
    CHECK(parts.close.box.width == 0 && parts.minimize.box.width == 0);

    // The same window at 200%.
    const TitleBarParts doubled = LayOutTitleBar(1018, 58, 192, 13, TitleButtons::All, false);
    CHECK(doubled.icon == (PixelRect{15, 13, 32, 32}));
    CHECK(doubled.close.symbol == (PixelRect{959, 19, 20, 20}));
    CHECK(doubled.minimize.symbol == (PixelRect{775, 19, 20, 20}));
}

TEST(SymbolsOfTheButtonsCoverTheirSquaresAsThoseOfWindowsDo) {
    const auto at = [](const std::vector<std::uint8_t>& mask, int side, int x, int y) {
        return static_cast<int>(mask[static_cast<size_t>(y) * side + x]);
    };
    for (const int side : {10, 12, 15, 20}) {
        const std::wstring what = std::to_wstring(side);
        const std::vector<std::uint8_t> cross = TitleSymbolMask(TitleSymbol::Close, side, 0);
        REQUIRE(cross.size() == static_cast<size_t>(side) * side);
        // Both strokes go through the corners and cross in the middle, and nothing is beside
        // them: the middle of the top row is empty.
        CHECK_FOR(at(cross, side, 0, 0) > 200 && at(cross, side, side - 1, 0) > 200, what);
        CHECK_FOR(at(cross, side, 0, side - 1) > 200 && at(cross, side, side - 1, side - 1) > 200,
                  what);
        CHECK_FOR(at(cross, side, side / 2, side / 2) > 200, what);
        CHECK_FOR(at(cross, side, side / 2, 0) == 0 && at(cross, side, 0, side / 2) == 0, what);
        // Left and right are alike, and so are top and bottom.
        for (int y = 0; y < side; ++y) {
            for (int x = 0; x < side; ++x) {
                CHECK_FOR(at(cross, side, x, y) == at(cross, side, side - 1 - x, y), what);
                CHECK_FOR(at(cross, side, x, y) == at(cross, side, x, side - 1 - y), what);
            }
        }

        const std::vector<std::uint8_t> frame = TitleSymbolMask(TitleSymbol::Maximize, side, 0);
        // The sides are whole, the corners are rounded off, and the inside is empty.
        CHECK_FOR(at(frame, side, side / 2, 0) == 255 && at(frame, side, 0, side / 2) == 255, what);
        CHECK_FOR(at(frame, side, side - 1, side / 2) == 255, what);
        CHECK_FOR(at(frame, side, 0, 0) < 200 &&
                      at(frame, side, 0, 0) == at(frame, side, side - 1, side - 1),
                  what);
        CHECK_FOR(at(frame, side, side / 2, side / 2) == 0, what);

        const int row = side / 2;
        const std::vector<std::uint8_t> line = TitleSymbolMask(TitleSymbol::Minimize, side, row);
        const int thick = side / 10;
        for (int y = 0; y < side; ++y) {
            const int expected = y >= row && y < row + thick ? 255 : 0;
            CHECK_FOR(at(line, side, 0, y) == expected && at(line, side, side - 1, y) == expected,
                      what);
        }
    }
    // As the symbols of Windows at 100%: the stroke of the cross covers nine tenths of a pixel
    // that it goes through and a quarter of the next one.
    const std::vector<std::uint8_t> small = TitleSymbolMask(TitleSymbol::Close, 10, 0);
    CHECK_NEAR(at(small, 10, 3, 3), 230, 16);
    CHECK_NEAR(at(small, 10, 4, 3), 64, 16);
    CHECK(TitleSymbolMask(TitleSymbol::Close, 0, 0).empty());
    // A line below the square is the last row of it.
    CHECK(at(TitleSymbolMask(TitleSymbol::Minimize, 10, 50), 10, 5, 9) == 255);
}

TEST(TitleBarOfADialogHasOneButtonNearerToTheEdge) {
    const TitleBarParts parts = LayOutTitleBar(358, 31, 96, 8, TitleButtons::Close, false);
    CHECK(parts.close.symbol == (PixelRect{337, 10, 10, 10}));
    CHECK(parts.maximize.symbol.width == 0 && parts.minimize.symbol.width == 0);
    CHECK(parts.textRight == 327);

    const TitleBarParts bare = LayOutTitleBar(358, 31, 96, 8, TitleButtons::None, false);
    CHECK(bare.close.symbol.width == 0);
    CHECK(bare.textRight == 357);
    CHECK(bare.icon == parts.icon && bare.textLeft == parts.textLeft);
}

TEST(TitleBarOfAContrastThemeHasItsButtonsInBoxes) {
    // The Photo Manager at 100% with a contrast theme, whose frame is all seen.
    const TitleBarParts parts = LayOutTitleBar(520, 31, 96, 8, TitleButtons::All, true);
    CHECK(parts.close.box == (PixelRect{467, 2, 52, 28}));
    CHECK(parts.maximize.box == (PixelRect{421, 2, 44, 28}));
    CHECK(parts.minimize.box == (PixelRect{374, 2, 45, 28}));
    // The symbol of the box at the edge is in the middle of its button, not of its box.
    CHECK(parts.close.symbol == (PixelRect{484, 11, 9, 8}));
    // The icon and the title stand as far from the edge of the window as without the theme,
    // where seven pixels of the frame are not seen.
    CHECK(parts.icon == (PixelRect{16, 7, 16, 16}));
    CHECK(parts.textLeft == 38);
    CHECK(Inside(parts.maximize.symbol, parts.maximize.box));
    CHECK(Inside(parts.minimize.symbol, parts.minimize.box));
    CHECK(parts.textRight < parts.minimize.box.x);

    const TitleBarParts dialog = LayOutTitleBar(372, 31, 96, 8, TitleButtons::Close, true);
    CHECK(dialog.close.box == (PixelRect{332, 2, 39, 28}));
    CHECK(dialog.maximize.box.width == 0);
    // The symbol of a window with this button alone was measured: its right end is 19 pixels
    // from the edge of the window here, and 34 at 175%, where the symbols also stand a pixel
    // lower than the middle of their boxes.
    CHECK(dialog.close.symbol == (PixelRect{344, 11, 9, 8}));
    const TitleBarParts larger = LayOutTitleBar(637, 52, 168, 14, TitleButtons::Close, true);
    CHECK(larger.close.symbol == (PixelRect{590, 20, 13, 12}));
    CHECK(Inside(larger.close.symbol, larger.close.box));
    CHECK(LayOutTitleBar(959, 52, 168, 14, TitleButtons::All, true).minimize.symbol.y == 20);
}

TEST(TitleBarKeepsItsPartsInsideAtEveryScale) {
    for (const unsigned dpi : kScales) {
        const TitleBarLook look = TitleBarLookFor(dpi);
        const int line = FrameLineFor(dpi);
        // As Windows has them: the bar is as high as the title and its frame, and the frame
        // at the sides is half of what the symbols keep from the edge.
        const int height = look.symbolTop * 2 + look.symbolSize + 1;
        const int border = look.iconLeft - line;
        const PixelRect bar{0, 0, 800 * static_cast<int>(dpi) / 96, height};
        for (const bool contrast : {false, true}) {
            const TitleBarParts parts =
                LayOutTitleBar(bar.width, bar.height, dpi, border, TitleButtons::All, contrast);
            const std::wstring what = std::to_wstring(dpi) + (contrast ? L" contrast" : L"");
            CHECK_FOR(Inside(parts.icon, bar), what);
            CHECK_FOR(Inside(parts.close.symbol, bar), what);
            CHECK_FOR(Inside(parts.maximize.symbol, bar), what);
            CHECK_FOR(Inside(parts.minimize.symbol, bar), what);
            CHECK_FOR(parts.minimize.symbol.x < parts.maximize.symbol.x &&
                          parts.maximize.symbol.x < parts.close.symbol.x,
                      what);
            CHECK_FOR(parts.textLeft >= parts.icon.x + parts.icon.width &&
                          parts.textLeft < parts.textRight && parts.textRight <= bar.width,
                      what);
            CHECK_FOR(parts.textBaseline > 0 && parts.textBaseline < bar.height, what);
            if (contrast) {
                CHECK_FOR(Inside(parts.close.box, bar) && Inside(parts.minimize.box, bar), what);
                CHECK_FOR(
                    parts.minimize.box.x + parts.minimize.box.width + 2 == parts.maximize.box.x,
                    what);
                CHECK_FOR(parts.maximize.box.x + parts.maximize.box.width + 2 == parts.close.box.x,
                          what);
            }
        }
    }
}

TEST(LookOfAScaleInBetweenIsThatOfTheNearestMadeLargerOrSmaller) {
    // 110% is nearer to 100% than to 125%.
    const TitleBarLook look = TitleBarLookFor(106);
    CHECK(look.iconSize == 18);
    CHECK(look.symbolSize == 11);
    CHECK(look.closeFromRight == 32);
    // 350% is beyond the table.
    const TitleBarLook large = TitleBarLookFor(336);
    CHECK(large.iconSize == 56);
    CHECK(large.symbolSize == 23);

    const MenuLook menu = MenuLookFor(106, false);
    CHECK(menu.itemHeight == 24 && menu.textLeft == 42);
    // The frame of a menu has three pixels at every scale.
    CHECK(menu.frame == 3 && MenuLookFor(288, false).frame == 3);
}

TEST(MenuIsLaidOutAsWindowsDoesIt) {
    // The menu of the notification icon at 100%, which is 191 by 240 pixels.
    const MenuParts parts = LayOutMenu(kTrayMenu, MenuLookFor(96, false));
    CHECK(parts.width == 191 && parts.height == 240);
    REQUIRE(parts.items.size() == kTrayMenu.size());
    CHECK(parts.items[0].item == (PixelRect{0, 3, 191, 22}));
    CHECK(parts.items[0].highlight == (PixelRect{6, 3, 179, 22}));
    CHECK(parts.items[0].textLeft == 38);
    CHECK(parts.items[0].line.width == 0);
    // The first separator, and the item below it, where the real menu has its highlight.
    CHECK(parts.items[1].item == (PixelRect{0, 25, 191, 9}));
    CHECK(parts.items[1].line == (PixelRect{9, 29, 173, 1}));
    CHECK(parts.items[1].highlight.width == 0);
    CHECK(parts.items[2].highlight == (PixelRect{6, 34, 179, 22}));
    CHECK(parts.items.back().item.y + parts.items.back().item.height + 3 == parts.height);
}

TEST(MenuOfAContrastThemeHasLowerSeparators) {
    const MenuParts usual = LayOutMenu(kTrayMenu, MenuLookFor(96, false));
    const MenuParts contrast = LayOutMenu(kTrayMenu, MenuLookFor(96, true));
    CHECK(contrast.width == usual.width);
    CHECK(contrast.height == 228);
    CHECK(contrast.items[1].line == (PixelRect{9, 27, 173, 1}));
    // At the largest scales its items are lower too, and their texts begin earlier.
    const MenuLook large = MenuLookFor(288, true);
    CHECK(large.itemHeight == 60 && large.textLeft == 84);
    CHECK(MenuLookFor(288, false).itemHeight == 66);
}

TEST(MenuHasTheSizesThatWereMeasuredAtEveryScale) {
    // The widths of the widest text of the two menus in English, and the sizes of the real
    // menus, the one of the notification icon and the one of a photo.
    const struct {
        unsigned dpi;
        int trayText;
        int photoText;
        int trayWidth;
        int trayHeight;
        int photoWidth;
    } measured[] = {
        {96, 93, 140, 191, 240, 238},   {120, 119, 172, 232, 284, 285},
        {144, 146, 207, 278, 365, 339}, {168, 169, 244, 309, 400, 384},
        {192, 196, 279, 357, 454, 440}, {216, 219, 310, 393, 489, 484},
        {240, 240, 349, 437, 570, 546}, {288, 288, 416, 514, 668, 642},
    };
    for (const auto& item : measured) {
        std::vector<int> tray = kTrayMenu;
        tray[0] = item.trayText;
        const MenuLook look = MenuLookFor(item.dpi, false);
        const MenuParts parts = LayOutMenu(tray, look);
        CHECK_FOR(parts.width == item.trayWidth && parts.height == item.trayHeight,
                  std::to_wstring(item.dpi));
        const int photo[] = {item.photoText};
        CHECK_FOR(LayOutMenu(photo, look).width == item.photoWidth, std::to_wstring(item.dpi));
    }
}

TEST(MenuWithoutItemsIsItsFrame) {
    const MenuParts parts = LayOutMenu({}, MenuLookFor(96, false));
    CHECK(parts.items.empty());
    CHECK(parts.height == 6);
}
