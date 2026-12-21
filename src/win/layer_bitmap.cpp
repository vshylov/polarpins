// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/layer_bitmap.hpp"

#include <cstring>

namespace polarpins::win {

LayerBitmap::~LayerBitmap() {
    Release();
    if (dc_) {
        DeleteDC(dc_);
    }
}

void LayerBitmap::Release() {
    if (bitmap_) {
        SelectObject(dc_, previous_);
        DeleteObject(bitmap_);
        bitmap_ = nullptr;
        previous_ = nullptr;
        bits_ = nullptr;
    }
    width_ = 0;
    height_ = 0;
}

bool LayerBitmap::Resize(int width, int height) {
    if (bitmap_ && width == width_ && height == height_) {
        return true;
    }
    if (width <= 0 || height <= 0) {
        return false;
    }
    if (!dc_) {
        dc_ = CreateCompatibleDC(nullptr);
        if (!dc_) {
            return false;
        }
    }
    Release();

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    bitmap_ = CreateDIBSection(dc_, &info, DIB_RGB_COLORS, &bits_, nullptr, 0);
    if (!bitmap_) {
        bits_ = nullptr;
        return false;
    }
    previous_ = SelectObject(dc_, bitmap_);
    width_ = width;
    height_ = height;
    return true;
}

void LayerBitmap::Clear() {
    if (bits_) {
        std::memset(bits_, 0, static_cast<size_t>(width_) * static_cast<size_t>(height_) * 4);
    }
}

}  // namespace polarpins::win
