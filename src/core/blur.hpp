// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/pixel_buffer.hpp"

namespace polarpins::core {

// Blurs the image where it is, about as the Gaussian blur of SVG does. Three
// times, every pixel becomes the average of the pixels up to `radius` away in
// its row, and then in its column: that is close to a Gaussian blur whose
// standard deviation is the radius plus a half. The pixels at an edge count for
// what would lie beyond it, so the image does not fade towards its edges.
// A radius below 1 changes nothing.
void BlurPixels(PixelBuffer& image, int radius);

}  // namespace polarpins::core
