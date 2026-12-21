// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <exception>

#include "refused_memory.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/clipboard.hpp"

using namespace polarpins;

// The clipboard itself belongs to the person at the computer, and no test touches it. These
// give the code a bitmap of their own, as the clipboard would.

namespace {

// A bitmap of one color, with nothing in the byte that a picture has its opacity in.
class Bitmap {
public:
    Bitmap(int width, int height, std::uint32_t color) {
        BITMAPINFO format{};
        format.bmiHeader.biSize = sizeof(format.bmiHeader);
        format.bmiHeader.biWidth = width;
        format.bmiHeader.biHeight = -height;
        format.bmiHeader.biPlanes = 1;
        format.bmiHeader.biBitCount = 32;
        format.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        bitmap_ = CreateDIBSection(nullptr, &format, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bitmap_) {
            auto* const pixels = static_cast<std::uint32_t*>(bits);
            for (std::size_t i = 0; i < static_cast<std::size_t>(width) * height; ++i) {
                pixels[i] = color & 0x00FFFFFF;
            }
        }
    }
    ~Bitmap() { DeleteObject(bitmap_); }
    Bitmap(const Bitmap&) = delete;
    Bitmap& operator=(const Bitmap&) = delete;

    HBITMAP get() const { return bitmap_; }

private:
    HBITMAP bitmap_ = nullptr;
};

}  // namespace

TEST(BitmapGivesItsPixelsOpaque) {
    const Bitmap bitmap(3, 2, test::kBlue);
    REQUIRE(bitmap.get() != nullptr);
    const core::PixelBuffer pixels = ui::BitmapPixels(bitmap.get());
    CHECK(pixels.width == 3 && pixels.height == 2);
    CHECK(pixels.pixels == test::SolidPicture(3, 2, test::kBlue).pixels);
    CHECK(ui::BitmapPixels(nullptr).empty());
}

// A program can put a bitmap of any size on the clipboard. The memory for its pixels is asked
// for on the thread of the windows, where the refusal ended the program.
TEST(BitmapTooLargeForTheMemoryGivesNothing) {
    const Bitmap bitmap(800, 600, test::kBlue);
    REQUIRE(bitmap.get() != nullptr);
    {
        const test::RefusedMemory memory(1024 * 1024, 0);
        core::PixelBuffer pixels;
        bool thrown = false;
        try {
            pixels = ui::BitmapPixels(bitmap.get());
        } catch (const std::exception&) {
            thrown = true;
        }
        CHECK(!thrown);
        CHECK(pixels.empty() && pixels.width == 0 && pixels.height == 0);
        CHECK_EQ(memory.refused(), std::size_t{1});
    }
    CHECK(ui::BitmapPixels(bitmap.get()).width == 800);
}
