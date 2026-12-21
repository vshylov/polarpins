// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/scaling.hpp"
#include "core/value_slider.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// A 140x26 control at 96 DPI, just high enough for the thumb and its focus
// mark: the track runs from 4 to 136 at height 13, and the center of the thumb
// travels from 13 to 127.
ValueSliderLayout Layout() {
    return LayoutValueSlider({0, 0, 140, 26}, 96);
}

// Whether the mark of the focus around the thumb lies within the control.
bool MarkFits(const ValueSliderLayout& layout, int width, int height) {
    for (const int value : {0, 10}) {
        const ScreenRect thumb = ValueSliderThumbRect(layout, 0, 10, value, layout.thumbSize);
        if (thumb.left - layout.focusReach < 0 || thumb.right + layout.focusReach > width ||
            thumb.top - layout.focusReach < 0 || thumb.bottom + layout.focusReach > height) {
            return false;
        }
    }
    return true;
}

}  // namespace

TEST(ValueSliderLeavesRoomForTheFocusMark) {
    const ValueSliderLayout layout = Layout();
    CHECK((layout.track == ScreenRect{4, 11, 136, 15}));
    CHECK(layout.centerY == 13);
    CHECK(layout.thumbSize == 18);
    CHECK(layout.focusReach == 4);
    const ScreenRect thumb = ValueSliderThumbRect(layout, 0, 10, 0, layout.thumbSize);
    CHECK(thumb.top - layout.focusReach == 0);
    CHECK(thumb.bottom + layout.focusReach == 26);
    CHECK(thumb.left - layout.focusReach == 0);
}

TEST(ValueSliderOfTheStandardHeightHoldsTheWholeMarkAtEveryScale) {
    for (int dpi = 96; dpi <= 384; dpi += 6) {
        // A dialog rounds the height up or down, depending on where the control lies.
        const int scaled = kValueSliderHeight * dpi / 96;
        for (const int height : {scaled, scaled + 1}) {
            const ValueSliderLayout layout = LayoutValueSlider({0, 0, 300, height}, dpi);
            CHECK(layout.focusReach == ScaleForDpi(kValueSliderFocusReach, dpi));
            CHECK(MarkFits(layout, 300, height));
        }
    }
}

TEST(ValueSliderDrawsTheMarkCloserInALowControl) {
    // At 125% the thumb is 23 and the reach 5, which makes 33, one pixel more
    // than 26 logical pixels may come to. The mark used to be cut at the bottom.
    const ValueSliderLayout low = LayoutValueSlider({0, 0, 171, 32}, 120);
    CHECK(low.thumbSize == 23);
    CHECK(low.focusReach == 4);
    CHECK(MarkFits(low, 171, 32));
    CHECK(LayoutValueSlider({0, 0, 171, 33}, 120).focusReach == 5);
    // Without any room there is no mark, and the track spans the control.
    const ValueSliderLayout flat = LayoutValueSlider({0, 0, 171, 20}, 120);
    CHECK(flat.focusReach == 0);
    CHECK(flat.track.left == 0 && flat.track.right == 171);
}

TEST(ValueSliderGrowsWithTheDisplayScale) {
    const ValueSliderLayout layout = LayoutValueSlider({0, 0, 210, 39}, 144);
    CHECK(layout.thumbSize == 27);
    CHECK(layout.focusReach == 6);
    CHECK(layout.track.left == 6 && layout.track.right == 204);
    CHECK(layout.track.height() == 6);
    CHECK(layout.centerY == 19);
}

TEST(ValueSliderIsCenteredInItsControl) {
    const ValueSliderLayout layout = LayoutValueSlider({10, 20, 150, 60}, 96);
    CHECK(layout.centerY == 40);
    CHECK((layout.track == ScreenRect{14, 38, 146, 42}));
}

TEST(ValueSliderThumbStaysWithinTheTrack) {
    const ValueSliderLayout layout = Layout();
    CHECK(ValueSliderThumbCenter(layout, 0, 10, 0) == 13);
    CHECK(ValueSliderThumbCenter(layout, 0, 10, 5) == 70);
    CHECK(ValueSliderThumbCenter(layout, 0, 10, 10) == 127);
    CHECK(ValueSliderThumbRect(layout, 0, 10, 0, 18).left == layout.track.left);
    CHECK(ValueSliderThumbRect(layout, 0, 10, 10, 18).right == layout.track.right);
    // The range may start anywhere.
    CHECK(ValueSliderThumbCenter(layout, 8, 28, 8) == 13);
    CHECK(ValueSliderThumbCenter(layout, 8, 28, 18) == 70);
    CHECK(ValueSliderThumbCenter(layout, -5, 5, 0) == 70);
}

TEST(ValueSliderTreatsAValueOutsideTheRangeAsItsEnd) {
    const ValueSliderLayout layout = Layout();
    CHECK(ValueSliderThumbCenter(layout, 0, 10, -3) == 13);
    CHECK(ValueSliderThumbCenter(layout, 0, 10, 99) == 127);
}

TEST(ValueSliderWithOneValueKeepsTheThumbAtTheStart) {
    const ValueSliderLayout layout = Layout();
    CHECK(ValueSliderThumbCenter(layout, 4, 4, 4) == 13);
    CHECK(ValueSliderThumbCenter(layout, 4, 3, 4) == 13);
    CHECK(ValueSliderValueAt(layout, 4, 4, 100) == 4);
    CHECK(ValueSliderValueAt(layout, 4, 3, 100) == 4);
}

TEST(ValueSliderPointerOnTheThumbGivesItsValue) {
    const ValueSliderLayout layout = Layout();
    for (int maximum = 1; maximum <= 20; ++maximum) {
        for (int value = -2; value <= maximum; ++value) {
            CHECK(ValueSliderValueAt(layout, -2, maximum,
                                     ValueSliderThumbCenter(layout, -2, maximum, value)) == value);
        }
    }
}

TEST(ValueSliderPointerBeyondTheTrackGivesTheEnds) {
    const ValueSliderLayout layout = Layout();
    CHECK(ValueSliderValueAt(layout, 0, 10, -100) == 0);
    CHECK(ValueSliderValueAt(layout, 0, 10, 0) == 0);
    CHECK(ValueSliderValueAt(layout, 0, 10, 139) == 10);
    CHECK(ValueSliderValueAt(layout, 0, 10, 1000) == 10);
    CHECK(ValueSliderValueAt(layout, 3, 7, 1000) == 7);
}

TEST(ValueSliderPointerBetweenTwoValuesTakesTheNearer) {
    const ValueSliderLayout layout = Layout();
    // With three values the thumb stops at 13, 70 and 127.
    CHECK(ValueSliderValueAt(layout, 0, 2, 41) == 0);
    CHECK(ValueSliderValueAt(layout, 0, 2, 42) == 1);
    CHECK(ValueSliderValueAt(layout, 0, 2, 98) == 1);
    CHECK(ValueSliderValueAt(layout, 0, 2, 99) == 2);
}

TEST(ValueSliderTooNarrowForItsThumbStaysAtTheStart) {
    const ValueSliderLayout layout = LayoutValueSlider({0, 0, 20, 26}, 96);
    CHECK(layout.track.width() == 12);
    CHECK(ValueSliderThumbCenter(layout, 0, 10, 10) == 13);
    CHECK(ValueSliderValueAt(layout, 0, 10, 19) == 0);
}

TEST(ValueSliderThumbIsHotInsideItsSquare) {
    const ValueSliderLayout layout = Layout();
    CHECK((ValueSliderThumbRect(layout, 0, 10, 0, 10) == ScreenRect{8, 8, 18, 18}));
    CHECK((ValueSliderThumbRect(layout, 0, 10, 5, 18) == ScreenRect{61, 4, 79, 22}));
    CHECK(IsOverValueSliderThumb(layout, 0, 10, 5, {70, 13}));
    CHECK(IsOverValueSliderThumb(layout, 0, 10, 5, {61, 4}));
    CHECK(IsOverValueSliderThumb(layout, 0, 10, 5, {78, 21}));
    CHECK(!IsOverValueSliderThumb(layout, 0, 10, 5, {60, 13}));
    CHECK(!IsOverValueSliderThumb(layout, 0, 10, 5, {79, 13}));
    CHECK(!IsOverValueSliderThumb(layout, 0, 10, 5, {70, 3}));
    CHECK(!IsOverValueSliderThumb(layout, 0, 10, 5, {70, 22}));
    CHECK(!IsOverValueSliderThumb(layout, 0, 10, 0, {70, 13}));
}
