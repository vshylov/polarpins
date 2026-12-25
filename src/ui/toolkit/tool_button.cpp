// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/tool_button.hpp"

#include <algorithm>

#include "render/gdiplus.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/dialog_window.hpp"
#include "ui/toolkit/hover.hpp"
#include "win/handles.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr int kIconSize = 16;
constexpr int kIconGap = 4;
constexpr int kCornerRadius = 3;
constexpr int kSwatchRadius = 4;
constexpr BYTE kSwatchBorderAlpha = 64;
constexpr BYTE kSwatchHotAlpha = 150;
constexpr BYTE kSwatchPressedAlpha = 210;

int Scaled(int value, UINT dpi) {
    return MulDiv(value, static_cast<int>(dpi), 96);
}

gp::Color ToGdi(core::Color color) {
    return {255, color.r, color.g, color.b};
}

void FillBox(HDC dc, int x, int y, int width, int height, COLORREF color) {
    chrome::FillSolidRect(dc, RECT{x, y, x + width, y + height}, color);
}

void FillRoundedRect(gp::Graphics& graphics, const gp::Brush& brush, float x, float y, float width,
                     float height, float radius) {
    const float diameter = radius * 2;
    gp::GraphicsPath path;
    path.AddArc(x, y, diameter, diameter, 180, 90);
    path.AddArc(x + width - diameter, y, diameter, diameter, 270, 90);
    path.AddArc(x + width - diameter, y + height - diameter, diameter, diameter, 0, 90);
    path.AddArc(x, y + height - diameter, diameter, diameter, 90, 90);
    path.CloseFigure();
    graphics.FillPath(&brush, &path);
}

// The outline is the difference of two filled shapes, which keeps its straight
// edges on whole pixels and leaves only the corners antialiased.
void DrawButtonFace(HDC dc, int width, int height, core::Color fill, core::Color border, UINT dpi) {
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const float line = static_cast<float>(std::max(1, Scaled(1, dpi)));
    const float radius = static_cast<float>(Scaled(kCornerRadius, dpi));
    const float fullWidth = static_cast<float>(width);
    const float fullHeight = static_cast<float>(height);
    const gp::SolidBrush borderBrush(ToGdi(border));
    const gp::SolidBrush fillBrush(ToGdi(fill));
    FillRoundedRect(graphics, borderBrush, 0, 0, fullWidth, fullHeight, radius);
    FillRoundedRect(graphics, fillBrush, line, line, fullWidth - line * 2, fullHeight - line * 2,
                    std::max(radius - line, 0.5f));
}

void DrawAlignIcon(HDC dc, ToolIcon icon, int x, int y, int size, COLORREF color, UINT dpi) {
    const int thickness = std::max(1, Scaled(1, dpi));
    const int rows = 5;
    const int step = (size - thickness) / (rows - 1);
    for (int row = 0; row < rows; ++row) {
        const int width = row % 2 == 0 ? size : size * 5 / 8;
        int left = x;
        if (icon == ToolIcon::AlignCenter) {
            left = x + (size - width) / 2;
        } else if (icon == ToolIcon::AlignRight) {
            left = x + size - width;
        }
        FillBox(dc, left, y + row * step, width, thickness, color);
    }
}

void DrawStyleLetter(HDC dc, ToolIcon icon, const RECT& rect, COLORREF color, UINT dpi) {
    const win::UniqueFont letterFont(CreateFontW(
        -Scaled(14, dpi), 0, 0, 0, icon == ToolIcon::Bold ? FW_BOLD : FW_NORMAL,
        icon == ToolIcon::Italic, icon == ToolIcon::Underline, FALSE, DEFAULT_CHARSET,
        OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Georgia"));
    const win::ScopedSelectObject selected(dc, letterFont.get());
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    const wchar_t* letter = icon == ToolIcon::Bold ? L"B" : icon == ToolIcon::Italic ? L"I" : L"U";
    RECT area = rect;
    DrawTextW(dc, letter, 1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void PaintToolButton(HDC dc, const RECT& rect, const NMCUSTOMDRAW& draw, ToolIcon icon,
                     const wchar_t* caption, HFONT font, UINT dpi, core::Color background) {
    // A button without a theme does not redraw itself for the pointer, so it
    // may be set up with TrackHover, which does.
    const bool hot = (draw.uItemState & CDIS_HOT) != 0 || IsHovered(draw.hdr.hwndFrom);
    const bool pressed = (draw.uItemState & CDIS_SELECTED) != 0;
    const bool disabled = (draw.uItemState & CDIS_DISABLED) != 0;
    const bool checked = SendMessageW(draw.hdr.hwndFrom, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const int width = rect.right - rect.left;
    const int height = rect.bottom - rect.top;

    FillBox(dc, rect.left, rect.top, width, height, ToColorRef(background));
    if (!disabled && (hot || pressed || checked)) {
        const int shade = pressed ? 45 : checked ? (hot ? 35 : 25) : 12;
        DrawButtonFace(dc, width, height, core::ShadeApart(background, shade),
                       core::ShadeApart(background, 110), dpi);
    }

    const chrome::Palette palette = chrome::CurrentPalette();
    const COLORREF ink = disabled ? chrome::GrayText(palette) : palette.ink;
    const int iconSize = Scaled(kIconSize, dpi);
    switch (icon) {
        case ToolIcon::Bold:
        case ToolIcon::Italic:
        case ToolIcon::Underline:
            DrawStyleLetter(dc, icon, rect, ink, dpi);
            break;
        case ToolIcon::ChevronUp:
        case ToolIcon::ChevronDown:
            chrome::DrawChevron(dc, rect, icon == ToolIcon::ChevronUp,
                                ToColorRef(core::ShadeApart(background, 120)), dpi);
            break;
        default: {
            const int alignSize = iconSize * 3 / 4;
            const int iconX = rect.left + Scaled(kIconGap, dpi);
            DrawAlignIcon(dc, icon, iconX, rect.top + (height - alignSize) / 2, alignSize, ink,
                          dpi);
            if (caption) {
                const win::ScopedSelectObject selected(dc, font);
                SetBkMode(dc, TRANSPARENT);
                SetTextColor(dc, ink);
                RECT text{iconX + alignSize + Scaled(kIconGap, dpi), rect.top, rect.right,
                          rect.bottom};
                DrawTextW(dc, caption, -1, &text,
                          DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            }
            break;
        }
    }

    // The same mark as on every other control the program draws.
    if ((draw.uItemState & CDIS_FOCUS) &&
        !(SendMessageW(draw.hdr.hwndFrom, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
        chrome::DrawFocusRing(dc, rect, Scaled(kCornerRadius, dpi), palette, dpi);
    }
}

// A rectangle whose left and right corners are rounded each by its own radius.
void AddSegmentShape(gp::GraphicsPath& path, float x, float y, float width, float height,
                     float leftRadius, float rightRadius) {
    const auto corner = [&path](float cornerX, float cornerY, float radius, float left, float top,
                                float start) {
        if (radius > 0) {
            path.AddArc(left, top, radius * 2, radius * 2, start, 90);
        } else {
            path.AddLine(cornerX, cornerY, cornerX, cornerY);
        }
    };
    const float right = x + width;
    const float bottom = y + height;
    corner(x, y, leftRadius, x, y, 180);
    corner(right, y, rightRadius, right - rightRadius * 2, y, 270);
    corner(right, bottom, rightRadius, right - rightRadius * 2, bottom - rightRadius * 2, 0);
    corner(x, bottom, leftRadius, x, bottom - leftRadius * 2, 90);
    path.CloseFigure();
}

// How a segment looks in one of its states.
struct SegmentLook {
    COLORREF fill = 0;
    BYTE fillAlpha = 255;
    COLORREF edge = 0;
    BYTE edgeAlpha = 0;
    BYTE lowerEdgeAlpha = 0;  // of the ink of the palette, added along the bottom
    COLORREF ink = 0;         // the icon
};

struct SegmentState {
    bool checked = false;
    bool hot = false;
    bool pressed = false;
    bool disabled = false;
};

// The states stand as far apart as those of a push button, and the checked
// one differs from them all by its color.
SegmentLook LookOfSegment(const chrome::Palette& palette, COLORREF behind,
                          const SegmentState& state) {
    SegmentLook look;
    if (palette.highContrast) {
        look.edge = palette.text;
        look.edgeAlpha = 255;
        if (state.checked) {
            look.fill = palette.control;
            look.ink = palette.onControl;
        } else {
            const int shade = state.pressed ? 60 : state.hot ? 30 : 0;
            look.fill = ToColorRef(core::ShadeApart(FromColorRef(behind), shade));
            look.ink = state.disabled ? chrome::DisabledText(palette) : palette.text;
        }
        return look;
    }
    look.edge = palette.ink;
    look.edgeAlpha = 23;
    look.ink = palette.text;
    if (palette.dark) {
        // As a push button has it there: the ink over what lies behind, and no lower edge.
        look.fill = palette.ink;
        if (state.disabled) {
            look.fillAlpha = 8;
            look.ink = chrome::DisabledText(palette);
        } else if (state.checked) {
            // The control color shows through what is behind the segment, and the icon is
            // of that color, lightened.
            const int share = state.pressed ? 120 : state.hot ? 96 : 72;
            look.fill = chrome::Mix(behind, palette.control, share);
            look.ink = chrome::Mix(palette.control, palette.ink, 110);
        } else {
            look.fillAlpha = state.pressed ? BYTE{58} : state.hot ? BYTE{38} : BYTE{15};
        }
        return look;
    }
    look.lowerEdgeAlpha = 27;
    if (state.disabled) {
        look.fill = palette.disabledFace;
        look.fillAlpha = 77;
        look.lowerEdgeAlpha = 0;
        look.ink = chrome::DisabledText(palette);
    } else if (state.checked) {
        const int share = state.pressed ? 102 : state.hot ? 79 : 56;  // of the control color
        look.fill = chrome::Mix(palette.paper, palette.control, share);
        look.ink = chrome::Mix(palette.control, palette.ink, 90);
    } else if (state.pressed) {
        look.fill = palette.pressed;
    } else if (state.hot) {
        look.fill = palette.hover;
    } else {
        look.fill = palette.paper;
        look.fillAlpha = 179;
    }
    return look;
}

void PaintSegmentButton(HDC dc, const RECT& rect, const NMCUSTOMDRAW& draw, ToolIcon icon,
                        SegmentPlace place, const chrome::Palette& palette, SegmentArrow arrow,
                        bool open) {
    constexpr int kSegmentRadius = 4;
    constexpr int kAlignIconSize = 13;
    // Logical pixels. The arrow is the chevron of a drop-down list, in the
    // tone that it has there.
    constexpr int kArrowRoom = 14;    // of the width, taken from the icon
    constexpr int kArrowMiddle = 14;  // from the right edge
    constexpr int kArrowInk = 140;    // of 255 of the icon's color
    const HWND button = draw.hdr.hwndFrom;
    const UINT dpi = GetDpiForWindow(button);
    SegmentState state;
    state.checked = SendMessageW(button, BM_GETCHECK, 0, 0) == BST_CHECKED;
    state.hot = (draw.uItemState & CDIS_HOT) != 0;
    state.pressed = open || (draw.uItemState & CDIS_SELECTED) != 0;
    state.disabled = (draw.uItemState & CDIS_DISABLED) != 0;

    const auto back = reinterpret_cast<HBRUSH>(SendMessageW(GetParent(button), WM_CTLCOLORBTN,
                                                            reinterpret_cast<WPARAM>(dc),
                                                            reinterpret_cast<LPARAM>(button)));
    const HBRUSH behindBrush = back ? back : GetSysColorBrush(COLOR_BTNFACE);
    LOGBRUSH brushInfo{};
    const COLORREF behind = GetObjectW(behindBrush, sizeof(brushInfo), &brushInfo)
                                ? brushInfo.lbColor
                                : GetSysColor(COLOR_BTNFACE);
    FillRect(dc, &rect, behindBrush);
    const SegmentLook look = LookOfSegment(palette, behind, state);

    {
        gp::Graphics graphics(dc);
        graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
        const float line = static_cast<float>(chrome::HairlineWidth(dpi));
        const float radius = static_cast<float>(Scaled(kSegmentRadius, dpi));
        // Every button but the first leaves its left edge to its neighbor: the
        // shape starts one line outside the button, where nothing is drawn.
        const float outside = place == SegmentPlace::First ? 0 : line;
        const float left = static_cast<float>(rect.left) - outside;
        const float top = static_cast<float>(rect.top);
        const float width = static_cast<float>(rect.right - rect.left) + outside;
        const float height = static_cast<float>(rect.bottom - rect.top);
        const float leftRadius = place == SegmentPlace::First ? radius : 0;
        const float rightRadius = place == SegmentPlace::Last ? radius : 0;

        gp::GraphicsPath shape;
        AddSegmentShape(shape, left, top, width, height, leftRadius, rightRadius);
        const gp::SolidBrush fill(gp::Color(look.fillAlpha, GetRValue(look.fill),
                                            GetGValue(look.fill), GetBValue(look.fill)));
        graphics.FillPath(&fill, &shape);

        // The middle of the stroke lies half a line inside the shape.
        gp::GraphicsPath border;
        AddSegmentShape(border, left + line / 2, top + line / 2, width - line, height - line,
                        std::max(leftRadius - line / 2, 0.0f),
                        std::max(rightRadius - line / 2, 0.0f));
        const gp::Pen edge(gp::Color(look.edgeAlpha, GetRValue(look.edge), GetGValue(look.edge),
                                     GetBValue(look.edge)),
                           line);
        graphics.DrawPath(&edge, &border);
        if (look.lowerEdgeAlpha != 0) {
            graphics.SetClip(gp::RectF(static_cast<float>(rect.left), top + height - line,
                                       static_cast<float>(rect.right - rect.left), line));
            const gp::Pen lower(gp::Color(look.lowerEdgeAlpha, GetRValue(palette.ink),
                                          GetGValue(palette.ink), GetBValue(palette.ink)),
                                line);
            graphics.DrawPath(&lower, &border);
            graphics.ResetClip();
        }
    }

    RECT iconArea = rect;
    if (arrow == SegmentArrow::Shown) {
        iconArea.right -= Scaled(kArrowRoom, dpi);
        const int middle = Scaled(kArrowMiddle, dpi);
        const RECT arrowArea{rect.right - middle * 2, rect.top, rect.right, rect.bottom};
        const COLORREF body = chrome::Mix(behind, look.fill, look.fillAlpha);
        chrome::DrawChevron(dc, arrowArea, false, chrome::Mix(body, look.ink, kArrowInk), dpi);
    }
    switch (icon) {
        case ToolIcon::Bold:
        case ToolIcon::Italic:
        case ToolIcon::Underline:
            DrawStyleLetter(dc, icon, iconArea, look.ink, dpi);
            break;
        default: {
            const int size = Scaled(kAlignIconSize, dpi);
            DrawAlignIcon(dc, icon, iconArea.left + (iconArea.right - iconArea.left - size) / 2,
                          rect.top + (rect.bottom - rect.top - size) / 2, size, look.ink, dpi);
            break;
        }
    }

    if ((open || (draw.uItemState & CDIS_FOCUS)) &&
        !(SendMessageW(button, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
        chrome::DrawFocusRing(dc, rect, Scaled(kSegmentRadius, dpi), palette, dpi);
    }
}

}  // namespace

LRESULT DrawSegmentButton(const NMCUSTOMDRAW& draw, ToolIcon icon, SegmentPlace place,
                          const chrome::Palette& palette, SegmentArrow arrow, bool open) {
    if (draw.dwDrawStage != CDDS_PREPAINT) {
        return CDRF_DODEFAULT;
    }
    chrome::PaintOffScreen(
        draw.hdc, draw.rc,
        [&draw, icon, place, &palette, arrow, open](HDC memory, const RECT& area) {
            PaintSegmentButton(memory, area, draw, icon, place, palette, arrow, open);
        });
    return CDRF_SKIPDEFAULT;
}

LRESULT DrawToolButton(const NMCUSTOMDRAW& draw, ToolIcon icon, const wchar_t* caption, HFONT font,
                       UINT dpi, core::Color background) {
    if (draw.dwDrawStage != CDDS_PREPAINT) {
        return CDRF_DODEFAULT;
    }
    // Painted off-screen, so a hovered button never shows a half-drawn state.
    chrome::PaintOffScreen(
        draw.hdc, draw.rc,
        [&draw, icon, caption, font, dpi, background](HDC memory, const RECT& area) {
            PaintToolButton(memory, area, draw, icon, caption, font, dpi, background);
        });
    return CDRF_SKIPDEFAULT;
}

void DrawColorSwatch(const DRAWITEMSTRUCT& item, core::Color color, UINT dpi) {
    const chrome::Palette palette = chrome::CurrentPalette();
    const int radius = Scaled(kSwatchRadius, dpi);
    const auto draw = [&item, &palette, radius, color, dpi](HDC dc, const RECT& rect) {
        // What shows behind the rounded corners.
        const auto back = reinterpret_cast<HBRUSH>(
            SendMessageW(GetParent(item.hwndItem), WM_CTLCOLORBTN, reinterpret_cast<WPARAM>(dc),
                         reinterpret_cast<LPARAM>(item.hwndItem)));
        FillRect(dc, &rect, back ? back : GetSysColorBrush(COLOR_BTNFACE));

        // The border darkens the color itself, so it suits a light swatch and
        // a dark one alike. A contrast theme gets its own line color.
        const int line = chrome::HairlineWidth(dpi);
        const bool pressed = (item.itemState & ODS_SELECTED) != 0;
        const bool hot = IsHovered(item.hwndItem);
        chrome::Paint paint;
        paint.fill = ToColorRef(color);
        paint.fillAlpha = 255;
        paint.border = palette.ink;
        paint.borderAlpha = palette.highContrast ? BYTE{255}
                            : pressed            ? kSwatchPressedAlpha
                            : hot                ? kSwatchHotAlpha
                                                 : kSwatchBorderAlpha;
        paint.borderWidth = hot || pressed ? line * 2 : line;
        chrome::DrawRoundedRect(dc, rect, radius, paint);
        if (hot || pressed) {
            // Under the pointer the border is heavier, and a light line inside
            // it shows the change on a dark color too.
            RECT inside = rect;
            InflateRect(&inside, -line * 2, -line * 2);
            chrome::Paint inner;
            inner.border = palette.paper;
            inner.borderAlpha = 255;
            inner.borderWidth = line;
            chrome::DrawRoundedRect(dc, inside, std::max(radius - line * 2, 0), inner);
        }

        if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT)) {
            chrome::DrawFocusRing(dc, rect, radius, palette, dpi);
        }
    };
    chrome::PaintOffScreen(item.hDC, item.rcItem, draw);
}

}  // namespace polarpins::ui
