// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/color.hpp"
#include "core/pixel_buffer.hpp"

namespace polarpins::core {

// The grids of pixels that a toolbar icon is drawn for, each in a drawing of its own
// (resources/icons/toolbar), from the smallest to the largest.
inline constexpr int kIconGrids[] = {16, 20, 24};

// The grid whose drawing shows best at `size` pixels. A grid that goes into the size a whole
// number of times keeps its edges on whole pixels, and of two such grids the larger one has
// more detail. A size that none goes into gets the largest grid that is not above it, and one
// below them all the smallest.
int IconGridFor(int size);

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
