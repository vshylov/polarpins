// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <d2d1.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <string_view>

#include "core/pixel_buffer.hpp"

namespace polarpins::render {

// Draws SVG drawings into pixels with Direct2D, which has read them itself since Windows 10
// 1703: shapes, paths, gradients and clip paths, and no text, filters, masks or style sheets.
// What it does not know, it leaves out. Create one per thread, after COM has been initialized
// on that thread.
class SvgPainter {
public:
    SvgPainter();

    bool ok() const { return wic_ != nullptr && direct2d_ != nullptr; }

    // The drawing in width x height premultiplied pixels, clear where it paints nothing. A
    // drawing whose root has a viewBox and no size of its own fills them. Empty if Direct2D
    // cannot read the drawing, and for a size that is not above zero.
    core::PixelBuffer Draw(std::string_view svg, int width, int height) const;

private:
    Microsoft::WRL::ComPtr<IWICImagingFactory> wic_;
    Microsoft::WRL::ComPtr<ID2D1Factory> direct2d_;
};

}  // namespace polarpins::render
