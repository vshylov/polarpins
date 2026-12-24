// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <vector>

#include "core/crop_model.hpp"
#include "core/geometry.hpp"
#include "core/pixel_buffer.hpp"
#include "core/window_placement.hpp"

namespace polarpins::core {

// The picture on the Crop Board's canvas. Coordinates are the canvas's client
// pixels. A picture smaller than the view is centered in it, a larger one is
// scrolled.
struct CropView {
    int imageWidth = 0;  // picture pixels
    int imageHeight = 0;
    double zoom = 1;
    int scrollX = 0;
    int scrollY = 0;
    int viewWidth = 0;  // client pixels
    int viewHeight = 0;

    int ZoomedWidth() const;
    int ZoomedHeight() const;
    ScreenRect ImageRect() const;
    // A rectangle in picture pixels, such as the selection.
    ScreenRect ToClient(const PixelRect& rect) const;
    PointF ToImage(ScreenPoint point) const;
};

// The same view at another zoom, with the point in the middle of the view kept
// there. The scroll position may need clamping to the scroll range afterwards.
CropView ZoomAroundCenter(const CropView& view, double zoom);

// The same view at another zoom, moved so that the point of the picture that was at `from` in
// the view is at `to`: where two fingers were on the picture, and where they are now. The scroll
// position may need clamping to the scroll range afterwards.
CropView ZoomAround(const CropView& view, double zoom, ScreenPoint from, ScreenPoint to);

// How far to scroll so that the point comes into the view.
ScreenPoint ScrollToReveal(const CropView& view, ScreenPoint point);

// The place of a handle on the edge of the selection: a corner, or the middle of a side.
ScreenPoint CropHandlePlace(const ScreenRect& selection, CropHandle handle);

// The box of a selection handle, of the given size: around its place on the
// selection's edge, but kept inside the picture and the room that the view
// shows around it, so that the edge of the view never cuts a handle.
ScreenRect CropHandleRect(const CropView& view, const ScreenRect& selection, CropHandle handle,
                          int size);

// The handle under the point. The target is larger than the box by slack on
// each side. Where targets overlap, the later handle in the order of
// CropHandle wins.
CropHandle CropHandleAt(const CropView& view, const ScreenRect& selection, ScreenPoint point,
                        int size, int slack);

// The handle that a finger means when it comes down at the point. A finger is far less exact
// than a pointer, and hides what it is on. So the target of each handle is its box with `reach`
// more on each side, and where targets overlap, the handle wins whose box has its middle
// nearest to the point. Inside the selection a target ends a quarter of the shorter side from
// the edge, however long the reach is: a finger can still move a small selection by its middle.
CropHandle CropHandleUnderFinger(const CropView& view, const ScreenRect& selection,
                                 ScreenPoint point, int size, int reach);

// Lines over the picture on the Crop Board that help to compose it, as in a
// camera's viewfinder. The values are those of the profile.
enum class CropGrid { Off = 0, Thirds = 1, GoldenRatio = 2 };

// A value from the profile, with one it does not know read as Off.
CropGrid CropGridFrom(int value);

// The lines of the grid over an area of the canvas, each `width` pixels thick:
// the vertical ones from left to right, then the horizontal ones from top to
// bottom. Each pair lies as far from the area's two edges.
std::vector<ScreenRect> CropGridLines(CropGrid grid, const ScreenRect& area, int width);

// The client height of a new Crop Board for a picture of the given aspect, at
// the given client width: the picture's own shape, no taller than maxHeight.
// A wide picture still gets at least half the width, even past maxHeight, and
// a tall one at most 1.2 times the width.
int CropBoardClientHeight(double aspect, int width, int maxHeight);

}  // namespace polarpins::core
