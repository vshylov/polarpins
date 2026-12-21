// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <atomic>

#include "import_table.hpp"

namespace polarpins::test {

// Counts how often the test program, and so the code of the program that is linked into it,
// has Windows shape and write a text by DrawTextW, for as long as this lives. Only one at a time.
// DrawTextW takes milliseconds for a text in a font that the process has not written in before,
// which no test can show by the clock.
class DrawTextCalls {
public:
    DrawTextCalls() {
        count_ = 0;
        // Ready before the counting function is in place.
        if (void** const slot = ImportSlot("DrawTextW")) {
            original_ = *slot;
            ExchangeImport("DrawTextW", reinterpret_cast<void*>(&Counted));
        }
    }
    ~DrawTextCalls() {
        if (original_) {
            ExchangeImport("DrawTextW", original_);
            original_ = nullptr;
        }
    }
    DrawTextCalls(const DrawTextCalls&) = delete;
    DrawTextCalls& operator=(const DrawTextCalls&) = delete;

    // False if the test program has no place for the function. Then nothing is counted.
    bool placed() const { return original_ != nullptr; }
    int count() const { return count_; }

private:
    using DrawText = int WINAPI(HDC, LPCWSTR, int, LPRECT, UINT);

    static int WINAPI Counted(HDC dc, LPCWSTR text, int length, LPRECT area, UINT format) {
        ++count_;
        return reinterpret_cast<DrawText*>(original_)(dc, text, length, area, format);
    }

    static inline std::atomic<int> count_{0};
    static inline void* original_ = nullptr;
};

}  // namespace polarpins::test
