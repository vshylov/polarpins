// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/slider.hpp"

#include <commctrl.h>
#include <windowsx.h>

#include <memory>

#include "core/value_slider.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/keyboard.hpp"
#include "win/failure.hpp"
#include "win/touch.hpp"

namespace polarpins::ui {
namespace {

constexpr UINT_PTR kSubclassId = 1;

// Logical pixels.
constexpr int kFocusRingWidth = 2;
constexpr BYTE kDisabledShade = 55;

struct SliderState {
    bool hot = false;  // the pointer is over the thumb
    bool dragging = false;
    bool trackingLeave = false;
};

struct SliderValue {
    int minimum = 0;
    int maximum = 0;
    int value = 0;
};

SliderValue ValueOf(HWND slider) {
    return {static_cast<int>(SendMessageW(slider, TBM_GETRANGEMIN, 0, 0)),
            static_cast<int>(SendMessageW(slider, TBM_GETRANGEMAX, 0, 0)),
            static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0))};
}

core::ValueSliderLayout LayoutOf(HWND slider) {
    RECT client{};
    GetClientRect(slider, &client);
    return core::LayoutValueSlider({client.left, client.top, client.right, client.bottom},
                                   static_cast<int>(GetDpiForWindow(slider)));
}

RECT ToRect(const core::ScreenRect& rect) {
    return {rect.left, rect.top, rect.right, rect.bottom};
}

void Paint(HWND slider, HDC dc, const RECT& client, const SliderState& state) {
    const UINT dpi = GetDpiForWindow(slider);
    const auto px = [dpi](int logical) { return MulDiv(logical, static_cast<int>(dpi), 96); };
    const chrome::Palette palette = chrome::CurrentPalette();

    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(slider), WM_CTLCOLORSTATIC,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(slider)));
    FillRect(dc, &client, back ? back : GetSysColorBrush(COLOR_BTNFACE));

    const core::ValueSliderLayout layout = core::LayoutValueSlider(
        {client.left, client.top, client.right, client.bottom}, static_cast<int>(dpi));
    const SliderValue at = ValueOf(slider);
    const bool enabled = IsWindowEnabled(slider) != FALSE;
    const COLORREF disabled = palette.highContrast
                                  ? GetSysColor(COLOR_GRAYTEXT)
                                  : chrome::Mix(palette.base, palette.ink, kDisabledShade);
    const COLORREF fill = enabled ? palette.control : disabled;

    chrome::DrawSliderTrack(dc, ToRect(layout.track),
                            core::ValueSliderThumbCenter(layout, at.minimum, at.maximum, at.value),
                            enabled ? palette.track : disabled, fill);
    const RECT thumb = ToRect(
        core::ValueSliderThumbRect(layout, at.minimum, at.maximum, at.value, layout.thumbSize));
    const int dot = !enabled         ? chrome::kSliderDot
                    : state.dragging ? chrome::kSliderDotPressed
                    : state.hot      ? chrome::kSliderDotHot
                                     : chrome::kSliderDot;
    chrome::DrawSliderThumb(dc, thumb, px(dot), fill, palette, chrome::HairlineWidth(dpi));

    if (HasKeyboard(slider) && !(SendMessageW(slider, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
        RECT ring = thumb;
        InflateRect(&ring, layout.focusReach, layout.focusReach);
        chrome::Paint paint;
        paint.border = palette.text;
        paint.borderAlpha = 255;
        paint.borderWidth = px(kFocusRingWidth);
        chrome::DrawEllipse(dc, ring, paint);
    }
}

// Moves the thumb to the pointer and tells the parent the way a trackbar does.
void DragTo(HWND slider, int x) {
    const SliderValue at = ValueOf(slider);
    const int value = core::ValueSliderValueAt(LayoutOf(slider), at.minimum, at.maximum, x);
    if (value == at.value) {
        return;
    }
    // The trackbar only takes the value; the slider is shown in its new state
    // before the parent starts on what may be long work, such as rendering a
    // photo again.
    SendMessageW(slider, TBM_SETPOS, FALSE, value);
    UpdateWindow(slider);
    // What the trackbar tells screen readers when it redraws by itself.
    NotifyWinEvent(EVENT_OBJECT_VALUECHANGE, slider, OBJID_CLIENT, CHILDID_SELF);
    SendMessageW(GetParent(slider), WM_HSCROLL, MAKEWPARAM(TB_THUMBTRACK, value),
                 reinterpret_cast<LPARAM>(slider));
}

void SetHot(HWND slider, SliderState& state, bool hot) {
    if (state.hot != hot) {
        state.hot = hot;
        InvalidateRect(slider, nullptr, FALSE);
    }
}

// Whatever may move the thumb or change its look redraws the slider, also
// where the trackbar itself would not, as after a value set without a redraw.
bool ChangesLook(UINT message) {
    switch (message) {
        case TBM_SETPOS:
        case TBM_SETPOSNOTIFY:
        case TBM_SETRANGE:
        case TBM_SETRANGEMIN:
        case TBM_SETRANGEMAX:
        case WM_KEYDOWN:
        case WM_MOUSEWHEEL:
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
        case WM_ENABLE:
        case WM_UPDATEUISTATE:
        case WM_SIZE:
        case WM_SYSCOLORCHANGE:
        case WM_THEMECHANGED:
            return true;
        default:
            return false;
    }
}

LRESULT CALLBACK SliderProc(HWND slider, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                            DWORD_PTR data) noexcept try {
    auto& state = *reinterpret_cast<SliderState*>(data);
    // A finger is no pointer over the thumb: see core::FingerTrace.
    const bool finger = win::MouseIsAFinger(slider, message, lParam);
    switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            // The trackbar asks for the old and the new place of its own thumb
            // alone and has them painted at once, as when a key moves the
            // thumb. This slider's thumb, track and focus mark lie elsewhere,
            // so painting just those places would leave pieces of the old state
            // on the screen until the next full paint. Every paint is a whole
            // one instead.
            InvalidateRect(slider, nullptr, FALSE);
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(slider, &paint);
            RECT client{};
            GetClientRect(slider, &client);
            chrome::PaintOffScreen(dc, client, [slider, &state](HDC memory, const RECT& area) {
                Paint(slider, memory, area, state);
            });
            EndPaint(slider, &paint);
            return 0;
        }
        case WM_PRINTCLIENT: {
            RECT client{};
            GetClientRect(slider, &client);
            Paint(slider, reinterpret_cast<HDC>(wParam), client, state);
            return 0;
        }
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            SetFocus(slider);
            state.dragging = true;
            SetCapture(slider);
            InvalidateRect(slider, nullptr, FALSE);
            DragTo(slider, GET_X_LPARAM(lParam));
            return 0;
        case WM_MOUSEMOVE: {
            if (state.dragging) {
                DragTo(slider, GET_X_LPARAM(lParam));
                return 0;
            }
            const SliderValue at = ValueOf(slider);
            SetHot(slider, state,
                   !finger && core::IsOverValueSliderThumb(
                                  LayoutOf(slider), at.minimum, at.maximum, at.value,
                                  {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)}));
            if (!state.trackingLeave) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, slider, 0};
                state.trackingLeave = TrackMouseEvent(&track) != FALSE;
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            state.trackingLeave = false;
            SetHot(slider, state, false);
            return 0;
        case WM_LBUTTONUP:
            if (state.dragging) {
                ReleaseCapture();
            }
            return 0;
        case WM_CAPTURECHANGED: {
            if (!state.dragging) {
                break;
            }
            state.dragging = false;
            InvalidateRect(slider, nullptr, FALSE);
            UpdateWindow(slider);
            const HWND parent = GetParent(slider);
            const int value = ValueOf(slider).value;
            SendMessageW(parent, WM_HSCROLL, MAKEWPARAM(TB_THUMBPOSITION, value),
                         reinterpret_cast<LPARAM>(slider));
            SendMessageW(parent, WM_HSCROLL, MAKEWPARAM(TB_ENDTRACK, 0),
                         reinterpret_cast<LPARAM>(slider));
            return 0;
        }
        case WM_NCDESTROY: {
            // Freed once the window is done with it.
            const std::unique_ptr<SliderState> owned(&state);
            RemoveWindowSubclass(slider, SliderProc, kSubclassId);
            return DefSubclassProc(slider, message, wParam, lParam);
        }
        default:
            break;
    }
    const LRESULT result = DefSubclassProc(slider, message, wParam, lParam);
    if (ChangesLook(message)) {
        InvalidateRect(slider, nullptr, FALSE);
    }
    return result;
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

void StyleSlider(HWND trackbar) {
    auto state = std::make_unique<SliderState>();
    if (SetWindowSubclass(trackbar, SliderProc, kSubclassId,
                          reinterpret_cast<DWORD_PTR>(state.get()))) {
        state.release();  // the subclass frees it at WM_NCDESTROY
    }
}

}  // namespace polarpins::ui
