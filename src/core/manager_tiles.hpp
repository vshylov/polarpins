// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <array>

#include "core/pixel_buffer.hpp"
#include "core/window_placement.hpp"

namespace polarpins::core {

// The thumbnail sizes the Photo Manager offers, in logical pixels.
inline constexpr std::array<int, 6> kManagerThumbSizes{32, 48, 64, 96, 128, 256};
// Between a thumbnail and the edges of its cell, in logical pixels.
inline constexpr int kManagerThumbPadding = 4;

// How the list view lays out an item of an icon view, in pixels whatever the
// DPI: what it adds to the height of the image and the gap before the label.
// The label is one line of text high.
inline constexpr int kListIconFrame = 4;
inline constexpr int kListLabelGap = 1;

// The sizes of an item in the Photo Manager, in physical pixels. A tile marks
// an item: a square cell with the thumbnail, and a line of caption under it.
struct ManagerTiles {
    int thumbSide = 0;   // the longer side of a thumbnail
    int padding = 0;     // between the thumbnail and the edges of its cell
    int cellSize = 0;    // the side of the cell
    int cellHeight = 0;  // the height of an item's image in the list
    int side = 0;        // between the cell and the side edges of the tile
    int top = 0;         // between the tile's top edge and the cell
    int tileWidth = 0;
    int tileHeight = 0;
    int gap = 0;         // between tiles; half of it lies on each side of a tile
    int lineHeight = 0;  // of a caption
    // The sign of a picture in the middle of the cell, until the thumbnail is there.
    PixelRect sign;
};

// The thumbnail size index is clamped to the sizes on offer.
ManagerTiles ComputeManagerTiles(int thumbSizeIndex, int dpi, int lineHeight);

struct ManagerTileLayout {
    ScreenRect tile;
    ScreenPoint cell;  // the top-left corner of the cell
    ScreenRect label;
    // Where a list that draws its own items has the cell: at the top of the
    // item, higher than the tile has it. Its caption is at the bottom of the
    // item, lower than the one of the tile.
    ScreenRect listCell;
};

// The tile in the middle of an item's icon rectangle, half a gap below its
// top. It never reaches below the item's bounds.
ManagerTileLayout LayoutManagerTile(const ManagerTiles& tiles, const ScreenRect& icon,
                                    int boundsBottom);

// Where a picture of the given size goes in a square cell: scaled down to fit
// inside the padding, never up, at least a pixel each way, and centered.
PixelRect FitThumbnail(int width, int height, int cell, int padding);

// While photos are dragged, the list scrolls up (-1) or down (1) when the
// pointer is within the area of its top or bottom edge, and only then (0).
int DragScrollDirection(const ScreenRect& client, ScreenPoint pointer, int area);

}  // namespace polarpins::core
