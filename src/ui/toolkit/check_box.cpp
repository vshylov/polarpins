// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/check_box.hpp"

#include <algorithm>
#include <iterator>

#include "render/gdiplus.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr int kBoxRadius = 3;
constexpr int kRingRadius = 4;

// How the box looks in one of its states. An alpha of 0 leaves that part out.
struct BoxLook {
    COLORREF fill = 0;
    BYTE fillAlpha = 255;
    COLORREF edge = 0;
    BYTE edgeAlpha = 0;
    COLORREF mark = 0;
};

// An empty box is an outline that darkens under the pointer; a marked one is
// filled with the control color and, like the main button, lights up under
// the pointer and darkens when pressed.
BoxLook LookOf(const CheckBoxStatus& status, COLORREF behind, const chrome::Palette& palette) {
    BoxLook look;
    const bool marked = status.mark != CheckMark::None;
    if (palette.highContrast) {
        look.fill = marked ? palette.control : behind;
        look.mark = palette.onControl;
        look.edge = status.disabled                ? GetSysColor(COLOR_GRAYTEXT)
                    : status.hot || status.pressed ? palette.control
                                                   : palette.text;
        look.edgeAlpha = 255;
        if (status.disabled && marked) {
            look.fill = look.edge;
        }
        return look;
    }
    if (palette.dark) {
        if (status.disabled) {
            look.mark = palette.base;
            look.fill = palette.ink;
            look.fillAlpha = marked ? BYTE{55} : BYTE{0};
            look.edge = palette.ink;
            look.edgeAlpha = marked ? BYTE{0} : BYTE{55};
            return look;
        }
        if (marked) {
            look.fill = chrome::Mix(palette.control, palette.paper,
                                    status.pressed ? 56
                                    : status.hot   ? 28
                                                   : 0);
            look.mark = palette.onControl;
            return look;
        }
        // An empty box is darker than what it lies on, as Windows 11 has it in the dark,
        // and its outline is lighter than that of a light box is dark.
        look.fill = status.pressed ? palette.pressed : status.hot ? palette.hover : palette.paper;
        look.fillAlpha = status.pressed || status.hot ? BYTE{255} : BYTE{40};
        look.edge = palette.ink;
        look.edgeAlpha = status.pressed ? BYTE{100} : status.hot ? BYTE{180} : BYTE{139};
        return look;
    }
    if (status.disabled) {
        look.mark = palette.paper;
        if (marked) {
            look.fill = palette.ink;
            look.fillAlpha = 55;
        } else {
            look.fillAlpha = 0;
            look.edge = palette.ink;
            look.edgeAlpha = 55;
        }
        return look;
    }
    if (marked) {
        look.fill = status.pressed ? chrome::Mix(palette.control, palette.ink, 56)
                    : status.hot   ? chrome::Mix(palette.control, palette.paper, 40)
                                   : palette.control;
        look.mark = palette.onControl;
        return look;
    }
    look.fill = status.pressed ? palette.pressed : status.hot ? palette.hover : palette.paper;
    look.fillAlpha = status.pressed || status.hot ? BYTE{255} : BYTE{179};
    look.edge = palette.ink;
    look.edgeAlpha = status.pressed ? BYTE{90} : status.hot ? BYTE{150} : BYTE{114};
    return look;
}

gp::Color ToGdi(COLORREF color, BYTE alpha = 255) {
    return {alpha, GetRValue(color), GetGValue(color), GetBValue(color)};
}

CheckBoxStatus StatusOf(const NMCUSTOMDRAW& draw) {
    CheckBoxStatus status;
    const LRESULT check = SendMessageW(draw.hdr.hwndFrom, BM_GETCHECK, 0, 0);
    status.mark = check == BST_CHECKED         ? CheckMark::Check
                  : check == BST_INDETERMINATE ? CheckMark::Dash
                                               : CheckMark::None;
    status.hot = (draw.uItemState & CDIS_HOT) != 0;
    status.pressed = (draw.uItemState & CDIS_SELECTED) != 0;
    status.disabled = (draw.uItemState & CDIS_DISABLED) != 0;
    return status;
}

void PaintCheckBox(HDC dc, const RECT& rect, const NMCUSTOMDRAW& draw,
                   const chrome::Palette& palette) {
    const HWND button = draw.hdr.hwndFrom;
    const UINT dpi = GetDpiForWindow(button);
    const auto px = [dpi](int logical) { return MulDiv(logical, static_cast<int>(dpi), 96); };
    const CheckBoxStatus status = StatusOf(draw);

    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(button), WM_CTLCOLORBTN,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(button)));
    const HBRUSH behindBrush = back ? back : GetSysColorBrush(COLOR_BTNFACE);
    LOGBRUSH brushInfo{};
    const COLORREF behind = GetObjectW(behindBrush, sizeof(brushInfo), &brushInfo)
                                ? brushInfo.lbColor
                                : GetSysColor(COLOR_BTNFACE);
    FillRect(dc, &rect, behindBrush);

    const int side = px(kCheckBoxSide);
    const int boxLeft = rect.left + px(kCheckBoxPadding);
    const int boxTop = rect.top + (rect.bottom - rect.top - side) / 2;
    PaintCheckBoxMark(dc, RECT{boxLeft, boxTop, boxLeft + side, boxTop + side}, status, behind,
                      palette, dpi);

    wchar_t caption[256]{};
    GetWindowTextW(button, caption, static_cast<int>(std::size(caption)));
    const LRESULT uiState = SendMessageW(button, WM_QUERYUISTATE, 0, 0);
    const auto font = reinterpret_cast<HFONT>(SendMessageW(button, WM_GETFONT, 0, 0));
    const HGDIOBJ previous = font ? SelectObject(dc, font) : nullptr;
    const UINT format =
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | ((uiState & UISF_HIDEACCEL) ? DT_HIDEPREFIX : 0);
    RECT text{boxLeft + side + px(kCheckBoxGap), rect.top, rect.right, rect.bottom};
    RECT measured = text;
    DrawTextW(dc, caption, -1, &measured, format | DT_CALCRECT);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, status.disabled ? chrome::DisabledText(palette) : palette.text);
    DrawTextW(dc, caption, -1, &text, format);
    if (previous) {
        SelectObject(dc, previous);
    }

    if ((draw.uItemState & CDIS_FOCUS) && !(uiState & UISF_HIDEFOCUS)) {
        // Around the box and the caption, not around the room left after them.
        RECT ring = rect;
        ring.right = std::min<LONG>(rect.right, measured.right + px(kCheckBoxTail));
        chrome::DrawFocusRing(dc, ring, px(kRingRadius), palette, dpi);
    }
}

}  // namespace

void PaintCheckBoxMark(HDC dc, const RECT& box, const CheckBoxStatus& status, COLORREF behind,
                       const chrome::Palette& palette, UINT dpi) {
    const BoxLook look = LookOf(status, behind, palette);
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const float left = static_cast<float>(box.left);
    const float top = static_cast<float>(box.top);
    const float side = static_cast<float>(box.right - box.left);
    const float radius = static_cast<float>(MulDiv(kBoxRadius, static_cast<int>(dpi), 96));
    const float line = static_cast<float>(chrome::HairlineWidth(dpi));

    if (look.fillAlpha != 0) {
        gp::GraphicsPath shape;
        chrome::AddRoundedRect(shape, left, top, side, side, radius);
        const gp::SolidBrush fill(ToGdi(look.fill, look.fillAlpha));
        graphics.FillPath(&fill, &shape);
    }
    if (look.edgeAlpha != 0) {
        // The middle of the stroke lies half a line inside the box.
        gp::GraphicsPath border;
        chrome::AddRoundedRect(border, left + line / 2, top + line / 2, side - line, side - line,
                               radius - line / 2);
        const gp::Pen pen(ToGdi(look.edge, look.edgeAlpha), line);
        graphics.DrawPath(&pen, &border);
    }
    if (status.mark == CheckMark::None) {
        return;
    }

    // The mark in sixteenths of the box, drawn with a round pen.
    const float unit = side / 16;
    gp::Pen pen(ToGdi(look.mark), 1.6f * unit);
    pen.SetStartCap(gp::LineCapRound);
    pen.SetEndCap(gp::LineCapRound);
    pen.SetLineJoin(gp::LineJoinRound);
    const auto at = [&](float x, float y) { return gp::PointF(left + x * unit, top + y * unit); };
    if (status.mark == CheckMark::Check) {
        const gp::PointF points[] = {at(4.2f, 8.3f), at(6.9f, 11.0f), at(11.8f, 5.3f)};
        graphics.DrawLines(&pen, points, static_cast<INT>(std::size(points)));
    } else {
        graphics.DrawLine(&pen, at(4.6f, 8.0f), at(11.4f, 8.0f));
    }
}

LRESULT DrawCheckBox(const NMCUSTOMDRAW& draw, const chrome::Palette& palette) {
    if (draw.dwDrawStage != CDDS_PREPAINT) {
        return CDRF_DODEFAULT;
    }
    chrome::PaintOffScreen(draw.hdc, draw.rc, [&draw, &palette](HDC memory, const RECT& area) {
        PaintCheckBox(memory, area, draw, palette);
    });
    return CDRF_SKIPDEFAULT;
}

}  // namespace polarpins::ui
