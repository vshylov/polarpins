// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo_layout.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace polarpins::core {
namespace {

constexpr float kMinPictureAspect = 0.5f;
constexpr float kMaxPictureAspect = 1.5f;
// The grip's disc is as large as the thumb of a slider in the dialogs, 18
// logical pixels across, on every photo. If it grew with the width of the
// frame, the grips of two photos would differ, and a grip would change while
// it resizes its photo.
constexpr float kGripRadius = 9.0f;
// How far from the middle of the grip a finger still takes it, in logical pixels.
constexpr float kGripFingerReach = 22.0f;
constexpr float kBottomFactor = 1.9f;
constexpr float kTextHeightFactor = 2.0f;

// The frame keeps its widths, and the picture fills the room that it leaves. That room has
// the shape of the picture, but for an upright photo: its sides are rounded to whole pixels
// one by one, and its picture is stretched by a pixel at most.
RectF ComputePictureRect(const RectF& background, float frame, float bottom, float aspect,
                         bool framed) {
    if (!framed) {
        return background;
    }
    RectF picture{background.x + frame, background.y + frame, background.width - frame * 2,
                  background.height - frame * 2 - bottom};
    // A very tall or very wide picture keeps its shape, in the middle of the room.
    if (aspect < kMinPictureAspect) {
        const float width = picture.height * aspect;
        picture.x += (picture.width - width) / 2;
        picture.width = width;
    } else if (aspect > kMaxPictureAspect) {
        const float height = picture.width / aspect;
        picture.y += (picture.height - height) / 2;
        picture.height = height;
    }
    return picture;
}

RectF ComputeTextRect(const RectF& background, float frame, float bottom, int fontSize) {
    RectF text;
    text.width = background.width - frame * 2;
    text.height = frame * kTextHeightFactor / kMaxFontSize * static_cast<float>(fontSize);
    text.x = background.x + frame;
    text.y = background.bottom() - (bottom + frame) + (bottom - text.height + frame) / 2;
    return text;
}

PhotoPolygon ComputePolygon(const RectF& rect, float angle, PointF origin) {
    return {RotatePoint(angle, {rect.x, rect.y}, origin),
            RotatePoint(angle, {rect.x + rect.width / 2, rect.y}, origin),
            RotatePoint(angle, {rect.right(), rect.y}, origin),
            RotatePoint(angle, {rect.right(), rect.bottom()}, origin),
            RotatePoint(angle, {rect.x, rect.bottom()}, origin)};
}

float FrameOf(float side, const PhotoStyle& style) {
    return side / 100 * static_cast<float>(style.frameWidth);
}

// Whether the edges of a photo at this angle run along the rows and columns of pixels.
bool IsUpright(float angle) {
    return std::fmod(angle, 90.0f) == 0;
}

double NearestPixel(double value) {
    return std::floor(value + 0.5);
}

// The photo of the layout, moved and resized by half a pixel at most, for a photo that is
// upright. `line` is how far outside the photo the line lies that has to fall on whole pixels.
//
// The edge of a frame is a dark line with a light one inside it, each half of kFrameEdge wide.
// Smoothing mixes the two wherever the line between them falls inside a pixel: in the middle
// of one they give the color of the frame, and the edge is gone. Left where the center and
// the size put it, the edge would come and go from side to side and from size to size. With
// that line on whole pixels it looks the same everywhere, and at each scale it is as strong
// as the scale allows.
//
// The pixels are those of the screen, so the rounding is done there, straight from the center
// and the size of the photo. Nothing of the window takes part in it, whose size and origin
// change with the shadow: another shadow cannot move the photo.
RectF OnWholePixels(const PhotoPlacement& placement, PhotoSize photo, float line,
                    const PhotoLayout& layout) {
    if (std::fmod(placement.angle, 180.0f) != 0) {
        std::swap(photo.width, photo.height);  // it lies on its side
    }
    const double reach = photo.width / 2.0 + line;
    const double rise = photo.height / 2.0 + line;
    const double left = NearestPixel(placement.centerX - reach) + line - layout.originX;
    const double right = NearestPixel(placement.centerX + reach) - line - layout.originX;
    const double top = NearestPixel(placement.centerY - rise) + line - layout.originY;
    const double bottom = NearestPixel(placement.centerY + rise) - line - layout.originY;

    // Back to the photo before it is turned, which is what the layout describes.
    const PointF first = RotatePoint(
        -placement.angle, {static_cast<float>(left), static_cast<float>(top)}, layout.center);
    const PointF second = RotatePoint(
        -placement.angle, {static_cast<float>(right), static_cast<float>(bottom)}, layout.center);
    return {std::min(first.x, second.x), std::min(first.y, second.y), std::abs(second.x - first.x),
            std::abs(second.y - first.y)};
}

}  // namespace

PhotoSize ComputePhotoSize(float sideLength, const PhotoStyle& style, float pictureAspect) {
    const float frames = FrameOf(sideLength, style) * 2;
    const float bottom = FrameOf(sideLength, style) * kBottomFactor;
    float aspect = pictureAspect;
    if (style.frameWidth > 0) {
        aspect = std::clamp(aspect, kMinPictureAspect, kMaxPictureAspect);
    }
    // The side length leaves one side of the picture, the shape of the picture gives its other
    // side, and the frame goes around both again.
    if (aspect <= 1) {
        const float pictureHeight = sideLength - frames - bottom;
        return {pictureHeight * aspect + frames, sideLength};
    }
    const float pictureWidth = sideLength - frames;
    return {sideLength, pictureWidth / aspect + frames + bottom};
}

PhotoLayout ComputePhotoLayout(const PhotoPlacement& placement, const PhotoStyle& style,
                               float pictureAspect, float scale) {
    PhotoLayout layout;
    layout.scale = scale;

    const float side = placement.sideLength * scale;
    const bool framed = style.frameWidth > 0;
    layout.frame = FrameOf(side, style);
    layout.bottom = layout.frame * kBottomFactor;
    layout.shadow = static_cast<float>(style.shadowWidth) * scale;
    layout.gripRadius = kGripRadius * scale;

    // The window holds the photo and its shadow, half of whose width lies on every side.
    const PhotoSize photo = ComputePhotoSize(side, style, pictureAspect);
    const float width = photo.width + layout.shadow;
    const float height = photo.height + layout.shadow;

    const double radians = placement.angle * std::numbers::pi / 180.0;
    const float cosine = static_cast<float>(std::abs(std::cos(radians)));
    const float sine = static_cast<float>(std::abs(std::sin(radians)));
    const float rotatedWidth = width * cosine + height * sine;
    const float rotatedHeight = width * sine + height * cosine;
    // The grip lies on the photo's edge, half of it outside. An upright photo is moved onto
    // whole pixels, by half a pixel at most, and takes its grip along.
    const bool upright = IsUpright(placement.angle);
    const float margin = layout.gripRadius + kGripHalo * scale + (upright ? 0.5f : 0.0f);
    const float outerWidth = rotatedWidth + margin * 2;
    const float outerHeight = rotatedHeight + margin * 2;

    // The fractional part of the position stays inside the bitmap, otherwise
    // the photo would wobble by a pixel while being rotated.
    const double left = placement.centerX - outerWidth / 2.0;
    const double top = placement.centerY - outerHeight / 2.0;
    layout.originX = static_cast<int>(std::floor(left));
    layout.originY = static_cast<int>(std::floor(top));
    const float dx = static_cast<float>(left - layout.originX);
    const float dy = static_cast<float>(top - layout.originY);
    layout.width = static_cast<int>(std::ceil(outerWidth + dx));
    layout.height = static_cast<int>(std::ceil(outerHeight + dy));

    layout.center = {outerWidth / 2 + dx, outerHeight / 2 + dy};
    layout.backgroundRect = {layout.center.x - photo.width / 2, layout.center.y - photo.height / 2,
                             photo.width, photo.height};
    if (upright) {
        layout.backgroundRect =
            OnWholePixels(placement, photo, framed ? kFrameEdge * scale / 2 : 0, layout);
    }
    layout.shadowRect = Inflated(layout.backgroundRect, layout.shadow / 2);
    layout.pictureRect = ComputePictureRect(layout.backgroundRect, layout.frame, layout.bottom,
                                            pictureAspect, framed);
    layout.textRect =
        ComputeTextRect(layout.backgroundRect, layout.frame, layout.bottom, style.font.size);
    layout.gripPoint = {layout.backgroundRect.right(), layout.center.y};

    layout.innerPolygon = ComputePolygon(layout.backgroundRect, placement.angle, layout.center);
    layout.outerPolygon = layout.innerPolygon;
    for (PointF& point : layout.outerPolygon) {
        point.x += static_cast<float>(layout.originX);
        point.y += static_cast<float>(layout.originY);
    }
    return layout;
}

bool HitGrip(const PhotoLayout& layout, float angle, PointF point) {
    const PointF grip = RotatePoint(angle, layout.gripPoint, layout.center);
    return PolarRadius(grip.x, grip.y, point.x, point.y) <= layout.gripRadius;
}

bool GripIsUnderFinger(const PhotoLayout& layout, float angle, PointF point) {
    const float quarter = std::min(layout.backgroundRect.width, layout.backgroundRect.height) / 4;
    const float reach =
        std::max(layout.gripRadius, std::min(kGripFingerReach * layout.scale, quarter));
    const PointF grip = RotatePoint(angle, layout.gripPoint, layout.center);
    return PolarRadius(grip.x, grip.y, point.x, point.y) <= reach;
}

bool HitPhoto(const PhotoLayout& layout, PointF point) {
    return PointInPolygon(point, layout.innerPolygon);
}

}  // namespace polarpins::core
