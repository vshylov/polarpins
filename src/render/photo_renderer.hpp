// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>
#include "core/photo.hpp"
#include "core/photo_layout.hpp"

#include "render/gdiplus.hpp"
#include "render/handle.hpp"
#include "win/layer_bitmap.hpp"

namespace polarpins::render {

// The grip of a photo that is being turned and resized: a handle on the middle
// of the photo's right edge, joined by a line to the center it turns around.
struct Grip {
    HandleState state = HandleState::Idle;
    HandleColors colors;
};

// Draws the photo into the layer, which must already match the layout's size.
// With a grip the photo is drawn as it is while being edited: plain, so that
// it is quick to draw again and again.
void RenderPhoto(win::LayerBitmap& layer, const core::PhotoLayout& layout,
                 const core::PhotoStyle& style, Gdiplus::Bitmap& picture, float angle,
                 const std::optional<Grip>& grip);

// How far the photo, apart from its shadow, is painted outside its background
// rectangle. The edge of the frame grows with the monitor's scale.
float PaintedOutset(const core::PhotoLayout& layout, const core::PhotoStyle& style);

}  // namespace polarpins::render
