// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/crop_model.hpp"

#include <algorithm>
#include <cmath>

namespace polarpins::core {

PixelBuffer ApplyTransform(const PixelBuffer& image, PictureTransform transform) {
    if (image.empty()) {
        return image;
    }
    const int w = image.width;
    const int h = image.height;
    const bool swapped =
        transform == PictureTransform::RotateRight || transform == PictureTransform::RotateLeft;

    PixelBuffer result;
    result.width = swapped ? h : w;
    result.height = swapped ? w : h;
    result.pixels.resize(image.pixels.size());
    for (int y = 0; y < h; ++y) {
        const std::uint32_t* row = image.pixels.data() + static_cast<size_t>(y) * w;
        for (int x = 0; x < w; ++x) {
            int targetX = x;
            int targetY = y;
            switch (transform) {
                case PictureTransform::RotateRight:
                    targetX = h - 1 - y;
                    targetY = x;
                    break;
                case PictureTransform::RotateLeft:
                    targetX = y;
                    targetY = w - 1 - x;
                    break;
                case PictureTransform::FlipHorizontal:
                    targetX = w - 1 - x;
                    break;
                case PictureTransform::FlipVertical:
                    targetY = h - 1 - y;
                    break;
            }
            result.pixels[static_cast<size_t>(targetY) * result.width + targetX] = row[x];
        }
    }
    return result;
}

PixelRect TransformRect(const PixelRect& rect, int width, int height, PictureTransform transform) {
    switch (transform) {
        case PictureTransform::RotateRight:
            return {height - rect.y - rect.height, rect.x, rect.height, rect.width};
        case PictureTransform::RotateLeft:
            return {rect.y, width - rect.x - rect.width, rect.height, rect.width};
        case PictureTransform::FlipHorizontal:
            return {width - rect.x - rect.width, rect.y, rect.width, rect.height};
        case PictureTransform::FlipVertical:
            return {rect.x, height - rect.y - rect.height, rect.width, rect.height};
    }
    return rect;
}

void CropSelection::SetImageSize(int width, int height) {
    imageWidth_ = width;
    imageHeight_ = height;
    Clear();
}

void CropSelection::Clear() {
    start_ = {};
    end_ = {};
}

// The nearest point of the picture.
PointF CropSelection::Inside(PointF point) const {
    return {std::clamp(point.x, 0.0f, static_cast<float>(imageWidth_)),
            std::clamp(point.y, 0.0f, static_cast<float>(imageHeight_))};
}

PixelRect CropSelection::Bounds() const {
    PixelRect rect;
    rect.x = static_cast<int>(std::lround(std::min(start_.x, end_.x)));
    rect.y = static_cast<int>(std::lround(std::min(start_.y, end_.y)));
    rect.width = static_cast<int>(std::lround(std::max(start_.x, end_.x))) - rect.x;
    rect.height = static_cast<int>(std::lround(std::max(start_.y, end_.y))) - rect.y;
    return rect;
}

bool CropSelection::IsCropped() const {
    const PixelRect rect = Bounds();
    return rect.width > 0 && rect.height > 0;
}

void CropSelection::SetBounds(const PixelRect& rect) {
    start_ = Inside({static_cast<float>(rect.x), static_cast<float>(rect.y)});
    end_ =
        Inside({static_cast<float>(rect.x + rect.width), static_cast<float>(rect.y + rect.height)});
}

CropRatio CropSelection::Ratio() const {
    if (!IsCropped() || imageWidth_ <= 0 || imageHeight_ <= 0) {
        return {};
    }
    const PixelRect rect = Bounds();
    const float width = static_cast<float>(imageWidth_);
    const float height = static_cast<float>(imageHeight_);
    return {static_cast<float>(rect.x) / width, static_cast<float>(rect.y) / height,
            static_cast<float>(rect.width) / width, static_cast<float>(rect.height) / height};
}

void CropSelection::SetRatio(const CropRatio& ratio) {
    const double width = imageWidth_;
    const double height = imageHeight_;
    SetBounds({static_cast<int>(std::lround(width * ratio.x)),
               static_cast<int>(std::lround(height * ratio.y)),
               static_cast<int>(std::lround(width * ratio.width)),
               static_cast<int>(std::lround(height * ratio.height))});
}

bool CropSelection::HasAcceptableShape() const {
    if (!IsCropped()) {
        return IsAcceptableShape(imageWidth_, imageHeight_);
    }
    const PixelRect rect = Bounds();
    return IsAcceptableShape(rect.width, rect.height);
}

void CropSelection::BeginDraw(PointF point) {
    start_ = Inside(point);
    end_ = start_;
}

void CropSelection::ContinueDraw(PointF point) {
    end_ = Inside(point);
}

void CropSelection::BeginHandleDrag() {
    const PointF first{std::min(start_.x, end_.x), std::min(start_.y, end_.y)};
    const PointF second{std::max(start_.x, end_.x), std::max(start_.y, end_.y)};
    start_ = first;
    end_ = second;
}

void CropSelection::DragHandle(CropHandle handle, PointF point) {
    point = Inside(point);
    switch (handle) {
        case CropHandle::TopLeft:
        case CropHandle::MiddleLeft:
        case CropHandle::BottomLeft:
            start_.x = point.x;
            break;
        case CropHandle::TopRight:
        case CropHandle::MiddleRight:
        case CropHandle::BottomRight:
            end_.x = point.x;
            break;
        default:
            break;
    }
    switch (handle) {
        case CropHandle::TopLeft:
        case CropHandle::TopCenter:
        case CropHandle::TopRight:
            start_.y = point.y;
            break;
        case CropHandle::BottomLeft:
        case CropHandle::BottomCenter:
        case CropHandle::BottomRight:
            end_.y = point.y;
            break;
        default:
            break;
    }
}

void CropSelection::MoveBy(float dx, float dy) {
    BeginHandleDrag();
    const float width = end_.x - start_.x;
    const float height = end_.y - start_.y;
    start_.x =
        std::clamp(start_.x + dx, 0.0f, std::max(static_cast<float>(imageWidth_) - width, 0.0f));
    start_.y =
        std::clamp(start_.y + dy, 0.0f, std::max(static_cast<float>(imageHeight_) - height, 0.0f));
    end_.x = start_.x + width;
    end_.y = start_.y + height;
}

void CropSelection::Transform(PictureTransform transform) {
    const bool cropped = IsCropped();
    const PixelRect rect =
        cropped ? TransformRect(Bounds(), imageWidth_, imageHeight_, transform) : PixelRect{};
    if (transform == PictureTransform::RotateRight || transform == PictureTransform::RotateLeft) {
        std::swap(imageWidth_, imageHeight_);
    }
    if (cropped) {
        SetBounds(rect);
    } else {
        Clear();
    }
}

double FitZoom(int imageWidth, int imageHeight, int boardWidth, int boardHeight, int margin) {
    if (imageWidth <= 0 || imageHeight <= 0) {
        return 1;
    }
    const double zoom = static_cast<double>(boardWidth) / imageWidth <
                                static_cast<double>(boardHeight) / imageHeight
                            ? static_cast<double>(boardWidth - margin * 2) / imageWidth
                            : static_cast<double>(boardHeight - margin * 2) / imageHeight;
    return std::max(zoom, kMinCropZoom);
}

int TenthsOfPercent(double zoom) {
    return static_cast<int>(std::lround(zoom * 1000));
}

double ZoomByPixels(double zoom, int imageWidth, int imageHeight, int pixels) {
    const double side = std::max(imageWidth, imageHeight) * zoom;
    if (side <= 0) {
        return zoom;
    }
    return std::max(zoom * (side + pixels) / side, kMinCropZoom);
}

double ZoomByFingers(double zoom, double spread) {
    if (!(spread > 0)) {
        return zoom;
    }
    return std::clamp(zoom * spread, kMinCropZoom, std::max(zoom, kMaxFingerZoom));
}

int CoordinateToKeepInView(int pointerBefore, int pointerNow, int selectionStart, int selectionEnd,
                           int viewLength) {
    if (selectionEnd - selectionStart >= viewLength) {
        return pointerNow;
    }
    return pointerNow <= pointerBefore ? selectionStart : selectionEnd;
}

}  // namespace polarpins::core
