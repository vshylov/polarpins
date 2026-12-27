// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/screen_picture.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <utility>

namespace polarpins::core {
namespace {

// Logical pixels. The corners are those of the windows and menus of Windows 11.
constexpr float kCornerRadius = 8;
constexpr float kShadowDrop = 6;
constexpr float kShadowBlur = 5;  // the reach of one of the passes
constexpr int kShadowPasses = 3;
constexpr float kShadowMargin = 24;  // more than all the passes and the drop reach
constexpr float kShadowAlpha = 70;
constexpr int kOutlineGray = 120;
constexpr unsigned kLogicalDpi = 96;

// The selection rectangle of a list in Windows 11: the color of its edge and the color and the
// opacity of the rest.
constexpr std::uint32_t kMarqueeEdge = 0xFF0078D7;
constexpr std::uint32_t kMarqueeFill = 0xFF0066CC;
constexpr int kMarqueeAlpha = 70;

std::uint32_t& At(PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

std::uint32_t At(const PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

int Channel(std::uint32_t pixel, int shift) {
    return static_cast<int>((pixel >> shift) & 0xFF);
}

// How much of a pixel lies in the rounded rectangle, which is the whole picture with the inset
// taken off every side.
float Coverage(const PixelBuffer& image, int x, int y, float radius, float inset) {
    const float rounding = std::max(0.0f, radius - inset);
    const float halfWidth = static_cast<float>(image.width) / 2.0f;
    const float halfHeight = static_cast<float>(image.height) / 2.0f;
    const float dx =
        std::abs(static_cast<float>(x) + 0.5f - halfWidth) - (halfWidth - inset - rounding);
    const float dy =
        std::abs(static_cast<float>(y) + 0.5f - halfHeight) - (halfHeight - inset - rounding);
    const float outside = std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) +
                          std::min(std::max(dx, dy), 0.0f) - rounding;
    return std::clamp(0.5f - outside, 0.0f, 1.0f);
}

// Replaces every value of a row or a column with the average around it.
void BlurLine(float* values, int count, size_t stride, int reach, std::vector<float>& line) {
    line.resize(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        line[static_cast<size_t>(i)] = values[static_cast<size_t>(i) * stride];
    }
    float sum = 0;
    for (int i = 0; i < std::min(reach, count); ++i) {
        sum += line[static_cast<size_t>(i)];
    }
    for (int i = 0; i < count; ++i) {
        if (i + reach < count) {
            sum += line[static_cast<size_t>(i + reach)];
        }
        if (i - reach - 1 >= 0) {
            sum -= line[static_cast<size_t>(i - reach - 1)];
        }
        values[static_cast<size_t>(i) * stride] = sum / static_cast<float>(reach * 2 + 1);
    }
}

// Several passes of an average come close to a Gaussian blur.
void Blur(std::vector<float>& values, int width, int height, int reach) {
    std::vector<float> line;
    for (int pass = 0; pass < kShadowPasses; ++pass) {
        for (int y = 0; y < height; ++y) {
            BlurLine(values.data() + static_cast<size_t>(y) * width, width, 1, reach, line);
        }
        for (int x = 0; x < width; ++x) {
            BlurLine(values.data() + x, height, static_cast<size_t>(width), reach, line);
        }
    }
}

int Scaled(float logical, float scale) {
    return static_cast<int>(std::lround(logical * scale));
}

// The smallest size, at least the given one, that is whole in logical pixels.
int WholeInLogicalPixels(int size, unsigned dpi) {
    const int dots = static_cast<int>(std::max(dpi, 1u));
    const int step = dots / std::gcd(dots, static_cast<int>(kLogicalDpi));
    return (size + step - 1) / step * step;
}

// Where a place of a line of `length` pixels is on a line that is only `shortLength` long and
// has the same two ends: all the middle of the long one is the middle pixel of the short one.
int InShorter(int at, int length, int shortLength) {
    const int head = shortLength / 2;
    if (at < head) {
        return at;
    }
    return at >= length - (shortLength - head) ? at - (length - shortLength) : head;
}

}  // namespace

PixelBuffer BlankPicture(int width, int height, std::uint32_t color) {
    if (width <= 0 || height <= 0) {
        return {};
    }
    return {width, height,
            std::vector<std::uint32_t>(static_cast<size_t>(width) * static_cast<size_t>(height),
                                       color)};
}

PixelBuffer MadeOpaque(PixelBuffer image) {
    for (std::uint32_t& pixel : image.pixels) {
        pixel |= 0xFF000000;
    }
    return image;
}

PixelBuffer CutOut(const PixelBuffer& image, const PixelRect& part) {
    if (part.x < 0 || part.y < 0 || part.width <= 0 || part.height <= 0 ||
        part.x > image.width - part.width || part.y > image.height - part.height) {
        return {};
    }
    PixelBuffer result{part.width, part.height, {}};
    result.pixels.reserve(static_cast<size_t>(part.width) * static_cast<size_t>(part.height));
    for (int y = part.y; y < part.y + part.height; ++y) {
        const auto row = image.pixels.begin() + static_cast<std::ptrdiff_t>(y) * image.width;
        result.pixels.insert(result.pixels.end(), row + part.x, row + part.x + part.width);
    }
    return result;
}

void DrawOver(PixelBuffer& target, const PixelBuffer& source, int left, int top) {
    const int firstY = std::max(0, -top);
    const int lastY = std::min(source.height, target.height - top);
    const int firstX = std::max(0, -left);
    const int lastX = std::min(source.width, target.width - left);
    for (int y = firstY; y < lastY; ++y) {
        for (int x = firstX; x < lastX; ++x) {
            const std::uint32_t over = At(source, x, y);
            std::uint32_t& under = At(target, x + left, y + top);
            const int rest = 255 - Channel(over, 24);
            std::uint32_t mixed = 0;
            for (int shift = 0; shift < 32; shift += 8) {
                const int value = Channel(over, shift) + (Channel(under, shift) * rest + 127) / 255;
                mixed |= static_cast<std::uint32_t>(std::min(value, 255)) << shift;
            }
            under = mixed;
        }
    }
}

PixelBuffer TrimmedToLogicalPixels(const PixelBuffer& image, unsigned dpi) {
    int left = image.width;
    int top = image.height;
    int right = 0;
    int bottom = 0;
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            if (Channel(At(image, x, y), 24) != 0) {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x + 1);
                bottom = std::max(bottom, y + 1);
            }
        }
    }
    const PixelBuffer part = CutOut(image, {left, top, right - left, bottom - top});
    if (part.empty()) {
        return {};
    }
    PixelBuffer result =
        BlankPicture(WholeInLogicalPixels(part.width, dpi), WholeInLogicalPixels(part.height, dpi));
    DrawOver(result, part, result.width - part.width, result.height - part.height);
    return result;
}

void ReplaceEdges(PixelBuffer& image, const Edges& edges) {
    const auto row = [&image](int y) {
        return image.pixels.begin() + static_cast<std::ptrdiff_t>(y) * image.width;
    };
    const int right = image.width - edges.right;
    const int bottom = image.height - edges.bottom;
    if (edges.left < 0 || edges.top < 0 || edges.right < 0 || edges.bottom < 0 ||
        edges.left >= right || edges.top >= bottom) {
        return;
    }
    for (int y = 0; y < image.height; ++y) {
        std::fill(row(y), row(y) + edges.left, row(y)[edges.left]);
        std::fill(row(y) + right, row(y) + image.width, row(y)[right - 1]);
    }
    for (int y = 0; y < edges.top; ++y) {
        std::copy_n(row(edges.top), image.width, row(y));
    }
    for (int y = bottom; y < image.height; ++y) {
        std::copy_n(row(bottom - 1), image.width, row(y));
    }
}

int ShadowMargin(float scale) {
    return Scaled(kShadowMargin, scale);
}

PixelBuffer WithShadow(PixelBuffer window, float scale, const Outline& outline) {
    if (window.empty()) {
        return {};
    }
    const int margin = ShadowMargin(scale);
    const float radius = kCornerRadius * scale;
    PixelBuffer result = BlankPicture(window.width + margin * 2, window.height + margin * 2);

    // The shadow is the same all along each side of a window. So it is made for a window that
    // has only its corners and what the blur reaches of them, in a fraction of the time, and
    // its middle is drawn out to the size of the window.
    const int reach = std::max(1, Scaled(kShadowBlur, scale));
    const int drop = Scaled(kShadowDrop, scale);
    const int corner = static_cast<int>(std::ceil(radius)) + 1 + reach * kShadowPasses + drop;
    const PixelBuffer small = BlankPicture(std::min(window.width, corner * 2 + 1),
                                           std::min(window.height, corner * 2 + 1));
    const int width = small.width + margin * 2;
    const int height = small.height + margin * 2;
    std::vector<float> shadow(static_cast<size_t>(width) * static_cast<size_t>(height), 0.0f);
    for (int y = 0; y < small.height; ++y) {
        for (int x = 0; x < small.width; ++x) {
            const size_t row = static_cast<size_t>(y + margin + drop) * static_cast<size_t>(width);
            shadow[row + static_cast<size_t>(x + margin)] = Coverage(small, x, y, radius, 0);
        }
    }
    Blur(shadow, width, height, reach);
    std::vector<std::uint32_t> shade(shadow.size());
    for (size_t i = 0; i < shadow.size(); ++i) {
        shade[i] = static_cast<std::uint32_t>(std::lround(shadow[i] * kShadowAlpha)) << 24;
    }
    std::vector<size_t> column(static_cast<size_t>(result.width));
    for (int x = 0; x < result.width; ++x) {
        column[static_cast<size_t>(x)] = static_cast<size_t>(InShorter(x, result.width, width));
    }
    for (int y = 0; y < result.height; ++y) {
        const size_t from =
            static_cast<size_t>(InShorter(y, result.height, height)) * static_cast<size_t>(width);
        for (int x = 0; x < result.width; ++x) {
            At(result, x, y) = shade[from + column[static_cast<size_t>(x)]];
        }
    }

    // Only the pixels along the edges are in a corner or under the outline. The others are
    // opaque, as they are.
    const int band = static_cast<int>(std::ceil(radius + static_cast<float>(outline.width))) + 1;
    for (int y = 0; y < window.height; ++y) {
        const bool atAnEdge = y < band || y >= window.height - band;
        for (int x = 0; x < window.width; ++x) {
            std::uint32_t& pixel = At(window, x, y);
            if (!atAnEdge && x >= band && x < window.width - band) {
                pixel |= 0xFF000000;
                continue;
            }
            const float inside = Coverage(window, x, y, radius, 0);
            if (inside <= 0) {
                pixel = 0;
                continue;
            }
            // How much of what is left of the pixel lies on a line of this width.
            const auto onLine = [&](int lineWidth) {
                return 1 - Coverage(window, x, y, radius, static_cast<float>(lineWidth)) / inside;
            };
            const float edge = outline.edge.has_value() ? onLine(1) : 0;
            const float line = onLine(outline.width) * outline.opacity;
            auto shaped = static_cast<std::uint32_t>(std::lround(inside * 255)) << 24;
            for (int shift = 0; shift < 24; shift += 8) {
                auto value = static_cast<float>(Channel(pixel, shift));
                if (outline.edge.has_value()) {
                    value += (static_cast<float>(Channel(*outline.edge, shift)) - value) * edge;
                }
                shaped |= static_cast<std::uint32_t>(
                              std::lround((value + (kOutlineGray - value) * line) * inside))
                          << shift;
            }
            pixel = shaped;
        }
    }
    DrawOver(result, window, margin, margin);
    return result;
}

void DrawMarquee(PixelBuffer& target, const PixelRect& area) {
    const int right = std::min(area.x + area.width, target.width);
    const int bottom = std::min(area.y + area.height, target.height);
    for (int y = std::max(area.y, 0); y < bottom; ++y) {
        for (int x = std::max(area.x, 0); x < right; ++x) {
            std::uint32_t& pixel = At(target, x, y);
            if (y == area.y || y == area.y + area.height - 1 || x == area.x ||
                x == area.x + area.width - 1) {
                pixel = kMarqueeEdge;
                continue;
            }
            std::uint32_t mixed = 0xFF000000;
            for (int shift = 0; shift < 24; shift += 8) {
                const int under = Channel(pixel, shift);
                const int fill = Channel(kMarqueeFill, shift);
                const int value = under + (fill - under) * kMarqueeAlpha / 255;
                mixed |= static_cast<std::uint32_t>(value) << shift;
            }
            pixel = mixed;
        }
    }
}

}  // namespace polarpins::core
