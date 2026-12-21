// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/photo_drag_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <utility>

#include "core/manager_tiles.hpp"
#include "render/gdiplus.hpp"
#include "render/picture.hpp"
#include "ui/toolkit/chrome.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr BYTE kThumbBorderAlpha = 34;
constexpr int kDragCard = 48;
constexpr int kDragStackStep = 2;
constexpr BYTE kDragAlpha = 230;
constexpr int kDragCursorOffsetX = 8;
constexpr int kDragCursorOffsetY = 18;

// A cell of the image list that shows nothing, for drawing with an alpha. Null if there is no
// memory for it.
win::UniqueBitmap EmptyCell(int cell, int cellHeight, std::uint32_t*& pixels) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = cell;
    info.bmiHeader.biHeight = -cellHeight;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    win::UniqueBitmap bitmap(CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0));
    if (bitmap) {
        pixels = static_cast<std::uint32_t*>(bits);
        std::fill_n(pixels, static_cast<size_t>(cell) * cellHeight, 0u);
    }
    return bitmap;
}

// The sign of a picture: its frame, a sun, and two hills. It is drawn on a field of 18 by 14.
void DrawPictureSign(gp::Graphics& graphics, const core::PixelRect& place, gp::Color ink) {
    const auto left = static_cast<float>(place.x);
    const auto top = static_cast<float>(place.y);
    const auto width = static_cast<float>(place.width);
    const auto height = static_cast<float>(place.height);
    const auto at = [=](float x, float y) {
        return gp::PointF(left + width * x / 18, top + height * y / 14);
    };
    // Whole pixels, so that the sides of the frame are sharp.
    const float line = std::max(1.0f, std::round(width / 18));
    gp::GraphicsPath frame;
    chrome::AddRoundedRect(frame, left + line / 2, top + line / 2, width - line, height - line,
                           width / 9);
    const gp::Pen pen(ink, line);
    graphics.DrawPath(&pen, &frame);

    const gp::SolidBrush brush(ink);
    const gp::PointF sun = at(4, 3);
    graphics.FillEllipse(&brush, sun.X, sun.Y, width / 6, width / 6);
    const gp::PointF hills[] = {at(2, 12), at(6.5f, 7), at(9, 9.5f), at(12, 5.5f), at(16, 12)};
    graphics.FillPolygon(&brush, hills, static_cast<INT>(std::size(hills)));
}

}  // namespace

win::UniqueBitmap ComposeThumbnailCell(core::PixelBuffer pixels, int cell, int cellHeight,
                                       int padding, int radius, int hairline) {
    std::uint32_t* bits = nullptr;
    win::UniqueBitmap bitmap = EmptyCell(cell, cellHeight, bits);
    if (!bitmap) {
        return nullptr;
    }
    if (!pixels.empty()) {
        const int fullWidth = pixels.width;
        const int fullHeight = pixels.height;
        const render::Picture source(std::move(pixels), fullWidth, fullHeight);
        const core::PixelRect fit = core::FitThumbnail(fullWidth, fullHeight, cell, padding);
        const int width = fit.width;
        const int height = fit.height;
        const float left = static_cast<float>(fit.x);
        const float top = static_cast<float>(fit.y);

        // The scaled picture becomes a brush: a filled path has smooth corners,
        // which a clipping region would not give.
        gp::Bitmap scaled(width, height, PixelFormat32bppPARGB);
        {
            gp::Graphics scaling(&scaled);
            scaling.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic);
            scaling.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
            gp::ImageAttributes attributes;
            attributes.SetWrapMode(gp::WrapModeTileFlipXY);
            scaling.DrawImage(
                source.bitmap(),
                gp::RectF(0, 0, static_cast<gp::REAL>(width), static_cast<gp::REAL>(height)), 0, 0,
                static_cast<gp::REAL>(fullWidth), static_cast<gp::REAL>(fullHeight), gp::UnitPixel,
                &attributes);
        }
        gp::Bitmap canvas(cell, cellHeight, cell * 4, PixelFormat32bppPARGB,
                          reinterpret_cast<BYTE*>(bits));
        gp::Graphics graphics(&canvas);
        graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
        gp::TextureBrush brush(&scaled);
        brush.TranslateTransform(left, top);
        gp::GraphicsPath shape;
        chrome::AddRoundedRect(shape, left, top, static_cast<float>(width),
                               static_cast<float>(height), static_cast<float>(radius));
        graphics.FillPath(&brush, &shape);

        // The line keeps a light picture apart from the light background.
        const float line = static_cast<float>(hairline);
        gp::GraphicsPath edge;
        chrome::AddRoundedRect(edge, left + line / 2, top + line / 2,
                               static_cast<float>(width) - line, static_cast<float>(height) - line,
                               static_cast<float>(radius) - line / 2);
        gp::Pen pen(gp::Color(kThumbBorderAlpha, 0, 0, 0), line);
        graphics.DrawPath(&pen, &edge);
    }
    // An image list draws a bitmap without any alpha as opaque black, and a picture can be
    // transparent all over. The corner lies in the padding, so one almost invisible pixel
    // there does no harm.
    if (*bits == 0) {
        *bits = 0x01000000u;
    }
    return bitmap;
}

win::UniqueBitmap ComposePlaceholderCell(const core::ManagerTiles& tiles, int radius,
                                         const PlaceholderLook& look) {
    std::uint32_t* bits = nullptr;
    win::UniqueBitmap bitmap = EmptyCell(tiles.cellSize, tiles.cellHeight, bits);
    if (!bitmap) {
        return nullptr;
    }
    gp::Bitmap canvas(tiles.cellSize, tiles.cellHeight, tiles.cellSize * 4, PixelFormat32bppPARGB,
                      reinterpret_cast<BYTE*>(bits));
    gp::Graphics graphics(&canvas);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const auto ink = [&look](BYTE alpha) {
        return gp::Color(alpha, GetRValue(look.ink), GetGValue(look.ink), GetBValue(look.ink));
    };
    gp::GraphicsPath place;
    const auto side = static_cast<float>(tiles.thumbSide);
    const auto padding = static_cast<float>(tiles.padding);
    chrome::AddRoundedRect(place, padding, padding, side, side, static_cast<float>(radius));
    const gp::SolidBrush fill(ink(look.fill));
    graphics.FillPath(&fill, &place);
    DrawPictureSign(graphics, tiles.sign, ink(look.sign));
    return bitmap;
}

bool PhotoDragWindow::Open(HIMAGELIST images, int image, int count, UINT dpi) {
    constexpr wchar_t kClass[] = L"PolarPins.PhotoDrag";
    if (!RegisterWindowClass(kClass, 0, nullptr) ||
        !CreateNative(
            kClass,
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
            WS_POPUP, nullptr)) {
        return false;
    }
    images_ = images;
    image_ = image;
    dpi_ = dpi;
    layers_ = std::min(count, 3);
    return true;
}

void PhotoDragWindow::Update(POINT cursor, bool allowed) {
    const int card = MulDiv(kDragCard, static_cast<int>(dpi_), 96);
    const int step = MulDiv(kDragStackStep, static_cast<int>(dpi_), 96);
    const int side = card + (layers_ - 1) * step;
    POINT position{cursor.x - side / 2 + MulDiv(kDragCursorOffsetX, static_cast<int>(dpi_), 96),
                   cursor.y + MulDiv(kDragCursorOffsetY, static_cast<int>(dpi_), 96)};
    if (!painted_ || allowed != allowed_) {
        Paint(side, card, step, allowed);
    }
    SIZE size{side, side};
    POINT source{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, kDragAlpha, AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd(), nullptr, &position, &size, layer_.dc(), &source, 0, &blend,
                        ULW_ALPHA);
    if (!IsWindowVisible(hwnd())) {
        ShowWindow(hwnd(), SW_SHOWNOACTIVATE);
    }
}

void PhotoDragWindow::Paint(int side, int card, int step, bool allowed) {
    painted_ = true;
    allowed_ = allowed;
    if (!layer_.Resize(side, side)) {
        return;
    }
    layer_.Clear();
    {
        gp::Bitmap canvas(side, side, side * 4, PixelFormat32bppPARGB,
                          static_cast<BYTE*>(layer_.bits()));
        gp::Graphics graphics(&canvas);
        graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
        const COLORREF accent = chrome::CurrentPalette().accent;
        gp::SolidBrush fill(gp::Color(255, 255, 255, 255));
        gp::Pen border(gp::Color(255, GetRValue(accent), GetGValue(accent), GetBValue(accent)),
                       static_cast<float>(dpi_) / 96);
        const float radius = 3.0f * static_cast<float>(dpi_) / 96;
        for (int i = 0; i < layers_; ++i) {
            const float offset = static_cast<float>(i * step) + 0.5f;
            const float extent = static_cast<float>(card) - 1;
            gp::GraphicsPath path;
            chrome::AddRoundedRect(path, offset, offset, extent, extent, radius);
            graphics.FillPath(&fill, &path);
            graphics.DrawPath(&border, &path);
        }
        const float cardX = static_cast<float>((layers_ - 1) * step);
        const float center = cardX + static_cast<float>(card) / 2;
        if (!allowed) {
            // The "not allowed" sign.
            const float mark = static_cast<float>(card) * 0.28f;
            gp::Pen pen(gp::Color(255, 196, 43, 28), 3.0f * static_cast<float>(dpi_) / 96);
            graphics.DrawEllipse(&pen, center - mark, center - mark, mark * 2, mark * 2);
            const float diagonal = mark * 0.707f;
            graphics.DrawLine(&pen, center - diagonal, center - diagonal, center + diagonal,
                              center + diagonal);
        }
    }
    if (allowed && images_ && image_ >= 0) {
        const int padding = MulDiv(core::kManagerThumbPadding, static_cast<int>(dpi_), 96) / 2;
        DrawCell((layers_ - 1) * step + padding, card - padding * 2);
    }
}

// The image list holds full-size cells, so a scaled copy is drawn through GDI+.
void PhotoDragWindow::DrawCell(int offset, int side) {
    int cell = 0;
    int cellHeight = 0;
    ImageList_GetIconSize(images_, &cell, &cellHeight);
    win::LayerBitmap source;
    if (cell <= 0 || !source.Resize(cell, cell)) {
        return;
    }
    source.Clear();
    ImageList_Draw(images_, image_, source.dc(), 0, 0, ILD_TRANSPARENT);
    gp::Bitmap cellBitmap(cell, cell, cell * 4, PixelFormat32bppPARGB,
                          static_cast<BYTE*>(source.bits()));
    gp::Bitmap canvas(layer_.width(), layer_.height(), layer_.width() * 4, PixelFormat32bppPARGB,
                      static_cast<BYTE*>(layer_.bits()));
    gp::Graphics graphics(&canvas);
    graphics.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    graphics.DrawImage(&cellBitmap,
                       gp::RectF(static_cast<gp::REAL>(offset), static_cast<gp::REAL>(offset),
                                 static_cast<gp::REAL>(side), static_cast<gp::REAL>(side)),
                       0, 0, static_cast<gp::REAL>(cell), static_cast<gp::REAL>(cell),
                       gp::UnitPixel);
}

}  // namespace polarpins::ui
