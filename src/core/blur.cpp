// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/blur.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace polarpins::core {
namespace {

constexpr int kChannels = 4;
constexpr int kPasses = 3;

std::uint32_t Channel(std::uint32_t pixel, int index) {
    return (pixel >> (index * 8)) & 255;
}

// One line of pixels, a row or a column: `step` is how far apart its pixels lie.
struct Line {
    const std::uint32_t* in;
    std::uint32_t* out;
    int count;
    int step;

    std::uint32_t At(int index) const {
        return in[static_cast<std::ptrdiff_t>(std::clamp(index, 0, count - 1)) * step];
    }
};

// Every pixel of the line becomes the average of those up to `radius` away. The sum moves
// along with the pixel: one pixel leaves it and one comes, however wide the blur.
void AverageLine(const Line& line, int radius) {
    std::array<std::uint32_t, kChannels> sum{};
    for (int i = -radius; i <= radius; ++i) {
        for (int channel = 0; channel < kChannels; ++channel) {
            sum[channel] += Channel(line.At(i), channel);
        }
    }
    const std::uint32_t window = static_cast<std::uint32_t>(radius) * 2 + 1;
    for (int i = 0; i < line.count; ++i) {
        std::uint32_t pixel = 0;
        for (int channel = 0; channel < kChannels; ++channel) {
            pixel |= ((sum[channel] + window / 2) / window) << (channel * 8);
        }
        line.out[static_cast<std::ptrdiff_t>(i) * line.step] = pixel;
        const std::uint32_t leaving = line.At(i - radius);
        const std::uint32_t coming = line.At(i + radius + 1);
        for (int channel = 0; channel < kChannels; ++channel) {
            sum[channel] += Channel(coming, channel);
            sum[channel] -= Channel(leaving, channel);
        }
    }
}

}  // namespace

void BlurPixels(PixelBuffer& image, int radius) {
    if (radius < 1 || image.width < 1 || image.height < 1 ||
        image.pixels.size() != static_cast<size_t>(image.width) * image.height) {
        return;
    }
    std::vector<std::uint32_t> other(image.pixels.size());
    for (int pass = 0; pass < kPasses; ++pass) {
        for (int y = 0; y < image.height; ++y) {
            const size_t row = static_cast<size_t>(y) * image.width;
            AverageLine({&image.pixels[row], &other[row], image.width, 1}, radius);
        }
        for (int x = 0; x < image.width; ++x) {
            AverageLine({&other[x], &image.pixels[x], image.height, image.width}, radius);
        }
    }
}

}  // namespace polarpins::core
