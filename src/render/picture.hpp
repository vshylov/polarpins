// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <memory>

#include "core/pixel_buffer.hpp"
#include "render/gdiplus.hpp"

namespace polarpins::render {

// The pixels a photo is currently drawn from, sized for its size on screen.
// They are decoded on a thread of the loader and may be dropped when idle,
// because the layered window keeps its own copy of the finished image.
class Picture {
public:
    // fullWidth and fullHeight are the size of the whole picture as shown.
    Picture(core::PixelBuffer pixels, int fullWidth, int fullHeight);

    float aspect() const {
        return static_cast<float>(fullWidth_) / static_cast<float>(fullHeight_);
    }
    bool hasPixels() const { return bitmap_ != nullptr; }
    Gdiplus::Bitmap* bitmap() const { return bitmap_.get(); }

    // True if drawing at this size would need more detail than is in memory.
    bool NeedsPixelsFor(int side) const;

    void SetPixels(core::PixelBuffer pixels);
    void ReleasePixels();

private:
    core::PixelBuffer pixels_;
    std::unique_ptr<Gdiplus::Bitmap> bitmap_;  // wraps pixels_ without copying
    int fullWidth_;
    int fullHeight_;
};

}  // namespace polarpins::render
