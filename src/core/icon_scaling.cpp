// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/icon_scaling.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace polarpins::core {
namespace {

struct Tap {
    int index = 0;
    double weight = 0;
};

// For every target pixel along one axis: the source pixels it covers and their
// shares of it. The shares of one target pixel add up to 1.
std::vector<std::vector<Tap>> AreaTaps(int from, int to) {
    std::vector<std::vector<Tap>> taps(static_cast<size_t>(to));
    const double scale = static_cast<double>(from) / to;
    for (int target = 0; target < to; ++target) {
        const double start = target * scale;
        const double end = (target + 1) * scale;
        for (int index = static_cast<int>(start); index < from && index < end; ++index) {
            const double covered =
                std::min<double>(end, index + 1) - std::max<double>(start, index);
            if (covered > 1e-9) {
                taps[static_cast<size_t>(target)].push_back({index, covered / scale});
            }
        }
    }
    return taps;
}

PixelBuffer RepeatPixels(const PixelBuffer& source, int factor) {
    PixelBuffer result{source.width * factor, source.height * factor, {}};
    result.pixels.resize(static_cast<size_t>(result.width) * result.height);
    for (int y = 0; y < result.height; ++y) {
        for (int x = 0; x < result.width; ++x) {
            result.pixels[static_cast<size_t>(y) * result.width + x] =
                source.pixels[static_cast<size_t>(y / factor) * source.width + x / factor];
        }
    }
    return result;
}

PixelBuffer AverageArea(const PixelBuffer& source, int width, int height) {
    const auto columns = AreaTaps(source.width, width);
    const auto rows = AreaTaps(source.height, height);
    PixelBuffer result{width, height, {}};
    result.pixels.resize(static_cast<size_t>(width) * height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            double sums[4] = {};
            for (const Tap& row : rows[static_cast<size_t>(y)]) {
                for (const Tap& column : columns[static_cast<size_t>(x)]) {
                    const std::uint32_t pixel =
                        source.pixels[static_cast<size_t>(row.index) * source.width + column.index];
                    const double weight = row.weight * column.weight;
                    for (int channel = 0; channel < 4; ++channel) {
                        sums[channel] += ((pixel >> (8 * channel)) & 0xFF) * weight;
                    }
                }
            }
            const auto toByte = [](double value) {
                return static_cast<std::uint32_t>(std::clamp<long>(std::lround(value), 0, 255));
            };
            const std::uint32_t alpha = toByte(sums[3]);
            std::uint32_t pixel = alpha << 24;
            for (int channel = 0; channel < 3; ++channel) {
                // Premultiplied color never exceeds alpha, rounding included.
                pixel |= std::min(toByte(sums[channel]), alpha) << (8 * channel);
            }
            result.pixels[static_cast<size_t>(y) * width + x] = pixel;
        }
    }
    return result;
}

}  // namespace

int IconGridFor(int size) {
    int whole = 0;
    int below = kIconGrids[0];
    for (const int grid : kIconGrids) {
        if (size > 0 && size % grid == 0) {
            whole = grid;
        }
        if (grid <= size) {
            below = grid;
        }
    }
    return whole != 0 ? whole : below;
}

PixelBuffer ResampleIcon(const PixelBuffer& source, int width, int height) {
    if (source.empty() || width <= 0 || height <= 0) {
        return {};
    }
    if (width == source.width && height == source.height) {
        return source;
    }
    const int factor = std::max({1, (width + source.width - 1) / source.width,
                                 (height + source.height - 1) / source.height});
    if (factor == 1) {
        return AverageArea(source, width, height);
    }
    PixelBuffer grown = RepeatPixels(source, factor);
    if (grown.width == width && grown.height == height) {
        return grown;
    }
    return AverageArea(grown, width, height);
}

PixelBuffer MakeSilhouette(PixelBuffer image, Color color) {
    for (std::uint32_t& pixel : image.pixels) {
        const std::uint32_t alpha = pixel >> 24;
        // The pixels are premultiplied.
        const auto channel = [alpha](std::uint32_t value) { return (value * alpha + 127) / 255; };
        pixel =
            (alpha << 24) | (channel(color.r) << 16) | (channel(color.g) << 8) | channel(color.b);
    }
    return image;
}

PixelBuffer MakeShade(PixelBuffer image, Color color) {
    // What black keeps of its opacity.
    constexpr double kDarkest = 0.3;
    // How light a pixel is, from 0 to 1, whatever its opacity: the pixels are premultiplied.
    const auto lightness = [](std::uint32_t pixel) {
        const std::uint32_t alpha = pixel >> 24;
        const std::uint32_t weighed =
            77 * ((pixel >> 16) & 0xFF) + 150 * ((pixel >> 8) & 0xFF) + 29 * (pixel & 0xFF);
        return alpha == 0 ? 0.0 : std::min(1.0, weighed / (256.0 * alpha));
    };
    double lightest = 0;
    for (const std::uint32_t pixel : image.pixels) {
        lightest = std::max(lightest, lightness(pixel));
    }
    for (std::uint32_t& pixel : image.pixels) {
        const double share = lightest > 0 ? lightness(pixel) / lightest : 1.0;
        const auto alpha = static_cast<std::uint32_t>(
            std::lround((pixel >> 24) * (kDarkest + (1 - kDarkest) * share)));
        const auto channel = [alpha](std::uint32_t value) { return (value * alpha + 127) / 255; };
        pixel =
            (alpha << 24) | (channel(color.r) << 16) | (channel(color.g) << 8) | channel(color.b);
    }
    return image;
}

PixelBuffer StraightAlpha(PixelBuffer image) {
    for (std::uint32_t& pixel : image.pixels) {
        const std::uint32_t alpha = pixel >> 24;
        if (alpha == 0 || alpha == 255) {
            continue;
        }
        const auto restore = [alpha](std::uint32_t channel) {
            return std::min<std::uint32_t>((channel * 255 + alpha / 2) / alpha, 255);
        };
        pixel = (alpha << 24) | (restore((pixel >> 16) & 0xFF) << 16) |
                (restore((pixel >> 8) & 0xFF) << 8) | restore(pixel & 0xFF);
    }
    return image;
}

}  // namespace polarpins::core
