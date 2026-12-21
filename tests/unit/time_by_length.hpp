// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <algorithm>
#include <chrono>

namespace polarpins::test {

// Whether four times the length takes less than eight times as long: about
// four times is right, and 16 times is what looking through all the others for
// each one takes.
//
// Other work on the computer can only make a length take longer, and on a busy
// runner it once did so for the long one alone. So the shortest time of each
// length counts, over as many rounds as it takes to see that the growth is
// right.
inline bool TakesNoLongerThanItsLength(std::chrono::steady_clock::duration (*timeOf)(int),
                                       int length) {
    constexpr int kRounds = 5;
    auto few = std::chrono::steady_clock::duration::max();
    auto many = few;
    for (int round = 0; round < kRounds; ++round) {
        few = std::min(few, timeOf(length));
        many = std::min(many, timeOf(length * 4));
        if (many < few * 8) {
            return true;
        }
    }
    return false;
}

}  // namespace polarpins::test
