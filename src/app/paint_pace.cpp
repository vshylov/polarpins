// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/paint_pace.hpp"

#include <utility>

namespace polarpins::app {

PaintPace::PaintPace(Painter paint, Clock now) : paint_(std::move(paint)), now_(std::move(now)) {}

void PaintPace::Paint() {
    const auto now = now_();
    if (paintedAt_ && now - *paintedAt_ < kPaintingPause) {
        return;
    }
    if (paint_()) {
        paintedAt_ = now;
    }
}

}  // namespace polarpins::app
