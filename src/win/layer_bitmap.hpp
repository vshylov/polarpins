// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::win {

// A 32-bit premultiplied top-down DIB selected into a memory DC, ready for
// UpdateLayeredWindow.
class LayerBitmap {
public:
    LayerBitmap() = default;
    ~LayerBitmap();
    LayerBitmap(const LayerBitmap&) = delete;
    LayerBitmap& operator=(const LayerBitmap&) = delete;

    bool Resize(int width, int height);
    void Clear();
    void Release();

    HDC dc() const { return dc_; }
    void* bits() const { return bits_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    void* bits_ = nullptr;
    int width_ = 0;
    int height_ = 0;
};

}  // namespace polarpins::win
