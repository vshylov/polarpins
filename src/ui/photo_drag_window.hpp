// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include "core/manager_tiles.hpp"
#include "core/pixel_buffer.hpp"
#include "win/handles.hpp"
#include "win/layer_bitmap.hpp"
#include "win/window.hpp"

namespace polarpins::ui {

// Draws a thumbnail with rounded corners and a hairline, centered on the
// square at the top of a transparent cell for the Photo Manager image list.
win::UniqueBitmap ComposeThumbnailCell(core::PixelBuffer pixels, int cell, int cellHeight,
                                       int padding, int radius, int hairline);

// How strongly the place of a thumbnail is filled and the sign on it is drawn.
struct PlaceholderLook {
    COLORREF ink = 0;
    BYTE fill = 0;
    BYTE sign = 0;
};

// The cell of a photo whose thumbnail is not there yet: its place, with the sign of a picture.
win::UniqueBitmap ComposePlaceholderCell(const core::ManagerTiles& tiles, int radius,
                                         const PlaceholderLook& look);

// A small stack of cards that follows the cursor while photos are dragged
// out of the Photo Manager.
class PhotoDragWindow final : public win::Window {
public:
    bool Open(HIMAGELIST images, int image, int count, UINT dpi);
    void Update(POINT cursor, bool allowed);
    // What the window shows. UpdateLayeredWindow has it, and nothing reads it
    // back from the window itself.
    const win::LayerBitmap& picture() const { return layer_; }

private:
    void Paint(int side, int card, int step, bool allowed);
    void DrawCell(int offset, int side);

    win::LayerBitmap layer_;
    HIMAGELIST images_ = nullptr;
    int image_ = -1;
    int layers_ = 1;
    UINT dpi_ = USER_DEFAULT_SCREEN_DPI;
    bool painted_ = false;
    bool allowed_ = false;
};

}  // namespace polarpins::ui
