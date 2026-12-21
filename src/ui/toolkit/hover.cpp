// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/hover.hpp"

#include <commctrl.h>
#include <windowsx.h>

#include "win/failure.hpp"

namespace polarpins::ui {
namespace {

constexpr UINT_PTR kSubclassId = 2;
constexpr wchar_t kHoveredProperty[] = L"PolarPins.Hovered";

void SetHovered(HWND control, bool hovered) {
    if (hovered == IsHovered(control)) {
        return;
    }
    if (hovered) {
        SetPropW(control, kHoveredProperty, reinterpret_cast<HANDLE>(1));
    } else {
        RemovePropW(control, kHoveredProperty);
    }
    InvalidateRect(control, nullptr, FALSE);
}

bool IsOver(HWND control, LPARAM position) {
    RECT client{};
    GetClientRect(control, &client);
    const POINT point{GET_X_LPARAM(position), GET_Y_LPARAM(position)};
    return PtInRect(&client, point) != FALSE;
}

LRESULT CALLBACK HoverProc(HWND control, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                           DWORD_PTR) noexcept try {
    switch (message) {
        case WM_MOUSEMOVE:
            // A control that holds the mouse, as a list does while it is open,
            // hears of the pointer wherever it is.
            if (!IsHovered(control) && IsOver(control, lParam)) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, control, 0};
                if (TrackMouseEvent(&track)) {
                    SetHovered(control, true);
                }
            }
            break;
        case WM_MOUSELEAVE:
            SetHovered(control, false);
            break;
        case WM_NCDESTROY:
            RemovePropW(control, kHoveredProperty);
            RemoveWindowSubclass(control, HoverProc, kSubclassId);
            break;
        default:
            break;
    }
    return DefSubclassProc(control, message, wParam, lParam);
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

void TrackHover(HWND control) {
    SetWindowSubclass(control, HoverProc, kSubclassId, 0);
}

bool IsHovered(HWND control) {
    return GetPropW(control, kHoveredProperty) != nullptr;
}

}  // namespace polarpins::ui
