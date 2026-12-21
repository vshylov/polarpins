// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/status_slider.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// A 600x28 bar at 96 DPI: the track runs from 463 to 559 at height 14.
StatusSliderLayout Layout() {
    return LayoutStatusSlider({0, 0, 600, 28}, 1, 96);
}

}  // namespace

TEST(SliderSitsAtTheRightEndOfTheBar) {
    const StatusSliderLayout layout = Layout();
    CHECK((layout.larger == ScreenRect{573, 8, 586, 21}));
    CHECK((layout.track == ScreenRect{463, 12, 559, 16}));
    CHECK((layout.smaller == ScreenRect{441, 10, 449, 18}));
    CHECK((layout.all == ScreenRect{429, 0, 600, 28}));
    CHECK(layout.centerY == 14);
}

TEST(SliderIsCenteredBelowTheHairline) {
    CHECK(LayoutStatusSlider({0, 0, 600, 28}, 2, 96).centerY == 15);
    CHECK(LayoutStatusSlider({0, 10, 600, 38}, 1, 96).centerY == 24);
}

TEST(SliderGrowsWithTheDisplayScale) {
    const StatusSliderLayout layout = LayoutStatusSlider({0, 0, 900, 42}, 1, 144);
    CHECK(layout.track.width() == 144);
    CHECK(layout.track.height() == 6);
    CHECK(layout.thumbSize == 24);
    CHECK(layout.larger.right == 900 - 21);
}

TEST(ThumbPositionsSpreadEvenlyAlongTheTrack) {
    const StatusSliderLayout layout = Layout();
    CHECK(SliderThumbCenter(layout, 6, 0) == 463);
    CHECK(SliderThumbCenter(layout, 6, 2) == 501);
    CHECK(SliderThumbCenter(layout, 6, 5) == 559);
    CHECK(SliderThumbCenter(layout, 1, 0) == 463);
}

TEST(PointerOnTheThumbGivesItsPosition) {
    const StatusSliderLayout layout = Layout();
    for (int count = 2; count <= 8; ++count) {
        for (int position = 0; position < count; ++position) {
            CHECK(SliderPositionAt(layout, count, SliderThumbCenter(layout, count, position)) ==
                  position);
        }
    }
}

TEST(PointerBeyondTheTrackGivesTheEnds) {
    const StatusSliderLayout layout = Layout();
    CHECK(SliderPositionAt(layout, 6, 0) == 0);
    CHECK(SliderPositionAt(layout, 6, 600) == 5);
    CHECK(SliderPositionAt(layout, 1, 500) == 0);
    // Halfway between two positions, the pointer takes the next one.
    CHECK(SliderPositionAt(layout, 5, 463 + 12) == 1);
    CHECK(SliderPositionAt(layout, 5, 463 + 11) == 0);
}

TEST(PressesOnTheMarksStepThePosition) {
    const StatusSliderLayout layout = Layout();
    CHECK(HitStatusSlider(layout, {445, 14}) == SliderPart::Smaller);
    CHECK(HitStatusSlider(layout, {437, 6}) == SliderPart::Smaller);  // within reach
    CHECK(HitStatusSlider(layout, {436, 14}) == SliderPart::None);
    CHECK(HitStatusSlider(layout, {580, 14}) == SliderPart::Larger);
    CHECK(HitStatusSlider(layout, {589, 24}) == SliderPart::Larger);
    CHECK(HitStatusSlider(layout, {590, 14}) == SliderPart::None);
}

TEST(PressesNearTheTrackGrabTheThumb) {
    const StatusSliderLayout layout = Layout();
    CHECK(HitStatusSlider(layout, {500, 14}) == SliderPart::Track);
    CHECK(HitStatusSlider(layout, {455, 0}) == SliderPart::Track);   // any height
    CHECK(HitStatusSlider(layout, {567, 27}) == SliderPart::Track);  // half a thumb beyond
    CHECK(HitStatusSlider(layout, {454, 14}) == SliderPart::None);
    CHECK(HitStatusSlider(layout, {568, 14}) == SliderPart::None);
    // Between the reach of a mark and the end of the track nothing happens.
    CHECK(HitStatusSlider(layout, {453, 14}) == SliderPart::None);
}

TEST(ThumbIsHotAroundItsCenter) {
    const StatusSliderLayout layout = Layout();
    CHECK((SliderThumbRect(layout, 6, 0, 16) == ScreenRect{455, 6, 471, 22}));
    CHECK(IsOverSliderThumb(layout, 6, 0, {453, 4}));
    CHECK(IsOverSliderThumb(layout, 6, 0, {472, 23}));
    CHECK(!IsOverSliderThumb(layout, 6, 0, {473, 14}));
    CHECK(!IsOverSliderThumb(layout, 6, 0, {463, 24}));
    CHECK(!IsOverSliderThumb(layout, 6, 5, {463, 14}));
}
