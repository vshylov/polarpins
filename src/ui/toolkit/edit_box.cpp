// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/edit_box.hpp"

#include <commctrl.h>
#include <uxtheme.h>
#include <vssym32.h>

#include <algorithm>

#include "render/gdiplus.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/keyboard.hpp"
#include "ui/toolkit/push_button.hpp"
#include "win/failure.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr UINT_PTR kSubclassId = 1;

// Logical pixels. The text stands as far from the sides of the control as the
// border of the system kept it, which is also where a list has its text.
constexpr int kSideInset = 2;
// The line along the bottom of a field that has the keyboard. A resting field
// has a hairline there.
constexpr int kFocusLine = 2;

// The resting line: the ink of the palette at this opacity over the outline,
// which on a white field comes to the gray that the system draws there.
constexpr BYTE kRestLineAlpha = 111;

// The program draws the frame unless the control has the border of the
// system, which it gets back with a high contrast theme.
bool HasOwnFrame(HWND edit) {
    return !(GetWindowLongPtrW(edit, GWL_EXSTYLE) & WS_EX_CLIENTEDGE);
}

int LineHeight(HWND edit) {
    const auto font = reinterpret_cast<HFONT>(SendMessageW(edit, WM_GETFONT, 0, 0));
    const HDC dc = GetDC(nullptr);
    const HGDIOBJ previous = font ? SelectObject(dc, font) : nullptr;
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    if (previous) {
        SelectObject(dc, previous);
    }
    ReleaseDC(nullptr, dc);
    return metrics.tmHeight;
}

// Where the text goes in a control with the given bounds: an area one line
// high in the middle of the height, clear of the outline and of the line
// along the bottom.
RECT TextAreaIn(HWND edit, const RECT& bounds) {
    const UINT dpi = GetDpiForWindow(edit);
    const int side = MulDiv(kSideInset, static_cast<int>(dpi), 96);
    const int line = LineHeight(edit);
    const int height = bounds.bottom - bounds.top;
    const int lowest = height - MulDiv(kFocusLine, static_cast<int>(dpi), 96);
    const int above = std::max((height - line) / 2, chrome::HairlineWidth(dpi));
    // A control too small for its text has no room for it at all.
    const int below = std::max(std::min(above + line, lowest), above);
    const int left = bounds.left + side;
    const int right = std::max(static_cast<int>(bounds.right) - side, left);
    return {left, bounds.top + above, right, bounds.top + below};
}

// The control and its client area, both measured from the corner of the control.
struct Geometry {
    RECT bounds;
    RECT client;
};

Geometry Measure(HWND edit) {
    RECT window{};
    GetWindowRect(edit, &window);
    RECT client{};
    GetClientRect(edit, &client);
    MapWindowPoints(edit, nullptr, reinterpret_cast<POINT*>(&client), 2);
    OffsetRect(&client, -window.left, -window.top);
    return {RECT{0, 0, window.right - window.left, window.bottom - window.top}, client};
}

COLORREF ColorOf(HBRUSH brush, int fallback) {
    LOGBRUSH description{};
    if (brush && GetObjectW(brush, sizeof(description), &description) == sizeof(description) &&
        description.lbStyle == BS_SOLID) {
        return description.lbColor;
    }
    return GetSysColor(fallback);
}

// What lies behind the control: the parent's answer, as for a label.
COLORREF ColorBehind(HWND edit, HDC dc) {
    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(edit), WM_CTLCOLORSTATIC,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(edit)));
    return ColorOf(back, COLOR_BTNFACE);
}

// The background that the control gives its text: it asks the parent the same
// way, as a label when it takes no text.
COLORREF FieldColor(HWND edit, HDC dc) {
    const bool takesText =
        IsWindowEnabled(edit) && !(GetWindowLongPtrW(edit, GWL_STYLE) & ES_READONLY);
    const auto back = reinterpret_cast<HBRUSH>(
        SendMessageW(GetParent(edit), takesText ? WM_CTLCOLOREDIT : WM_CTLCOLORSTATIC,
                     reinterpret_cast<WPARAM>(dc), reinterpret_cast<LPARAM>(edit)));
    return ColorOf(back, takesText ? COLOR_WINDOW : COLOR_BTNFACE);
}

gp::Color ToGdi(COLORREF color, BYTE alpha = 255) {
    return {alpha, GetRValue(color), GetGValue(color), GetBValue(color)};
}

// The whole control without its text: the client area is painted over this,
// or left out of it, by the caller.
void PaintFrame(HWND edit, HDC dc, const RECT& bounds) {
    EditBoxFrame frame;
    // The parent sets the colors of a text on the DC, which is not its to keep.
    const int saved = SaveDC(dc);
    frame.behind = ColorBehind(edit, dc);
    frame.field = FieldColor(edit, dc);
    RestoreDC(dc, saved);
    frame.disabled = !IsWindowEnabled(edit);
    frame.focused = HasKeyboard(edit);
    PaintEditBoxFrame(dc, bounds, frame, chrome::CurrentPalette(), GetDpiForWindow(edit));
}

// Puts the frame on the screen in one step, around the client area, which the
// control paints itself.
void DrawFrame(HWND edit) {
    const Geometry at = Measure(edit);
    const HDC dc = GetWindowDC(edit);
    ExcludeClipRect(dc, at.client.left, at.client.top, at.client.right, at.client.bottom);
    chrome::PaintOffScreen(
        dc, at.bounds, [edit](HDC memory, const RECT& area) { PaintFrame(edit, memory, area); });
    ReleaseDC(edit, dc);
}

// The frame, and inside it what the control prints as its client area.
void Print(HWND edit, HDC dc, LPARAM options) {
    const Geometry at = Measure(edit);
    PaintFrame(edit, dc, at.bounds);
    POINT origin{};
    OffsetViewportOrgEx(dc, at.client.left, at.client.top, &origin);
    DefSubclassProc(edit, WM_PRINT, reinterpret_cast<WPARAM>(dc), options & ~PRF_NONCLIENT);
    SetViewportOrgEx(dc, origin.x, origin.y, nullptr);
}

// The border that Windows gives the control with a contrast theme, and inside it what the
// control prints as its client area. Windows paints that border on the screen in the colors
// of the theme, and prints the edge of an older look in its place, which a contrast theme
// does not show.
void PrintWithBorderOfWindows(HWND edit, HDC dc, LPARAM options) {
    const Geometry at = Measure(edit);
    if (const HTHEME theme = OpenThemeData(edit, L"Edit")) {
        const int state = !IsWindowEnabled(edit) ? EPSN_DISABLED
                          : HasKeyboard(edit)    ? EPSN_FOCUSED
                                                 : EPSN_NORMAL;
        const int saved = SaveDC(dc);
        ExcludeClipRect(dc, at.client.left, at.client.top, at.client.right, at.client.bottom);
        DrawThemeBackground(theme, dc, EP_EDITBORDER_NOSCROLL, state, &at.bounds, nullptr);
        RestoreDC(dc, saved);
        CloseThemeData(theme);
    }
    POINT origin{};
    OffsetViewportOrgEx(dc, at.client.left, at.client.top, &origin);
    DefSubclassProc(edit, WM_PRINT, reinterpret_cast<WPARAM>(dc), options & ~PRF_NONCLIENT);
    SetViewportOrgEx(dc, origin.x, origin.y, nullptr);
}

void RecalculateFrame(HWND edit) {
    SetWindowPos(edit, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    RedrawWindow(edit, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
}

// Chooses between the frame of the program and the border of the system.
void ApplyFrame(HWND edit) {
    const LONG_PTR style = GetWindowLongPtrW(edit, GWL_EXSTYLE);
    const LONG_PTR wanted = chrome::CurrentPalette().highContrast ? style | WS_EX_CLIENTEDGE
                                                                  : style & ~WS_EX_CLIENTEDGE;
    if (wanted != style) {
        SetWindowLongPtrW(edit, GWL_EXSTYLE, wanted);
    }
    RecalculateFrame(edit);
}

LRESULT CALLBACK EditBoxProc(HWND edit, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                             DWORD_PTR) noexcept try {
    switch (message) {
        case WM_NCCALCSIZE:
            if (HasOwnFrame(edit)) {
                // In either form of the message the first rectangle comes in as
                // the control and goes out as its client area.
                auto* area = reinterpret_cast<RECT*>(lParam);
                *area = TextAreaIn(edit, *area);
                return 0;
            }
            break;
        case WM_NCHITTEST:
            if (HasOwnFrame(edit)) {
                // The frame belongs to the field: a press on it, above or below
                // the line of text, sets the caret like one on the text.
                return HTCLIENT;
            }
            break;
        case WM_NCPAINT:
            if (HasOwnFrame(edit)) {
                DrawFrame(edit);
                return 0;
            }
            break;
        case WM_PRINT:
            if ((lParam & PRF_NONCLIENT) &&
                (!(lParam & PRF_CHECKVISIBLE) || IsWindowVisible(edit))) {
                if (HasOwnFrame(edit)) {
                    Print(edit, reinterpret_cast<HDC>(wParam), lParam);
                } else {
                    PrintWithBorderOfWindows(edit, reinterpret_cast<HDC>(wParam), lParam);
                }
                return 0;
            }
            break;
        case WM_NCDESTROY:
            RemoveWindowSubclass(edit, EditBoxProc, kSubclassId);
            break;
        default:
            break;
    }
    const LRESULT result = DefSubclassProc(edit, message, wParam, lParam);
    switch (message) {
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
            if (HasOwnFrame(edit)) {
                // At once, so that the line changes together with the focus.
                DrawFrame(edit);
            }
            break;
        case WM_ENABLE:
            if (HasOwnFrame(edit)) {
                // The field changes its background: the frame and the text
                // follow in one step.
                RedrawWindow(edit, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
            }
            break;
        case WM_SETFONT:
            RecalculateFrame(edit);  // the height of a line has changed
            break;
        case WM_THEMECHANGED:
        case WM_SYSCOLORCHANGE:
            ApplyFrame(edit);
            break;
        default:
            break;
    }
    return result;
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

void PaintEditBoxFrame(HDC dc, const RECT& bounds, const EditBoxFrame& frame,
                       const chrome::Palette& palette, UINT dpi) {
    chrome::FillSolidRect(dc, bounds, frame.behind);  // shows outside the rounded corners

    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const float left = static_cast<float>(bounds.left);
    const float top = static_cast<float>(bounds.top);
    const float width = static_cast<float>(bounds.right - bounds.left);
    const float height = static_cast<float>(bounds.bottom - bounds.top);
    const float radius = static_cast<float>(MulDiv(kButtonCornerRadius, static_cast<int>(dpi), 96));
    const float line = static_cast<float>(chrome::HairlineWidth(dpi));

    gp::GraphicsPath shape;
    chrome::AddRoundedRect(shape, left, top, width, height, radius);
    const gp::SolidBrush fill(ToGdi(frame.field));
    graphics.FillPath(&fill, &shape);
    if (!IsRectEmpty(&frame.toned)) {
        graphics.SetClip(gp::Rect(frame.toned.left, frame.toned.top,
                                  frame.toned.right - frame.toned.left,
                                  frame.toned.bottom - frame.toned.top));
        const gp::SolidBrush tone(ToGdi(frame.tone));
        graphics.FillPath(&tone, &shape);
        graphics.ResetClip();
    }

    // The middle of the stroke lies half a line inside, so the outline stays
    // within the control.
    gp::GraphicsPath outline;
    chrome::AddRoundedRect(outline, left + line / 2, top + line / 2, width - line, height - line,
                           radius - line / 2);
    const gp::Pen edge(ToGdi(palette.ink, kButtonEdgeAlpha), line);
    graphics.DrawPath(&edge, &outline);

    if (frame.disabled) {
        return;  // no line under a field that takes no text
    }
    // The line follows the rounded corners: it is the lowest part of the shape.
    if (frame.focused) {
        const float thick = static_cast<float>(MulDiv(kFocusLine, static_cast<int>(dpi), 96));
        graphics.SetClip(gp::RectF(left, top + height - thick, width, thick));
        const gp::SolidBrush mark(ToGdi(palette.control));
        graphics.FillPath(&mark, &shape);
    } else {
        graphics.SetClip(gp::RectF(left, top + height - line, width, line));
        const gp::Pen rest(ToGdi(palette.ink, kRestLineAlpha), line);
        graphics.DrawPath(&rest, &outline);
    }
}

void StyleEditBox(HWND edit) {
    if (SetWindowSubclass(edit, EditBoxProc, kSubclassId, 0)) {
        ApplyFrame(edit);
    }
}

}  // namespace polarpins::ui
