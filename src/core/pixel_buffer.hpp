// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/photo.hpp"

namespace polarpins::core {

// Premultiplied 32-bit BGRA pixels, top-down, without padding between rows.
struct PixelBuffer {
    int width = 0;
    int height = 0;
    std::vector<std::uint32_t> pixels;

    bool empty() const { return pixels.empty(); }
};

struct PixelRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    bool operator==(const PixelRect&) const = default;
};

// Applies an EXIF orientation value (1..8). Other values leave the image as is.
PixelBuffer ApplyExifOrientation(PixelBuffer image, int orientation);

// Width and height swap for orientations 5..8.
bool OrientationSwapsSides(int orientation);

// The crop in pixels, always inside the image and at least 1x1.
PixelRect ResolveCrop(int width, int height, const CropRatio& crop);

PixelBuffer CropPixels(PixelBuffer image, const CropRatio& crop);

// How many bytes that many rows of `stride` bytes take, if 32 bits hold the number. WIC and GDI
// are told the size of a picture's memory in 32 bits, and a larger number would be cut short.
std::optional<std::uint32_t> BytesOfRows(std::uint64_t stride, std::uint64_t rows);

// A picture format and the file name patterns of its filter in an open dialog,
// like L"*.jpg;*.jpeg".
struct PictureFormat {
    std::wstring_view name;
    std::wstring_view patterns;
};

// Every supported format, in the order of the open dialog.
std::span<const PictureFormat> PictureFormats();

// The patterns of every supported format in one filter.
std::wstring AllPicturePatterns();

// Whether the file name has an extension of a supported picture format.
bool IsSupportedPictureName(std::wstring_view fileName);

}  // namespace polarpins::core
