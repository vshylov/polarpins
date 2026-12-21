// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/manager_tiles.hpp"

#include <algorithm>
#include <cmath>

#include "core/scaling.hpp"

namespace polarpins::core {
namespace {

// Logical pixels.
constexpr int kTileGap = 8;
constexpr int kTileSide = 4;
constexpr int kTileTop = 2;
constexpr int kTileBottom = 6;  // under the caption

// The sign of a picture that is not there yet: so wide for a thumbnail of this width, but no
// smaller than what can be made out, and no larger than what stays quiet.
constexpr int kSignPercent = 30;
constexpr int kMinSignWidth = 16;
constexpr int kMaxSignWidth = 56;

PixelRect PlaceSign(int thumbSide, int cell, int minWidth, int maxWidth) {
    // As many pixels on the one side as on the other.
    const auto centered = [cell](int size) { return size + (cell - size) % 2; };
    const int width = std::clamp(thumbSide * kSignPercent / 100, minWidth, maxWidth);
    PixelRect sign;
    sign.width = centered(width);
    sign.height = centered(width * 7 / 9);
    sign.x = (cell - sign.width) / 2;
    sign.y = (cell - sign.height) / 2;
    return sign;
}

}  // namespace

ManagerTiles ComputeManagerTiles(int thumbSizeIndex, int dpi, int lineHeight) {
    const auto px = [dpi](int logical) { return ScaleForDpi(logical, dpi); };
    const int index =
        std::clamp(thumbSizeIndex, 0, static_cast<int>(kManagerThumbSizes.size()) - 1);
    ManagerTiles tiles;
    tiles.thumbSide = px(kManagerThumbSizes[static_cast<size_t>(index)]);
    tiles.padding = px(kManagerThumbPadding);
    tiles.cellSize = tiles.thumbSide + tiles.padding * 2;
    tiles.side = px(kTileSide);
    tiles.top = px(kTileTop);
    tiles.gap = px(kTileGap);
    tiles.lineHeight = lineHeight;
    tiles.tileWidth = tiles.cellSize + tiles.side * 2;
    tiles.tileHeight = tiles.top + tiles.cellSize + lineHeight + px(kTileBottom);
    // The list makes an item as tall as its image plus a label. The image gets
    // the rows that make the item exactly one tile and one gap tall, so that
    // the tile never leaves the rectangle the list repaints.
    tiles.cellHeight =
        tiles.gap + tiles.top + tiles.cellSize + px(kTileBottom) - kListIconFrame - kListLabelGap;
    tiles.sign = PlaceSign(tiles.thumbSide, tiles.cellSize, px(kMinSignWidth), px(kMaxSignWidth));
    return tiles;
}

ManagerTileLayout LayoutManagerTile(const ManagerTiles& tiles, const ScreenRect& icon,
                                    int boundsBottom) {
    ManagerTileLayout layout;
    layout.tile.left = icon.left + (icon.width() - tiles.tileWidth) / 2;
    layout.tile.right = layout.tile.left + tiles.tileWidth;
    layout.tile.top = icon.top + tiles.gap / 2;
    layout.tile.bottom = std::min(layout.tile.top + tiles.tileHeight, boundsBottom);
    layout.cell = {layout.tile.left + tiles.side, layout.tile.top + tiles.top};
    // Inside the cell the thumbnail has its own padding, which keeps the text apart.
    const int labelTop = layout.cell.y + tiles.cellSize;
    layout.label = {layout.tile.left, labelTop, layout.tile.right, labelTop + tiles.lineHeight};
    // The list centers the image in the icon rectangle, under half of its frame.
    const int listTop = icon.top + kListIconFrame / 2;
    layout.listCell = {layout.cell.x, listTop, layout.cell.x + tiles.cellSize,
                       listTop + tiles.cellSize};
    return layout;
}

PixelRect FitThumbnail(int width, int height, int cell, int padding) {
    if (width <= 0 || height <= 0) {
        return {};
    }
    const float inner = static_cast<float>(cell - padding * 2);
    const float fit =
        std::min({inner / static_cast<float>(width), inner / static_cast<float>(height), 1.0f});
    const auto scale = [fit](int side) {
        return std::max(1, static_cast<int>(std::round(static_cast<float>(side) * fit)));
    };
    PixelRect rect;
    rect.width = scale(width);
    rect.height = scale(height);
    rect.x = (cell - rect.width) / 2;
    rect.y = (cell - rect.height) / 2;
    return rect;
}

int DragScrollDirection(const ScreenRect& client, ScreenPoint pointer, int area) {
    if (pointer.x < client.left || pointer.x >= client.right) {
        return 0;
    }
    if (pointer.y >= client.top && pointer.y <= client.top + area) {
        return -1;
    }
    if (pointer.y <= client.bottom && pointer.y >= client.bottom - area) {
        return 1;
    }
    return 0;
}

}  // namespace polarpins::core
