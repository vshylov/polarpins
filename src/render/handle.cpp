// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/handle.hpp"

#include <algorithm>

namespace gp = Gdiplus;

namespace polarpins::render {
namespace {

// The dot's share of the disc, as in a slider: 10, 12 and 8 pixels of a thumb of 18.
constexpr float kDotIdle = 10.0f / 18;
constexpr float kDotHot = 12.0f / 18;
constexpr float kDotDragged = 8.0f / 18;

// Logical pixels. The shadow fades over twice the blur, half of it under the
// handle, and lies lower than the handle by the offset.
constexpr float kShadowBlur = 2.0f;
constexpr float kShadowOffset = 1.0f;
static_assert(kShadowBlur + kShadowOffset == kHandleShadowReach);

gp::Color ToGdi(core::Color color) {
    return {color.a, color.r, color.g, color.b};
}

gp::RectF Around(core::PointF center, float radius) {
    return {center.x - radius, center.y - radius, radius * 2, radius * 2};
}

void DrawShadow(gp::Graphics& graphics, core::PointF center, float radius, float scale,
                std::uint8_t alpha) {
    const float blur = kShadowBlur * scale;
    const float outer = radius + blur;
    const core::PointF middle{center.x, center.y + kShadowOffset * scale};
    gp::GraphicsPath path;
    path.AddEllipse(Around(middle, outer));
    gp::PathGradientBrush brush(&path);
    brush.SetCenterPoint(gp::PointF(middle.x, middle.y));
    brush.SetCenterColor(gp::Color(alpha, 0, 0, 0));
    const gp::Color clear(0, 0, 0, 0);
    INT count = 1;
    brush.SetSurroundColors(&clear, &count);
    // Full strength up to where the fading begins.
    const float solid = std::max(radius - blur, 0.0f) / outer;
    brush.SetFocusScales(solid, solid);
    graphics.FillPath(&brush, &path);
}

}  // namespace

float HandleDotRadius(float discRadius, HandleState state) {
    switch (state) {
        case HandleState::Hot:
            return discRadius * kDotHot;
        case HandleState::Dragged:
            return discRadius * kDotDragged;
        default:
            return discRadius * kDotIdle;
    }
}

void DrawHandle(gp::Graphics& graphics, core::PointF center, float discRadius, float dotRadius,
                float scale, const HandleColors& colors) {
    const float rimmed = discRadius + kHandleRim * scale;
    if (colors.shadowAlpha != 0) {
        DrawShadow(graphics, center, rimmed, scale, colors.shadowAlpha);
    }
    // The rim is the part of a larger disc that the handle's own leaves in sight.
    gp::SolidBrush rim(ToGdi(colors.rim));
    graphics.FillEllipse(&rim, Around(center, rimmed));
    gp::SolidBrush disc(ToGdi(colors.disc));
    graphics.FillEllipse(&disc, Around(center, discRadius));
    if (dotRadius > 0) {
        gp::SolidBrush dot(ToGdi(colors.dot));
        graphics.FillEllipse(&dot, Around(center, dotRadius));
    }
}

}  // namespace polarpins::render
