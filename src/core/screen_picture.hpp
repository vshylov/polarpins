// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>
#include <optional>

#include "core/pixel_buffer.hpp"

namespace polarpins::core {

// What a picture of a window or a menu is put together with, as the screen shows them: the
// pictures that the help has of the program are made of these. All of them take and give
// premultiplied pixels, and none fails: a part that does not lie in its picture gives nothing.

PixelBuffer BlankPicture(int width, int height, std::uint32_t color = 0);

// GDI leaves the fourth byte of what it draws alone, so it means nothing there.
PixelBuffer MadeOpaque(PixelBuffer image);

// Empty if the part does not lie in the picture, or has no pixel.
PixelBuffer CutOut(const PixelBuffer& image, const PixelRect& part);

// Draws the source over the target with its top left corner there. What lies outside the
// target is left out.
void DrawOver(PixelBuffer& target, const PixelBuffer& source, int left, int top);

// Cuts off the edges with nothing on them. Then adds back just enough for the size to be a
// whole number of logical pixels too, at this number of dots to the inch: a page shows the
// picture at that size, pixel for pixel. What is added is above and to the left, because a
// picture may end with something that the page goes on with, as the taskbar under a menu.
// Empty for a picture with nothing on it.
PixelBuffer TrimmedToLogicalPixels(const PixelBuffer& image, unsigned dpi);

// Repeats the pixels beside the edges on them: the left, the top, the right and the bottom
// edge are this many pixels thick. Windows draws the line around a window itself, so a window
// that has drawn itself has nothing of its own there. Nothing happens to a picture that is
// smaller than its edges.
struct Edges {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};
void ReplaceEdges(PixelBuffer& image, const Edges& edges);

// How a window or a menu stands out from what is behind it.
struct Outline {
    int width = 1;  // pixels
    float opacity = 0;
    // The color, as 0xRRGGBB, of a line of one pixel that the window has along its edges itself,
    // as a menu does. It is drawn on around the corners, which cut off what the window drew.
    std::optional<std::uint32_t> edge = std::nullopt;
};

// Rounds the corners of a window or a menu and puts an outline and a soft shadow around it,
// as Windows 11 does when it puts one on the screen. The result is larger by ShadowMargin on
// every side. The scale is how many pixels a logical one has.
PixelBuffer WithShadow(PixelBuffer window, float scale, const Outline& outline);
int ShadowMargin(float scale);

// Draws a selection rectangle as a list of Windows 11 does, over an opaque picture: an edge of
// one pixel at any scale, and the rest filled thinly.
void DrawMarquee(PixelBuffer& target, const PixelRect& area);

}  // namespace polarpins::core
