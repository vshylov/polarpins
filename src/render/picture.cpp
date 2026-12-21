// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/picture.hpp"

namespace gp = Gdiplus;

namespace polarpins::render {

Picture::Picture(core::PixelBuffer pixels, int fullWidth, int fullHeight)
    : fullWidth_(fullWidth), fullHeight_(fullHeight) {
    SetPixels(std::move(pixels));
}

bool Picture::NeedsPixelsFor(int side) const {
    if (!hasPixels()) {
        return true;
    }
    const int current = std::max(pixels_.width, pixels_.height);
    return current < side && current < std::max(fullWidth_, fullHeight_);
}

void Picture::SetPixels(core::PixelBuffer pixels) {
    bitmap_.reset();
    pixels_ = std::move(pixels);
    if (!pixels_.empty()) {
        bitmap_ = std::make_unique<gp::Bitmap>(pixels_.width, pixels_.height, pixels_.width * 4,
                                               PixelFormat32bppPARGB,
                                               reinterpret_cast<BYTE*>(pixels_.pixels.data()));
    }
}

void Picture::ReleasePixels() {
    bitmap_.reset();
    pixels_ = {};
}

}  // namespace polarpins::render
