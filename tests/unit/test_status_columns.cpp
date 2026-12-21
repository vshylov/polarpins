// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <vector>

#include "core/status_columns.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

using Columns = std::vector<StatusColumn>;

// A bar that is 600 wide, with its text from 12 to 588 and a gap of 12 after a
// text that has outgrown its column.
Columns Layout(const std::vector<int>& rightEdges, const std::vector<int>& textWidths) {
    return LayoutStatusColumns(12, rightEdges, textWidths, 12, 588);
}

}  // namespace

TEST(StatusColumnsEndWhereTheyWereGiven) {
    CHECK((Layout({132}, {70, 60}) == Columns{{12, 132}, {132, 588}}));
    CHECK((Layout({142, 222}, {100, 40, 200}) == Columns{{12, 142}, {142, 222}, {222, 588}}));
    // A text that ends a gap before the edge is the widest that fits.
    CHECK((Layout({132}, {108, 60}) == Columns{{12, 132}, {132, 588}}));
    // Nothing to show is no reason to move.
    CHECK((Layout({132}, {0, 0}) == Columns{{12, 132}, {132, 588}}));
}

TEST(StatusBarWithoutColumnsIsOneText) {
    CHECK((Layout({}, {900}) == Columns{{12, 588}}));
    CHECK(Layout({}, {}).empty());
}

TEST(StatusColumnGrowsForAWiderText) {
    // The column ends a gap after its text, so the next text does not touch it.
    CHECK((Layout({132}, {109, 60}) == Columns{{12, 133}, {133, 588}}));
    CHECK((Layout({132}, {200, 60}) == Columns{{12, 224}, {224, 588}}));
}

TEST(GrownStatusColumnMovesTheNextOnlyAsFarAsNeeded) {
    // The second column keeps its end while its own text still fits.
    CHECK((Layout({142, 240}, {150, 40, 10}) == Columns{{12, 174}, {174, 240}, {240, 588}}));
    // And gives it up when it does not: 174 + 40 + 12.
    CHECK((Layout({142, 202}, {150, 40, 10}) == Columns{{12, 174}, {174, 226}, {226, 588}}));
    // An empty column after a grown one takes no room at all.
    CHECK((Layout({142, 160}, {150, 0, 10}) == Columns{{12, 174}, {174, 174}, {174, 588}}));
}

TEST(StatusColumnsStopAtTheLimit) {
    CHECK((Layout({132}, {700, 60}) == Columns{{12, 588}, {588, 588}}));
    CHECK((Layout({700, 800}, {10, 10, 10}) == Columns{{12, 588}, {588, 588}, {588, 588}}));
}
