// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <atomic>

#include "import_table.hpp"

namespace polarpins::test {

// A message window with an icon makes the sound that Windows has for it, on the hidden desktop
// as well, and whoever sits at the computer hears it. While this lives, the test program, and
// so the code of the program that is linked into it, makes none: the sounds are only counted.
// Only one at a time.
class MutedBeeps {
public:
    MutedBeeps() {
        count_ = 0;
        original_ = ExchangeImport("MessageBeep", reinterpret_cast<void*>(&Muted));
    }
    ~MutedBeeps() {
        if (original_) {
            ExchangeImport("MessageBeep", original_);
            original_ = nullptr;
        }
    }
    MutedBeeps(const MutedBeeps&) = delete;
    MutedBeeps& operator=(const MutedBeeps&) = delete;

    // False if the test program has no place for the function. Then the sounds are made, and
    // none is counted.
    bool placed() const { return original_ != nullptr; }
    int count() const { return count_; }

private:
    static BOOL WINAPI Muted(UINT) {
        ++count_;
        return TRUE;
    }

    static inline std::atomic<int> count_{0};
    static inline void* original_ = nullptr;
};

}  // namespace polarpins::test
