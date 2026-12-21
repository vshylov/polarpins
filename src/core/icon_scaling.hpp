// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/color.hpp"
#include "core/pixel_buffer.hpp"

namespace polarpins::core {

// Resamples a picture of premultiplied pixels to width x height. Shrinking
// averages the area each new pixel covers, so pixel art keeps its look
// without blur. Growing first repeats every pixel a whole number of times and
// then shrinks, so the pixels stay square.
PixelBuffer ResampleIcon(const PixelBuffer& source, int width, int height);

// Leaves only the shape of a picture: every pixel keeps its opacity and takes
// the given color. The alpha of the color itself does not matter.
PixelBuffer MakeSilhouette(PixelBuffer image, Color color);

}  // namespace polarpins::core
