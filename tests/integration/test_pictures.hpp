// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

#include "core/pixel_buffer.hpp"

namespace polarpins::test {

// Premultiplied BGRA, as in core::PixelBuffer.
inline constexpr std::uint32_t kRed = 0xFFFF0000;
inline constexpr std::uint32_t kGreen = 0xFF00FF00;
inline constexpr std::uint32_t kBlue = 0xFF0000FF;
inline constexpr std::uint32_t kWhite = 0xFFFFFFFF;
inline constexpr std::uint32_t kBlack = 0xFF000000;
inline constexpr std::uint32_t kClear = 0;

inline core::PixelBuffer SolidPicture(int width, int height, std::uint32_t color) {
    return {width, height,
            std::vector<std::uint32_t>(static_cast<size_t>(width) * static_cast<size_t>(height),
                                       color)};
}

// The left half in one color and the right half in another.
inline core::PixelBuffer SplitPicture(int width, int height, std::uint32_t left,
                                      std::uint32_t right) {
    core::PixelBuffer image = SolidPicture(width, height, left);
    for (int y = 0; y < height; ++y) {
        for (int x = width / 2; x < width; ++x) {
            image.pixels[static_cast<size_t>(y) * width + x] = right;
        }
    }
    return image;
}

inline std::uint32_t PixelAt(const core::PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

// 0 is blue, 1 green, 2 red and 3 alpha.
inline int Channel(std::uint32_t pixel, int index) {
    return static_cast<int>((pixel >> (index * 8)) & 0xFF);
}

// Every channel is within the tolerance, for lossy formats and smoothing.
inline bool CloseTo(std::uint32_t actual, std::uint32_t expected, int tolerance) {
    for (int i = 0; i < 4; ++i) {
        if (std::abs(Channel(actual, i) - Channel(expected, i)) > tolerance) {
            return false;
        }
    }
    return true;
}

inline bool AllCloseTo(const core::PixelBuffer& image, std::uint32_t expected, int tolerance) {
    for (const std::uint32_t pixel : image.pixels) {
        if (!CloseTo(pixel, expected, tolerance)) {
            return false;
        }
    }
    return !image.empty();
}

inline std::string ReadBytes(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

inline void WriteBytes(const std::filesystem::path& path, std::string_view bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

}  // namespace polarpins::test
