// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/crop_view.hpp"

#include <algorithm>
#include <cmath>

namespace polarpins::core {
namespace {

bool Contains(const ScreenRect& rect, ScreenPoint point) {
    return point.x >= rect.left && point.x < rect.right && point.y >= rect.top &&
           point.y < rect.bottom;
}

}  // namespace

int CropView::ZoomedWidth() const {
    return static_cast<int>(imageWidth * zoom);
}

int CropView::ZoomedHeight() const {
    return static_cast<int>(imageHeight * zoom);
}

ScreenRect CropView::ImageRect() const {
    const int width = ZoomedWidth();
    const int height = ZoomedHeight();
    const int left = std::max((viewWidth - width) / 2, 0) - scrollX;
    const int top = std::max((viewHeight - height) / 2, 0) - scrollY;
    return {left, top, left + width, top + height};
}

ScreenRect CropView::ToClient(const PixelRect& rect) const {
    const ScreenRect image = ImageRect();
    if (imageWidth <= 0 || imageHeight <= 0) {
        return {image.left, image.top, image.left, image.top};
    }
    const double factorX = static_cast<double>(image.width()) / imageWidth;
    const double factorY = static_cast<double>(image.height()) / imageHeight;
    // Each edge by itself, so that one of them stays where it is while the
    // opposite one is dragged.
    const auto x = [&](int pixel) {
        return image.left + static_cast<int>(std::lround(pixel * factorX));
    };
    const auto y = [&](int pixel) {
        return image.top + static_cast<int>(std::lround(pixel * factorY));
    };
    return {x(rect.x), y(rect.y), x(rect.x + rect.width), y(rect.y + rect.height)};
}

PointF CropView::ToImage(ScreenPoint point) const {
    if (imageWidth <= 0 || imageHeight <= 0) {
        return {};
    }
    const ScreenRect image = ImageRect();
    // A picture zoomed out below one pixel still maps to a point inside it.
    const double factorX = static_cast<double>(std::max(image.width(), 1)) / imageWidth;
    const double factorY = static_cast<double>(std::max(image.height(), 1)) / imageHeight;
    return {static_cast<float>((point.x - image.left) / factorX),
            static_cast<float>((point.y - image.top) / factorY)};
}

CropView ZoomAroundCenter(const CropView& view, double zoom) {
    const double centerX = (view.scrollX + view.viewWidth / 2.0) / std::max(view.ZoomedWidth(), 1);
    const double centerY =
        (view.scrollY + view.viewHeight / 2.0) / std::max(view.ZoomedHeight(), 1);
    CropView result = view;
    result.zoom = std::max(zoom, kMinCropZoom);
    result.scrollX = static_cast<int>(centerX * result.ZoomedWidth() - view.viewWidth / 2.0);
    result.scrollY = static_cast<int>(centerY * result.ZoomedHeight() - view.viewHeight / 2.0);
    return result;
}

CropView ZoomAround(const CropView& view, double zoom, ScreenPoint from, ScreenPoint to) {
    const PointF picture = view.ToImage(from);
    CropView result = view;
    result.zoom = std::max(zoom, kMinCropZoom);
    // Where the picture begins while it is smaller than the view, which then centers it.
    const int left = std::max((view.viewWidth - result.ZoomedWidth()) / 2, 0);
    const int top = std::max((view.viewHeight - result.ZoomedHeight()) / 2, 0);
    result.scrollX = static_cast<int>(std::lround(picture.x * result.zoom)) + left - to.x;
    result.scrollY = static_cast<int>(std::lround(picture.y * result.zoom)) + top - to.y;
    return result;
}

ScreenPoint ScrollToReveal(const CropView& view, ScreenPoint point) {
    ScreenPoint scroll;
    if (point.x < 0) {
        scroll.x = point.x;
    } else if (point.x > view.viewWidth) {
        scroll.x = point.x - view.viewWidth;
    }
    if (point.y < 0) {
        scroll.y = point.y;
    } else if (point.y > view.viewHeight) {
        scroll.y = point.y - view.viewHeight;
    }
    return scroll;
}

ScreenPoint CropHandlePlace(const ScreenRect& selection, CropHandle handle) {
    using H = CropHandle;
    int x = selection.left;
    if (handle == H::TopCenter || handle == H::BottomCenter) {
        x = (selection.left + selection.right) / 2;
    } else if (handle == H::TopRight || handle == H::MiddleRight || handle == H::BottomRight) {
        x = selection.right;
    }
    int y = selection.top;
    if (handle == H::MiddleLeft || handle == H::MiddleRight) {
        y = (selection.top + selection.bottom) / 2;
    } else if (handle == H::BottomLeft || handle == H::BottomCenter || handle == H::BottomRight) {
        y = selection.bottom;
    }
    return {x, y};
}

ScreenRect CropHandleRect(const CropView& view, const ScreenRect& selection, CropHandle handle,
                          int size) {
    const ScreenRect image = view.ImageRect();
    const ScreenPoint place = CropHandlePlace(selection, handle);
    int x = place.x;
    int y = place.y;
    // A picture smaller than the view has room around it, a larger one ends
    // where the view does or beyond.
    const ScreenRect room{std::min(image.left, 0), std::min(image.top, 0),
                          std::max(image.right, view.viewWidth),
                          std::max(image.bottom, view.viewHeight)};
    x = std::clamp(x - size / 2, room.left, std::max(room.right - size, room.left));
    y = std::clamp(y - size / 2, room.top, std::max(room.bottom - size, room.top));
    return {x, y, x + size, y + size};
}

CropHandle CropHandleAt(const CropView& view, const ScreenRect& selection, ScreenPoint point,
                        int size, int slack) {
    CropHandle found = CropHandle::None;
    for (int i = static_cast<int>(CropHandle::TopLeft);
         i <= static_cast<int>(CropHandle::BottomRight); ++i) {
        const auto handle = static_cast<CropHandle>(i);
        const ScreenRect box = CropHandleRect(view, selection, handle, size);
        if (Contains({box.left - slack, box.top - slack, box.right + slack, box.bottom + slack},
                     point)) {
            found = handle;
        }
    }
    return found;
}

CropHandle CropHandleUnderFinger(const CropView& view, const ScreenRect& selection,
                                 ScreenPoint point, int size, int reach) {
    if (Contains(selection, point)) {
        const int quarter = std::min(selection.width(), selection.height()) / 4;
        reach = std::clamp(quarter - size / 2, 0, reach);
    }
    CropHandle found = CropHandle::None;
    long long nearest = 0;
    for (int i = static_cast<int>(CropHandle::TopLeft);
         i <= static_cast<int>(CropHandle::BottomRight); ++i) {
        const auto handle = static_cast<CropHandle>(i);
        const ScreenRect box = CropHandleRect(view, selection, handle, size);
        if (!Contains({box.left - reach, box.top - reach, box.right + reach, box.bottom + reach},
                      point)) {
            continue;
        }
        // Twice as far as it is, so that the middle of a box needs no half.
        const long long x = 2LL * point.x - box.left - box.right;
        const long long y = 2LL * point.y - box.top - box.bottom;
        const long long distance = x * x + y * y;
        // As far from two of them, the later one wins, as under a pointer.
        if (found == CropHandle::None || distance <= nearest) {
            found = handle;
            nearest = distance;
        }
    }
    return found;
}

CropGrid CropGridFrom(int value) {
    switch (value) {
        case static_cast<int>(CropGrid::Thirds):
            return CropGrid::Thirds;
        case static_cast<int>(CropGrid::GoldenRatio):
            return CropGrid::GoldenRatio;
        default:
            return CropGrid::Off;
    }
}

std::vector<ScreenRect> CropGridLines(CropGrid grid, const ScreenRect& area, int width) {
    // Of the line nearer to the start of the area: the other one is its mirror.
    double fraction = 0;
    if (grid == CropGrid::Thirds) {
        fraction = 1.0 / 3;
    } else if (grid == CropGrid::GoldenRatio) {
        fraction = 1 - 2 / (1 + std::sqrt(5.0));  // 1 - 1/φ, about 0.382
    }
    if (fraction == 0 || width <= 0 || area.width() <= 0 || area.height() <= 0) {
        return {};
    }
    const auto offset = [&](int length) {
        return static_cast<int>(std::lround(length * fraction - width / 2.0));
    };
    const int x = offset(area.width());
    const int y = offset(area.height());
    return {
        {area.left + x, area.top, area.left + x + width, area.bottom},
        {area.right - x - width, area.top, area.right - x, area.bottom},
        {area.left, area.top + y, area.right, area.top + y + width},
        {area.left, area.bottom - y - width, area.right, area.bottom - y},
    };
}

int CropBoardClientHeight(double aspect, int width, int maxHeight) {
    if (aspect >= 1) {
        return static_cast<int>(
            std::max(std::min(width / aspect, static_cast<double>(maxHeight)), width / 2.0));
    }
    return static_cast<int>(
        std::min({width / aspect, width * 1.2, static_cast<double>(maxHeight)}));
}

}  // namespace polarpins::core
