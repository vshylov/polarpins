// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cstdlib>

#include "core/color_field.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

constexpr ScreenRect kField{10, 20, 265, 160};  // 255 wide, 140 high
constexpr ScreenRect kBar{10, 200, 369, 212};   // 359 wide

}  // namespace

TEST(ColorFieldSpreadsSaturationRightAndValueUp) {
    CHECK((SaturationValueAt(kField, {10, 20}) == SaturationValue{0, 255}));     // white
    CHECK((SaturationValueAt(kField, {265, 20}) == SaturationValue{255, 255}));  // the pure hue
    CHECK((SaturationValueAt(kField, {10, 160}) == SaturationValue{0, 0}));      // black
    CHECK((SaturationValueAt(kField, {265, 160}) == SaturationValue{255, 0}));
    // Half way down, the value is half: 127.5, counted from the top as 128.
    CHECK((SaturationValueAt(kField, {110, 90}) == SaturationValue{100, 127}));
}

TEST(ColorFieldTakesAPointOutsideForTheNearestInside) {
    CHECK((SaturationValueAt(kField, {-500, -500}) == SaturationValue{0, 255}));
    CHECK((SaturationValueAt(kField, {9000, 9000}) == SaturationValue{255, 0}));
    CHECK((SaturationValueAt(kField, {110, -3}) == SaturationValue{100, 255}));
    CHECK((SaturationValueAt(kField, {300, 90}) == SaturationValue{255, 127}));
}

TEST(ColorFieldMarkStandsWhereItsColorIsChosen) {
    CHECK((PointOfSaturationValue(kField, 0, 255) == ScreenPoint{10, 20}));
    CHECK((PointOfSaturationValue(kField, 255, 0) == ScreenPoint{265, 160}));
    CHECK((PointOfSaturationValue(kField, 100, 255) == ScreenPoint{110, 20}));
    // Values beyond the scale stay at its ends.
    CHECK((PointOfSaturationValue(kField, 999, -5) == ScreenPoint{265, 160}));
    // Pressing on the mark keeps the color, whatever the size of the field.
    const ScreenRect fields[] = {kField, {0, 0, 305, 175}, {3, 3, 491, 283}};
    for (const ScreenRect& field : fields) {
        for (int saturation = 0; saturation <= 255; saturation += 5) {
            for (int value = 0; value <= 255; value += 15) {
                const ScreenPoint mark = PointOfSaturationValue(field, saturation, value);
                // A field lower than 255 pixels cannot tell every value apart.
                const SaturationValue chosen = SaturationValueAt(field, mark);
                CHECK(chosen.saturation == saturation);
                CHECK(std::abs(chosen.value - value) <= (field.height() < 255 ? 1 : 0));
            }
        }
    }
}

TEST(HueBarRunsThroughAllHues) {
    CHECK(HueAt(kBar, 10) == 0);
    CHECK(HueAt(kBar, 369) == 359);
    CHECK(HueAt(kBar, 130) == 120);
    CHECK(HueAt(kBar, -100) == 0);
    CHECK(HueAt(kBar, 5000) == 359);
    CHECK(XOfHue(kBar, 0) == 10);
    CHECK(XOfHue(kBar, 359) == 369);
    CHECK(XOfHue(kBar, 120) == 130);
    CHECK(XOfHue(kBar, 400) == 369);
    CHECK(XOfHue(kBar, -1) == 10);
    // A narrower bar still reaches both ends.
    const ScreenRect narrow{0, 0, 244, 12};
    CHECK(HueAt(narrow, 0) == 0 && HueAt(narrow, 244) == 359);
    CHECK(HueAt(narrow, XOfHue(narrow, 180)) == 180);
}

TEST(ColorFieldWithoutAreaChoosesItsStart) {
    const ScreenRect empty{5, 5, 5, 5};
    CHECK((SaturationValueAt(empty, {50, 50}) == SaturationValue{0, 255}));
    CHECK((PointOfSaturationValue(empty, 200, 100) == ScreenPoint{5, 5}));
    CHECK(HueAt(empty, 50) == 0);
    CHECK(XOfHue(empty, 200) == 5);
}
