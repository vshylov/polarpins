// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <span>
#include <vector>

#include "core/window_placement.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(CenterInKeepsWindowInside) {
    const ScreenRect outer{100, 100, 500, 400};
    CHECK((CenterIn(outer, 200, 100) == ScreenPoint{200, 200}));
    CHECK((CenterIn(outer, 600, 500) == ScreenPoint{100, 100}));
}

TEST(PlaceBesideChoosesWidestSide) {
    const ScreenRect outer{0, 0, 1000, 800};
    // More room on the right.
    CHECK((PlaceBeside(outer, {100, 300, 300, 500}, 200, 100) == ScreenPoint{300, 350}));
    // More room on the left.
    CHECK((PlaceBeside(outer, {700, 300, 900, 500}, 200, 100) == ScreenPoint{500, 350}));
    // More room below.
    CHECK((PlaceBeside(outer, {50, 20, 950, 120}, 200, 100) == ScreenPoint{400, 120}));
}

TEST(PlaceBesideStaysInsideOuterRect) {
    const ScreenRect outer{0, 0, 400, 300};
    const ScreenPoint point = PlaceBeside(outer, {0, 0, 400, 300}, 200, 100);
    CHECK(point.x >= 0 && point.x + 200 <= 400);
    CHECK(point.y >= 0 && point.y + 100 <= 300);
}

TEST(UnionHoldsEveryRect) {
    const std::vector<ScreenRect> rects{{100, 200, 300, 400}, {-50, 250, 150, 260}, {0, 0, 10, 10}};
    CHECK((UnionOf(rects) == ScreenRect{-50, 0, 300, 400}));
    CHECK((UnionOf(std::span(rects).first(1)) == rects.front()));
    CHECK(!UnionOf({}).has_value());
}
