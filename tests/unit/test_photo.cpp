// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(SideLengthIsClamped) {
    CHECK_NEAR(ClampSideLength(10, 0), kMinSideLength, 1e-6);
    CHECK_NEAR(ClampSideLength(5000, 0), 5000, 1e-6);
    CHECK_NEAR(ClampSideLength(500, 384), 384, 1e-6);
    CHECK_NEAR(ClampSideLength(100, 50), kMinSideLength, 1e-6);
}

TEST(PhotoIsAtMostFourTimesAsLongAsItIsWide) {
    CHECK(kMaxSideRatio == 4);
    for (const bool upright : {false, true}) {
        const auto acceptable = [upright](int longSide, int shortSide) {
            return upright ? IsAcceptableShape(shortSide, longSide)
                           : IsAcceptableShape(longSide, shortSide);
        };
        const wchar_t* what = upright ? L"upright" : L"lying";
        CHECK_FOR(acceptable(1, 1), what);
        CHECK_FOR(acceptable(400, 100), what);
        CHECK_FOR(!acceptable(401, 100), what);
        CHECK_FOR(acceptable(4, 1), what);
        CHECK_FOR(!acceptable(5, 1), what);
        // Sizes whose product would not fit an int.
        CHECK_FOR(acceptable(2'000'000'000, 500'000'000), what);
        CHECK_FOR(!acceptable(2'000'000'000, 499'999'999), what);
    }
    // A picture without pixels has no shape at all.
    CHECK(!IsAcceptableShape(0, 0));
    CHECK(!IsAcceptableShape(0, 10));
    CHECK(!IsAcceptableShape(10, -1));
}
