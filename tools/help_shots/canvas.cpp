// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "canvas.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace polarpins::shots {
namespace {

// Logical pixels. The corners are those of the windows and menus of Windows 11.
constexpr float kCornerRadius = 8;
constexpr float kShadowDrop = 6;
constexpr float kShadowBlur = 5;  // the reach of one of the passes
constexpr int kShadowPasses = 3;
constexpr float kShadowMargin = 24;  // more than all the passes and the drop reach
constexpr float kShadowAlpha = 70;
constexpr int kOutlineGray = 120;
constexpr float kPointerSide = 32;

// The selection rectangle of a list in Windows 11: the color of its edge, one
// pixel wide at any display scale, and the color and the opacity of the rest.
constexpr std::uint32_t kMarqueeEdge = 0xFF0078D7;
constexpr std::uint32_t kMarqueeFill = 0xFF0066CC;
constexpr int kMarqueeAlpha = 70;

std::uint32_t& At(core::PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

std::uint32_t At(const core::PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

int Channel(std::uint32_t pixel, int shift) {
    return static_cast<int>((pixel >> shift) & 0xFF);
}

// How much of a pixel lies in the rounded rectangle, which is the whole
// picture with the inset taken off every side.
float Coverage(const core::PixelBuffer& image, int x, int y, float radius, float inset) {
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
        line[i] = values[i * stride];
    }
    float sum = 0;
    for (int i = 0; i < std::min(reach, count); ++i) {
        sum += line[i];
    }
    for (int i = 0; i < count; ++i) {
        if (i + reach < count) {
            sum += line[i + reach];
        }
        if (i - reach - 1 >= 0) {
            sum -= line[i - reach - 1];
        }
        values[i * stride] = sum / static_cast<float>(reach * 2 + 1);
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
int WholeInLogicalPixels(int size, UINT dpi) {
    const int dots = static_cast<int>(dpi);
    const int step = dots / std::gcd(dots, USER_DEFAULT_SCREEN_DPI);
    return (size + step - 1) / step * step;
}

}  // namespace

core::PixelBuffer Blank(int width, int height, std::uint32_t color) {
    return {width, height,
            std::vector<std::uint32_t>(static_cast<size_t>(width) * static_cast<size_t>(height),
                                       color)};
}

core::PixelBuffer CopyOf(const win::LayerBitmap& layer) {
    GdiFlush();
    const auto* bits = static_cast<const std::uint32_t*>(layer.bits());
    return {layer.width(), layer.height(),
            std::vector<std::uint32_t>(bits,
                                       bits + static_cast<size_t>(layer.width()) * layer.height())};
}

core::PixelBuffer Opaque(core::PixelBuffer image) {
    for (std::uint32_t& pixel : image.pixels) {
        pixel |= 0xFF000000;
    }
    return image;
}

core::PixelBuffer CutOut(const core::PixelBuffer& image, const RECT& part) {
    if (part.left < 0 || part.top < 0 || part.right > image.width || part.bottom > image.height ||
        part.left >= part.right || part.top >= part.bottom) {
        throw std::runtime_error("A part to cut out does not lie in its picture");
    }
    core::PixelBuffer result{part.right - part.left, part.bottom - part.top, {}};
    result.pixels.reserve(static_cast<size_t>(result.width) * result.height);
    for (int y = part.top; y < part.bottom; ++y) {
        const auto row = image.pixels.begin() + static_cast<ptrdiff_t>(y) * image.width;
        result.pixels.insert(result.pixels.end(), row + part.left, row + part.right);
    }
    return result;
}

void DrawOver(core::PixelBuffer& target, const core::PixelBuffer& source, int left, int top) {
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

core::PixelBuffer Finished(const core::PixelBuffer& image, UINT dpi) {
    RECT drawn{image.width, image.height, 0, 0};
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            if (Channel(At(image, x, y), 24) != 0) {
                drawn.left = std::min<LONG>(drawn.left, x);
                drawn.top = std::min<LONG>(drawn.top, y);
                drawn.right = std::max<LONG>(drawn.right, x + 1);
                drawn.bottom = std::max<LONG>(drawn.bottom, y + 1);
            }
        }
    }
    const core::PixelBuffer part = CutOut(image, drawn);
    core::PixelBuffer result =
        Blank(WholeInLogicalPixels(part.width, dpi), WholeInLogicalPixels(part.height, dpi));
    DrawOver(result, part, 0, 0);
    return result;
}

int ShadowMargin(float scale) {
    return Scaled(kShadowMargin, scale);
}

core::PixelBuffer WithShadow(core::PixelBuffer window, float scale, const Outline& outline) {
    const int margin = ShadowMargin(scale);
    const float radius = kCornerRadius * scale;
    core::PixelBuffer result = Blank(window.width + margin * 2, window.height + margin * 2);

    std::vector<float> shadow(result.pixels.size(), 0.0f);
    const int drop = Scaled(kShadowDrop, scale);
    for (int y = 0; y < window.height; ++y) {
        for (int x = 0; x < window.width; ++x) {
            const size_t row = static_cast<size_t>(y + margin + drop) * result.width;
            shadow[row + x + margin] = Coverage(window, x, y, radius, 0);
        }
    }
    Blur(shadow, result.width, result.height, std::max(1, Scaled(kShadowBlur, scale)));
    for (size_t i = 0; i < shadow.size(); ++i) {
        result.pixels[i] = static_cast<std::uint32_t>(std::lround(shadow[i] * kShadowAlpha)) << 24;
    }

    for (int y = 0; y < window.height; ++y) {
        for (int x = 0; x < window.width; ++x) {
            std::uint32_t& pixel = At(window, x, y);
            const float inside = Coverage(window, x, y, radius, 0);
            const float line =
                (inside - Coverage(window, x, y, radius, static_cast<float>(outline.width))) *
                outline.opacity;
            auto shaped = static_cast<std::uint32_t>(std::lround(inside * 255)) << 24;
            for (int shift = 0; shift < 24; shift += 8) {
                const auto value = static_cast<float>(Channel(pixel, shift));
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

void DrawPointer(core::PixelBuffer& target, POINT tip, float scale) {
    const int side = Scaled(kPointerSide, scale);
    wchar_t windows[MAX_PATH]{};
    GetWindowsDirectoryW(windows, MAX_PATH);
    const std::wstring file = std::wstring(windows) + L"\\Cursors\\aero_arrow.cur";
    const auto arrow = static_cast<HCURSOR>(
        LoadImageW(nullptr, file.c_str(), IMAGE_CURSOR, side, side, LR_LOADFROMFILE));
    ICONINFO info{};
    if (!arrow || !GetIconInfo(arrow, &info)) {
        throw std::runtime_error("Cannot read the pointer of Windows");
    }
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);

    win::LayerBitmap layer;
    const bool drawn = layer.Resize(side, side);
    if (drawn) {
        layer.Clear();
        DrawIconEx(layer.dc(), 0, 0, arrow, side, side, 0, nullptr, DI_NORMAL);
    }
    DestroyCursor(arrow);
    if (!drawn) {
        throw std::runtime_error("Cannot draw the pointer");
    }
    DrawOver(target, CopyOf(layer), tip.x - static_cast<int>(info.xHotspot),
             tip.y - static_cast<int>(info.yHotspot));
}

void DrawMarquee(core::PixelBuffer& target, const RECT& area) {
    for (int y = area.top; y < area.bottom; ++y) {
        for (int x = area.left; x < area.right; ++x) {
            std::uint32_t& pixel = At(target, x, y);
            if (y == area.top || y == area.bottom - 1 || x == area.left || x == area.right - 1) {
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

}  // namespace polarpins::shots
