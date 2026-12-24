// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/shade_wall.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "render/gdiplus.hpp"
#include "render/photo_renderer.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.ShadeWall";
constexpr DWORD kExStyle = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
constexpr BYTE kShadeAlpha = 128;
constexpr int kMargin = 3;

}  // namespace

ShadeShape ShadeShapeOf(const core::PhotoLayout& layout, const core::PhotoStyle& style, float angle,
                        bool showGrip) {
    ShadeShape shape;
    shape.polygon = layout.outerPolygon;
    shape.outset = render::PaintedOutset(layout, style);
    if (showGrip) {
        const core::PointF grip = core::RotatePoint(angle, layout.gripPoint, layout.center);
        shape.gripCenter = core::PointF{grip.x + static_cast<float>(layout.originX),
                                        grip.y + static_cast<float>(layout.originY)};
        shape.gripRadius = layout.gripRadius;
    }
    return shape;
}

void PaintShade(win::LayerBitmap& layer, POINT origin, std::span<const ShadeShape> shapes) {
    layer.Clear();
    gp::Bitmap canvas(layer.width(), layer.height(), layer.width() * 4, PixelFormat32bppPARGB,
                      static_cast<BYTE*>(layer.bits()));
    gp::Graphics graphics(&canvas);
    graphics.SetSmoothingMode(gp::SmoothingModeHighQuality);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHighQuality);
    gp::SolidBrush black(gp::Color(255, 0, 0, 0));
    gp::Pen pen(&black);
    const float originX = static_cast<float>(origin.x);
    const float originY = static_cast<float>(origin.y);
    for (const ShadeShape& shape : shapes) {
        gp::PointF points[std::tuple_size_v<core::PhotoPolygon>];
        for (size_t i = 0; i < shape.polygon.size(); ++i) {
            points[i] = gp::PointF(shape.polygon[i].x - originX, shape.polygon[i].y - originY);
        }
        const INT count = static_cast<INT>(shape.polygon.size());
        graphics.FillPolygon(&black, points, count);
        // The outline reaches as far outside the polygon as the photo does.
        pen.SetWidth(shape.outset * 2);
        graphics.DrawPolygon(&pen, points, count);
        if (shape.gripCenter) {
            // The grip's disc. Its rim and its shadow are dark as they are.
            const float radius = shape.gripRadius;
            graphics.FillEllipse(
                &black, gp::RectF(shape.gripCenter->x - originX - radius,
                                  shape.gripCenter->y - originY - radius, radius * 2, radius * 2));
        }
    }
}

bool ShadeWall::Prepare(HWND owner, std::span<const ShadeShape> shapes) {
    if (shapes.empty() || !owner) {
        Hide();
        return false;
    }
    if (hwnd() && GetWindow(hwnd(), GW_OWNER) != owner && !ChangeOwner(owner)) {
        Destroy();  // Explorer has restarted
        visible_ = false;
        prepared_ = false;
    }
    if (!hwnd()) {
        if (!RegisterWindowClass(kClassName, 0, nullptr) ||
            !CreateNative(kClassName, kExStyle, WS_POPUP, owner)) {
            return false;
        }
        // Right above the desktop, never for a moment above other programs.
        placing_ = true;
        SetWindowPos(hwnd(), HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        placing_ = false;
    }

    float left = shapes[0].polygon[0].x;
    float top = shapes[0].polygon[0].y;
    float right = left;
    float bottom = top;
    const auto include = [&](float x, float y, float radius) {
        left = std::min(left, x - radius);
        top = std::min(top, y - radius);
        right = std::max(right, x + radius);
        bottom = std::max(bottom, y + radius);
    };
    for (const ShadeShape& shape : shapes) {
        for (const core::PointF& point : shape.polygon) {
            include(point.x, point.y, shape.outset);
        }
        if (shape.gripCenter) {
            include(shape.gripCenter->x, shape.gripCenter->y, shape.gripRadius);
        }
    }
    const int originX = static_cast<int>(std::floor(left)) - kMargin;
    const int originY = static_cast<int>(std::floor(top)) - kMargin;
    const int width = static_cast<int>(std::ceil(right)) + kMargin - originX;
    const int height = static_cast<int>(std::ceil(bottom)) + kMargin - originY;
    if (!layer_.Resize(width, height)) {
        return false;
    }
    PaintShade(layer_, POINT{originX, originY}, shapes);

    POINT position{originX, originY};
    SIZE size{width, height};
    POINT source{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, kShadeAlpha, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(hwnd(), nullptr, &position, &size, layer_.dc(), &source, 0, &blend,
                             ULW_ALPHA)) {
        return false;
    }
    prepared_ = true;
    return true;
}

void ShadeWall::Reveal() {
    if (prepared_ && !visible_ && hwnd()) {
        ShowWindow(hwnd(), SW_SHOWNOACTIVATE);
        visible_ = true;
    }
}

void ShadeWall::Hide() {
    if (visible_ && hwnd()) {
        ShowWindow(hwnd(), SW_HIDE);
    }
    visible_ = false;
    prepared_ = false;
    layer_.Release();  // a wall can take as much memory as the whole screen
}

void ShadeWall::SetOrderChangedHandler(std::function<void()> handler) {
    onOrderChanged_ = std::move(handler);
}

void ShadeWall::SetOrderChangingHandler(std::function<void(WINDOWPOS&)> handler) {
    onOrderChanging_ = std::move(handler);
}

LRESULT ShadeWall::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_MOUSEACTIVATE) {
        return MA_NOACTIVATE;
    }
    if (message == WM_WINDOWPOSCHANGING && onOrderChanging_ && !placing_) {
        // As with a photo: a move without SWP_NOOWNERZORDER is not the program's own.
        auto* position = reinterpret_cast<WINDOWPOS*>(lParam);
        if (!(position->flags & (SWP_NOZORDER | SWP_NOOWNERZORDER))) {
            onOrderChanging_(*position);
        }
    }
    if (message == WM_WINDOWPOSCHANGED && onOrderChanged_ &&
        !(reinterpret_cast<const WINDOWPOS*>(lParam)->flags & SWP_NOZORDER)) {
        onOrderChanged_();
    }
    return Window::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
