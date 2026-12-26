// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/window_picture.hpp"

#include <commctrl.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/screen_picture.hpp"
#include "core/window_look.hpp"
#include "render/title_bar.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/failure.hpp"
#include "win/handles.hpp"
#include "win/layer_bitmap.hpp"

namespace polarpins::ui {
namespace {

constexpr float kWindowOutline = 0.6f;
constexpr float kPointerSide = 32;  // logical pixels
constexpr int kAnySize = 30000;
constexpr UINT_PTR kAnySizeSubclass = 1;

RECT WindowRectOf(HWND window) {
    RECT rect{};
    GetWindowRect(window, &rect);
    return rect;
}

core::PixelBuffer CopyOf(const win::LayerBitmap& layer) {
    GdiFlush();
    const auto* bits = static_cast<const std::uint32_t*>(layer.bits());
    return {layer.width(), layer.height(),
            std::vector<std::uint32_t>(bits,
                                       bits + static_cast<size_t>(layer.width()) * layer.height())};
}

// What the window draws of itself, frame and all, into a picture as large as it is. The
// frame is the plain one that Windows has for a window that is printed, and the title bar
// with it: PictureOfWindow draws its own over that.
core::PixelBuffer Printed(HWND window) {
    // The window looks as the active one of its thread, and as after a click: no control
    // shows where the keyboard is, and no menu its access letters.
    SendMessageW(window, WM_NCACTIVATE, TRUE, -1);
    SendMessageW(window, WM_UPDATEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);

    const RECT rect = WindowRectOf(window);
    win::LayerBitmap layer;
    if (!layer.Resize(rect.right - rect.left, rect.bottom - rect.top)) {
        return {};
    }
    layer.Clear();
    SendMessageW(window, WM_PRINT, reinterpret_cast<WPARAM>(layer.dc()),
                 PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND | PRF_CHILDREN);

    // Windows 10 can print the light line of the frame over the first rows of the client area
    // (sdi_window.cpp says when). So they are printed once more, without the frame, and without
    // the controls, which Windows puts at other places then. None lies so near the edge.
    RECT client{};
    GetClientRect(window, &client);
    const int rows = std::min<int>(
        1 + static_cast<int>(GetDpiForWindow(window)) / USER_DEFAULT_SCREEN_DPI, client.bottom);
    if (client.right > 0 && rows > 0) {
        win::LayerBitmap first;
        if (!first.Resize(client.right, rows)) {
            return {};
        }
        first.Clear();
        SendMessageW(window, WM_PRINT, reinterpret_cast<WPARAM>(first.dc()),
                     PRF_CLIENT | PRF_ERASEBKGND);
        POINT corner{};
        ClientToScreen(window, &corner);
        BitBlt(layer.dc(), corner.x - rect.left, corner.y - rect.top, client.right, rows,
               first.dc(), 0, 0, SRCCOPY);
    }
    return core::MadeOpaque(CopyOf(layer));
}

core::TitleButtons ButtonsOf(HWND window) {
    const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
    if (!(style & WS_SYSMENU)) {
        return core::TitleButtons::None;
    }
    return (style & (WS_MINIMIZEBOX | WS_MAXIMIZEBOX)) ? core::TitleButtons::All
                                                       : core::TitleButtons::Close;
}

std::wstring TitleOf(HWND window) {
    std::wstring title(static_cast<size_t>(GetWindowTextLengthW(window)) + 1, L'\0');
    title.resize(
        static_cast<size_t>(GetWindowTextW(window, title.data(), static_cast<int>(title.size()))));
    return title;
}

// The title bar as Windows 11 would draw it for the window, in the colors that the program
// has for its bars, or in those of a contrast theme.
core::PixelBuffer TitleBarOf(HWND window, int width, int height, UINT dpi, int border) {
    const chrome::Palette palette = chrome::CurrentPalette();
    const core::TitleButtons buttons = ButtonsOf(window);
    const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);

    render::TitleBar bar;
    bar.title = TitleOf(window);
    bar.icon = reinterpret_cast<HICON>(SendMessageW(window, WM_GETICON, ICON_SMALL, 0));
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi);
    bar.font = metrics.lfCaptionFont.lfFaceName;
    bar.canMinimize = (style & WS_MINIMIZEBOX) != 0;
    bar.canMaximize = (style & WS_MAXIMIZEBOX) != 0;
    bar.contrast = palette.highContrast;
    if (palette.highContrast) {
        bar.ground = GetSysColor(COLOR_ACTIVECAPTION);
        bar.text = GetSysColor(COLOR_CAPTIONTEXT);
        bar.box = GetSysColor(COLOR_BTNFACE);
        bar.symbol = GetSysColor(COLOR_BTNTEXT);
        bar.paleSymbol = GetSysColor(COLOR_GRAYTEXT);
    } else {
        bar.ground = palette.base;
        bar.text = palette.text;
        bar.symbol = palette.ink;
        bar.paleSymbol = palette.mutedText;
    }
    return render::DrawTitleBar(
        width, height, dpi,
        core::LayOutTitleBar(width, height, dpi, border, buttons, palette.highContrast), bar);
}

// With a contrast theme Windows draws the menu bar itself, and for a window that is printed it
// writes the names of the menus as it does for one that is not active, in the gray of the
// theme. This writes them again as the active window has them.
void WriteMenuBarAsActive(core::PixelBuffer& all, HWND window) {
    const HMENU menu = GetMenu(window);
    const int count = menu ? GetMenuItemCount(menu) : 0;
    if (count <= 0) {
        return;
    }
    const RECT outer = WindowRectOf(window);
    win::LayerBitmap layer;
    if (!layer.Resize(all.width, all.height)) {
        return;
    }
    // The bar as it is printed lies under the names.
    std::copy(all.pixels.begin(), all.pixels.end(), static_cast<std::uint32_t*>(layer.bits()));
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0,
                               GetDpiForWindow(window));
    const win::UniqueFont font(CreateFontIndirectW(&metrics.lfMenuFont));
    const HGDIOBJ before = SelectObject(layer.dc(), font.get());
    SetBkMode(layer.dc(), TRANSPARENT);
    SetTextColor(layer.dc(), GetSysColor(COLOR_WINDOWTEXT));
    for (int i = 0; i < count; ++i) {
        MENUBARINFO item{sizeof(item)};
        wchar_t name[128]{};
        if (!GetMenuBarInfo(window, OBJID_MENU, i + 1, &item) ||
            GetMenuStringW(menu, static_cast<UINT>(i), name, static_cast<int>(std::size(name)),
                           MF_BYPOSITION) <= 0) {
            continue;
        }
        RECT area = item.rcBar;
        OffsetRect(&area, -outer.left, -outer.top);
        // What is behind the name: the color beside it.
        const COLORREF ground = GetPixel(layer.dc(), area.left, area.top);
        chrome::FillSolidRect(layer.dc(), area, ground);
        DrawTextW(layer.dc(), name, -1, &area,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_HIDEPREFIX);
    }
    SelectObject(layer.dc(), before);
    all = core::MadeOpaque(CopyOf(layer));
}

LRESULT CALLBACK AnySizeProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id,
                             DWORD_PTR) noexcept try {
    const LRESULT result = DefSubclassProc(window, message, wParam, lParam);
    if (message == WM_GETMINMAXINFO) {
        reinterpret_cast<MINMAXINFO*>(lParam)->ptMaxTrackSize = {kAnySize, kAnySize};
    } else if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(window, AnySizeProc, id);
    }
    return result;
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

core::PixelBuffer PictureOfWindow(HWND window) {
    if (!window) {
        return {};
    }
    core::PixelBuffer all = Printed(window);
    if (all.empty()) {
        return {};
    }
    const UINT dpi = GetDpiForWindow(window);
    const int line = core::FrameLineFor(dpi);
    const RECT outer = WindowRectOf(window);
    RECT client{};
    GetClientRect(window, &client);
    MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
    const int border = client.left - outer.left;

    // Of its frame at the sides and below, Windows shows only a line: the rest is there to take
    // the window by. A contrast theme shows it all.
    const bool contrast = chrome::CurrentPalette().highContrast;
    const int unseen = contrast ? 0 : std::max(border - line, 0);
    const RECT frame{outer.left + unseen, outer.top, outer.right - unseen, outer.bottom - unseen};

    // The title bar ends where the menu bar begins, or the window itself.
    MENUBARINFO menu{sizeof(menu)};
    const bool hasMenu = GetMenu(window) && GetMenuBarInfo(window, OBJID_MENU, 0, &menu);
    const int titleHeight = (hasMenu ? menu.rcBar.top : client.top) - outer.top;
    if (hasMenu && contrast) {
        WriteMenuBarAsActive(all, window);
    }
    core::DrawOver(all, TitleBarOf(window, frame.right - frame.left, titleHeight, dpi, border),
                   frame.left - outer.left, 0);

    core::PixelBuffer image = core::CutOut(
        all, {frame.left - outer.left, 0, frame.right - frame.left, frame.bottom - frame.top});
    // Windows draws the line around a window itself, and the frame beside it has the color of
    // what it surrounds. What is beside the edges goes there, for the outline to lie on.
    core::ReplaceEdges(image, {std::max<int>(client.left - frame.left, line), line,
                               std::max<int>(frame.right - client.right, line),
                               std::max<int>(frame.bottom - client.bottom, line)});
    return core::WithShadow(std::move(image), static_cast<float>(dpi) / USER_DEFAULT_SCREEN_DPI,
                            {line, kWindowOutline});
}

core::PixelBuffer PictureOfPart(HWND window, HWND child, RECT part) {
    if (!window || !child) {
        return {};
    }
    const core::PixelBuffer all = Printed(window);
    const RECT outer = WindowRectOf(window);
    MapWindowPoints(child, nullptr, reinterpret_cast<POINT*>(&part), 2);
    return core::CutOut(all, {part.left - outer.left, part.top - outer.top, part.right - part.left,
                              part.bottom - part.top});
}

void AllowAnySize(HWND window) {
    SetWindowSubclass(window, AnySizeProc, kAnySizeSubclass, 0);
}

void GrowUntilNothingScrolls(HWND window) {
    AllowAnySize(window);
    for (HWND child = GetWindow(window, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE};
        if (!(GetWindowLongPtrW(child, GWL_STYLE) & WS_VSCROLL) ||
            !GetScrollInfo(child, SB_VERT, &info)) {
            continue;
        }
        const int hidden = info.nMax - info.nMin + 1 - static_cast<int>(info.nPage);
        const RECT rect = WindowRectOf(window);
        if (hidden > 0) {
            SetWindowPos(window, nullptr, 0, 0, rect.right - rect.left,
                         rect.bottom - rect.top + hidden,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
}

bool DrawPointer(core::PixelBuffer& target, POINT tip, float scale) {
    const int side = static_cast<int>(std::lround(kPointerSide * scale));
    wchar_t windows[MAX_PATH]{};
    GetWindowsDirectoryW(windows, MAX_PATH);
    const std::wstring file = std::wstring(windows) + L"\\Cursors\\aero_arrow.cur";
    const auto arrow = static_cast<HCURSOR>(
        LoadImageW(nullptr, file.c_str(), IMAGE_CURSOR, side, side, LR_LOADFROMFILE));
    ICONINFO info{};
    if (!arrow || !GetIconInfo(arrow, &info)) {
        if (arrow) {
            DestroyCursor(arrow);
        }
        return false;
    }
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);

    win::LayerBitmap layer;
    const bool drawn = layer.Resize(side, side);
    if (drawn) {
        layer.Clear();
        DrawIconEx(layer.dc(), 0, 0, arrow, side, side, 0, nullptr, DI_NORMAL);
        core::DrawOver(target, CopyOf(layer), tip.x - static_cast<int>(info.xHotspot),
                       tip.y - static_cast<int>(info.yHotspot));
    }
    DestroyCursor(arrow);
    return drawn;
}

}  // namespace polarpins::ui
