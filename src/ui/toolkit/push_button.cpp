// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/push_button.hpp"

#include <iterator>

#include "render/gdiplus.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr int kCornerRadius = kButtonCornerRadius;

// How a button looks in one of its states. An alpha of 0 leaves that part out.
struct Face {
    COLORREF fill = 0;
    BYTE fillAlpha = 0;
    COLORREF edge = 0;  // the border on all sides
    BYTE edgeAlpha = 0;
    BYTE lowerEdgeAlpha = 0;  // of the ink of the palette, added along the bottom
    COLORREF text = 0;
};

// The states stand well apart. Steps of a few levels, as WinUI has them between
// a resting, a hovered and a pressed button, went unnoticed on a real screen.

// A plain button rests lighter than the dialog and turns to the tones that the
// toolbar buttons of the frame windows have under the pointer and when pressed.
Face PlainFace(const chrome::Palette& palette, const ButtonState& state) {
    Face face;
    face.edge = palette.ink;
    face.text = palette.text;
    if (palette.dark) {
        // The ink over what lies behind the button, more of it in each state: the tones of
        // the palette are those of the bars, and a button on a sheet would hardly show in
        // them. No darker lower edge, which is the shadow of a light button.
        face.fill = palette.ink;
        if (state.disabled) {
            face.fillAlpha = 8;
            face.edgeAlpha = 14;
            face.text = chrome::DisabledText(palette);
            return face;
        }
        face.fillAlpha = state.pressed ? BYTE{58} : state.hot ? BYTE{38} : BYTE{15};
        face.edgeAlpha = state.pressed ? BYTE{34} : BYTE{24};
        return face;
    }
    if (state.disabled) {
        face.fill = palette.disabledFace;
        face.fillAlpha = 77;
        face.edgeAlpha = kButtonEdgeAlpha;
        face.text = chrome::Mix(palette.base, palette.ink, 92);
        return face;
    }
    face.fillAlpha = 255;
    if (state.pressed) {
        // No darker lower edge: the button no longer stands out of the dialog.
        face.fill = palette.pressed;
        face.edgeAlpha = 56;
        return face;
    }
    face.lowerEdgeAlpha = 27;
    if (state.hot) {
        face.fill = palette.hover;
        face.edgeAlpha = 38;
        return face;
    }
    face.fill = palette.paper;
    face.fillAlpha = 179;
    face.edgeAlpha = kButtonEdgeAlpha;
    return face;
}

// The main button lights up under the pointer and darkens when pressed.
Face MainFace(const chrome::Palette& palette, const ButtonState& state) {
    constexpr int kLighter = 40;
    constexpr int kDarker = 56;
    Face face;
    face.text = palette.onControl;
    if (palette.dark) {
        // A light button on the dark dialog: it darkens under the pointer, and more when
        // pressed, as the main button of Windows 11 does there.
        if (state.disabled) {
            face.fill = palette.ink;
            face.fillAlpha = 40;
            face.text = chrome::Mix(palette.base, palette.ink, 120);
            return face;
        }
        face.fillAlpha = 255;
        face.fill = chrome::Mix(palette.control, palette.paper,
                                state.pressed ? kDarker
                                : state.hot   ? kDarker / 2
                                              : 0);
        return face;
    }
    if (state.disabled) {
        face.fill = palette.ink;
        face.fillAlpha = 55;
        return face;
    }
    face.fillAlpha = 255;
    if (state.pressed) {
        face.fill = chrome::Mix(palette.control, palette.ink, kDarker);
        return face;
    }
    face.fill = state.hot ? chrome::Mix(palette.control, palette.paper, kLighter) : palette.control;
    face.edge = palette.paper;
    face.edgeAlpha = 20;
    face.lowerEdgeAlpha = 36;
    return face;
}

gp::Color ToGdi(COLORREF color, BYTE alpha) {
    return {alpha, GetRValue(color), GetGValue(color), GetBValue(color)};
}

void PaintFace(HDC dc, const RECT& rect, const Face& face, const chrome::Palette& palette,
               UINT dpi) {
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const float left = static_cast<float>(rect.left);
    const float top = static_cast<float>(rect.top);
    const float width = static_cast<float>(rect.right - rect.left);
    const float height = static_cast<float>(rect.bottom - rect.top);
    const float radius = static_cast<float>(MulDiv(kCornerRadius, static_cast<int>(dpi), 96));
    const float line = static_cast<float>(chrome::HairlineWidth(dpi));

    gp::GraphicsPath shape;
    chrome::AddRoundedRect(shape, left, top, width, height, radius);
    const gp::SolidBrush fill(ToGdi(face.fill, face.fillAlpha));
    graphics.FillPath(&fill, &shape);

    // The middle of the stroke lies half a line inside, so the border stays
    // within the button.
    gp::GraphicsPath border;
    chrome::AddRoundedRect(border, left + line / 2, top + line / 2, width - line, height - line,
                           radius - line / 2);
    if (face.edgeAlpha != 0) {
        const gp::Pen pen(ToGdi(face.edge, face.edgeAlpha), line);
        graphics.DrawPath(&pen, &border);
    }
    if (face.lowerEdgeAlpha != 0) {
        graphics.SetClip(gp::RectF(left, top + height - line, width, line));
        const gp::Pen pen(ToGdi(palette.ink, face.lowerEdgeAlpha), line);
        graphics.DrawPath(&pen, &border);
        graphics.ResetClip();
    }
}

void PaintPushButton(HDC dc, const RECT& rect, const NMCUSTOMDRAW& draw,
                     const chrome::Palette& palette, bool isMain) {
    const HWND button = draw.hdr.hwndFrom;
    const UINT dpi = GetDpiForWindow(button);
    ButtonState state;
    state.disabled = (draw.uItemState & CDIS_DISABLED) != 0;
    state.pressed = (draw.uItemState & CDIS_SELECTED) != 0;
    state.hot = (draw.uItemState & CDIS_HOT) != 0;
    const Face face = isMain ? MainFace(palette, state) : PlainFace(palette, state);

    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(button), WM_CTLCOLORBTN,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(button)));
    FillRect(dc, &rect, back ? back : GetSysColorBrush(COLOR_BTNFACE));
    PaintFace(dc, rect, face, palette, dpi);

    wchar_t caption[128]{};
    GetWindowTextW(button, caption, static_cast<int>(std::size(caption)));
    const LRESULT uiState = SendMessageW(button, WM_QUERYUISTATE, 0, 0);
    const auto font = reinterpret_cast<HFONT>(SendMessageW(button, WM_GETFONT, 0, 0));
    const HGDIOBJ previous = font ? SelectObject(dc, font) : nullptr;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, face.text);
    RECT text = rect;
    const UINT prefix = (uiState & UISF_HIDEACCEL) ? DT_HIDEPREFIX : 0;
    DrawTextW(dc, caption, -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE | prefix);
    if (previous) {
        SelectObject(dc, previous);
    }

    if ((draw.uItemState & CDIS_FOCUS) && !(uiState & UISF_HIDEFOCUS)) {
        chrome::DrawFocusRing(dc, rect, MulDiv(kCornerRadius, static_cast<int>(dpi), 96), palette,
                              dpi);
    }
}

}  // namespace

COLORREF PlainButtonColor(const ButtonState& state, const chrome::Palette& palette,
                          COLORREF behind) {
    const Face face = PlainFace(palette, state);
    return chrome::Mix(behind, face.fill, face.fillAlpha);
}

void PaintPlainButtonBody(HDC dc, const RECT& rect, const ButtonState& state,
                          const chrome::Palette& palette, COLORREF behind, UINT dpi) {
    // Filled with the very color that PlainButtonColor names, so that what is
    // drawn over the body in that color leaves no trace.
    Face face = PlainFace(palette, state);
    face.fill = chrome::Mix(behind, face.fill, face.fillAlpha);
    face.fillAlpha = 255;
    PaintFace(dc, rect, face, palette, dpi);
}

LRESULT DrawPushButton(const NMCUSTOMDRAW& draw, const chrome::Palette& palette, bool isMain) {
    if (palette.highContrast || draw.dwDrawStage != CDDS_PREPAINT) {
        return CDRF_DODEFAULT;
    }
    chrome::PaintOffScreen(draw.hdc, draw.rc,
                           [&draw, &palette, isMain](HDC memory, const RECT& area) {
                               PaintPushButton(memory, area, draw, palette, isMain);
                           });
    return CDRF_SKIPDEFAULT;
}

}  // namespace polarpins::ui
