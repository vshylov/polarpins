// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <string_view>
#include <vector>

#include "core/geometry.hpp"

namespace polarpins::core {

// One step along the outline of a shape. A curve is a cubic Bezier curve from
// the point before it, with two control points.
struct PathStep {
    enum class Kind { MoveTo, LineTo, CurveTo, Close };

    Kind kind = Kind::MoveTo;
    PointF control1;  // of a curve only
    PointF control2;  // of a curve only
    PointF point;     // where the step ends; nothing for Close
};

// The steps of the path data of SVG, the "d" of a path, so that a shape of the
// icon or of the site can be drawn from the same text. It reads the commands
// M, L, H, V, C, S, Q and Z, absolute or relative, which is all those drawings
// use. Every point comes out absolute, and a quadratic curve as the cubic one
// of the same shape.
//
// Data with a mistake, or with a command that is not read, gives no steps at
// all: a shape that is missing shows, and half a shape might not.
std::vector<PathStep> ParsePath(std::string_view data);

}  // namespace polarpins::core
