// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/color.hpp"
#include "core/pixel_buffer.hpp"

namespace polarpins::core {

// The sizes in pixels that a toolbar icon has a frame of (resources/icons/toolbar), from the
// smallest to the largest: those of an icon of 16 logical pixels at the display scales that
// Windows offers from 100% to 400%. tools/draw_toolbar_icons.py has the same list.
inline constexpr int kIconFrames[] = {16, 20, 24, 28, 32, 36, 40, 48, 56, 64};

// The frame that an icon of `size` pixels is made from: the frame of that size, or else the
// next larger one, which only has to shrink, or the largest one for a size above them all.
int IconFrameFor(int size);

// Resamples a picture of premultiplied pixels to width x height. Shrinking
// averages the area each new pixel covers, so pixel art keeps its look
// without blur. Growing first repeats every pixel a whole number of times and
// then shrinks, so the pixels stay square.
PixelBuffer ResampleIcon(const PixelBuffer& source, int width, int height);

// Leaves only the shape of a picture: every pixel keeps its opacity and takes
// the given color. The alpha of the color itself does not matter.
PixelBuffer MakeSilhouette(PixelBuffer image, Color color);

// A picture in one color that still shows what is in it, for a dark ground: every pixel takes
// the given color, and is the clearer the darker it was. The lightest color of the picture
// keeps all its opacity, and black three tenths of it. A silhouette makes one blot of an icon
// that is filled all over, as a sheet of paper or a clipboard is. The alpha of the color itself
// does not matter.
PixelBuffer MakeShade(PixelBuffer image, Color color);

// The picture with the colors it had before they were multiplied by their opacity. An image
// list of Windows wants such pixels and multiplies them itself: given premultiplied ones, it
// darkens every pixel that is neither clear nor opaque a second time.
PixelBuffer StraightAlpha(PixelBuffer image);

}  // namespace polarpins::core
