// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <cstdint>

#include "test_framework.hpp"
#include "win/layer_bitmap.hpp"

using namespace polarpins;

TEST(LayerHasTopDownPixels) {
    win::LayerBitmap layer;
    CHECK(layer.dc() == nullptr && layer.bits() == nullptr);
    CHECK(layer.Resize(30, 20));
    CHECK(layer.width() == 30 && layer.height() == 20);
    CHECK(layer.dc() != nullptr && layer.bits() != nullptr);

    // GDI drawing lands in the same memory, row 0 at the top.
    CHECK(SetPixelV(layer.dc(), 2, 1, RGB(255, 0, 0)));
    GdiFlush();
    const auto* pixels = static_cast<const std::uint32_t*>(layer.bits());
    CHECK((pixels[1 * 30 + 2] & 0x00FFFFFF) == 0x00FF0000);
}

TEST(LayerIsClearedToTransparent) {
    win::LayerBitmap layer;
    CHECK(layer.Resize(4, 4));
    auto* pixels = static_cast<std::uint32_t*>(layer.bits());
    for (int i = 0; i < 16; ++i) {
        pixels[i] = 0xFFFFFFFF;
    }
    layer.Clear();
    for (int i = 0; i < 16; ++i) {
        CHECK(pixels[i] == 0);
    }
}

TEST(LayerKeepsItsMemoryForTheSameSize) {
    win::LayerBitmap layer;
    CHECK(layer.Resize(8, 8));
    void* bits = layer.bits();
    const HDC dc = layer.dc();
    CHECK(layer.Resize(8, 8));
    CHECK(layer.bits() == bits);
    CHECK(layer.Resize(16, 4));
    CHECK(layer.width() == 16 && layer.height() == 4);
    CHECK(layer.dc() == dc);
}

TEST(LayerRefusesAnEmptySize) {
    win::LayerBitmap layer;
    CHECK(!layer.Resize(0, 10));
    CHECK(!layer.Resize(10, -1));
    CHECK(layer.bits() == nullptr);
    CHECK(layer.Resize(2, 2));
    // A failed resize keeps the old pixels.
    CHECK(!layer.Resize(0, 0));
    CHECK(layer.bits() != nullptr && layer.width() == 2);
}

TEST(LayerRefusesAnImpossibleSize) {
    win::LayerBitmap layer;
    CHECK(!layer.Resize(65536, 65536));  // 16 GB
    CHECK(layer.bits() == nullptr && layer.width() == 0);
    CHECK(layer.Resize(2, 2));
}

TEST(ReleasedLayerHasNoPixels) {
    win::LayerBitmap layer;
    CHECK(layer.Resize(5, 5));
    layer.Release();
    CHECK(layer.bits() == nullptr && layer.width() == 0 && layer.height() == 0);
    layer.Clear();  // harmless without pixels
    layer.Release();
    CHECK(layer.Resize(3, 3));
    CHECK(layer.bits() != nullptr);
}
