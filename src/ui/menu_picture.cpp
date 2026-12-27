// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/menu_picture.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "core/screen_picture.hpp"
#include "core/window_look.hpp"
#include "render/gdiplus.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/handles.hpp"
#include "win/layer_bitmap.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

// The corners of the mark under the pointer have this radius at every scale.
constexpr gp::REAL kHighlightRadius = 4;

// The colors of a menu of Windows 11, as measured on its menus. Those of a contrast theme are
// colors of the theme.
struct MenuColors {
    COLORREF ground = 0;
    COLORREF edge = 0;  // the line around the menu
    COLORREF item = 0;  // behind an item, where it is not the ground
    COLORREF highlight = 0;
    COLORREF highlightEdge = 0;  // only a contrast theme has one
    COLORREF line = 0;           // of a separator
    COLORREF text = 0;
    COLORREF highlightText = 0;
    COLORREF grayText = 0;
};

MenuColors ColorsOf(const chrome::Palette& palette) {
    MenuColors colors;
    if (palette.highContrast) {
        // The ground and the text of the theme: a menu of Windows 11 has those of a window
        // there, not the ones that Windows names for menus.
        colors.ground = GetSysColor(COLOR_WINDOW);
        colors.text = GetSysColor(COLOR_WINDOWTEXT);
        colors.edge = colors.text;
        colors.item = colors.ground;
        colors.highlight = GetSysColor(COLOR_HIGHLIGHT);
        colors.highlightEdge = colors.text;
        colors.line = colors.text;
        colors.highlightText = GetSysColor(COLOR_HIGHLIGHTTEXT);
        colors.grayText = GetSysColor(COLOR_GRAYTEXT);
    } else if (palette.dark) {
        colors.ground = RGB(0x2B, 0x2B, 0x2B);
        colors.edge = RGB(0x7F, 0x7F, 0x7F);
        colors.item = RGB(0x2C, 0x2C, 0x2C);
        colors.highlight = RGB(0x35, 0x35, 0x35);
        colors.line = RGB(0x3E, 0x3E, 0x3E);
        colors.text = RGB(0xFF, 0xFF, 0xFF);
        colors.highlightText = colors.text;
        colors.grayText = RGB(0x79, 0x79, 0x79);
    } else {
        colors.ground = RGB(0xF9, 0xF9, 0xF9);
        colors.edge = RGB(0xE5, 0xE5, 0xE5);
        colors.item = colors.ground;
        colors.highlight = RGB(0xF0, 0xF0, 0xF0);
        colors.line = RGB(0xD7, 0xD7, 0xD7);
        colors.text = RGB(0, 0, 0);
        colors.highlightText = colors.text;
        colors.grayText = RGB(0x9F, 0x9F, 0x9F);
    }
    return colors;
}

struct Item {
    std::wstring text;
    UINT id = 0;
    bool separator = false;
    bool leads = false;  // the default item, in bold letters
    bool grayed = false;
};

std::vector<Item> ItemsOf(HMENU menu) {
    std::vector<Item> items;
    const UINT lead = GetMenuDefaultItem(menu, FALSE, GMDI_USEDISABLED);
    const int count = std::max(GetMenuItemCount(menu), 0);
    for (int i = 0; i < count; ++i) {
        wchar_t text[256]{};
        MENUITEMINFOW info{sizeof(info)};
        info.fMask = MIIM_FTYPE | MIIM_STATE | MIIM_ID | MIIM_STRING;
        info.dwTypeData = text;
        info.cch = static_cast<UINT>(std::size(text)) - 1;
        if (!GetMenuItemInfoW(menu, static_cast<UINT>(i), TRUE, &info)) {
            continue;
        }
        Item item;
        item.separator = (info.fType & MFT_SEPARATOR) != 0;
        item.text = text;
        item.id = info.wID;
        item.leads = !item.separator && info.wID == lead;
        item.grayed = (info.fState & MFS_GRAYED) != 0;
        items.push_back(std::move(item));
    }
    return items;
}

gp::Color ColorOf(COLORREF color) {
    return {255, GetRValue(color), GetGValue(color), GetBValue(color)};
}

void FillRounded(HDC dc, const core::PixelRect& box, COLORREF color) {
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const auto x = static_cast<gp::REAL>(box.x);
    const auto y = static_cast<gp::REAL>(box.y);
    const auto right = static_cast<gp::REAL>(box.x + box.width);
    const auto bottom = static_cast<gp::REAL>(box.y + box.height);
    const gp::REAL side = kHighlightRadius * 2;
    gp::GraphicsPath path;
    path.AddArc(x, y, side, side, 180, 90);
    path.AddArc(right - side, y, side, side, 270, 90);
    path.AddArc(right - side, bottom - side, side, side, 0, 90);
    path.AddArc(x, bottom - side, side, side, 90, 90);
    path.CloseFigure();
    const gp::SolidBrush brush(ColorOf(color));
    graphics.FillPath(&brush, &path);
}

RECT RectOf(const core::PixelRect& box) {
    return {box.x, box.y, box.x + box.width, box.y + box.height};
}

}  // namespace

MenuPicture DrawMenu(HMENU menu, UINT pointed, UINT dpi) {
    if (!menu) {
        return {};
    }
    const chrome::Palette palette = chrome::CurrentPalette();
    const MenuColors colors = ColorsOf(palette);
    const std::vector<Item> items = ItemsOf(menu);

    // Menus are written in the font that Windows has for them, the default item in bold.
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi);
    const win::UniqueFont usual(CreateFontIndirectW(&metrics.lfMenuFont));
    LOGFONTW heavy = metrics.lfMenuFont;
    heavy.lfWeight = FW_BOLD;
    const win::UniqueFont strong(CreateFontIndirectW(&heavy));

    win::LayerBitmap layer;
    if (!usual || !strong || !layer.Resize(1, 1)) {
        return {};
    }
    const HDC dc = layer.dc();
    const HGDIOBJ before = SelectObject(dc, usual.get());
    std::vector<int> widths;
    widths.reserve(items.size());
    for (const Item& item : items) {
        if (item.separator) {
            widths.push_back(-1);
            continue;
        }
        SelectObject(dc, item.leads ? strong.get() : usual.get());
        RECT area{};
        DrawTextW(dc, item.text.c_str(), -1, &area, DT_SINGLELINE | DT_CALCRECT);
        widths.push_back(std::max<int>(area.right, 0));
    }
    SelectObject(dc, before);

    const core::MenuParts parts =
        core::LayOutMenu(widths, core::MenuLookFor(dpi, palette.highContrast));
    if (!layer.Resize(parts.width, parts.height)) {
        return {};
    }
    const HDC picture = layer.dc();
    const RECT all{0, 0, parts.width, parts.height};
    chrome::FillSolidRect(picture, all, colors.ground);
    const win::UniqueBrush edge(CreateSolidBrush(colors.edge));
    FrameRect(picture, &all, edge.get());

    MenuPicture result;
    result.edge = colors.edge;
    SetBkMode(picture, TRANSPARENT);
    const HGDIOBJ old = SelectObject(picture, usual.get());
    for (size_t i = 0; i < items.size() && i < parts.items.size(); ++i) {
        const Item& item = items[i];
        const core::MenuItemPlace& place = parts.items[i];
        if (item.separator) {
            chrome::FillSolidRect(picture, RectOf(place.line), colors.line);
            continue;
        }
        const bool marked = pointed != 0 && item.id == pointed && !item.grayed;
        if (palette.highContrast) {
            if (marked) {
                RECT box = RectOf(place.highlight);
                chrome::FillSolidRect(picture, box, colors.highlightEdge);
                InflateRect(&box, -1, -1);
                chrome::FillSolidRect(picture, box, colors.highlight);
            }
        } else if (marked) {
            FillRounded(picture, place.highlight, colors.highlight);
        } else if (colors.item != colors.ground) {
            FillRounded(picture, place.highlight, colors.item);
        }
        if (pointed != 0 && item.id == pointed) {
            result.pointed =
                POINT{place.item.x + place.item.width / 2, place.item.y + place.item.height / 2};
        }
        SelectObject(picture, item.leads ? strong.get() : usual.get());
        SetTextColor(picture,
                     item.grayed ? colors.grayText : (marked ? colors.highlightText : colors.text));
        RECT area{place.textLeft, place.item.y, parts.width, place.item.y + place.item.height};
        DrawTextW(picture, item.text.c_str(), -1, &area,
                  DT_SINGLELINE | DT_LEFT | DT_VCENTER | DT_HIDEPREFIX);
    }
    SelectObject(picture, old);

    GdiFlush();
    const auto* bits = static_cast<const std::uint32_t*>(layer.bits());
    result.pixels = core::MadeOpaque(
        {parts.width, parts.height,
         std::vector<std::uint32_t>(bits, bits + static_cast<size_t>(parts.width) * parts.height)});
    return result;
}

}  // namespace polarpins::ui
