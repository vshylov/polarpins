// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/geometry.hpp"
#include "core/photo.hpp"
#include "core/pixel_buffer.hpp"

namespace polarpins::core {

enum class PictureTransform { RotateRight, RotateLeft, FlipHorizontal, FlipVertical };

PixelBuffer ApplyTransform(const PixelBuffer& image, PictureTransform transform);
// The same rectangle after the picture of the given size has been transformed.
PixelRect TransformRect(const PixelRect& rect, int width, int height, PictureTransform transform);

enum class CropHandle {
    None,
    TopLeft,
    TopCenter,
    TopRight,
    MiddleLeft,
    MiddleRight,
    BottomLeft,
    BottomCenter,
    BottomRight,
};

// The selected part of a picture, in the picture's pixels. While a side is
// being dragged it may cross the opposite side, so the corners are not sorted.
// They are always inside the picture, however far outside the pointer goes.
class CropSelection {
public:
    void SetImageSize(int width, int height);
    int imageWidth() const { return imageWidth_; }
    int imageHeight() const { return imageHeight_; }

    void Clear();
    bool IsCropped() const;
    PixelRect Bounds() const;
    void SetBounds(const PixelRect& rect);

    // All zeros means the whole picture.
    CropRatio Ratio() const;
    void SetRatio(const CropRatio& ratio);
    // Whether a photo may show the selection, or the whole picture when
    // nothing is selected (IsAcceptableShape).
    bool HasAcceptableShape() const;

    void BeginDraw(PointF point);
    void ContinueDraw(PointF point);
    // Puts the corners in order, so that a handle maps to one side.
    void BeginHandleDrag();
    void DragHandle(CropHandle handle, PointF point);
    // Moves the selection without letting it leave the picture.
    void MoveBy(float dx, float dy);

    void Transform(PictureTransform transform);

private:
    PointF Inside(PointF point) const;

    int imageWidth_ = 0;
    int imageHeight_ = 0;
    PointF start_;
    PointF end_;
};

// The smallest zoom the board allows.
inline constexpr double kMinCropZoom = 0.01;

// The zoom at which the picture fits the board with a margin on each side.
double FitZoom(int imageWidth, int imageHeight, int boardWidth, int boardHeight, int margin);

// The zoom after the longer side of the zoomed picture changes by the given pixels.
double ZoomByPixels(double zoom, int imageWidth, int imageHeight, int pixels);

// As far as two fingers zoom in. The keys and the wheel go on from there, by 100 pixels a step.
inline constexpr double kMaxFingerZoom = 32;

// The zoom after two fingers on the picture have come this much farther apart: twice as far is
// twice the zoom. Fingers do not take the zoom beyond kMaxFingerZoom, nor back to it.
double ZoomByFingers(double zoom, double spread);

// The zoom in tenths of a percent. The status bar shows them as two whole numbers, for what
// stands between the two depends on the language.
int TenthsOfPercent(double zoom);

// While the selection is being moved, the coordinate along one axis that the
// view scrolls to show. A selection that fits in the view keeps its far edge
// in view when the pointer moves forward, and its near edge otherwise. A larger
// selection lets the view follow the pointer.
int CoordinateToKeepInView(int pointerBefore, int pointerNow, int selectionStart, int selectionEnd,
                           int viewLength);

}  // namespace polarpins::core
