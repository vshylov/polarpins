// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/title_bar.hpp"

#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/screen_picture.hpp"
#include "render/gdiplus.hpp"
#include "win/layer_bitmap.hpp"

namespace gp = Gdiplus;

namespace polarpins::render {
namespace {

using Microsoft::WRL::ComPtr;

gp::Color ColorOf(COLORREF color) {
    return {255, GetRValue(color), GetGValue(color), GetBValue(color)};
}

gp::RectF BoxOf(const core::PixelRect& rect) {
    return {static_cast<gp::REAL>(rect.x), static_cast<gp::REAL>(rect.y),
            static_cast<gp::REAL>(rect.width), static_cast<gp::REAL>(rect.height)};
}

void AddRounded(gp::GraphicsPath& path, gp::RectF box, gp::REAL radius) {
    radius = std::max<gp::REAL>(std::min({radius, box.Width / 2, box.Height / 2}), 0);
    if (radius < 0.05f) {
        path.AddRectangle(box);
        return;
    }
    const gp::REAL side = radius * 2;
    path.StartFigure();
    path.AddArc(box.X, box.Y, side, side, 180, 90);
    path.AddArc(box.GetRight() - side, box.Y, side, side, 270, 90);
    path.AddArc(box.GetRight() - side, box.GetBottom() - side, side, side, 0, 90);
    path.AddArc(box.X, box.GetBottom() - side, side, side, 90, 90);
    path.CloseFigure();
}

// The frame of a square with round corners, as thick as given, inside the box.
void FillFrame(gp::Graphics& graphics, const gp::RectF& box, gp::REAL thickness, gp::REAL radius,
               const gp::Brush& brush) {
    gp::GraphicsPath path(gp::FillModeAlternate);
    AddRounded(path, box, radius);
    gp::RectF inner = box;
    inner.Inflate(-thickness, -thickness);
    if (inner.Width > 0 && inner.Height > 0) {
        AddRounded(path, inner, radius - thickness);
    }
    graphics.FillPath(&brush, &path);
}

// The two strokes of a cross from corner to corner of the box, cut off at its sides.
void DrawCross(gp::Graphics& graphics, const gp::RectF& box, gp::REAL thickness,
               const gp::Color& color) {
    const gp::GraphicsState state = graphics.Save();
    graphics.SetClip(box);
    const gp::Pen pen(color, thickness);
    const gp::REAL reach = thickness;  // past the corners, where the clip ends the strokes
    graphics.DrawLine(&pen, box.X - reach, box.Y - reach, box.GetRight() + reach,
                      box.GetBottom() + reach);
    graphics.DrawLine(&pen, box.GetRight() + reach, box.Y - reach, box.X - reach,
                      box.GetBottom() + reach);
    graphics.Restore(state);
}

// Lays a symbol over the bar in its color: core::TitleSymbolMask says how much of each pixel
// it covers.
void LaySymbol(core::PixelBuffer& bar, const core::PixelRect& box, core::TitleSymbol symbol,
               int minimizeLine, COLORREF color) {
    if (box.width <= 0 || box.x < 0 || box.y < 0 || box.x + box.width > bar.width ||
        box.y + box.width > bar.height) {
        return;
    }
    const std::vector<std::uint8_t> mask = core::TitleSymbolMask(symbol, box.width, minimizeLine);
    const int ink[3] = {GetBValue(color), GetGValue(color), GetRValue(color)};
    for (int y = 0; y < box.width; ++y) {
        for (int x = 0; x < box.width; ++x) {
            const int cover = mask[static_cast<size_t>(y) * box.width + x];
            std::uint32_t& pixel =
                bar.pixels[static_cast<size_t>(box.y + y) * bar.width + box.x + x];
            std::uint32_t mixed = 0xFF000000;
            for (int channel = 0; channel < 3; ++channel) {
                const int under = static_cast<int>((pixel >> (channel * 8)) & 0xFF);
                const int value = (ink[channel] * cover + under * (255 - cover) + 127) / 255;
                mixed |= static_cast<std::uint32_t>(value) << (channel * 8);
            }
            pixel = mixed;
        }
    }
}

// The symbols as Windows 11 draws them on a bar of its usual colors: fine strokes.
void LaySymbols(core::PixelBuffer& image, unsigned dpi, const core::TitleBarParts& parts,
                const TitleBar& bar) {
    const int line = core::TitleBarLookFor(dpi).minimizeLine;
    LaySymbol(image, parts.close.symbol, core::TitleSymbol::Close, line, bar.symbol);
    LaySymbol(image, parts.maximize.symbol, core::TitleSymbol::Maximize, line,
              bar.canMaximize ? bar.symbol : bar.paleSymbol);
    LaySymbol(image, parts.minimize.symbol, core::TitleSymbol::Minimize, line,
              bar.canMinimize ? bar.symbol : bar.paleSymbol);
}

// With a contrast theme: boxes on the bar, and heavy symbols in them.
void DrawBoxes(gp::Graphics& graphics, const core::TitleBarParts& parts, const TitleBar& bar) {
    const gp::SolidBrush ground(ColorOf(bar.box));
    const gp::SolidBrush ink(ColorOf(bar.symbol));
    const gp::SolidBrush pale(ColorOf(bar.paleSymbol));
    for (const core::TitleButton* button : {&parts.close, &parts.maximize, &parts.minimize}) {
        if (button->box.width > 0) {
            graphics.FillRectangle(&ground, button->box.x, button->box.y, button->box.width,
                                   button->box.height);
        }
    }
    const auto heavy = [](const core::PixelRect& symbol) {
        return std::max(2, static_cast<int>(std::lround(symbol.width / 4.5)));
    };
    if (parts.close.symbol.width > 0) {
        DrawCross(graphics, BoxOf(parts.close.symbol),
                  static_cast<gp::REAL>(heavy(parts.close.symbol)) * 1.2f, ColorOf(bar.symbol));
    }
    if (parts.maximize.symbol.width > 0) {
        FillFrame(graphics, BoxOf(parts.maximize.symbol),
                  static_cast<gp::REAL>(heavy(parts.maximize.symbol)), 0,
                  bar.canMaximize ? ink : pale);
    }
    if (parts.minimize.symbol.width > 0) {
        const core::PixelRect& box = parts.minimize.symbol;
        const int thick = heavy(box);
        graphics.FillRectangle(bar.canMinimize ? &ink : &pale, box.x, box.y + box.height - thick,
                               box.width, thick);
    }
}

D2D1_COLOR_F D2dColorOf(COLORREF color) {
    return D2D1::ColorF(static_cast<float>(GetRValue(color)) / 255.0f,
                        static_cast<float>(GetGValue(color)) / 255.0f,
                        static_cast<float>(GetBValue(color)) / 255.0f);
}

// The title, on one line that ends with an ellipsis where the bar has no more room. Windows
// lays it out with DirectWrite and smooths its letters in gray.
void DrawTitle(HDC dc, int width, int height, unsigned dpi, const core::TitleBarParts& parts,
               const TitleBar& bar) {
    const float room = static_cast<float>(parts.textRight - parts.textLeft);
    if (bar.title.empty() || room <= 0) {
        return;
    }
    const float size = static_cast<float>(core::TitleBarLookFor(dpi).textSize);
    ComPtr<ID2D1Factory> direct2d;
    ComPtr<IDWriteFactory> directWrite;
    ComPtr<ID2D1DCRenderTarget> target;
    ComPtr<IDWriteTextFormat> format;
    ComPtr<IDWriteTextLayout> layout;
    ComPtr<ID2D1SolidColorBrush> brush;
    const D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_SOFTWARE,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
    const RECT all{0, 0, width, height};
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, direct2d.GetAddressOf())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   &directWrite)) ||
        FAILED(direct2d->CreateDCRenderTarget(&properties, &target)) ||
        FAILED(target->BindDC(dc, &all)) ||
        FAILED(directWrite->CreateTextFormat(bar.font.c_str(), nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                             DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                             size, L"", &format))) {
        return;
    }
    format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    ComPtr<IDWriteInlineObject> ellipsis;
    if (SUCCEEDED(directWrite->CreateEllipsisTrimmingSign(format.Get(), &ellipsis))) {
        const DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
        format->SetTrimming(&trimming, ellipsis.Get());
    }
    if (FAILED(directWrite->CreateTextLayout(bar.title.c_str(),
                                             static_cast<UINT32>(bar.title.size()), format.Get(),
                                             room, static_cast<float>(height), &layout)) ||
        FAILED(target->CreateSolidColorBrush(D2dColorOf(bar.text), &brush))) {
        return;
    }
    DWRITE_LINE_METRICS line{};
    UINT32 lines = 0;
    layout->GetLineMetrics(&line, 1, &lines);
    target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    target->BeginDraw();
    // Windows begins a title so that the strokes of its first letter begin in one column of
    // pixels, whatever the letter: one with room before its strokes, as P has it, begins the
    // whole pixels of that room earlier.
    DWRITE_OVERHANG_METRICS beyond{};
    layout->GetOverhangMetrics(&beyond);
    const float left = static_cast<float>(parts.textLeft) + std::ceil(beyond.left);
    target->DrawTextLayout({left, static_cast<float>(parts.textBaseline) - line.baseline},
                           layout.Get(), brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
    target->EndDraw();
}

}  // namespace

core::PixelBuffer DrawTitleBar(int width, int height, unsigned dpi,
                               const core::TitleBarParts& parts, const TitleBar& bar) {
    win::LayerBitmap layer;
    if (width <= 0 || height <= 0 || !layer.Resize(width, height)) {
        return {};
    }
    {
        gp::Graphics graphics(layer.dc());
        graphics.Clear(ColorOf(bar.ground));
        graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
        if (bar.contrast) {
            DrawBoxes(graphics, parts, bar);
        }
    }
    if (bar.icon) {
        DrawIconEx(layer.dc(), parts.icon.x, parts.icon.y, bar.icon, parts.icon.width,
                   parts.icon.height, 0, nullptr, DI_NORMAL);
    }
    DrawTitle(layer.dc(), width, height, dpi, parts, bar);

    GdiFlush();
    const auto* bits = static_cast<const std::uint32_t*>(layer.bits());
    core::PixelBuffer result{
        width, height,
        std::vector<std::uint32_t>(bits, bits + static_cast<size_t>(width) * height)};
    result = core::MadeOpaque(std::move(result));
    if (!bar.contrast) {
        LaySymbols(result, dpi, parts, bar);
    }
    return result;
}

}  // namespace polarpins::render
