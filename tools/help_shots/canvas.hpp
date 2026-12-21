// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <cstdint>

#include "core/pixel_buffer.hpp"
#include "win/layer_bitmap.hpp"

namespace polarpins::shots {

// The pictures are premultiplied BGRA, as everywhere in the program.

core::PixelBuffer Blank(int width, int height, std::uint32_t color = 0);

// A copy of what has been drawn into the layer.
core::PixelBuffer CopyOf(const win::LayerBitmap& layer);

// GDI leaves the fourth byte of what it draws alone, so it means nothing there.
core::PixelBuffer Opaque(core::PixelBuffer image);

core::PixelBuffer CutOut(const core::PixelBuffer& image, const RECT& part);

void DrawOver(core::PixelBuffer& target, const core::PixelBuffer& source, int left, int top);

// Cuts off the edges with nothing on them. Then adds back just enough for the
// size to be a whole number of logical pixels too: the help shows a picture at
// that size, and at the display scale it was made at, pixel for pixel.
core::PixelBuffer Finished(const core::PixelBuffer& image, UINT dpi);

// How a window or a menu stands out from what is behind it.
struct Outline {
    int width = 1;  // pixels
    float opacity = 0;
};

// Rounds the corners of a window or a menu and puts an outline and a soft
// shadow around it. DWM does this when it puts a window on the screen, so a
// captured window has none of it. The result is larger by ShadowMargin on
// every side.
core::PixelBuffer WithShadow(core::PixelBuffer window, float scale, const Outline& outline);
int ShadowMargin(float scale);

// Draws the arrow of Windows with its tip at the point, whatever pointers the
// user has chosen.
void DrawPointer(core::PixelBuffer& target, POINT tip, float scale);

// Draws a selection rectangle as a list does, over an opaque picture.
void DrawMarquee(core::PixelBuffer& target, const RECT& area);

}  // namespace polarpins::shots
