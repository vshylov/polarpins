// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "import_table.hpp"

namespace polarpins::test {

// Counts how often the code reads a pixel of a window, and not of a picture in memory, while this
// lives. Windows answers that only with the next picture of the desktop.
class PixelReads {
public:
    PixelReads() {
        ofWindows_ = 0;
        // Ready before the counting function is in place.
        if (void** const slot = ImportSlot("GetPixel")) {
            real_ = reinterpret_cast<Function>(*slot);
            ExchangeImport("GetPixel", reinterpret_cast<void*>(&Counted));
        }
    }
    ~PixelReads() {
        if (real_) {
            ExchangeImport("GetPixel", reinterpret_cast<void*>(real_));
            real_ = nullptr;
        }
    }
    PixelReads(const PixelReads&) = delete;
    PixelReads& operator=(const PixelReads&) = delete;

    bool on() const { return real_ != nullptr; }
    int ofWindows() const { return ofWindows_; }

private:
    using Function = COLORREF(WINAPI*)(HDC, int, int);

    static COLORREF WINAPI Counted(HDC dc, int x, int y) {
        if (WindowFromDC(dc)) {
            ++ofWindows_;
        }
        return real_(dc, x, y);
    }

    static inline Function real_ = nullptr;
    static inline int ofWindows_ = 0;
};

}  // namespace polarpins::test
