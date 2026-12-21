// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <functional>
#include <optional>
#include <span>

#include "core/geometry.hpp"
#include "core/photo.hpp"
#include "core/photo_layout.hpp"
#include "win/layer_bitmap.hpp"
#include "win/window.hpp"

namespace polarpins::ui {

// A dimmed photo, in screen coordinates.
struct ShadeShape {
    core::PhotoPolygon polygon;
    float outset = 0;  // how far the photo is painted outside the polygon
    std::optional<core::PointF> gripCenter;
    float gripRadius = 0;
};

// The silhouette of a photo window's photo, drawn as the photo window draws it.
ShadeShape ShadeShapeOf(const core::PhotoLayout& layout, const core::PhotoStyle& style, float angle,
                        bool showGrip);

// Paints the silhouettes in black into the layer. The origin is the screen
// position of the layer's top-left corner.
void PaintShade(win::LayerBitmap& layer, POINT origin, std::span<const ShadeShape> shapes);

// A translucent layer of photo silhouettes. It lies between the photos being
// edited and the others and lets the mouse through. Like the photos, it is
// owned by the desktop, so Win+D does not hide it.
class ShadeWall final : public win::Window {
public:
    ShadeWall() = default;

    // Draws the shapes. A wall that was not shown stays hidden until Reveal: shown where it
    // happens to lie in the Z-order, it would dim for a moment whatever is under that place.
    // So it is drawn, put between the photos, and then shown.
    bool Prepare(HWND owner, std::span<const ShadeShape> shapes);
    void Reveal();
    void Hide();
    // Drawn, and shown or about to be: it has its place among the photos.
    bool prepared() const { return prepared_; }
    bool visible() const { return visible_; }

    // Runs when the wall has another place in the Z-order, whoever has put it there.
    void SetOrderChangedHandler(std::function<void()> handler);
    // Runs when somebody else is about to give the wall another place in the Z-order, as
    // Windows does with all that the desktop owns. Setting SWP_NOZORDER in the position keeps
    // the wall where it is.
    void SetOrderChangingHandler(std::function<void(WINDOWPOS&)> handler);

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    win::LayerBitmap layer_;
    std::function<void()> onOrderChanged_;
    std::function<void(WINDOWPOS&)> onOrderChanging_;
    bool prepared_ = false;
    bool visible_ = false;
    bool placing_ = false;  // the wall itself is choosing its place in the Z-order
};

}  // namespace polarpins::ui
