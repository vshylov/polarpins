// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/touch.hpp"

#include <windowsx.h>

#include "core/touch.hpp"

namespace polarpins::win {

namespace {

// The mark is the signature that Windows gives what it makes from a pen or a touch, with the
// bit that tells a finger from a pen. The low bits number the contacts. A pen is left alone: it
// has a pointer while it is near the screen, and takes it along when it goes.
constexpr ULONG_PTR kMarkMask = 0xFFFFFF80;

enum class Place { None, InWindow, OnScreen };

Place PlaceIn(UINT message) {
    if (message == WM_MOUSEWHEEL || message == WM_MOUSEHWHEEL) {
        return Place::None;
    }
    if (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) {
        return Place::InWindow;
    }
    return message >= WM_NCMOUSEMOVE && message <= WM_NCXBUTTONDBLCLK ? Place::OnScreen
                                                                      : Place::None;
}

}  // namespace

bool MouseIsAFinger(HWND window, UINT message, LPARAM lParam) {
    const Place place = PlaceIn(message);
    if (place == Place::None) {
        return false;
    }
    thread_local core::FingerTrace trace;
    POINT at{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    if (place == Place::InWindow) {
        ClientToScreen(window, &at);
    }
    const bool marked = (static_cast<ULONG_PTR>(GetMessageExtraInfo()) & kMarkMask) == kFingerMark;
    return trace.Has(marked, {at.x, at.y});
}

}  // namespace polarpins::win
