// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>

namespace polarpins::test {

// While one of these lives, the program is refused memory as it is when a picture is too large
// for the computer: `operator new` throws std::bad_alloc. That goes for every thread, so a test
// has one of them at a time. Only what is asked for in pieces of at least `atLeast` bytes
// counts, so that the test and the small things of the code go on as usual. What Windows
// allocates for itself, as WIC and GDI+ do, is not seen here.
class RefusedMemory {
public:
    // For `which`: every piece that counts is refused.
    static constexpr std::size_t kEvery = static_cast<std::size_t>(-1);

    // Refuses the piece with this number among those that count, 0 for the first, and no other.
    // Counting up from 0 until nothing is refused any more takes the code through every place
    // where it asks for much memory.
    RefusedMemory(std::size_t atLeast, std::size_t which);
    ~RefusedMemory();
    RefusedMemory(const RefusedMemory&) = delete;
    RefusedMemory& operator=(const RefusedMemory&) = delete;

    // How many pieces that count were asked for, refused or not.
    std::size_t asked() const;
    // How many of them were refused.
    std::size_t refused() const;
};

}  // namespace polarpins::test
