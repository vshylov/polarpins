// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <dwmapi.h>

#include <algorithm>
#include <iterator>
#include <mutex>
#include <vector>

#include "import_table.hpp"
#include "test_framework.hpp"

namespace polarpins::test {

// Notes when the code of the program tells Windows to draw no frame around a window or to draw
// one again, and whether the window could be seen at that moment. Only one at a time. Windows hears
// none of it, and the test says whether it is one that has the thin border of Windows 11, so a
// test is the same on Windows 10. What this is good for, no test can show: Windows draws the frame
// in the corner of the screen for one picture now and then, and a hidden desktop has no pictures
// at all.
class FrameDrawing {
public:
    struct Asked {
        HWND window;
        DWMNCRENDERINGPOLICY policy;
        bool visible;
    };

    enum class Windows { HasThinBorders, HasNone };

    explicit FrameDrawing(Windows windows = Windows::HasThinBorders) {
        {
            const std::lock_guard lock(mutex_);
            asked_.clear();
            windows_ = windows;
        }
        set_ = ExchangeImport("DwmSetWindowAttribute", reinterpret_cast<void*>(&Noted));
        get_ = ExchangeImport("DwmGetWindowAttribute", reinterpret_cast<void*>(&Answered));
    }
    ~FrameDrawing() {
        if (set_) {
            ExchangeImport("DwmSetWindowAttribute", set_);
            set_ = nullptr;
        }
        if (get_) {
            ExchangeImport("DwmGetWindowAttribute", get_);
            get_ = nullptr;
        }
    }
    FrameDrawing(const FrameDrawing&) = delete;
    FrameDrawing& operator=(const FrameDrawing&) = delete;

    // False if the test program has no place for the functions. Then nothing is noted.
    bool placed() const { return set_ && get_; }

    std::vector<Asked> Of(HWND window) const {
        const std::lock_guard lock(mutex_);
        std::vector<Asked> found;
        std::ranges::copy_if(asked_, std::back_inserter(found),
                             [window](const Asked& asked) { return asked.window == window; });
        return found;
    }

private:
    static HRESULT WINAPI Noted(HWND window, DWORD attribute, LPCVOID value, DWORD size) {
        const std::lock_guard lock(mutex_);
        if (attribute == DWMWA_NCRENDERING_POLICY && size == sizeof(DWMNCRENDERINGPOLICY)) {
            asked_.emplace_back(window, *static_cast<const DWMNCRENDERINGPOLICY*>(value),
                                IsWindowVisible(window) != FALSE);
        }
        return S_OK;
    }

    static HRESULT WINAPI Answered(HWND window, DWORD attribute, PVOID value, DWORD size) {
        const std::lock_guard lock(mutex_);
        if (attribute == DWMWA_VISIBLE_FRAME_BORDER_THICKNESS && size == sizeof(UINT) &&
            windows_ == Windows::HasThinBorders) {
            *static_cast<UINT*>(value) = 1;
            return S_OK;
        }
        if (attribute == DWMWA_NCRENDERING_ENABLED && size == sizeof(BOOL)) {
            // As the last one of them said.
            const auto last =
                std::ranges::find(asked_.rbegin(), asked_.rend(), window, &Asked::window);
            *static_cast<BOOL*>(value) = last == asked_.rend() || last->policy != DWMNCRP_DISABLED;
            return S_OK;
        }
        return E_INVALIDARG;
    }

    static inline std::mutex mutex_;
    static inline std::vector<Asked> asked_;                   // guarded by the mutex
    static inline Windows windows_ = Windows::HasThinBorders;  // guarded by the mutex
    static inline void* set_ = nullptr;
    static inline void* get_ = nullptr;
};

// For a window that has been shown: it had no frame while it was shown, and got it back at once.
// Later, the old frame that Windows draws in place of it would be seen.
inline void CheckShownWithoutFrame(const FrameDrawing& drawing, HWND window) {
    // Without it nothing is noted.
    REQUIRE(drawing.placed());
    CHECK(IsWindowVisible(window));
    const std::vector<FrameDrawing::Asked> asked = drawing.Of(window);
    REQUIRE(asked.size() == 2);
    CHECK(asked[0].policy == DWMNCRP_DISABLED);
    CHECK(!asked[0].visible);
    CHECK(asked[1].policy == DWMNCRP_USEWINDOWSTYLE);
    CHECK(asked[1].visible);
}

}  // namespace polarpins::test
