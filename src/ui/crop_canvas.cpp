// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/crop_canvas.hpp"

#include <windowsx.h>

#include <algorithm>
#include <optional>

#include "win/handles.hpp"
#include "win/touch.hpp"

namespace polarpins::ui {
namespace {

constexpr wchar_t kCanvasClass[] = L"PolarPins.CropCanvas";

}  // namespace

CropCanvas::CropCanvas(CropCanvasHost& host) : host_(host) {}

bool CropCanvas::Create(HWND parent) {
    return RegisterWindowClass(kCanvasClass, CS_DBLCLKS, LoadCursorW(nullptr, IDC_ARROW)) &&
           CreateNative(kCanvasClass, 0,
                        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_HSCROLL | WS_VSCROLL, parent);
}

LRESULT CropCanvas::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(hwnd(), &paint);
            RECT client{};
            GetClientRect(hwnd(), &client);
            const win::UniqueDc memory(CreateCompatibleDC(dc));
            const win::UniqueBitmap bitmap(CreateCompatibleBitmap(
                dc, std::max<int>(client.right, 1), std::max<int>(client.bottom, 1)));
            {
                const win::ScopedSelectObject selected(memory.get(), bitmap.get());
                host_.OnCanvasPaint(memory.get(), client);
                BitBlt(dc, paint.rcPaint.left, paint.rcPaint.top,
                       paint.rcPaint.right - paint.rcPaint.left,
                       paint.rcPaint.bottom - paint.rcPaint.top, memory.get(), paint.rcPaint.left,
                       paint.rcPaint.top, SRCCOPY);
            }
            EndPaint(hwnd(), &paint);
            return 0;
        }
        case WM_PRINTCLIENT: {
            RECT client{};
            GetClientRect(hwnd(), &client);
            host_.OnCanvasPaint(reinterpret_cast<HDC>(wParam), client);
            return 0;
        }
        case WM_SIZE:
            host_.OnCanvasResized();
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            SetFocus(hwnd());
            host_.OnCanvasMouseDown(point, win::MouseIsAFinger(hwnd(), message, lParam));
            return 0;
        case WM_MOUSEMOVE:
            // A finger that is not held down is no pointer over a handle: see
            // core::FingerTrace.
            if (win::MouseIsAFinger(hwnd(), message, lParam) && !(wParam & MK_LBUTTON)) {
                host_.OnCanvasMouseLeave();
                return 0;
            }
            WatchForLeave();
            host_.OnCanvasMouseMove(point);
            return 0;
        case WM_MOUSELEAVE:
            watchingLeave_ = false;
            host_.OnCanvasMouseLeave();
            return 0;
        case WM_LBUTTONUP:
            host_.OnCanvasMouseUp();
            if (win::MouseIsAFinger(hwnd(), message, lParam)) {
                host_.OnCanvasMouseLeave();
            } else {
                WatchForLeave();
            }
            return 0;
        case WM_CAPTURECHANGED:
            if (reinterpret_cast<HWND>(lParam) != hwnd()) {
                host_.OnCanvasMouseUp();
                WatchForLeave();
            }
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT && host_.OnCanvasSetCursor()) {
                return TRUE;
            }
            break;
        case WM_HSCROLL:
            host_.OnCanvasScroll(SB_HORZ, LOWORD(wParam));
            return 0;
        case WM_VSCROLL:
            host_.OnCanvasScroll(SB_VERT, LOWORD(wParam));
            return 0;
        case WM_MOUSEWHEEL:
            host_.OnCanvasWheel(GET_WHEEL_DELTA_WPARAM(wParam));
            return 0;
        case WM_GESTURENOTIFY:
            win::TakeTwoFingers(hwnd());
            break;
        case WM_GESTURE:
            if (const std::optional<win::TwoFingers> fingers = win::TwoFingersOf(lParam)) {
                POINT at = fingers->middle;
                ScreenToClient(hwnd(), &at);
                if (!fingers->first) {
                    const bool spreads = fingers->apart > 0 && fingersApart_ > 0;
                    host_.OnCanvasTwoFingers(fingersAt_, at,
                                             spreads ? fingers->apart / fingersApart_ : 1.0);
                }
                fingersAt_ = at;
                fingersApart_ = fingers->apart;
                return 0;
            }
            break;
        case WM_CONTEXTMENU:
            return SendMessageW(GetParent(hwnd()), message, wParam, lParam);
        default:
            break;
    }
    return Window::OnMessage(message, wParam, lParam);
}

// Asks the system to tell when the pointer goes, which it does at once if
// the pointer is elsewhere already: a drag may have ended outside.
void CropCanvas::WatchForLeave() {
    if (!watchingLeave_) {
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd(), 0};
        watchingLeave_ = TrackMouseEvent(&track) != FALSE;
    }
}

}  // namespace polarpins::ui
