// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/touch.hpp"

#include <cmath>

namespace polarpins::core {

bool FingerTrace::Has(bool marked, ScreenPoint at) {
    if (marked) {
        left_ = at;
        return true;
    }
    if (left_ == at) {
        return true;
    }
    left_.reset();
    return false;
}

PointF ExactPlace(ScreenPoint pixel, ScreenPoint fine, const ScreenRect& device,
                  const ScreenRect& display) {
    const PointF whole{static_cast<float>(pixel.x), static_cast<float>(pixel.y)};
    if (device.width() <= 0 || device.height() <= 0 || display.width() <= 0 ||
        display.height() <= 0) {
        return whole;
    }
    const double x = display.left +
                     (static_cast<double>(fine.x) - device.left) * display.width() / device.width();
    const double y = display.top + (static_cast<double>(fine.y) - device.top) * display.height() /
                                       device.height();
    if (std::abs(x - pixel.x) > 1 || std::abs(y - pixel.y) > 1) {
        return whole;
    }
    return {static_cast<float>(x), static_cast<float>(y)};
}

}  // namespace polarpins::core
