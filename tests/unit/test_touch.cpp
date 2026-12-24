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
