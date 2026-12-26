// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/combo_box.hpp"

#include <commctrl.h>

#include <algorithm>
#include <cwctype>
#include <string>
#include <string_view>
#include <vector>

#include "core/ui_text.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/edit_box.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/keyboard.hpp"
#include "ui/toolkit/push_button.hpp"
#include "win/failure.hpp"

namespace polarpins::ui {
namespace {

constexpr UINT_PTR kSubclassId = 1;

// Logical pixels from the right edge of the control. The chevron stands off
// that edge about as far as the text stands off the left one, and the field
// ends before the chevron: the control itself would let the field run up to
// where its own arrow stands, close to the edge.
constexpr int kChevronMiddle = 12;
constexpr int kFieldEnd = 20;

// How much of the text color the chevron takes, of 255.
constexpr int kChevronInk = 140;
constexpr int kChevronInkDisabled = 60;

// A capital, a small letter that rises above it in many fonts, and three that
// hang below the baseline. They reach as far as most text in a font does, so
// that the lines of one font, such as the weights of a family, share a baseline.
constexpr std::wstring_view kReachingLetters = L"Hdgpy";

// How far the letters of the text and those of kReachingLetters reach in the
// font of the DC. The cell of a font has room for accents and more above and
// below them, and it is higher than the field of a list in many fonts.
core::LetterReach ReachOfLetters(HDC dc, std::wstring_view text) {
    constexpr MAT2 kUnscaled{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    core::LetterReach reach;
    bool measured = false;
    const auto take = [&](wchar_t letter) {
        // Half of a pair has no shape of its own, and a space no ink.
        if (iswspace(letter) || (letter >= 0xD800 && letter <= 0xDFFF)) {
            return;
        }
        GLYPHMETRICS shape{};
        if (GetGlyphOutlineW(dc, letter, GGO_METRICS, &shape, 0, nullptr, &kUnscaled) ==
            GDI_ERROR) {
            return;
        }
        // The black box begins that many rows above the baseline.
        const int top = static_cast<int>(shape.gmptGlyphOrigin.y);
        reach.above = std::max(reach.above, top);
        reach.below = std::max(reach.below, static_cast<int>(shape.gmBlackBoxY) - top);
        measured = true;
    };
    for (const wchar_t letter : kReachingLetters) {
        take(letter);
    }
    for (const wchar_t letter : text) {
        take(letter);
    }
    if (!measured) {
        // A font without outlines: its whole cell.
        TEXTMETRICW metrics{};
        GetTextMetricsW(dc, &metrics);
        return {metrics.tmAscent, metrics.tmDescent};
    }
    return reach;
}

// Whether Windows would add no more than kerning and ligatures to the text in
// the font of the DC: the text stands letter by letter, the font has all of
// them, and the text fits the room, so that it needs no ellipsis.
bool WritesPlain(HDC dc, std::wstring_view text, int room) {
    constexpr WORD kNoGlyph = 0xFFFF;
    if (text.empty() || !core::StandsLetterByLetter(text)) {
        return false;
    }
    const int length = static_cast<int>(text.size());
    std::vector<WORD> glyphs(text.size());
    if (GetGlyphIndicesW(dc, text.data(), length, glyphs.data(), GGI_MARK_NONEXISTING_GLYPHS) ==
            GDI_ERROR ||
        std::ranges::find(glyphs, kNoGlyph) != glyphs.end()) {
        return false;
    }
    // The width by the glyphs, which are known by now, so that nothing looks at
    // the letters again.
    SIZE size{};
    return GetTextExtentPointI(dc, glyphs.data(), length, &size) && size.cx <= room;
}

bool ShowsFocus(HWND comboBox) {
    return HasKeyboard(comboBox) &&
           !(SendMessageW(comboBox, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS);
}

// What lies behind the control: the parent's answer, as for a label.
HBRUSH BrushBehind(HWND comboBox, HDC dc) {
    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(comboBox), WM_CTLCOLORSTATIC,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(comboBox)));
    return back ? back : GetSysColorBrush(COLOR_BTNFACE);
}

COLORREF ColorOf(HBRUSH brush) {
    LOGBRUSH description{};
    if (GetObjectW(brush, sizeof(description), &description) == sizeof(description) &&
        description.lbStyle == BS_SOLID) {
        return description.lbColor;
    }
    return GetSysColor(COLOR_BTNFACE);
}

// The field answers the pointer like a push button, and stays pressed for as
// long as its list is open.
ButtonState StateOf(HWND comboBox) {
    ButtonState state;
    state.disabled = !IsWindowEnabled(comboBox);
    state.pressed = SendMessageW(comboBox, CB_GETDROPPEDSTATE, 0, 0) != 0;
    state.hot = IsHovered(comboBox);
    return state;
}

COLORREF BodyColor(HWND comboBox, HDC dc, const chrome::Palette& palette) {
    return PlainButtonColor(StateOf(comboBox), palette, ColorOf(BrushBehind(comboBox, dc)));
}

// The owner writes the chosen item into the field, as it does when the control
// itself asks for it.
void DrawField(HWND comboBox, HDC dc, const RECT& field, const ButtonState& state) {
    DRAWITEMSTRUCT item{};
    item.CtlType = ODT_COMBOBOX;
    item.CtlID = static_cast<UINT>(GetDlgCtrlID(comboBox));
    item.itemID = static_cast<UINT>(-1);
    item.itemAction = ODA_DRAWENTIRE;
    item.itemState = ODS_COMBOBOXEDIT;
    if (state.disabled) {
        item.itemState |= ODS_DISABLED;
    }
    if (HasKeyboard(comboBox)) {
        item.itemState |= ODS_FOCUS;
    }
    item.hwndItem = comboBox;
    item.hDC = dc;
    item.rcItem = field;
    const LRESULT chosen = SendMessageW(comboBox, CB_GETCURSEL, 0, 0);
    if (chosen != CB_ERR) {
        item.itemID = static_cast<UINT>(chosen);
        item.itemData = static_cast<ULONG_PTR>(SendMessageW(comboBox, CB_GETITEMDATA, chosen, 0));
    }
    const int saved = SaveDC(dc);
    IntersectClipRect(dc, field.left, field.top, field.right, field.bottom);
    SendMessageW(GetParent(comboBox), WM_DRAWITEM, item.CtlID, reinterpret_cast<LPARAM>(&item));
    RestoreDC(dc, saved);
}

void Paint(HWND comboBox, HDC dc, const RECT& client, const chrome::Palette& palette) {
    const HBRUSH back = BrushBehind(comboBox, dc);
    FillRect(dc, &client, back);  // shows outside the rounded corners
    const UINT dpi = GetDpiForWindow(comboBox);
    const ButtonState state = StateOf(comboBox);
    const COLORREF behind = ColorOf(back);
    PaintPlainButtonBody(dc, client, state, palette, behind, dpi);

    const COLORREF body = PlainButtonColor(state, palette, behind);
    const int ink = state.disabled ? kChevronInkDisabled : kChevronInk;
    const int middle = MulDiv(kChevronMiddle, static_cast<int>(dpi), 96);
    const RECT chevron{client.right - middle * 2, client.top, client.right, client.bottom};
    chrome::DrawChevron(dc, chevron, false, chrome::Mix(body, palette.text, ink), dpi);

    COMBOBOXINFO parts{sizeof(parts)};
    if (GetComboBoxInfo(comboBox, &parts)) {
        DrawField(comboBox, dc, parts.rcItem, state);
    }
    if (ShowsFocus(comboBox)) {
        chrome::DrawFocusRing(dc, client, MulDiv(kButtonCornerRadius, static_cast<int>(dpi), 96),
                              palette, dpi);
    }
}

// After these the control draws its field by itself, over the inner edge of
// the ring or without it.
bool ChangesRing(UINT message) {
    switch (message) {
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
        case WM_UPDATEUISTATE:
        case WM_ENABLE:
            return true;
        default:
            return false;
    }
}

// Has the window of the list draw the chosen item into its field, as Windows asks it to when
// it paints the control.
void PrintChosenItem(HWND comboBox, HDC dc) {
    COMBOBOXINFO parts{sizeof(parts)};
    if (!GetComboBoxInfo(comboBox, &parts)) {
        return;
    }
    DRAWITEMSTRUCT item{};
    item.CtlType = ODT_COMBOBOX;
    item.CtlID = static_cast<UINT>(GetDlgCtrlID(comboBox));
    item.itemID = static_cast<UINT>(SendMessageW(comboBox, CB_GETCURSEL, 0, 0));
    item.itemAction = ODA_DRAWENTIRE;
    item.itemState = ODS_COMBOBOXEDIT | (IsWindowEnabled(comboBox) ? 0U : ODS_DISABLED);
    item.hwndItem = comboBox;
    item.hDC = dc;
    item.rcItem = parts.rcItem;
    if (item.itemID != static_cast<UINT>(CB_ERR)) {
        item.itemData =
            static_cast<ULONG_PTR>(SendMessageW(comboBox, CB_GETITEMDATA, item.itemID, 0));
    }
    const int saved = SaveDC(dc);
    SendMessageW(GetParent(comboBox), WM_DRAWITEM, item.CtlID, reinterpret_cast<LPARAM>(&item));
    RestoreDC(dc, saved);
}

LRESULT CALLBACK ComboBoxProc(HWND comboBox, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                              DWORD_PTR) noexcept try {
    switch (message) {
        case WM_ERASEBKGND:
            if (!chrome::CurrentPalette().highContrast) {
                return 1;  // painted whole in WM_PAINT
            }
            break;
        case WM_PAINT: {
            const chrome::Palette palette = chrome::CurrentPalette();
            if (palette.highContrast || wParam != 0) {
                break;
            }
            // The control asks for a part of itself at times. Its state shows
            // on all of it, so every paint is a whole one, and it reaches the
            // screen in one step.
            InvalidateRect(comboBox, nullptr, FALSE);
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(comboBox, &paint);
            RECT client{};
            GetClientRect(comboBox, &client);
            chrome::PaintOffScreen(dc, client, [comboBox, &palette](HDC memory, const RECT& area) {
                Paint(comboBox, memory, area, palette);
            });
            EndPaint(comboBox, &paint);
            return 0;
        }
        case WM_PRINTCLIENT: {
            const chrome::Palette palette = chrome::CurrentPalette();
            if (palette.highContrast) {
                // Windows prints the control. Of one that is not on the screen it leaves the
                // chosen item out, which its window draws.
                const LRESULT result = DefSubclassProc(comboBox, message, wParam, lParam);
                if (!IsWindowVisible(comboBox)) {
                    PrintChosenItem(comboBox, reinterpret_cast<HDC>(wParam));
                }
                return result;
            }
            RECT client{};
            GetClientRect(comboBox, &client);
            Paint(comboBox, reinterpret_cast<HDC>(wParam), client, palette);
            return 0;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(comboBox, ComboBoxProc, kSubclassId);
            break;
        default:
            break;
    }
    const LRESULT result = DefSubclassProc(comboBox, message, wParam, lParam);
    if (ChangesRing(message)) {
        // At once, so that the ring comes and goes together with the focus.
        InvalidateRect(comboBox, nullptr, FALSE);
        UpdateWindow(comboBox);
    }
    return result;
} catch (...) {
    return win::FailInWindowProcedure();
}

// A list with a field to type in keeps the focus in that field, a child of
// the control.
bool HasFocusWithin(HWND comboBox) {
    const HWND focus = GetFocus();
    return HasKeyboard(comboBox) || (focus && IsChild(comboBox, focus));
}

// Windows gives the wheel to the window under the pointer, whether it has the
// focus or not. A list would then change its choice while a page scrolls past.
LRESULT CALLBACK WheelProc(HWND comboBox, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                           DWORD_PTR) noexcept try {
    switch (message) {
        case WM_MOUSEWHEEL:
            if (!HasFocusWithin(comboBox)) {
                // Past the control: this hands the wheel on to the parent.
                return DefWindowProcW(comboBox, message, wParam, lParam);
            }
            break;
        case WM_NCDESTROY:
            RemoveWindowSubclass(comboBox, WheelProc, kSubclassId);
            break;
        default:
            break;
    }
    return DefSubclassProc(comboBox, message, wParam, lParam);
} catch (...) {
    return win::FailInWindowProcedure();
}

// The background that the field of a list has for its text: the parent's answer, as the
// field itself asks for it.
COLORREF FieldColor(HWND comboBox, HWND field, HDC dc) {
    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(comboBox), WM_CTLCOLOREDIT,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(field)));
    return back ? ColorOf(back) : GetSysColor(COLOR_WINDOW);
}

// What a list with a field to type in has around that field, which is a window of its own:
// the frame of a text field, and the arrow in it.
void PaintAroundField(HWND comboBox, HDC dc, const RECT& client, const chrome::Palette& palette) {
    COMBOBOXINFO parts{sizeof(parts)};
    if (!GetComboBoxInfo(comboBox, &parts)) {
        return;
    }
    const UINT dpi = GetDpiForWindow(comboBox);
    const ButtonState state = StateOf(comboBox);
    EditBoxFrame frame;
    // The parent sets the colors of a text on the DC, which is not its to keep.
    const int saved = SaveDC(dc);
    frame.behind = ColorOf(BrushBehind(comboBox, dc));
    frame.field = FieldColor(comboBox, parts.hwndItem, dc);
    RestoreDC(dc, saved);
    frame.disabled = state.disabled;
    frame.focused = HasFocusWithin(comboBox);
    // The arrow answers the pointer over it like a button, and stays pressed for as long as the
    // list is open. The tone goes from where Windows has the arrow to the end of the box, at its
    // whole height. At rest the arrow is the chevron alone.
    if (!state.disabled && (state.hot || state.pressed)) {
        frame.toned = {parts.rcButton.left, client.top, client.right, client.bottom};
        frame.tone = PlainButtonColor(state, palette, frame.field);
    }
    PaintEditBoxFrame(dc, client, frame, palette, dpi);

    const COLORREF under = IsRectEmpty(&frame.toned) ? frame.field : frame.tone;
    const int ink = state.disabled ? kChevronInkDisabled : kChevronInk;
    chrome::DrawChevron(dc, parts.rcButton, false, chrome::Mix(under, palette.text, ink), dpi);
}

// The line along the bottom of the frame changes with the keyboard, which the field has and
// not the list. The field tells the list that it has lost the keyboard in a message of
// Windows' own, without a name, so the field is watched itself.
LRESULT CALLBACK FieldOfComboBoxProc(HWND field, UINT message, WPARAM wParam, LPARAM lParam,
                                     UINT_PTR, DWORD_PTR) noexcept try {
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(field, FieldOfComboBoxProc, kSubclassId);
    }
    const LRESULT result = DefSubclassProc(field, message, wParam, lParam);
    if ((message == WM_SETFOCUS || message == WM_KILLFOCUS) &&
        !chrome::CurrentPalette().highContrast) {
        // At once, so that the line changes together with the focus. The field is left as it
        // is: it paints itself.
        RedrawWindow(GetParent(field), nullptr, nullptr,
                     RDW_INVALIDATE | RDW_NOCHILDREN | RDW_UPDATENOW);
    }
    return result;
} catch (...) {
    return win::FailInWindowProcedure();
}

LRESULT CALLBACK ComboBoxWithFieldProc(HWND comboBox, UINT message, WPARAM wParam, LPARAM lParam,
                                       UINT_PTR, DWORD_PTR) noexcept try {
    switch (message) {
        case WM_ERASEBKGND:
            if (!chrome::CurrentPalette().highContrast) {
                return 1;  // painted whole in WM_PAINT
            }
            break;
        case WM_PAINT: {
            const chrome::Palette palette = chrome::CurrentPalette();
            if (palette.highContrast || wParam != 0) {
                break;
            }
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(comboBox, &paint);
            // The field paints itself, and the list does not keep out of it by itself.
            COMBOBOXINFO parts{sizeof(parts)};
            if (GetComboBoxInfo(comboBox, &parts) && parts.hwndItem) {
                RECT field{};
                GetWindowRect(parts.hwndItem, &field);
                MapWindowPoints(nullptr, comboBox, reinterpret_cast<POINT*>(&field), 2);
                ExcludeClipRect(dc, field.left, field.top, field.right, field.bottom);
            }
            RECT client{};
            GetClientRect(comboBox, &client);
            chrome::PaintOffScreen(dc, client, [comboBox, &palette](HDC memory, const RECT& area) {
                PaintAroundField(comboBox, memory, area, palette);
            });
            EndPaint(comboBox, &paint);
            return 0;
        }
        case WM_PRINTCLIENT: {
            const chrome::Palette palette = chrome::CurrentPalette();
            if (palette.highContrast) {
                break;
            }
            RECT client{};
            GetClientRect(comboBox, &client);
            PaintAroundField(comboBox, reinterpret_cast<HDC>(wParam), client, palette);
            return 0;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(comboBox, ComboBoxWithFieldProc, kSubclassId);
            break;
        default:
            break;
    }
    return DefSubclassProc(comboBox, message, wParam, lParam);
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

void StyleComboBox(HWND comboBox) {
    SetWindowSubclass(comboBox, ComboBoxProc, kSubclassId, 0);
    TrackHover(comboBox);
    TakeWheelOnlyWithFocus(comboBox);
}

void StyleComboBoxWithField(HWND comboBox) {
    SetWindowSubclass(comboBox, ComboBoxWithFieldProc, kSubclassId, 0);
    // The field is a window of its own and keeps the pointer over it to itself. Marked as a
    // whole, the box would light its arrow up around the text and not over it.
    TrackHover(comboBox, HoverPart::Arrow);
    if (COMBOBOXINFO parts{sizeof(parts)}; GetComboBoxInfo(comboBox, &parts) && parts.hwndItem) {
        SetWindowSubclass(parts.hwndItem, FieldOfComboBoxProc, kSubclassId, 0);
    }
}

void TakeWheelOnlyWithFocus(HWND comboBox) {
    SetWindowSubclass(comboBox, WheelProc, kSubclassId, 0);
}

bool HasPlainComboBoxField(const DRAWITEMSTRUCT& item) {
    return (item.itemState & ODS_COMBOBOXEDIT) != 0 && !chrome::CurrentPalette().highContrast;
}

void DrawComboBoxItem(const DRAWITEMSTRUCT& item, HFONT font, int textInset, ItemText writing) {
    const HDC dc = item.hDC;
    RECT place = item.rcItem;
    // The field of the closed list looks the same with and without the focus,
    // which the ring around the whole control marks.
    const bool plainField = HasPlainComboBoxField(item);
    const bool selected = (item.itemState & ODS_SELECTED) != 0 && !plainField;
    // The chosen item of an open list has the highlight of the system, or the
    // accent color that the palette takes in its place.
    const chrome::Palette palette = chrome::CurrentPalette();
    if (plainField) {
        // The control asks for its field alone at times, past its own painting.
        // So the field keeps clear of the chevron here, whatever room the
        // control gives it, and has the color of the control at this moment.
        RECT client{};
        GetClientRect(item.hwndItem, &client);
        const int dpi = static_cast<int>(GetDpiForWindow(item.hwndItem));
        place.right = std::min(place.right, client.right - MulDiv(kFieldEnd, dpi, 96));
        chrome::FillSolidRect(dc, place, BodyColor(item.hwndItem, dc, palette));
    } else if (selected) {
        chrome::FillSolidRect(dc, place, palette.accent);
    } else {
        chrome::FillSolidRect(dc, place, chrome::OpenListColor(palette));
    }
    if (item.itemID == static_cast<UINT>(-1)) {
        return;  // nothing is chosen
    }
    const LRESULT length = SendMessageW(item.hwndItem, CB_GETLBTEXTLEN, item.itemID, 0);
    if (length == CB_ERR) {
        return;
    }
    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
    SendMessageW(item.hwndItem, CB_GETLBTEXT, item.itemID, reinterpret_cast<LPARAM>(text.data()));
    text.resize(static_cast<size_t>(length));

    const int saved = SaveDC(dc);
    if (font) {
        SelectObject(dc, font);
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, (item.itemState & ODS_DISABLED) ? chrome::GrayText(palette)
                     : selected                      ? palette.onAccent
                                                     : palette.fieldText);
    // The line stands where DT_VCENTER would put it, with its cell in the
    // middle, unless its letters would be cut there.
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    const int height = place.bottom - place.top;
    const int middle = place.top + (height - metrics.tmHeight) / 2 + metrics.tmAscent;
    const int baseline =
        core::BaselineForWholeLetters(place.top, height, middle, ReachOfLetters(dc, text));
    RECT area{place.left + textInset, baseline - metrics.tmAscent, place.right,
              baseline - metrics.tmAscent + metrics.tmHeight};
    // As far as the text goes to the sides, and no further up or down than the
    // item: a letter that leans out on the left ends at the inset.
    IntersectClipRect(dc, area.left, place.top, area.right, place.bottom);
    if (writing == ItemText::Plain && WritesPlain(dc, text, area.right - area.left)) {
        // Where DrawTextW would begin the text.
        SetTextAlign(dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
        ExtTextOutW(dc, area.left, area.top, 0, nullptr, text.c_str(),
                    static_cast<UINT>(text.size()), nullptr);
    } else {
        DrawTextW(dc, text.c_str(), -1, &area,
                  DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS | DT_NOCLIP);
    }
    RestoreDC(dc, saved);

    if (!plainField && (item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT)) {
        DrawFocusRect(dc, &place);
    }
}

}  // namespace polarpins::ui
