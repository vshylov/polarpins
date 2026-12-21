// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/manager_tiles.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(ManagerTilesAt96Dpi) {
    // 64 pixel thumbnails with a 16 pixel caption line.
    const ManagerTiles tiles = ComputeManagerTiles(2, 96, 16);
    CHECK(tiles.thumbSide == 64);
    CHECK(tiles.padding == 4);
    CHECK(tiles.cellSize == 72);
    CHECK(tiles.tileWidth == 80);
    CHECK(tiles.tileHeight == 96);
    CHECK(tiles.cellHeight == 83);
    CHECK(tiles.gap == 8);
}

TEST(ManagerTilesGrowWithTheDisplayScale) {
    const ManagerTiles tiles = ComputeManagerTiles(5, 144, 24);
    CHECK(tiles.thumbSide == 384);
    CHECK(tiles.padding == 6);
    CHECK(tiles.cellSize == 396);
    CHECK(tiles.gap == 12);
}

TEST(ManagerThumbSizeIsClampedToTheChoices) {
    CHECK(ComputeManagerTiles(-1, 96, 16).thumbSide == kManagerThumbSizes.front());
    CHECK(ComputeManagerTiles(99, 96, 16).thumbSide == kManagerThumbSizes.back());
}

TEST(ListItemIsExactlyOneTileAndOneGapTall) {
    // The list view adds its frame, the gap before the label and the label to the image.
    for (const int dpi : {96, 120, 144, 168, 192, 288}) {
        for (int index = 0; index < static_cast<int>(kManagerThumbSizes.size()); ++index) {
            for (const int lineHeight : {13, 16, 20, 31}) {
                const ManagerTiles tiles = ComputeManagerTiles(index, dpi, lineHeight);
                CHECK(tiles.cellHeight + kListIconFrame + kListLabelGap + lineHeight ==
                      tiles.tileHeight + tiles.gap);
                CHECK(tiles.cellHeight >= tiles.cellSize);
            }
        }
    }
}

TEST(SignOfAPictureIsInTheMiddleOfItsCellAtEverySize) {
    // Three tenths of a thumbnail of 96 pixels.
    CHECK((ComputeManagerTiles(3, 96, 16).sign == PixelRect{38, 41, 28, 22}));
    for (const int dpi : {96, 120, 144, 168, 192, 288}) {
        int width = 0;
        for (int index = 0; index < static_cast<int>(kManagerThumbSizes.size()); ++index) {
            const ManagerTiles tiles = ComputeManagerTiles(index, dpi, 16);
            const PixelRect& sign = tiles.sign;
            CHECK(sign.x * 2 + sign.width == tiles.cellSize);
            CHECK(sign.y * 2 + sign.height == tiles.cellSize);
            CHECK(sign.width > sign.height);
            // Large enough to be made out, with room around it in the smallest thumbnail.
            CHECK(sign.width >= 16 * dpi / 96);
            CHECK(sign.width <= tiles.thumbSide * 2 / 3);
            CHECK(sign.width >= width);
            width = sign.width;
        }
        CHECK(width <= 56 * dpi / 96 + 1);
    }
}

TEST(TileIsCenteredInTheItem) {
    const ManagerTiles tiles = ComputeManagerTiles(2, 96, 16);
    const ManagerTileLayout layout = LayoutManagerTile(tiles, {100, 50, 190, 133}, 200);
    CHECK((layout.tile == ScreenRect{105, 54, 185, 150}));
    CHECK((layout.cell == ScreenPoint{109, 56}));
    CHECK((layout.label == ScreenRect{105, 128, 185, 144}));
    CHECK((layout.listCell == ScreenRect{109, 52, 181, 124}));
}

TEST(TileStaysInsideTheItemBounds) {
    const ManagerTiles tiles = ComputeManagerTiles(2, 96, 16);
    CHECK(LayoutManagerTile(tiles, {100, 50, 190, 133}, 140).tile.bottom == 140);
}

TEST(CellOfTheListIsOverTheCellOfTheTileAndClearOfTheLabel) {
    // The list puts the image at the top of the item, in the middle of the icon
    // rectangle, and the label at the bottom, one line of text high.
    for (const int dpi : {96, 120, 144, 168, 192, 288}) {
        for (int index = 0; index < static_cast<int>(kManagerThumbSizes.size()); ++index) {
            for (const int lineHeight : {13, 16, 20, 31}) {
                const ManagerTiles tiles = ComputeManagerTiles(index, dpi, lineHeight);
                for (const int iconWidth : {tiles.tileWidth, tiles.tileWidth + tiles.gap + 1}) {
                    const ScreenRect icon{100, 50, 100 + iconWidth,
                                          50 + tiles.cellHeight + kListIconFrame};
                    const int itemBottom = 50 + tiles.tileHeight + tiles.gap;
                    const ManagerTileLayout layout = LayoutManagerTile(tiles, icon, itemBottom);
                    const ScreenRect& cell = layout.listCell;
                    CHECK(cell.width() == tiles.cellSize && cell.height() == tiles.cellSize);
                    CHECK(cell.left == icon.left + (iconWidth - tiles.cellSize) / 2);
                    CHECK(cell.left == layout.cell.x);
                    CHECK(cell.top == icon.top + 2 && cell.top < layout.cell.y);
                    // All the rows of the image are over the label, and so is the cell.
                    CHECK(cell.bottom <= icon.bottom - 2);
                    CHECK(icon.bottom < itemBottom - lineHeight);
                }
            }
        }
    }
}

TEST(ThumbnailShrinksToFitItsCell) {
    CHECK((FitThumbnail(200, 100, 72, 4) == PixelRect{4, 20, 64, 32}));
    CHECK((FitThumbnail(100, 200, 72, 4) == PixelRect{20, 4, 32, 64}));
}

TEST(SmallThumbnailIsNotEnlarged) {
    CHECK((FitThumbnail(20, 10, 72, 4) == PixelRect{26, 31, 20, 10}));
}

TEST(ThinThumbnailKeepsAPixel) {
    CHECK((FitThumbnail(1000, 1, 72, 4) == PixelRect{4, 35, 64, 1}));
    CHECK((FitThumbnail(0, 10, 72, 4) == PixelRect{}));
}

TEST(DragScrollsNearTheEdgesOfTheList) {
    const ScreenRect client{0, 0, 300, 400};
    CHECK(DragScrollDirection(client, {150, 0}, 30) == -1);
    CHECK(DragScrollDirection(client, {150, 30}, 30) == -1);
    CHECK(DragScrollDirection(client, {150, 31}, 30) == 0);
    CHECK(DragScrollDirection(client, {150, 370}, 30) == 1);
    CHECK(DragScrollDirection(client, {150, 400}, 30) == 1);
    CHECK(DragScrollDirection(client, {150, 401}, 30) == 0);
    CHECK(DragScrollDirection(client, {150, -1}, 30) == 0);
}

TEST(DragDoesNotScrollBesideTheList) {
    const ScreenRect client{0, 0, 300, 400};
    CHECK(DragScrollDirection(client, {-1, 10}, 30) == 0);
    CHECK(DragScrollDirection(client, {300, 10}, 30) == 0);
}
