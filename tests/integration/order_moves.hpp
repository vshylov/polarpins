// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <atomic>
#include <mutex>
#include <vector>

#include "import_table.hpp"

namespace polarpins::test {

// Counts how often the test program, and so the code of the program that is linked into it,
// asks Windows to put a window at another place in the Z-order, for as long as this lives.
// Only one at a time. Each such move is a step that the screen can show, so a photo that sinks
// through a heap by moving every other photo over it is seen to do so: no test can show that
// by looking, since the order is right in the end either way.
class OrderMoves {
public:
    OrderMoves() {
        count_ = 0;
        windows_.clear();
        // Ready before the counting function is in place.
        if (void** const slot = ImportSlot("SetWindowPos")) {
            original_ = *slot;
            ExchangeImport("SetWindowPos", reinterpret_cast<void*>(&Counted));
        }
        // The moves that are asked for together count one by one.
        if (void** const slot = ImportSlot("DeferWindowPos")) {
            originalDeferred_ = *slot;
            ExchangeImport("DeferWindowPos", reinterpret_cast<void*>(&CountedDeferred));
        }
    }
    ~OrderMoves() {
        if (original_) {
            ExchangeImport("SetWindowPos", original_);
            original_ = nullptr;
        }
        if (originalDeferred_) {
            ExchangeImport("DeferWindowPos", originalDeferred_);
            originalDeferred_ = nullptr;
        }
    }
    OrderMoves(const OrderMoves&) = delete;
    OrderMoves& operator=(const OrderMoves&) = delete;

    // False if the test program has no place for the function. Then nothing is counted.
    bool placed() const { return original_ != nullptr; }
    // The moves since the last time that this was asked.
    int Take() const { return count_.exchange(0); }
    // The windows of all the moves, in the order in which Windows was asked for them. What it makes
    // of them can differ from one version of Windows to the next.
    std::vector<HWND> Windows() const {
        const std::lock_guard lock(mutex_);
        return windows_;
    }

private:
    static void Note(HWND window, UINT flags) {
        if (!(flags & SWP_NOZORDER)) {
            ++count_;
            const std::lock_guard lock(mutex_);
            windows_.push_back(window);
        }
    }

    using SetPos = BOOL WINAPI(HWND, HWND, int, int, int, int, UINT);

    static BOOL WINAPI Counted(HWND window, HWND after, int x, int y, int width, int height,
                               UINT flags) {
        Note(window, flags);
        return reinterpret_cast<SetPos*>(original_)(window, after, x, y, width, height, flags);
    }

    using DeferPos = HDWP WINAPI(HDWP, HWND, HWND, int, int, int, int, UINT);

    static HDWP WINAPI CountedDeferred(HDWP together, HWND window, HWND after, int x, int y,
                                       int width, int height, UINT flags) {
        Note(window, flags);
        return reinterpret_cast<DeferPos*>(originalDeferred_)(together, window, after, x, y, width,
                                                              height, flags);
    }

    static inline std::atomic<int> count_{0};
    static inline std::mutex mutex_;
    static inline std::vector<HWND> windows_;
    static inline void* original_ = nullptr;
    static inline void* originalDeferred_ = nullptr;
};

}  // namespace polarpins::test
