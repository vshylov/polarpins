// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <vector>

#include "core/shading.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(ShadingKeepsStackOrderInBothGroups) {
    const std::vector<PhotoId> stack{5, 4, 3, 2, 1};
    const std::vector<PhotoId> attended{2, 4};
    const ShadedOrder order = SplitForShading(stack, attended);
    CHECK((order.lit == std::vector<PhotoId>{4, 2}));
    CHECK((order.dimmed == std::vector<PhotoId>{5, 3, 1}));
    CHECK(order.NeedsWall());
}

TEST(ShadingNeedsNoWallForNothingOrEverything) {
    const std::vector<PhotoId> stack{3, 2, 1};
    const std::vector<PhotoId> none;
    const std::vector<PhotoId> all{1, 2, 3};
    const std::vector<PhotoId> gone{9};
    CHECK(!SplitForShading(stack, none).NeedsWall());
    CHECK(!SplitForShading(stack, all).NeedsWall());
    CHECK(!SplitForShading(stack, gone).NeedsWall());
    CHECK((SplitForShading(stack, gone).lit == stack));
}
