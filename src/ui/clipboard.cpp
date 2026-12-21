// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/clipboard.hpp"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <optional>

namespace polarpins::ui {
namespace {

class ClipboardLock {
public:
    explicit ClipboardLock(HWND owner) : open_(OpenClipboard(owner) != FALSE) {}
    ~ClipboardLock() {
        if (open_) {
            CloseClipboard();
        }
    }
    ClipboardLock(const ClipboardLock&) = delete;
    ClipboardLock& operator=(const ClipboardLock&) = delete;

    explicit operator bool() const { return open_; }

private:
    bool open_;
};

}  // namespace

std::vector<std::wstring> ReadPictureFiles(HDROP drop) {
    std::vector<std::wstring> files;
    const UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    for (UINT i = 0; i < count; ++i) {
        const UINT length = DragQueryFileW(drop, i, nullptr, 0);
        std::wstring path(length, L'\0');
        DragQueryFileW(drop, i, path.data(), length + 1);
        if (core::IsSupportedPictureName(path)) {
            files.push_back(std::move(path));
        }
    }
    return files;
}

bool ClipboardHasBitmap() {
    return IsClipboardFormatAvailable(CF_DIB) != FALSE;
}

bool ClipboardHasPictures(HWND owner) {
    return ClipboardHasBitmap() ||
           (IsClipboardFormatAvailable(CF_HDROP) && !ReadClipboardFiles(owner).empty());
}

std::vector<std::wstring> ReadClipboardFiles(HWND owner) {
    const ClipboardLock lock(owner);
    if (!lock) {
        return {};
    }
    const auto drop = static_cast<HDROP>(GetClipboardData(CF_HDROP));
    return drop ? ReadPictureFiles(drop) : std::vector<std::wstring>{};
}

core::PixelBuffer ReadClipboardBitmap(HWND owner) {
    const ClipboardLock lock(owner);
    if (!lock) {
        return {};
    }
    return BitmapPixels(static_cast<HBITMAP>(GetClipboardData(CF_BITMAP)));
}

core::PixelBuffer BitmapPixels(HBITMAP bitmap) noexcept {
    core::PixelBuffer image;
    BITMAP info{};
    if (!bitmap || !GetObjectW(bitmap, sizeof(info), &info) || info.bmWidth <= 0 ||
        info.bmHeight <= 0) {
        return image;
    }

    BITMAPINFO format{};
    format.bmiHeader.biSize = sizeof(format.bmiHeader);
    format.bmiHeader.biWidth = info.bmWidth;
    format.bmiHeader.biHeight = -info.bmHeight;
    format.bmiHeader.biPlanes = 1;
    format.bmiHeader.biBitCount = 32;
    format.bmiHeader.biCompression = BI_RGB;

    image.width = info.bmWidth;
    image.height = info.bmHeight;
    // Another program has made the bitmap, of any size. This runs on the thread of the windows,
    // where an exception ends the program, so a picture too large for the memory of the
    // computer, or for a vector, is one that cannot be pasted.
    try {
        image.pixels.resize(static_cast<size_t>(info.bmWidth) * info.bmHeight);
    } catch (const std::exception&) {
        return {};
    }

    const HDC screen = GetDC(nullptr);
    const int rows = GetDIBits(screen, bitmap, 0, static_cast<UINT>(info.bmHeight),
                               image.pixels.data(), &format, DIB_RGB_COLORS);
    ReleaseDC(nullptr, screen);
    if (rows != info.bmHeight) {
        return {};
    }
    for (std::uint32_t& pixel : image.pixels) {
        pixel |= 0xFF000000u;
    }
    return image;
}

bool WriteClipboardBitmap(HWND owner, const core::PixelBuffer& image) {
    // The header of a bitmap has 32 bits for the number of its bytes.
    const std::optional<std::uint32_t> size =
        core::BytesOfRows(image.pixels.size(), sizeof(std::uint32_t));
    if (image.empty() || !size.has_value()) {
        return false;
    }
    const size_t pixelBytes = *size;
    const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + pixelBytes);
    if (!memory) {
        return false;
    }
    auto* header = static_cast<BITMAPINFOHEADER*>(GlobalLock(memory));
    if (!header) {
        GlobalFree(memory);
        return false;
    }
    *header = {};
    header->biSize = sizeof(BITMAPINFOHEADER);
    header->biWidth = image.width;
    header->biHeight = image.height;  // bottom-up, which every program can read
    header->biPlanes = 1;
    header->biBitCount = 32;
    header->biCompression = BI_RGB;
    header->biSizeImage = static_cast<DWORD>(pixelBytes);
    auto* target = reinterpret_cast<std::uint32_t*>(header + 1);
    for (int y = 0; y < image.height; ++y) {
        const std::uint32_t* row =
            image.pixels.data() + static_cast<size_t>(image.height - 1 - y) * image.width;
        for (int x = 0; x < image.width; ++x) {
            // Transparent areas become white, like in saved thumbnails.
            const std::uint32_t pixel = row[x];
            const std::uint32_t inverse = 255 - (pixel >> 24);
            const std::uint32_t blue = std::min<std::uint32_t>((pixel & 0xFF) + inverse, 255);
            const std::uint32_t green =
                std::min<std::uint32_t>(((pixel >> 8) & 0xFF) + inverse, 255);
            const std::uint32_t red =
                std::min<std::uint32_t>(((pixel >> 16) & 0xFF) + inverse, 255);
            target[static_cast<size_t>(y) * image.width + x] =
                0xFF000000u | (red << 16) | (green << 8) | blue;
        }
    }
    GlobalUnlock(memory);

    const ClipboardLock lock(owner);
    if (!lock || !EmptyClipboard() || !SetClipboardData(CF_DIB, memory)) {
        GlobalFree(memory);
        return false;
    }
    return true;  // the clipboard owns the memory now
}

}  // namespace polarpins::ui
