// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/touch.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(FingerTraceHasWhatWindowsMadeFromATouch) {
    FingerTrace trace;
    CHECK(!trace.Has(false, {10, 20}));
    CHECK(trace.Has(true, {10, 20}));
    CHECK(trace.Has(true, {40, 50}));
}

// The pointer rests where the finger left the screen, and Windows sends moves for it there
// that it does not mark.
TEST(FingerTraceHasThePointerThatRestsWhereTheFingerLeftIt) {
    FingerTrace trace;
    CHECK(trace.Has(true, {10, 20}));
    CHECK(trace.Has(true, {40, 50}));
    CHECK(trace.Has(false, {40, 50}));
    CHECK(trace.Has(false, {40, 50}));
}

TEST(FingerTraceEndsWhenAMouseMoves) {
    FingerTrace trace;
    CHECK(trace.Has(true, {40, 50}));
    CHECK(!trace.Has(false, {41, 50}));
    // Back where the finger was, the mouse is still a mouse.
    CHECK(!trace.Has(false, {40, 50}));
    CHECK(trace.Has(true, {40, 50}));
    CHECK(trace.Has(false, {40, 50}));
}

// A touch screen that is 3000 by 2000 of its units wide and high lies over a display of 1500 by
// 1000 pixels, which begins at 100 from the left: two of its units are a pixel.
TEST(ExactPlaceOfAFingerHasPartsOfAPixel) {
    const ScreenRect device{0, 0, 3000, 2000};
    const ScreenRect display{100, 0, 1600, 1000};
    const PointF at = ExactPlace({350, 120}, {501, 241}, device, display);
    CHECK_NEAR(at.x, 350.5, 1e-4);
    CHECK_NEAR(at.y, 120.5, 1e-4);
    // Windows may round the pixel either way.
    CHECK_NEAR(ExactPlace({351, 121}, {501, 241}, device, display).x, 350.5, 1e-4);
    CHECK_NEAR(ExactPlace({351, 120}, {502, 240}, device, display).x, 351, 1e-4);
}

// The fingers that a program injects have no screen, and a screen may be turned or lie over
// more than the display that it is said to: then the finer place is somewhere else, and the
// pixel is all that is known.
TEST(ExactPlaceOfAFingerIsItsPixelWhereTheScreenTellsOtherwise) {
    const ScreenRect device{0, 0, 3000, 2000};
    const ScreenRect display{100, 0, 1600, 1000};
    PointF at = ExactPlace({350, 120}, {510, 241}, device, display);
    CHECK_NEAR(at.x, 350, 1e-4);
    CHECK_NEAR(at.y, 120, 1e-4);
    at = ExactPlace({350, 120}, {501, 250}, device, display);
    CHECK_NEAR(at.x, 350, 1e-4);
    CHECK_NEAR(at.y, 120, 1e-4);
    at = ExactPlace({350, 120}, {501, 241}, {}, display);
    CHECK_NEAR(at.x, 350, 1e-4);
    at = ExactPlace({350, 120}, {501, 241}, device, {});
    CHECK_NEAR(at.y, 120, 1e-4);
}
