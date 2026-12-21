// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/menu_bar.hpp"

#include <uxtheme.h>
#include <vsstyle.h>

#include "win/handles.hpp"

namespace polarpins::ui {
namespace {

constexpr UINT kDrawMenuMessage = 0x0091;      // WM_UAHDRAWMENU
constexpr UINT kDrawMenuItemMessage = 0x0092;  // WM_UAHDRAWMENUITEM
constexpr int kItemRadius = 4;
constexpr int kMaxItemText = 256;

// What the two messages carry.
struct UahMenu {
    HMENU menu;
    HDC dc;
    DWORD flags;
};

struct UahSize {
    DWORD cx;
    DWORD cy;
};

union UahItemMetrics {
    UahSize bar[2];
    UahSize popup[4];
};

struct UahPopupMetrics {
    DWORD widths[4];
    DWORD updateMaxWidths : 2;
};

struct UahMenuItem {
    int position;  // of the item in the bar, from 0
    UahItemMetrics itemMetrics;
    UahPopupMetrics popupMetrics;
};

struct UahDrawMenuItem {
    DRAWITEMSTRUCT item;
    UahMenu menu;
    UahMenuItem menuItem;
};

bool DrawBar(HWND window, const UahMenu& menu, const chrome::Palette& palette) {
    MENUBARINFO info{sizeof(info)};
    RECT frame{};
    if (!GetMenuBarInfo(window, OBJID_MENU, 0, &info) || !GetWindowRect(window, &frame)) {
        return false;
    }
    // The device context covers the whole window, title bar included.
    RECT bar = info.rcBar;
    OffsetRect(&bar, -frame.left, -frame.top);
    // The items are drawn right after the bar, each in one step. Filling under
    // them here would wipe their text off the screen for a moment.
    const int saved = SaveDC(menu.dc);
    const int count = GetMenuItemCount(menu.menu);
    for (int index = 1; index <= count; ++index) {
        MENUBARINFO item{sizeof(item)};
        if (GetMenuBarInfo(window, OBJID_MENU, index, &item)) {
            OffsetRect(&item.rcBar, -frame.left, -frame.top);
            ExcludeClipRect(menu.dc, item.rcBar.left, item.rcBar.top, item.rcBar.right,
                            item.rcBar.bottom);
        }
    }
    chrome::FillSolidRect(menu.dc, bar, palette.base);
    RestoreDC(menu.dc, saved);
    return true;
}

struct ItemLook {
    const wchar_t* text = nullptr;
    int length = 0;
    UINT state = 0;  // ODS_ flags
};

void PaintItem(HDC dc, RECT area, HTHEME theme, const ItemLook& look,
               const chrome::Palette& palette, UINT dpi) {
    const bool disabled = (look.state & (ODS_GRAYED | ODS_DISABLED)) != 0;
    chrome::FillSolidRect(dc, area, palette.base);
    if (!disabled && (look.state & (ODS_HOTLIGHT | ODS_SELECTED))) {
        chrome::Paint paint;
        paint.fill = (look.state & ODS_SELECTED) ? palette.pressed : palette.hover;
        paint.fillAlpha = 255;
        chrome::DrawRoundedRect(dc, area, MulDiv(kItemRadius, static_cast<int>(dpi), 96), paint);
    }
    DWORD format = DT_CENTER | DT_SINGLELINE | DT_VCENTER;
    if (look.state & ODS_NOACCEL) {
        format |= DT_HIDEPREFIX;
    }
    DTTOPTS options{sizeof(options), DTT_TEXTCOLOR};
    options.crText = disabled ? GetSysColor(COLOR_GRAYTEXT) : palette.text;
    DrawThemeTextEx(theme, dc, MENU_BARITEM, MBI_NORMAL, look.text, look.length, format, &area,
                    &options);
}

bool DrawItem(HWND window, const UahDrawMenuItem& draw, const chrome::Palette& palette, UINT dpi) {
    wchar_t text[kMaxItemText]{};
    MENUITEMINFOW info{sizeof(info), MIIM_STRING};
    info.dwTypeData = text;
    info.cch = kMaxItemText - 1;
    if (!GetMenuItemInfoW(draw.menu.menu, static_cast<UINT>(draw.menuItem.position), TRUE, &info)) {
        return false;
    }
    const HTHEME theme = OpenThemeDataForDpi(window, VSCLASS_MENU, dpi);
    if (!theme) {
        return false;
    }
    const ItemLook look{text, static_cast<int>(info.cch), draw.item.itemState};
    const HDC dc = draw.menu.dc;
    const RECT& target = draw.item.rcItem;
    const int width = target.right - target.left;
    const int height = target.bottom - target.top;

    // The item is composed aside and reaches the screen in one step. Drawn
    // straight there, it would flash: first the background, then the text.
    const win::UniqueDc memory(CreateCompatibleDC(dc));
    const win::UniqueBitmap bitmap(
        width > 0 && height > 0 ? CreateCompatibleBitmap(dc, width, height) : nullptr);
    if (memory && bitmap) {
        const win::ScopedSelectObject selectedBitmap(memory.get(), bitmap.get());
        // The theme draws the text with the font of the device context: the
        // system has put the menu font into its own one.
        const win::ScopedSelectObject selectedFont(memory.get(), GetCurrentObject(dc, OBJ_FONT));
        PaintItem(memory.get(), RECT{0, 0, width, height}, theme, look, palette, dpi);
        BitBlt(dc, target.left, target.top, width, height, memory.get(), 0, 0, SRCCOPY);
    } else {
        PaintItem(dc, target, theme, look, palette, dpi);
    }
    CloseThemeData(theme);
    return true;
}

}  // namespace

bool PaintMenuBar(HWND window, UINT message, LPARAM lParam, const chrome::Palette& palette,
                  UINT dpi, LRESULT& result) {
    if (palette.highContrast || !lParam) {
        return false;  // a contrast theme draws its own menu bar
    }
    bool handled = false;
    if (message == kDrawMenuMessage) {
        handled = DrawBar(window, *reinterpret_cast<const UahMenu*>(lParam), palette);
    } else if (message == kDrawMenuItemMessage) {
        handled = DrawItem(window, *reinterpret_cast<const UahDrawMenuItem*>(lParam), palette, dpi);
    }
    if (handled) {
        result = 0;
    }
    return handled;
}

}  // namespace polarpins::ui
