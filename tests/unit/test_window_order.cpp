// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <vector>

#include "core/window_order.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

using Places = std::vector<size_t>;

size_t Moved(const std::vector<bool>& stays) {
    return static_cast<size_t>(std::ranges::count(stays, false));
}

// The row after the windows that do not stay were moved as the answer is meant: from the top
// place down, each right under the window of the place above it, and that of place 0 to the top.
Places AfterTheMoves(Places row, const std::vector<bool>& stays) {
    for (size_t place = 0; place < stays.size(); ++place) {
        if (stays[place]) {
            continue;
        }
        std::erase(row, place);
        const auto above = place == 0 ? row.begin() : std::ranges::find(row, place - 1) + 1;
        row.insert(above, place);
    }
    return row;
}

// The length of the longest run of windows in the right order, found by trying every choice.
size_t LongestRun(const Places& row) {
    size_t best = 0;
    for (size_t chosen = 0; chosen < (size_t{1} << row.size()); ++chosen) {
        size_t length = 0;
        size_t last = 0;
        bool rising = true;
        for (size_t i = 0; i < row.size() && rising; ++i) {
            if (!(chosen >> i & 1)) {
                continue;
            }
            rising = length == 0 || row[i] > last;
            last = row[i];
            ++length;
        }
        if (rising) {
            best = std::max(best, length);
        }
    }
    return best;
}

}  // namespace

TEST(WindowsInTheirOrderAllStay) {
    CHECK(WindowsThatStay(Places{}).empty());
    CHECK((WindowsThatStay(Places{0}) == std::vector<bool>{true}));
    CHECK(Moved(WindowsThatStay(Places{0, 1, 2, 3, 4})) == 0);
}

TEST(OneWindowOutOfPlaceIsTheOnlyOneToMove) {
    // The bottom window lies on top, as a photo that was brought forward for a while.
    CHECK((WindowsThatStay(Places{4, 0, 1, 2, 3}) ==
           std::vector<bool>{true, true, true, true, false}));
    // The top window lies at the bottom.
    CHECK((WindowsThatStay(Places{1, 2, 3, 4, 0}) ==
           std::vector<bool>{false, true, true, true, true}));
    // One from the middle lies on top, with another window under it, as a photo over the
    // layer that dims the others.
    CHECK((WindowsThatStay(Places{2, 5, 0, 1, 3, 4}) ==
           std::vector<bool>{true, true, false, true, true, false}));
}

TEST(WindowsInTheOppositeOrderAllMoveButOne) {
    CHECK(Moved(WindowsThatStay(Places{4, 3, 2, 1, 0})) == 4);
}

TEST(TheMovesGiveTheOrderAndAreAsFewAsItTakes) {
    // Every order of up to seven windows.
    for (size_t count = 1; count <= 7; ++count) {
        Places row(count);
        std::iota(row.begin(), row.end(), size_t{0});
        Places inOrder = row;
        bool allRight = true;
        bool allFew = true;
        do {
            const std::vector<bool> stays = WindowsThatStay(row);
            allRight = allRight && stays.size() == count && AfterTheMoves(row, stays) == inOrder;
            allFew = allFew && Moved(stays) == count - LongestRun(row);
        } while (std::ranges::next_permutation(row).found);
        CHECK(allRight);
        CHECK(allFew);
    }
}

TEST(PlacesThatAreNoOrderMoveEveryWindow) {
    // A place beyond the row: whoever asks has counted wrong, and nothing is taken for granted.
    CHECK(Moved(WindowsThatStay(Places{0, 1, 7})) == 3);
}
