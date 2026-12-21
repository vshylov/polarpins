// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>

#include "core/color.hpp"
#include "core/geometry.hpp"
#include "render/gdiplus.hpp"

namespace polarpins::render {

// A handle is a point on a picture that the user drags: the grip that turns a
// photo, a corner of the Crop Board's selection. It looks like the thumb of a
// slider in the dialogs, a light disc with a dot in the accent color. Unlike
// a thumb it lies on any picture at all, so a thin dark rim and a soft shadow
// set it apart from a light one, and the disc itself from a dark one.
struct HandleColors {
    core::Color disc{255, 255, 255, 255};
    core::Color rim{76, 0, 0, 0};
    core::Color dot{255, 0, 95, 184};
    std::uint8_t shadowAlpha = 102;  // 0 leaves the shadow out
};

enum class HandleState { Idle, Hot, Dragged };

// Logical pixels: the rim around the disc, and how far the shadow shows
// beyond the rim.
inline constexpr float kHandleRim = 1.0f;
inline constexpr float kHandleShadowReach = 3.0f;

// The dot of a handle with a disc of the given radius. As in a slider, it
// grows under the pointer and shrinks while the handle is dragged.
float HandleDotRadius(float discRadius, HandleState state);

// Draws a handle upright around the point: the shadow falls straight down, so
// the graphics must not be turned. A dot radius of 0 leaves the dot out.
void DrawHandle(Gdiplus::Graphics& graphics, core::PointF center, float discRadius, float dotRadius,
                float scale, const HandleColors& colors);

}  // namespace polarpins::render
