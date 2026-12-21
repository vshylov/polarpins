// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/pixel_buffer.hpp"

#include <algorithm>
#include <array>
#include <cwctype>
#include <limits>
#include <string>

namespace polarpins::core {

bool OrientationSwapsSides(int orientation) {
    return orientation >= 5 && orientation <= 8;
}

PixelBuffer ApplyExifOrientation(PixelBuffer image, int orientation) {
    if (orientation < 2 || orientation > 8 || image.empty()) {
        return image;
    }
    const int w = image.width;
    const int h = image.height;
    const bool swapped = OrientationSwapsSides(orientation);

    PixelBuffer result;
    result.width = swapped ? h : w;
    result.height = swapped ? w : h;
    result.pixels.resize(image.pixels.size());

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int targetX = x;
            int targetY = y;
            // clang-format off: a table, with an orientation of Exif in each line
            switch (orientation) {
                case 2: targetX = w - 1 - x; break;                     // mirror horizontally
                case 3: targetX = w - 1 - x; targetY = h - 1 - y; break;  // rotate 180
                case 4: targetY = h - 1 - y; break;                     // mirror vertically
                case 5: targetX = y; targetY = x; break;                // transpose
                case 6: targetX = h - 1 - y; targetY = x; break;        // rotate 90 clockwise
                case 7: targetX = h - 1 - y; targetY = w - 1 - x; break;  // transverse
                default: targetX = y; targetY = w - 1 - x; break;       // rotate 270 clockwise
            }
            // clang-format on
            result.pixels[static_cast<size_t>(targetY) * result.width + targetX] =
                image.pixels[static_cast<size_t>(y) * w + x];
        }
    }
    return result;
}

PixelRect ResolveCrop(int width, int height, const CropRatio& crop) {
    PixelRect rect;
    rect.x =
        std::clamp(static_cast<int>(static_cast<float>(width) * crop.x), 0, std::max(width - 1, 0));
    rect.y = std::clamp(static_cast<int>(static_cast<float>(height) * crop.y), 0,
                        std::max(height - 1, 0));
    const int cropWidth =
        crop.width > 0 ? static_cast<int>(static_cast<float>(width) * crop.width) : width;
    const int cropHeight =
        crop.height > 0 ? static_cast<int>(static_cast<float>(height) * crop.height) : height;
    rect.width = std::clamp(cropWidth, 1, std::max(width - rect.x, 1));
    rect.height = std::clamp(cropHeight, 1, std::max(height - rect.y, 1));
    return rect;
}

PixelBuffer CropPixels(PixelBuffer image, const CropRatio& crop) {
    if (image.empty()) {
        return image;
    }
    const PixelRect rect = ResolveCrop(image.width, image.height, crop);
    if (rect.x == 0 && rect.y == 0 && rect.width == image.width && rect.height == image.height) {
        return image;
    }
    PixelBuffer result;
    result.width = rect.width;
    result.height = rect.height;
    result.pixels.resize(static_cast<size_t>(rect.width) * rect.height);
    for (int row = 0; row < rect.height; ++row) {
        const auto source =
            image.pixels.begin() +
            static_cast<std::ptrdiff_t>(static_cast<size_t>(rect.y + row) * image.width + rect.x);
        std::copy_n(source, rect.width,
                    result.pixels.begin() +
                        static_cast<std::ptrdiff_t>(static_cast<size_t>(row) * rect.width));
    }
    return result;
}

std::optional<std::uint32_t> BytesOfRows(std::uint64_t stride, std::uint64_t rows) {
    constexpr std::uint64_t kMost = std::numeric_limits<std::uint32_t>::max();
    // Neither is more than 32 bits long, so their product is not cut short either.
    if (stride > kMost || rows > kMost || stride * rows > kMost) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(stride * rows);
}

namespace {

constexpr std::array<PictureFormat, 7> kPictureFormats{{
    {L"JPEG", L"*.jpg;*.jpeg;*.jpe;*.jfif"},
    {L"BMP", L"*.bmp;*.dib"},
    {L"PNG", L"*.png"},
    {L"GIF", L"*.gif"},
    {L"TIFF", L"*.tif;*.tiff"},
    {L"WebP", L"*.webp"},
    {L"HEIF", L"*.heic;*.heif"},
}};

}  // namespace

std::span<const PictureFormat> PictureFormats() {
    return kPictureFormats;
}

std::wstring AllPicturePatterns() {
    std::wstring all;
    for (const PictureFormat& format : kPictureFormats) {
        if (!all.empty()) {
            all += L';';
        }
        all += format.patterns;
    }
    return all;
}

bool IsSupportedPictureName(std::wstring_view fileName) {
    const size_t dot = fileName.find_last_of(L'.');
    if (dot == std::wstring_view::npos) {
        return false;
    }
    std::wstring wanted = L"*" + std::wstring(fileName.substr(dot));
    std::ranges::transform(wanted, wanted.begin(),
                           [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    for (const PictureFormat& format : kPictureFormats) {
        std::wstring_view rest = format.patterns;
        while (!rest.empty()) {
            const size_t end = std::min(rest.find(L';'), rest.size());
            if (rest.substr(0, end) == wanted) {
                return true;
            }
            rest.remove_prefix(std::min(end + 1, rest.size()));
        }
    }
    return false;
}

}  // namespace polarpins::core
