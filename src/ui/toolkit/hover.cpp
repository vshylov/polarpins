// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/hover.hpp"

#include <commctrl.h>
#include <windowsx.h>

#include "win/failure.hpp"
#include "win/touch.hpp"

namespace polarpins::ui {
namespace {

constexpr UINT_PTR kSubclassId = 2;
constexpr UINT_PTR kFingerSubclassId = 3;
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

// Where the control answers the pointer, in its client area.
RECT AreaOf(HWND control, HoverPart part) {
    if (part == HoverPart::Arrow) {
        COMBOBOXINFO parts{sizeof(parts)};
        return GetComboBoxInfo(control, &parts) ? parts.rcButton : RECT{};
    }
    RECT client{};
    GetClientRect(control, &client);
    return client;
}

bool IsOver(HWND control, HoverPart part, LPARAM position) {
    const RECT area = AreaOf(control, part);
    const POINT point{GET_X_LPARAM(position), GET_Y_LPARAM(position)};
    return PtInRect(&area, point) != FALSE;
}

LRESULT CALLBACK HoverProc(HWND control, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                           DWORD_PTR data) noexcept try {
    // A finger is no pointer, and where it left the screen nothing is under one.
    if (win::MouseIsAFinger(control, message, lParam)) {
        SetHovered(control, false);
        return DefSubclassProc(control, message, wParam, lParam);
    }
    switch (message) {
        case WM_MOUSEMOVE: {
            // A control that holds the mouse, as a list does while it is open,
            // hears of the pointer wherever it is.
            const auto part = static_cast<HoverPart>(data);
            const bool over = IsOver(control, part, lParam);
            if (over && !IsHovered(control)) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, control, 0};
                if (TrackMouseEvent(&track)) {
                    SetHovered(control, true);
                }
            } else if (part != HoverPart::Whole && !over) {
                // Windows tells when the pointer leaves the control, not when it leaves a part.
                SetHovered(control, false);
            }
            break;
        }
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

// Stands before a control that marks itself as under the pointer. It never hears of a finger
// that only passes or rests, and is told that the pointer has left when a finger lets go of it.
LRESULT CALLBACK FingerProc(HWND control, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                            DWORD_PTR) noexcept try {
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(control, FingerProc, kFingerSubclassId);
    } else if (win::MouseIsAFinger(control, message, lParam)) {
        switch (message) {
            case WM_MOUSEMOVE:
                // While a button is down the control has to know where the finger is: it
                // lets go of a press that has left it.
                if (!(wParam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON))) {
                    return 0;
                }
                break;
            case WM_LBUTTONUP:
            case WM_RBUTTONUP:
            case WM_MBUTTONUP: {
                const LRESULT result = DefSubclassProc(control, message, wParam, lParam);
                // A click may have closed the window of the control.
                if (IsWindow(control)) {
                    SendMessageW(control, WM_MOUSELEAVE, 0, 0);
                }
                return result;
            }
            default:
                break;
        }
    }
    return DefSubclassProc(control, message, wParam, lParam);
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

void TrackHover(HWND control, HoverPart part) {
    SetWindowSubclass(control, HoverProc, kSubclassId, static_cast<DWORD_PTR>(part));
}

void KeepFingersFromHover(HWND control) {
    SetWindowSubclass(control, FingerProc, kFingerSubclassId, 0);
}

bool IsHovered(HWND control) {
    return GetPropW(control, kHoveredProperty) != nullptr;
}

}  // namespace polarpins::ui
