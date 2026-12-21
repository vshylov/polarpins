// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/scaling.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(ScalingRoundsLikeMulDiv) {
    CHECK(MulDivRounded(5, 1, 2) == 3);
    CHECK(MulDivRounded(-5, 1, 2) == -3);
    CHECK(MulDivRounded(4, 1, 3) == 1);
    CHECK(ScaleForDpi(13, 144) == 20);
    CHECK(ScaleForDpi(1, 120) == 1);
    CHECK(ScaleForDpi(2, 120) == 3);
    CHECK(ScaleForDpi(100, 96) == 100);
}
