// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "import_table.hpp"

namespace polarpins::test {

// Where the pointer is, as the code of the program asks Windows with GetCursorPos. A photo
// that is dragged follows that place and not the one in the messages of the mouse, and a test
// must not move the pointer of whoever sits at the computer. While this lives, the test
// program, and so the code of the program that is linked into it, gets the place that the test
// has named last. Only one at a time, and on one thread.
class PointerPlace {
public:
    PointerPlace() {
        place_ = {};
        original_ = ExchangeImport("GetCursorPos", reinterpret_cast<void*>(&Named));
    }
    ~PointerPlace() {
        if (original_) {
            ExchangeImport("GetCursorPos", original_);
            original_ = nullptr;
        }
    }
    PointerPlace(const PointerPlace&) = delete;
    PointerPlace& operator=(const PointerPlace&) = delete;

    // False if the test program has no place for the function. Then the code asks Windows.
    bool placed() const { return original_ != nullptr; }
    void MoveTo(POINT place) const { place_ = place; }

private:
    static BOOL WINAPI Named(LPPOINT place) {
        *place = place_;
        return TRUE;
    }

    static inline POINT place_{};
    static inline void* original_ = nullptr;
};

}  // namespace polarpins::test
