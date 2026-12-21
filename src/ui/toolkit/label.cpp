// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/label.hpp"

#include <commctrl.h>

#include <string>

#include "ui/toolkit/chrome.hpp"
#include "win/failure.hpp"

namespace polarpins::ui {
namespace {

constexpr UINT_PTR kSubclassId = 1;

// How the control lays out its text, as DrawTextW takes it. Zero for a style
// that shows no text, or one that the program does not draw: the control
// draws that itself.
UINT TextFormat(HWND label) {
    const auto style = static_cast<DWORD>(GetWindowLongPtrW(label, GWL_STYLE));
    UINT format = DT_EXPANDTABS;
    switch (style & SS_TYPEMASK) {
        case SS_LEFT:
            format |= DT_LEFT | DT_WORDBREAK;
            break;
        case SS_CENTER:
            format |= DT_CENTER | DT_WORDBREAK;
            break;
        case SS_RIGHT:
            format |= DT_RIGHT | DT_WORDBREAK;
            break;
        case SS_LEFTNOWORDWRAP:
            format |= DT_LEFT;
            break;
        default:
            return 0;
    }
    if (style & SS_CENTERIMAGE) {
        // One line in the middle of the height.
        format = (format & ~DT_WORDBREAK) | DT_SINGLELINE | DT_VCENTER;
    }
    switch (style & SS_ELLIPSISMASK) {
        case SS_ENDELLIPSIS:
            format |= DT_END_ELLIPSIS;
            break;
        case SS_PATHELLIPSIS:
            format |= DT_PATH_ELLIPSIS;
            break;
        case SS_WORDELLIPSIS:
            format |= DT_WORD_ELLIPSIS;
            break;
        default:
            break;
    }
    if (style & SS_NOPREFIX) {
        format |= DT_NOPREFIX;
    } else if (SendMessageW(label, WM_QUERYUISTATE, 0, 0) & UISF_HIDEACCEL) {
        format |= DT_HIDEPREFIX;
    }
    return format;
}

void PaintDisabled(HWND label, HDC dc, UINT format) {
    // The parent sets its colors on the DC, and the label its font, which are
    // not theirs to keep: RestoreDC gives them all back.
    const int saved = SaveDC(dc);
    RECT client{};
    GetClientRect(label, &client);
    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(label), WM_CTLCOLORSTATIC,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(label)));
    FillRect(dc, &client, back ? back : GetSysColorBrush(COLOR_BTNFACE));

    std::wstring text(static_cast<size_t>(GetWindowTextLengthW(label)) + 1, L'\0');
    text.resize(
        static_cast<size_t>(GetWindowTextW(label, text.data(), static_cast<int>(text.size()))));
    if (const auto font = reinterpret_cast<HFONT>(SendMessageW(label, WM_GETFONT, 0, 0)); font) {
        SelectObject(dc, font);
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, chrome::DisabledText(chrome::CurrentPalette()));
    DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &client, format);
    RestoreDC(dc, saved);
}

LRESULT CALLBACK LabelProc(HWND label, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                           DWORD_PTR) noexcept try {
    switch (message) {
        case WM_PAINT:
        case WM_PRINTCLIENT: {
            const UINT format = IsWindowEnabled(label) ? 0 : TextFormat(label);
            if (format == 0) {
                break;
            }
            if (wParam) {
                // A DC given with the message, as the control takes one, too.
                PaintDisabled(label, reinterpret_cast<HDC>(wParam), format);
                return 0;
            }
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(label, &paint);
            RECT client{};
            GetClientRect(label, &client);
            chrome::PaintOffScreen(dc, client, [label, format](HDC memory, const RECT&) {
                PaintDisabled(label, memory, format);
            });
            EndPaint(label, &paint);
            return 0;
        }
        case WM_ENABLE: {
            const LRESULT result = DefSubclassProc(label, message, wParam, lParam);
            // Of the control and the label, the other one draws the text now.
            InvalidateRect(label, nullptr, FALSE);
            return result;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(label, LabelProc, kSubclassId);
            break;
        default:
            break;
    }
    return DefSubclassProc(label, message, wParam, lParam);
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

void StyleLabel(HWND label) {
    SetWindowSubclass(label, LabelProc, kSubclassId, 0);
}

}  // namespace polarpins::ui
