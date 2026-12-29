// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

#include "app/resource.hpp"
#include "built_in_files.hpp"
#include "contrast_theme.hpp"
#include "core/color.hpp"
#include "core/ini_document.hpp"
#include "core/manager_tiles.hpp"
#include "core/profile_format.hpp"
#include "dark_palette.hpp"
#include "icon_checks.hpp"
#include "menu_letters.hpp"
#include "pixel_reads.hpp"
#include "screen_checks.hpp"
#include "stray_frame_line.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/photo_manager.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/dark_mode.hpp"
#include "win/taskbar_theme.hpp"
#include "win/window_icons.hpp"

using namespace polarpins;
namespace chrome = ui::chrome;
using test::OnHiddenDesktop;
using test::PaintPending;

namespace {

struct Delegate final : ui::PhotoManagerDelegate {
    struct Call {
        ui::Command command;
        std::vector<core::PhotoId> selected;
        std::optional<core::PhotoId> lead;
    };

    void OnManagerCommand(ui::Command command, std::vector<core::PhotoId> selected,
                          std::optional<core::PhotoId> lead) override {
        calls.push_back({command, std::move(selected), lead});
    }
    void OnManagerMoved(std::vector<core::PhotoId>, int, bool) override {}
    void OnManagerDroppedOnDesktop(std::vector<core::PhotoId>, POINT) override {}
    void OnManagerFilesDropped(std::vector<std::wstring>, std::optional<core::PhotoId>) override {}
    void OnManagerOptionsChanged(const ui::ManagerOptions&) override {}
    void OnManagerSelectionChanged() override {}
    void OnManagerThumbnailNeeded(core::PhotoId id, int side) override {
        needed[id] = side;
        asked.push_back(id);
    }
    bool IsDesktopWindow(HWND) const override { return false; }
    bool CanPastePhotos() const override { return canPaste; }
    void OnManagerHelp(const wchar_t*) override {}

    std::vector<Call> calls;
    std::map<core::PhotoId, int> needed;  // the sides of the thumbnails
    std::vector<core::PhotoId> asked;     // for a thumbnail, in this order
    bool canPaste = true;
};

// What the list paints, row after row from the top.
struct Painted {
    int width = 0;
    std::vector<DWORD> pixels;  // 0x00RRGGBB

    COLORREF At(int x, int y) const {
        const DWORD pixel = pixels[static_cast<size_t>(y) * width + x];
        return RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF);
    }
};

constexpr COLORREF kWhite = RGB(255, 255, 255);

bool IsGray(COLORREF color) {
    return GetRValue(color) == GetGValue(color) && GetGValue(color) == GetBValue(color);
}

// A Photo Manager with photos 1, 2 and so on.
struct Manager {
    ui::PhotoManagerWindow& window;
    HWND list = nullptr;
    Delegate& delegate;

    int Hairline() const { return std::max(1, static_cast<int>(GetDpiForWindow(list)) / 96); }
    int Px(int logical) const {
        return MulDiv(logical, static_cast<int>(GetDpiForWindow(list)), 96);
    }

    // The tile of an item, laid out as the window does it.
    core::ManagerTileLayout LayoutOf(int index) const {
        const HDC dc = GetDC(list);
        const HGDIOBJ previous =
            SelectObject(dc, reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0)));
        TEXTMETRICW metrics{};
        GetTextMetricsW(dc, &metrics);
        SelectObject(dc, previous);
        ReleaseDC(list, dc);
        const core::ManagerTiles tiles =
            core::ComputeManagerTiles(ui::ManagerOptions{}.thumbSizeIndex,
                                      static_cast<int>(GetDpiForWindow(list)), metrics.tmHeight);
        RECT icon{};
        RECT bounds{};
        ListView_GetItemRect(list, index, &icon, LVIR_ICON);
        ListView_GetItemRect(list, index, &bounds, LVIR_BOUNDS);
        return core::LayoutManagerTile(tiles, {icon.left, icon.top, icon.right, icon.bottom},
                                       bounds.bottom);
    }

    // Selects exactly these items and gives one item the focus, selected or not.
    void Select(std::initializer_list<int> items, int focused) const {
        ListView_SetItemState(list, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        for (const int item : items) {
            ListView_SetItemState(list, item, LVIS_SELECTED, LVIS_SELECTED);
        }
        ListView_SetItemState(list, focused, LVIS_FOCUSED, LVIS_FOCUSED);
    }

    Painted Paint() const {
        RECT client{};
        GetClientRect(list, &client);
        test::Canvas target(client.right, client.bottom);
        SendMessageW(list, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(target.dc()), PRF_CLIENT);
        return {client.right, target.Pixels()};
    }

    // The color that fills a tile: under the thumbnail, where a caption would be.
    COLORREF FillOf(const Painted& painted, int index) const {
        const core::ManagerTileLayout layout = LayoutOf(index);
        return painted.At((layout.label.left + layout.label.right) / 2,
                          (layout.label.top + layout.label.bottom) / 2);
    }

    // The line around a tile: how many pixels it is wide half way down its left
    // edge, and its color there. The thumbnails are narrow, so the fill follows.
    int LineWidthOf(const Painted& painted, int index) const {
        const core::ManagerTileLayout layout = LayoutOf(index);
        const int y = (layout.tile.top + layout.tile.bottom) / 2;
        const COLORREF fill = painted.At(layout.tile.left + Px(6), y);
        int width = 0;
        while (width < Px(6) && painted.At(layout.tile.left + width, y) != fill) {
            ++width;
        }
        return width;
    }
    COLORREF LineOf(const Painted& painted, int index) const {
        const core::ManagerTileLayout layout = LayoutOf(index);
        return painted.At(layout.tile.left, (layout.tile.top + layout.tile.bottom) / 2);
    }
    // In a contrast theme, where the mark of a lead has its outer line: the
    // left edge of the cell as the list draws it, half way down.
    COLORREF MarkOf(const Painted& painted, int index) const {
        const core::ManagerTileLayout layout = LayoutOf(index);
        return painted.At(layout.listCell.left, (layout.listCell.top + layout.listCell.bottom) / 2);
    }

    // What the list has painted so far, whatever it may still owe.
    std::vector<DWORD> Shown() const {
        RECT client{};
        GetClientRect(list, &client);
        const test::Canvas shown(client.right, client.bottom);
        const HDC screen = GetDC(list);
        BitBlt(shown.dc(), 0, 0, client.right, client.bottom, screen, 0, 0, SRCCOPY);
        ReleaseDC(list, screen);
        return shown.Pixels();
    }

    // What the screen shows differs nowhere from what the list would paint now.
    int StaleAfterPainting() const {
        PaintPending();
        return test::StalePixels(list);
    }

    // The command of a menu item with this text, wherever it is in the menu bar.
    UINT CommandOf(const wchar_t* text) const { return CommandIn(GetMenu(window.hwnd()), text); }
    // The same within the menu with that text, for an item whose text another menu has too.
    UINT CommandOf(const wchar_t* menu, const wchar_t* text) const {
        const HMENU inner = MenuIn(GetMenu(window.hwnd()), menu);
        return inner ? CommandIn(inner, text) : 0;
    }
    bool IsEnabled(UINT command) const {
        return (GetMenuState(GetMenu(window.hwnd()), command, MF_BYCOMMAND) &
                (MF_GRAYED | MF_DISABLED)) == 0;
    }
    void Run(UINT command) const { SendMessageW(window.hwnd(), WM_COMMAND, command, 0); }
    // Opens the menu with that text, as far as the window learns of it, and tells whether its
    // item that opens the submenu with this text can be chosen. Nothing if there is no such item.
    std::optional<bool> OpensSubmenu(const wchar_t* menu, const wchar_t* submenu) const {
        const HMENU outer = MenuIn(GetMenu(window.hwnd()), menu);
        if (!outer) {
            return std::nullopt;
        }
        SendMessageW(window.hwnd(), WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(outer), 0);
        const int count = GetMenuItemCount(outer);
        for (int i = 0; i < count; ++i) {
            if (GetSubMenu(outer, i) && LabelOf(outer, i) == submenu) {
                return (GetMenuState(outer, static_cast<UINT>(i), MF_BYPOSITION) &
                        (MF_GRAYED | MF_DISABLED)) == 0;
            }
        }
        return std::nullopt;
    }

private:
    static std::wstring LabelOf(HMENU menu, int position) {
        wchar_t label[128]{};
        GetMenuStringW(menu, static_cast<UINT>(position), label, 128, MF_BYPOSITION);
        return label;
    }
    static UINT CommandIn(HMENU menu, const wchar_t* text) {
        const int count = GetMenuItemCount(menu);
        for (int i = 0; i < count; ++i) {
            if (const HMENU inner = GetSubMenu(menu, i)) {
                if (const UINT found = CommandIn(inner, text)) {
                    return found;
                }
                continue;
            }
            if (LabelOf(menu, i) == text) {
                return GetMenuItemID(menu, i);
            }
        }
        return 0;
    }
    static HMENU MenuIn(HMENU menu, const wchar_t* text) {
        const int count = GetMenuItemCount(menu);
        for (int i = 0; i < count; ++i) {
            const HMENU inner = GetSubMenu(menu, i);
            if (!inner) {
                continue;
            }
            if (LabelOf(menu, i) == text) {
                return inner;
            }
            if (const HMENU found = MenuIn(inner, text)) {
                return found;
            }
        }
        return nullptr;
    }
};

// The photos 1 to count, all with this caption or with none.
std::vector<ui::ManagerItem> Photos(int count, const wchar_t* caption) {
    std::vector<ui::ManagerItem> items;
    for (int i = 0; i < count; ++i) {
        items.push_back({static_cast<core::PhotoId>(i + 1), caption});
    }
    return items;
}

// A Photo Manager with so many photos, shown on the hidden desktop with the
// focus in its list. The marks of the keyboard are off, as after a click.
bool WithManager(int photos, const std::function<void(const Manager&)>& body,
                 const wchar_t* caption = L"") {
    return OnHiddenDesktop([&] {
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(640, 480, false, Photos(photos, caption)));
        for (const auto& [id, side] : std::map(delegate.needed)) {
            // Half as wide as high, so a tile shows its own color beside the picture.
            window.SetThumbnail(id, test::SolidPicture(side / 2, side, test::kGreen));
        }
        SendMessageW(window.hwnd(), WM_UPDATEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
        PaintPending();
        CHECK(test::IsWhollyOnScreen(window.hwnd()));
        const HWND list = FindWindowExW(window.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        CHECK(list != nullptr && ListView_GetItemCount(list) == photos);
        CHECK(GetFocus() == list);
        if (list && ListView_GetItemCount(list) == photos) {
            body({window, list, delegate});
        }
    });
}

int menusClosed = 0;

// A timer of the thread: closes the menu that a click has opened, so that the
// click returns.
void CALLBACK CloseTheMenu(HWND, UINT, UINT_PTR, DWORD) {
    GUITHREADINFO thread{sizeof(GUITHREADINFO)};
    if (GetGUIThreadInfo(GetCurrentThreadId(), &thread) &&
        (thread.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE))) {
        ++menusClosed;
        EndMenu();
    }
}

enum class Button { Left, Right };

// A click on the thumbnail of an item, as the list gets it from the mouse, with
// Ctrl (MK_CONTROL) or Shift (MK_SHIFT) held or not. The list waits in the
// press for what the mouse does next, so the release is in the queue before
// it. A right click opens the menu of the photos, which the timer closes.
void Click(const Manager& manager, int index, Button button, UINT held = 0) {
    const core::ManagerTileLayout layout = manager.LayoutOf(index);
    const LPARAM where = MAKELPARAM((layout.tile.left + layout.tile.right) / 2,
                                    (layout.tile.top + layout.label.top) / 2);
    // The high bit is down. Afterwards both keys are up, whatever the thread
    // believed before.
    const auto hold = [](bool ctrl, bool shift) {
        BYTE keys[256]{};
        GetKeyboardState(keys);
        const auto set = [&](int key, bool down) {
            keys[key] = static_cast<BYTE>(down ? keys[key] | 0x80 : keys[key] & 0x7F);
        };
        set(VK_CONTROL, ctrl);
        set(VK_SHIFT, shift);
        SetKeyboardState(keys);
    };
    hold((held & MK_CONTROL) != 0, (held & MK_SHIFT) != 0);

    const bool right = button == Button::Right;
    const UINT_PTR timer = SetTimer(nullptr, 0, 50, CloseTheMenu);
    PostMessageW(manager.list, right ? WM_RBUTTONUP : WM_LBUTTONUP, held, where);
    SendMessageW(manager.list, right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN,
                 held | (right ? MK_RBUTTON : MK_LBUTTON), where);
    PaintPending();
    KillTimer(nullptr, timer);

    hold(false, false);
}

POINT pointerOfMessages{};  // on the screen

// While a frame is dragged, the list asks each message where the pointer was
// when it was made, and a message that a test posts has the place of the real
// pointer. This hook of the thread puts there what the message itself says.
LRESULT CALLBACK PointerOfTheMessage(int code, WPARAM wParam, LPARAM lParam) {
    if (code >= 0) {
        auto* message = reinterpret_cast<MSG*>(lParam);
        if (message->message >= WM_MOUSEFIRST && message->message <= WM_MOUSELAST) {
            POINT point{static_cast<short>(LOWORD(message->lParam)),
                        static_cast<short>(HIWORD(message->lParam))};
            ClientToScreen(message->hwnd, &point);
            pointerOfMessages = point;
        }
        message->pt = pointerOfMessages;
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

// A frame dragged from an empty place of the list to another place, as the
// list gets it from the mouse. The moves and the release wait in the queue,
// since the list does not return from the press before the release.
void DragFrame(const Manager& manager, POINT from, POINT to) {
    constexpr int kSteps = 8;
    BYTE keys[256]{};
    GetKeyboardState(keys);
    const BYTE ctrl = keys[VK_CONTROL];
    keys[VK_LBUTTON] = 0x80;
    keys[VK_CONTROL] = static_cast<BYTE>(ctrl & 0x7F);
    SetKeyboardState(keys);
    const HHOOK hook =
        SetWindowsHookExW(WH_GETMESSAGE, PointerOfTheMessage, nullptr, GetCurrentThreadId());
    pointerOfMessages = from;
    ClientToScreen(manager.list, &pointerOfMessages);

    for (int step = 1; step <= kSteps; ++step) {
        PostMessageW(manager.list, WM_MOUSEMOVE, MK_LBUTTON,
                     MAKELPARAM(from.x + (to.x - from.x) * step / kSteps,
                                from.y + (to.y - from.y) * step / kSteps));
    }
    PostMessageW(manager.list, WM_LBUTTONUP, 0, MAKELPARAM(to.x, to.y));
    SendMessageW(manager.list, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(from.x, from.y));
    PaintPending();

    UnhookWindowsHookEx(hook);
    keys[VK_LBUTTON] = 0;
    keys[VK_CONTROL] = ctrl;
    SetKeyboardState(keys);
}

// A key pressed in the list, as the message loop of the program gets it and offers it to the
// window for its keys. True if the window has taken it for one of them.
bool Press(const Manager& manager, WPARAM key, bool ctrl = false, bool alt = false) {
    BYTE keys[256]{};
    GetKeyboardState(keys);
    const BYTE ctrlBefore = keys[VK_CONTROL];
    const BYTE altBefore = keys[VK_MENU];
    keys[VK_CONTROL] = ctrl ? 0x80 : 0;
    keys[VK_MENU] = alt ? 0x80 : 0;
    SetKeyboardState(keys);
    const UINT down = alt ? WM_SYSKEYDOWN : WM_KEYDOWN;
    MSG message{manager.list, down, key, 0};
    const bool taken = ui::SdiWindow::RouteMessage(message);
    keys[VK_CONTROL] = ctrlBefore;
    keys[VK_MENU] = altBefore;
    SetKeyboardState(keys);
    return taken;
}

// The numbers of the buttons that the toolbars of the window have, from left to right.
std::vector<int> ToolButtonsOf(HWND window) {
    std::vector<int> numbers;
    EnumChildWindows(
        window,
        [](HWND child, LPARAM found) -> BOOL {
            wchar_t className[64]{};
            GetClassNameW(child, className, 64);
            if (std::wstring(className) != TOOLBARCLASSNAMEW) {
                return TRUE;
            }
            const auto count = static_cast<int>(SendMessageW(child, TB_BUTTONCOUNT, 0, 0));
            for (int i = 0; i < count; ++i) {
                TBBUTTON button{};
                SendMessageW(child, TB_GETBUTTON, static_cast<WPARAM>(i),
                             reinterpret_cast<LPARAM>(&button));
                if (!(button.fsStyle & BTNS_SEP) && button.idCommand != 0) {
                    reinterpret_cast<std::vector<int>*>(found)->push_back(button.idCommand);
                }
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&numbers));
    return numbers;
}

// The commands of the items of a menu and of its submenus, from the top down.
void CollectCommands(HMENU menu, std::vector<int>& commands) {
    const int count = GetMenuItemCount(menu);
    for (int i = 0; i < count; ++i) {
        if (const HMENU inner = GetSubMenu(menu, i)) {
            CollectCommands(inner, commands);
        } else if (const UINT command = GetMenuItemID(menu, i); command != 0) {
            commands.push_back(static_cast<int>(command));
        }
    }
}

HWND ToolbarOf(const Manager& manager) {
    return FindWindowExW(manager.window.hwnd(), nullptr, TOOLBARCLASSNAMEW, nullptr);
}

// Where a toolbar has the button with this number.
RECT RectOfButton(HWND bar, int number) {
    RECT rect{};
    SendMessageW(bar, TB_GETRECT, static_cast<WPARAM>(number), reinterpret_cast<LPARAM>(&rect));
    return rect;
}

bool IsButtonEnabled(HWND bar, ui::Command command) {
    return SendMessageW(bar, TB_ISBUTTONENABLED, ui::CommandId(command), 0) != 0;
}

std::wstring TextOfButton(HWND bar, ui::Command command) {
    wchar_t text[128]{};
    TBBUTTONINFOW info{sizeof(info), TBIF_TEXT};
    info.pszText = text;
    info.cchText = 128;
    SendMessageW(bar, TB_GETBUTTONINFOW, ui::CommandId(command), reinterpret_cast<LPARAM>(&info));
    return text;
}

// A click on a button, as the toolbar gets it from the mouse.
void ClickButton(HWND bar, ui::Command command) {
    const RECT rect = RectOfButton(bar, ui::CommandId(command));
    const LPARAM where = MAKELPARAM((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
    SendMessageW(bar, WM_LBUTTONDOWN, MK_LBUTTON, where);
    SendMessageW(bar, WM_LBUTTONUP, 0, where);
}

}  // namespace

TEST(ManagerMarksThePhotoThatLeadsASelection) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        const chrome::Palette palette = chrome::CurrentPalette();
        if (palette.highContrast) {
            return;  // a contrast theme draws the items itself
        }
        manager.Select({0, 1, 2}, 1);
        const Painted painted = manager.Paint();
        // The others of the selection look alike, with a thin line.
        CHECK(manager.FillOf(painted, 0) == manager.FillOf(painted, 2));
        CHECK(manager.FillOf(painted, 0) != kWhite);
        CHECK(manager.LineWidthOf(painted, 0) == manager.Hairline());
        CHECK(manager.LineWidthOf(painted, 2) == manager.Hairline());
        // The lead is filled more densely, clearly so, and its line is twice
        // as thick and of the full accent color.
        CHECK(test::Apart(manager.FillOf(painted, 1), manager.FillOf(painted, 0)) >= 24);
        CHECK(test::Apart(manager.FillOf(painted, 1), kWhite) >
              test::Apart(manager.FillOf(painted, 0), kWhite));
        CHECK(manager.LineWidthOf(painted, 1) == 2 * manager.Hairline());
        CHECK(manager.LineOf(painted, 1) == palette.accent);
        CHECK(manager.LineOf(painted, 0) != palette.accent);
        // A photo that is not selected has no tile.
        CHECK(manager.FillOf(painted, 3) == kWhite);
        CHECK(manager.LineWidthOf(painted, 3) == 0);
    });
    CHECK(ran);
}

TEST(ManagerMarksNoLeadWhileOnePhotoIsSelected) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        manager.Select({0, 1}, 1);
        const COLORREF follower = manager.FillOf(manager.Paint(), 0);
        manager.Select({1}, 1);
        const Painted alone = manager.Paint();
        CHECK(manager.FillOf(alone, 1) == follower);
        CHECK(manager.LineWidthOf(alone, 1) == manager.Hairline());
    });
    CHECK(ran);
}

TEST(ManagerLeadIsTheFirstOfTheSelectionWhenTheFocusIsOutsideIt) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        manager.Select({1, 2}, 3);
        const Painted painted = manager.Paint();
        CHECK(manager.LineWidthOf(painted, 1) == 2 * manager.Hairline());
        CHECK(manager.LineWidthOf(painted, 2) == manager.Hairline());
        // The photo with the focus is not selected, so it has no tile at all
        // while the keyboard has not been used.
        CHECK(manager.LineWidthOf(painted, 3) == 0);
    });
    CHECK(ran);
}

TEST(ManagerRepaintsTheTilesWhenAnotherPhotoLeads) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        const auto leads = [&](int index) {
            return manager.LineWidthOf(manager.Paint(), index) == 2 * manager.Hairline();
        };
        manager.Select({0}, 0);
        CHECK(manager.StaleAfterPainting() == 0);
        // A second photo joins the selection. Nothing about the first one has
        // changed for the list, and yet it leads now.
        ListView_SetItemState(manager.list, 2, LVIS_SELECTED, LVIS_SELECTED);
        CHECK(leads(0));
        CHECK(manager.StaleAfterPainting() == 0);
        // The focus moves on to the other one.
        ListView_SetItemState(manager.list, 2, LVIS_FOCUSED, LVIS_FOCUSED);
        CHECK(leads(2) && !leads(0));
        CHECK(manager.StaleAfterPainting() == 0);
        // With the focus outside the selection the first one leads, and when it
        // leaves the selection, the next one.
        manager.Select({0, 1, 2}, 3);
        CHECK(manager.StaleAfterPainting() == 0);
        ListView_SetItemState(manager.list, 0, 0, LVIS_SELECTED);
        CHECK(leads(1) && !leads(0));
        CHECK(manager.StaleAfterPainting() == 0);
        // One photo is left, and the mark goes.
        ListView_SetItemState(manager.list, 2, 0, LVIS_SELECTED);
        CHECK(!leads(1));
        CHECK(manager.StaleAfterPainting() == 0);
    });
    CHECK(ran);
}

TEST(ManagerRepaintsTheTilesWhenTheLeadIsRemoved) {
    const bool ran = WithManager(5, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        // The first photo leads, since the one with the focus is not selected.
        manager.Select({0, 2, 3}, 1);
        CHECK(manager.window.LeadId() == core::PhotoId{1});
        CHECK(manager.StaleAfterPainting() == 0);
        // It goes, as when it is deleted, and the next one of the selection leads.
        std::vector<ui::ManagerItem> left = Photos(5, L"");
        left.erase(left.begin());
        manager.window.Sync(left);
        CHECK(manager.window.LeadId() == core::PhotoId{3});
        CHECK(manager.StaleAfterPainting() == 0);
        CHECK(manager.LineWidthOf(manager.Paint(), 1) == 2 * manager.Hairline());
        // The other photo leaves the selection, and the mark goes. Nothing
        // about the one that led has changed for the list.
        ListView_SetItemState(manager.list, 2, 0, LVIS_SELECTED);
        CHECK(manager.LineWidthOf(manager.Paint(), 1) == manager.Hairline());
        CHECK(manager.StaleAfterPainting() == 0);
    });
    CHECK(ran);
}

// Where a control has black, a contrast theme gives it the color of the text, and where it has
// white, that of the bars: the focus ring, the edge of a color swatch and that of a thumb.
TEST(ContrastThemeGivesThePaletteItsTextAsInkAndItsBarsAsPaper) {
    const test::ContrastTheme theme;
    CHECK(theme.on());
    const chrome::Palette palette = chrome::CurrentPalette();
    CHECK(palette.highContrast);
    CHECK(palette.ink == GetSysColor(COLOR_BTNTEXT));
    CHECK(palette.ink == palette.text);
    CHECK(palette.paper == GetSysColor(COLOR_BTNFACE));
    CHECK(palette.paper == palette.base);
    CHECK(palette.disabledFace == palette.base);
}

TEST(ContrastThemeKeepsItsColorsWhenTheDarkPaletteIsAskedFor) {
    const test::ContrastTheme theme;
    CHECK(theme.on());
    const test::DarkPalette dark;
    const chrome::Palette palette = chrome::CurrentPalette();
    CHECK(palette.highContrast && !palette.dark);
    CHECK(palette.base == GetSysColor(COLOR_BTNFACE));
    CHECK(palette.ink == palette.text);
    CHECK(palette.field == GetSysColor(COLOR_WINDOW));
    CHECK(palette.fieldText == GetSysColor(COLOR_WINDOWTEXT));
    CHECK(palette.thumb == GetSysColor(COLOR_WINDOW));
    CHECK(palette.handle == palette.control);
}

// The list has the color of a field behind its tiles, and that of the other palette as soon
// as the palette changes while the window is open.
TEST(ManagerHasTheFieldOfThePaletteBehindItsTiles) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        CHECK(ListView_GetBkColor(manager.list) == GetSysColor(COLOR_WINDOW));
        {
            const test::DarkPalette dark;
            SendMessageW(manager.window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
            const chrome::Palette palette = chrome::CurrentPalette();
            CHECK(ListView_GetBkColor(manager.list) == palette.field);
            CHECK(ListView_GetTextBkColor(manager.list) == palette.field);
            CHECK(ListView_GetTextColor(manager.list) == palette.fieldText);
            // A selected tile is told from the dark sheet, and one that is not is the sheet.
            manager.Select({1}, 1);
            const Painted painted = manager.Paint();
            CHECK(manager.FillOf(painted, 0) == palette.field);
            CHECK(test::Apart(manager.FillOf(painted, 1), palette.field) >= 20);
        }
        SendMessageW(manager.window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        CHECK(ListView_GetBkColor(manager.list) == GetSysColor(COLOR_WINDOW));
        CHECK(ListView_GetTextColor(manager.list) == GetSysColor(COLOR_WINDOWTEXT));
    });
    CHECK(ran);
}

namespace {

int LightOf(COLORREF color) {
    return GetRValue(color) + GetGValue(color) + GetBValue(color);
}

// What the window has painted so far, with its frame. The title bar that DWM draws is not in it.
Painted OnTheWindow(HWND window) {
    RECT frame{};
    GetWindowRect(window, &frame);
    const int width = frame.right - frame.left;
    const int height = frame.bottom - frame.top;
    const test::Canvas canvas(width, height);
    const HDC dc = GetWindowDC(window);
    BitBlt(canvas.dc(), 0, 0, width, height, dc, 0, 0, SRCCOPY);
    ReleaseDC(window, dc);
    return {width, canvas.Pixels()};
}

// A window as DWM shows it, with its title bar: the same twice in a row, and not black, as a
// capture is at times. Nothing if it does not settle. PrintWindow has the window paint itself anew:
// what a message has painted before is not in the picture, and now and then the picture is from the
// middle of that painting, also twice in a row. So this is only for what DWM draws, and the caller
// looks again if it is not right yet.
std::optional<Painted> Composed(HWND window) {
    RECT frame{};
    GetWindowRect(window, &frame);
    const int width = frame.right - frame.left;
    const int height = frame.bottom - frame.top;
    Painted previous;
    for (int attempt = 0; attempt < 40; ++attempt) {
        PaintPending();
        Sleep(50);
        const test::Canvas canvas(width, height);
        PrintWindow(window, canvas.dc(), PW_RENDERFULLCONTENT);
        Painted now{width, canvas.Pixels()};
        const auto black =
            std::ranges::count_if(now.pixels, [](DWORD pixel) { return (pixel & 0xFFFFFF) == 0; });
        if (now.pixels == previous.pixels && static_cast<size_t>(black) * 2 < now.pixels.size()) {
            return now;
        }
        previous = std::move(now);
    }
    return std::nullopt;
}

// The color that a menu of Windows has most of: its ground. A timer of the thread runs in the
// loop of the menu, takes its picture and closes it.
COLORREF groundOfMenu = CLR_INVALID;
int stepsOfMenu = 0;

void CALLBACK OnMenuTimer(HWND, UINT, UINT_PTR, DWORD) {
    HWND menu = nullptr;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND window, LPARAM found) -> BOOL {
            wchar_t name[16]{};
            GetClassNameW(window, name, static_cast<int>(std::size(name)));
            if (std::wstring_view(name) != L"#32768" || !IsWindowVisible(window)) {
                return TRUE;
            }
            *reinterpret_cast<HWND*>(found) = window;
            return FALSE;
        },
        reinterpret_cast<LPARAM>(&menu));
    if (++stepsOfMenu < 3 && menu) {
        return;  // let it draw itself
    }
    if (menu) {
        RECT frame{};
        GetWindowRect(menu, &frame);
        const test::Canvas canvas(frame.right - frame.left, frame.bottom - frame.top);
        PrintWindow(menu, canvas.dc(), 0);
        std::map<DWORD, int> counts;
        for (const DWORD pixel : canvas.Pixels()) {
            ++counts[pixel & 0xFFFFFF];
        }
        const auto most = std::ranges::max_element(
            counts, [](const auto& a, const auto& b) { return a.second < b.second; });
        groundOfMenu =
            RGB((most->first >> 16) & 0xFF, (most->first >> 8) & 0xFF, most->first & 0xFF);
    }
    if (menu || stepsOfMenu > 100) {
        EndMenu();
    }
}

COLORREF GroundOfTheFirstMenu(HWND window) {
    groundOfMenu = CLR_INVALID;
    stepsOfMenu = 0;
    const UINT_PTR timer = SetTimer(nullptr, 0, 50, OnMenuTimer);
    TrackPopupMenu(GetSubMenu(GetMenu(window), 0), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD,
                   100, 100, 0, window, nullptr);
    KillTimer(nullptr, timer);
    return groundOfMenu;
}

}  // namespace

// Windows draws the menus. They are dark while the palette is, by two functions that Windows
// does not document, and light again afterwards. A Windows that has not got them keeps its
// menus light, and there is nothing to look at.
TEST(MenusOfWindowsAreDarkOnlyWhileTheDarkPaletteIsAskedFor) {
    const bool ran = WithManager(1, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast || !win::UseDarkMenus(false)) {
            return;
        }
        const HWND window = manager.window.hwnd();
        CHECK(LightOf(GroundOfTheFirstMenu(window)) > 3 * 200);
        {
            const test::DarkPalette dark;
            const COLORREF ground = GroundOfTheFirstMenu(window);
            CHECK(ground != CLR_INVALID);
            CHECK(LightOf(ground) < 3 * 80);
        }
        CHECK(LightOf(GroundOfTheFirstMenu(window)) > 3 * 200);
    });
    CHECK(ran);
}

// The title bar is that of Windows, dark with the dark palette. Under the menu bar Windows
// draws a line in the color of its light menus, which the window covers with that of its bars: on
// light bars nobody would see the line.
TEST(ManagerHasADarkTitleBarAndNoLightLineUnderItsMenuBarInTheDarkPalette) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        const HWND window = manager.window.hwnd();
        RECT frame{};
        RECT client{};
        GetWindowRect(window, &frame);
        GetClientRect(window, &client);
        MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
        const int line = client.top - 1 - frame.top;
        const int middle = (frame.right - frame.left) / 2;
        const auto titleIsDark = [window] {
            BOOL dark = FALSE;
            DwmGetWindowAttribute(window, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
            return dark != FALSE;
        };
        const auto shown = [&] {
            SendMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
            RedrawWindow(window, nullptr, nullptr,
                         RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            return OnTheWindow(window);
        };
        CHECK(!titleIsDark());
        {
            const test::DarkPalette dark;
            const Painted painted = shown();
            const chrome::Palette palette = chrome::CurrentPalette();
            CHECK(titleIsDark());
            CHECK(painted.At(middle, line) == palette.base);
            CHECK(painted.At(middle, line - 4) == palette.base);  // the menu bar itself
            CHECK(painted.At(middle, line + 4) == palette.base);  // the band of the toolbar
        }
        const Painted painted = shown();
        CHECK(!titleIsDark());
        CHECK(painted.At(middle, line) == chrome::CurrentPalette().base);
    });
    CHECK(ran);
}

// In a program that was started at another display scale than the window has now, Windows 10 draws
// that line a row higher or lower, and only the row where it usually is was covered: at 175% it
// lay on the menu bar, and at 200% on the client area as soon as the window became active. In the
// light palette the usual row kept what it had before, which was dark after a change from it.
TEST(ManagerHasNoLineBesideTheUsualPlaceUnderItsMenuBar) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        const HWND window = manager.window.hwnd();
        RECT frame{};
        RECT client{};
        GetWindowRect(window, &frame);
        GetClientRect(window, &client);
        MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
        const int top = client.top - frame.top;
        const int middle = (frame.right - frame.left) / 2;
        const auto look = [&](int row, UINT message, const wchar_t* palette) {
            const std::wstring where =
                std::to_wstring(row) + L", " + std::to_wstring(message) + L", " + palette;
            SendMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
            RedrawWindow(window, nullptr, nullptr,
                         RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            const test::StrayFrameLine line(row);
            REQUIRE(line.on());
            if (message == WM_NCACTIVATE) {
                SendMessageW(window, message, FALSE, 0);
                SendMessageW(window, message, TRUE, 0);
            } else {
                SendMessageW(window, message, 1, 0);  // the whole frame
            }
            CHECK_FOR(line.drawn() > 0, where);
            // At once, before anything else paints over what the message has left.
            const Painted painted = OnTheWindow(window);
            for (int beside = -4; beside < 4; ++beside) {
                CHECK_FOR(painted.At(middle, top + beside) == chrome::CurrentPalette().base,
                          where + L": " + std::to_wstring(beside));
            }
            // Nor anything at the end of the menu bar.
            CHECK_FOR(painted.At(client.right - frame.left - 1, top - manager.Px(8)) ==
                          chrome::CurrentPalette().base,
                      where);
        };
        for (const int row : {-2, 0}) {
            for (const UINT message : {WM_NCPAINT, WM_NCACTIVATE}) {
                look(row, message, L"light");
                const test::DarkPalette dark;
                look(row, message, L"dark");
            }
        }
        SendMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
    });
    CHECK(ran);
}

TEST(ManagerReadsNoPixelOfItsWindowToCoverTheLine) {
    // Windows answers only with the next picture of the desktop, and now and then after half a
    // second. The taskbar asks the window for its icon at the same time and does not wait longer.
    // At the scale of the program the line is always in the usual row, so there is nothing to read.
    const bool ran = OnHiddenDesktop([] {
        const test::PixelReads reads;
        REQUIRE(reads.on());
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(500, 400, false, {}));
        const HWND hwnd = window.hwnd();
        if (GetDpiForWindow(hwnd) != GetDpiForSystem()) {
            return;
        }
        SendMessageW(hwnd, WM_NCACTIVATE, FALSE, 0);
        SendMessageW(hwnd, WM_NCACTIVATE, TRUE, 0);
        SendMessageW(hwnd, WM_NCPAINT, 1, 0);  // the whole frame
        CHECK(reads.ofWindows() == 0);
    });
    CHECK(ran);
}

// Windows 10 draws the title bar of the window that is active anew only when it is told whether the
// window is active: it kept the color of before until another window came to the front.
TEST(ActiveManagerChangesTheColorOfItsTitleBarWithThePalette) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        const HWND window = manager.window.hwnd();
        RECT frame{};
        RECT shown{};
        GetWindowRect(window, &frame);
        REQUIRE(SUCCEEDED(
            DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &shown, sizeof(shown))));
        // Between the title and the buttons, above the middle of the bar.
        const int x = (shown.left + shown.right) / 2 - frame.left;
        const int y = shown.top + manager.Px(8) - frame.top;
        const auto isActive = [window] {
            WINDOWINFO info{sizeof(info)};
            return GetWindowInfo(window, &info) && (info.dwWindowStatus & WS_ACTIVECAPTION) != 0;
        };
        // Windows lets no window of a hidden desktop come to the foreground. It flashes the title
        // bar of one that asks for it instead, twice a second.
        FLASHWINFO calm{sizeof(calm), window, FLASHW_STOP, 0, 0};
        FlashWindowEx(&calm);
        SendMessageW(window, WM_NCACTIVATE, TRUE, 0);
        // DWM may be behind with its pictures, so the color has a while to come.
        const auto titleBecomes = [&](bool dark) {
            return test::WaitUntil([&] {
                const std::optional<Painted> composed = Composed(window);
                return composed && (dark ? LightOf(composed->At(x, y)) < 3 * 80
                                         : LightOf(composed->At(x, y)) > 3 * 200);
            });
        };
        CHECK(isActive());
        CHECK(titleBecomes(false));
        {
            const test::DarkPalette dark;
            SendMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
            CHECK(titleBecomes(true));
            CHECK(isActive());
        }
        SendMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
        CHECK(titleBecomes(false));
        CHECK(isActive());
    });
    CHECK(ran);
}

// The scroll bar of the list is drawn by Windows, in the theme of a dark window of Explorer
// while the palette is dark.
TEST(ManagerHasADarkScrollBarInTheDarkPalette) {
    const bool ran = WithManager(60, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        SCROLLBARINFO bar{sizeof(bar)};
        const bool hasBar = GetScrollBarInfo(manager.list, OBJID_VSCROLL, &bar) &&
                            !(bar.rgstate[0] & STATE_SYSTEM_INVISIBLE);
        CHECK(hasBar);
        if (!hasBar) {
            return;
        }
        RECT frame{};
        GetWindowRect(manager.list, &frame);
        const int x = (bar.rcScrollBar.left + bar.rcScrollBar.right) / 2 - frame.left;
        const int y = bar.rcScrollBar.bottom - frame.top - 3 * manager.Px(17) / 2;
        const auto trackOfBar = [&] {
            SendMessageW(manager.window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
            const test::Canvas canvas(frame.right - frame.left, frame.bottom - frame.top);
            SendMessageW(manager.list, WM_PRINT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND);
            return canvas.At(x, y);
        };
        CHECK(LightOf(trackOfBar()) > 3 * 200);
        {
            const test::DarkPalette dark;
            CHECK(LightOf(trackOfBar()) < 3 * 80);
        }
        CHECK(LightOf(trackOfBar()) > 3 * 200);
    });
    CHECK(ran);
}

TEST(ManagerMarksTheLeadOverTheItemsOfAContrastTheme) {
    const test::ContrastTheme theme;
    CHECK(theme.on());
    const bool ran = WithManager(4, [](const Manager& manager) {
        const chrome::Palette palette = chrome::CurrentPalette();
        CHECK(palette.highContrast);
        // The list draws the items here, and fills a selected one with the
        // highlight of the theme. Of the two other colors of the theme, the
        // one that stands out more from it is the thick line of the mark.
        const auto color = [](COLORREF from) {
            return core::Color{255, GetRValue(from), GetGValue(from), GetBValue(from)};
        };
        const bool text = core::ClearerInkOn(color(palette.accent), color(palette.text),
                                             color(palette.base)) == color(palette.text);
        const COLORREF thick = text ? palette.text : palette.base;
        const COLORREF thin = text ? palette.base : palette.text;
        // The lead has it around the cell of its thumbnail, and no other item.
        manager.Select({0, 1, 2}, 1);
        Painted painted = manager.Paint();
        CHECK(manager.MarkOf(painted, 1) == thick);
        CHECK(manager.MarkOf(painted, 0) != thick);
        CHECK(manager.MarkOf(painted, 2) != thick);
        CHECK(manager.StaleAfterPainting() == 0);
        // The mark goes with the lead.
        ListView_SetItemState(manager.list, 2, LVIS_FOCUSED, LVIS_FOCUSED);
        painted = manager.Paint();
        CHECK(manager.MarkOf(painted, 2) == thick);
        CHECK(manager.MarkOf(painted, 1) != thick);
        CHECK(manager.StaleAfterPainting() == 0);
        // Inside the thick line lies a hairline of the other color.
        const core::ManagerTileLayout layout = manager.LayoutOf(2);
        const int y = (layout.listCell.top + layout.listCell.bottom) / 2;
        const int line = manager.Px(2);
        for (int x = 0; x < line; ++x) {
            CHECK(painted.At(layout.listCell.left + x, y) == thick);
        }
        for (int x = 0; x < manager.Hairline(); ++x) {
            CHECK(painted.At(layout.listCell.left + line + x, y) == thin);
        }
        const COLORREF inside = painted.At(layout.listCell.left + line + manager.Hairline(), y);
        CHECK(inside != thick && inside != thin);
        // One photo alone leads nothing.
        manager.Select({2}, 2);
        CHECK(manager.MarkOf(manager.Paint(), 2) != thick);
        CHECK(manager.StaleAfterPainting() == 0);
    });
    CHECK(ran);
}

TEST(ManagerKeepsTheMarkOfTheLeadOffWhatAContrastThemeDraws) {
    const test::ContrastTheme theme;
    CHECK(theme.on());
    const bool ran = WithManager(
        3,
        [](const Manager& manager) {
            CHECK(chrome::CurrentPalette().highContrast);
            // The list draws the caption here, at the bottom of the item, lower
            // than the tile of the program has it, and the thumbnail higher.
            RECT bounds{};
            RECT caption{};
            CHECK(ListView_GetItemRect(manager.list, 1, &bounds, LVIR_BOUNDS));
            CHECK(ListView_GetItemRect(manager.list, 1, &caption, LVIR_LABEL));
            CHECK(caption.bottom > manager.LayoutOf(1).tile.bottom);
            // Alone, the photo leads nothing, and has the focus as when it leads.
            manager.Select({1}, 1);
            const Painted alone = manager.Paint();
            manager.Select({0, 1, 2}, 1);
            const Painted leading = manager.Paint();
            // The thumbnail is as high as its cell lets it be, and green. The
            // line around it is green too, and darker.
            const auto ofThumbnail = [](COLORREF color) {
                return GetGValue(color) > 200 && GetRValue(color) < 40 && GetBValue(color) < 40;
            };
            int covered = 0;
            const auto changed = [&](int top, int bottom) {
                int pixels = 0;
                for (int y = top; y < bottom; ++y) {
                    for (int x = bounds.left; x < bounds.right; ++x) {
                        if (alone.At(x, y) != leading.At(x, y)) {
                            ++pixels;
                            covered += ofThumbnail(alone.At(x, y)) ? 1 : 0;
                        }
                    }
                }
                return pixels;
            };
            // The list has the thumbnail where the mark expects it: the top of
            // it is as far under the top of the cell as the padding is wide.
            const core::ManagerTileLayout layout = manager.LayoutOf(1);
            const int middle = (layout.listCell.left + layout.listCell.right) / 2;
            const int thumbnailTop = layout.listCell.top + manager.Px(core::kManagerThumbPadding);
            CHECK(ofThumbnail(alone.At(middle, thumbnailTop)));
            CHECK(!ofThumbnail(alone.At(middle, thumbnailTop - 1)));
            // The mark is there. The thumbnail and the rows of the caption are
            // as they were.
            CHECK(changed(bounds.top, caption.top) > 0);
            CHECK(covered == 0);
            CHECK(changed(caption.top, bounds.bottom) == 0);
            // There is a caption in these rows to keep clear of.
            const COLORREF fill = leading.At(bounds.left + manager.Px(4), caption.top);
            int ink = 0;
            for (int y = caption.top; y < caption.bottom; ++y) {
                for (int x = caption.left; x < caption.right; ++x) {
                    ink += test::Apart(leading.At(x, y), fill) >= 96 ? 1 : 0;
                }
            }
            CHECK(ink > 0);
        },
        L"Caption");
    CHECK(ran);
}

TEST(ManagerKeepsTheMarkOfTheLeadWithoutTheFocus) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        const chrome::Palette palette = chrome::CurrentPalette();
        if (palette.highContrast) {
            return;
        }
        manager.Select({0, 1}, 1);
        SetFocus(nullptr);
        const Painted painted = manager.Paint();
        SetFocus(manager.list);
        // Gray like the rest of a selection that is not in use, and still apart.
        CHECK(IsGray(manager.FillOf(painted, 1)) && IsGray(manager.LineOf(painted, 1)));
        CHECK(test::Apart(manager.FillOf(painted, 1), manager.FillOf(painted, 0)) >= 16);
        CHECK(manager.LineWidthOf(painted, 1) == 2 * manager.Hairline());
        CHECK(manager.LineWidthOf(painted, 0) == manager.Hairline());
        CHECK(test::Apart(manager.LineOf(painted, 1), kWhite) >
              test::Apart(manager.LineOf(painted, 0), kWhite));
    });
    CHECK(ran);
}

TEST(ManagerShowsThePointerOverTheLead) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        manager.Select({0, 1}, 1);
        const COLORREF resting = manager.FillOf(manager.Paint(), 1);
        ListView_SetHotItem(manager.list, 1);
        const COLORREF hot = manager.FillOf(manager.Paint(), 1);
        ListView_SetHotItem(manager.list, -1);
        CHECK(test::Apart(hot, resting) >= 12);
        CHECK(test::Apart(hot, kWhite) > test::Apart(resting, kWhite));
    });
    CHECK(ran);
}

TEST(ManagerMakesTheOthersTheSameAsTheMarkedPhoto) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        const UINT sameWidth = manager.CommandOf(ui::strings::kMenuSameWidth);
        const UINT crop = manager.CommandOf(ui::strings::kMenuCrop);
        CHECK(sameWidth != 0 && crop != 0);
        const auto last = [&] { return manager.delegate.calls.back(); };

        // Nothing to make the same while one photo is selected.
        manager.Select({1}, 1);
        CHECK(!manager.IsEnabled(sameWidth));

        // The photo with the focus leads, if it is selected.
        manager.Select({0, 1, 2}, 2);
        CHECK(manager.IsEnabled(sameWidth));
        manager.Run(sameWidth);
        CHECK(manager.delegate.calls.size() == 1);
        CHECK(last().command == ui::Command::MakeSameWidth);
        CHECK((last().selected == std::vector<core::PhotoId>{1, 2, 3}));
        CHECK(last().lead == core::PhotoId{3});

        // Or else the first one, which the list marks then.
        manager.Select({1, 2}, 3);
        manager.Run(sameWidth);
        CHECK(last().lead == core::PhotoId{2});
        manager.Run(crop);
        CHECK(last().command == ui::Command::Crop);
        CHECK(last().lead == core::PhotoId{2});
    });
    CHECK(ran);
}

// Randomize needs no photo to follow, so one is enough.
TEST(ManagerRandomizesEvenASinglePhoto) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        using namespace ui::strings;
        const UINT items[] = {manager.CommandOf(kMenuRandomize, kMenuRandomAngle),
                              manager.CommandOf(kMenuRandomize, kMenuRandomSize),
                              manager.CommandOf(kMenuRandomize, kMenuRandomPosition)};
        manager.Select({}, 0);
        for (const UINT item : items) {
            CHECK(item != 0);
            CHECK(!manager.IsEnabled(item));
        }
        manager.Select({2}, 2);
        for (const UINT item : items) {
            CHECK(manager.IsEnabled(item));
        }
        CHECK(!manager.IsEnabled(manager.CommandOf(kMenuMakeSame, kMenuSameAngle)));
        manager.Run(items[1]);
        CHECK(manager.delegate.calls.back().command == ui::Command::RandomizeSize);
        CHECK((manager.delegate.calls.back().selected == std::vector<core::PhotoId>{3}));
    });
    CHECK(ran);
}

// An item that opens a submenu is gray while nothing in the submenu can be chosen, so that it
// does not open a list of gray items.
TEST(ManagerGraysASubmenuWithNothingToChoose) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        using namespace ui::strings;
        manager.Select({}, 0);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuMakeSame) == false);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuRandomize) == false);
        manager.Select({1}, 1);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuMakeSame) == false);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuRandomize) == true);
        manager.Select({0, 1}, 1);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuMakeSame) == true);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuRandomize) == true);
        manager.Select({}, 0);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuMakeSame) == false);
        CHECK(manager.OpensSubmenu(kMenuPhoto, kMenuRandomize) == false);
        // The sizes of the thumbnails can always be chosen.
        CHECK(manager.OpensSubmenu(kMenuOptions, kMenuOptThumbSize) == true);
    });
    CHECK(ran);
}

TEST(ManagerPutsNewPhotosOnTheOneWithTheFocusOnly) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        const UINT open = manager.CommandOf(ui::strings::kMenuPhotoOpen);
        CHECK(open != 0);
        manager.Select({1, 2}, 2);
        manager.Run(open);
        CHECK(manager.delegate.calls.back().command == ui::Command::AddPhotos);
        CHECK(manager.delegate.calls.back().lead == core::PhotoId{3});
        // No photo to lie on when the one with the focus is not selected.
        manager.Select({1, 2}, 3);
        manager.Run(open);
        CHECK(!manager.delegate.calls.back().lead.has_value());
    });
    CHECK(ran);
}

// The window names a command to the program as the menus of the photos and of the tray icon
// name it: an item that asks the program for something has the number of that command.
TEST(ManagerHandsOnEachItemOfItsMenusAsTheCommandThatItIs) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        using namespace ui::strings;
        const struct {
            Text menu;
            Text item;
            ui::Command command;
        } items[] = {
            {kMenuManager, kMenuManagerBackUp, ui::Command::BackUpProfile},
            {kMenuManager, kMenuManagerRestore, ui::Command::RestoreProfile},
            {kMenuOptions, kMenuOptDefaultStyle, ui::Command::DefaultStyle},
            {kMenuPhoto, kMenuPhotoOpen, ui::Command::AddPhotos},
            {kMenuPhoto, kMenuPhotoPaste, ui::Command::PastePhotos},
            {kMenuPhoto, kMenuBringToFront, ui::Command::BringToFront},
            {kMenuPhoto, kMenuSendToBack, ui::Command::SendToBack},
            {kMenuMakeSame, kMenuSameAngle, ui::Command::MakeSameAngle},
            {kMenuMakeSame, kMenuSameWidth, ui::Command::MakeSameWidth},
            {kMenuMakeSame, kMenuSameHeight, ui::Command::MakeSameHeight},
            {kMenuMakeSame, kMenuSameStyle, ui::Command::MakeSameStyle},
            {kMenuRandomize, kMenuRandomAngle, ui::Command::RandomizeAngle},
            {kMenuRandomize, kMenuRandomSize, ui::Command::RandomizeSize},
            {kMenuRandomize, kMenuRandomPosition, ui::Command::RandomizePosition},
            {kMenuPhoto, kMenuCrop, ui::Command::Crop},
            {kMenuPhoto, kMenuProperties, ui::Command::Properties},
            {kMenuPhoto, kMenuDelete, ui::Command::Delete},
        };
        manager.Select({0, 1}, 0);
        for (const auto& [menu, item, command] : items) {
            const UINT number = manager.CommandOf(menu, item);
            CHECK_FOR(number == static_cast<UINT>(ui::CommandId(command)), item.str());
            CHECK_FOR(manager.IsEnabled(number), item.str());
            const size_t before = manager.delegate.calls.size();
            manager.Run(number);
            REQUIRE(manager.delegate.calls.size() == before + 1);
            CHECK_FOR(manager.delegate.calls.back().command == command, item.str());
            CHECK_FOR((manager.delegate.calls.back().selected == std::vector<core::PhotoId>{1, 2}),
                      item.str());
        }
    });
    CHECK(ran);
}

TEST(ManagerSaysWhichWayTheGripsGoAndReturnsAPhotoThatNoScreenShows) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        const auto asked = [&] { return manager.delegate.calls.back().command; };
        // Photo 2 is on no screen, and photo 3 has its grips.
        manager.window.Sync({{1, L""}, {2, L"", true}, {3, L"", false, true}});

        // The item for the grips is one item. The window knows what its selection has, and
        // asks to turn the grips on where none of the photos has them, and off where one has.
        const UINT grips = manager.CommandOf(ui::strings::kMenuResizeRotate);
        CHECK(grips == static_cast<UINT>(ui::CommandId(ui::Command::ResizeAndRotate)));
        manager.Select({0, 1}, 0);
        manager.Run(grips);
        REQUIRE(manager.delegate.calls.size() == 1);
        CHECK(asked() == ui::Command::EnableResizeRotate);
        manager.Select({0, 2}, 0);
        manager.Run(grips);
        REQUIRE(manager.delegate.calls.size() == 2);
        CHECK(asked() == ui::Command::DisableResizeRotate);

        // The item that returns a photo is there only while a lost one is selected.
        CHECK(manager.CommandOf(ui::strings::kMenuReturn) == 0);
        manager.Select({1}, 1);
        const UINT back = manager.CommandOf(ui::strings::kMenuReturn);
        CHECK(back == static_cast<UINT>(ui::CommandId(ui::Command::ReturnToScreen)));
        manager.Run(back);
        REQUIRE(manager.delegate.calls.size() == 3);
        CHECK(asked() == ui::Command::ReturnToScreen);
        CHECK((manager.delegate.calls.back().selected == std::vector<core::PhotoId>{2}));
        manager.Select({0}, 0);
        CHECK(manager.CommandOf(ui::strings::kMenuReturn) == 0);
    });
    CHECK(ran);
}

TEST(ManagerKeepsItsOwnItemsToItselfAndHandsOnNoCommandThatItDoesNotOffer) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        manager.Select({0}, 0);
        // What is the business of the window alone has a number that no command has.
        for (const ui::strings::Text item :
             {ui::strings::kMenuSelectAll, ui::strings::kMenuOptReordering,
              ui::strings::kMenuOptDropping, ui::strings::kMenuOptBringForward,
              ui::strings::kMenuHelpUsing, ui::strings::kMenuHelpContents,
              ui::strings::kMenuHelpAbout, ui::strings::kMenuManagerClose}) {
            const UINT number = manager.CommandOf(item);
            CHECK_FOR(number >= static_cast<UINT>(ui::kFirstOwnCommand), item.str());
            if (number != manager.CommandOf(ui::strings::kMenuManagerClose)) {
                manager.Run(number);
            }
        }
        CHECK(manager.delegate.calls.empty());
        CHECK(ListView_GetSelectedCount(manager.list) == 3);  // "Select all" was among them

        // Commands of the other menus, and the two that only the window chooses between, are
        // not for this window: whoever sends it their numbers gets nothing done.
        for (const ui::Command command :
             {ui::Command::Lock, ui::Command::PhotoManager, ui::Command::Options, ui::Command::Help,
              ui::Command::Close, ui::Command::EnableResizeRotate,
              ui::Command::DisableResizeRotate}) {
            manager.Run(static_cast<UINT>(ui::CommandId(command)));
        }
        CHECK(manager.delegate.calls.empty());
        CHECK(!manager.window.closed());

        // With nothing to paste, the key for it asks for nothing either.
        const UINT paste = static_cast<UINT>(ui::CommandId(ui::Command::PastePhotos));
        manager.delegate.canPaste = false;
        manager.Run(paste);
        CHECK(manager.delegate.calls.empty());
        manager.delegate.canPaste = true;
        manager.Run(paste);
        REQUIRE(manager.delegate.calls.size() == 1);
        CHECK(manager.delegate.calls.back().command == ui::Command::PastePhotos);
    });
    CHECK(ran);
}

TEST(ManagerKeysAndButtonsAskForTheCommandsOfItsMenus) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        const auto asked = [&] {
            return manager.delegate.calls.empty() ? ui::Command::None
                                                  : manager.delegate.calls.back().command;
        };
        manager.Select({0, 1}, 0);
        CHECK(Press(manager, 'O', true));
        CHECK(asked() == ui::Command::AddPhotos);
        CHECK(Press(manager, 'V', true));
        CHECK(asked() == ui::Command::PastePhotos);
        CHECK(Press(manager, 'P', true));
        CHECK(asked() == ui::Command::Crop);
        CHECK(Press(manager, 'R', true));
        CHECK(asked() == ui::Command::EnableResizeRotate);
        CHECK(Press(manager, VK_RETURN, false, true));
        CHECK(asked() == ui::Command::Properties);
        CHECK(Press(manager, VK_DELETE));
        CHECK(asked() == ui::Command::Delete);
        CHECK(manager.delegate.calls.size() == 6);

        // Ctrl+A is a key of the window itself.
        CHECK(Press(manager, 'A', true));
        CHECK(manager.delegate.calls.size() == 6);
        CHECK(ListView_GetSelectedCount(manager.list) == 3);
        // A key that the window has no use for goes on to the list.
        CHECK(!Press(manager, 'Q', true));

        // With nothing selected, the keys of the items that are grayed do nothing.
        manager.Select({}, 0);
        Press(manager, VK_DELETE);
        Press(manager, 'P', true);
        CHECK(manager.delegate.calls.size() == 6);

        // The buttons, from left to right.
        CHECK((ToolButtonsOf(manager.window.hwnd()) ==
               std::vector<int>{
                   ui::CommandId(ui::Command::AddPhotos), ui::CommandId(ui::Command::PastePhotos),
                   ui::CommandId(ui::Command::Crop), ui::CommandId(ui::Command::Properties),
                   ui::CommandId(ui::Command::Delete)}));
    });
    CHECK(ran);
}

// Whoever knows the menus finds the buttons in the same order.
TEST(ManagerHasItsButtonsInTheOrderOfItsMenus) {
    const bool ran = WithManager(1, [](const Manager& manager) {
        std::vector<int> items;
        CollectCommands(GetMenu(manager.window.hwnd()), items);
        std::vector<std::ptrdiff_t> places;
        for (const int button : ToolButtonsOf(manager.window.hwnd())) {
            const auto item = std::ranges::find(items, button);
            REQUIRE(item != items.end());
            places.push_back(item - items.begin());
        }
        CHECK(places.size() == 5);
        CHECK(std::ranges::is_sorted(places));
    });
    CHECK(ran);
}

TEST(ManagerButtonsActOnTheSelectedPhotosAndAreGrayWithoutThem) {
    const bool ran = WithManager(3, [](const Manager& manager) {
        const HWND bar = ToolbarOf(manager);
        REQUIRE(bar != nullptr);
        const auto& calls = manager.delegate.calls;
        const ui::Command commands[] = {ui::Command::Properties, ui::Command::Crop,
                                        ui::Command::Delete};

        // Nothing is selected when the window opens.
        for (const ui::Command command : commands) {
            CHECK_FOR(!IsButtonEnabled(bar, command), TextOfButton(bar, command));
            ClickButton(bar, command);
        }
        CHECK(calls.empty());

        // The photo with the focus leads, as it does for the items of the menu.
        manager.Select({0, 1}, 1);
        for (const ui::Command command : commands) {
            const std::wstring text = TextOfButton(bar, command);
            CHECK_FOR(IsButtonEnabled(bar, command), text);
            const size_t before = calls.size();
            ClickButton(bar, command);
            REQUIRE(calls.size() == before + 1);
            CHECK_FOR(calls.back().command == command, text);
            CHECK_FOR((calls.back().selected == std::vector<core::PhotoId>{1, 2}), text);
            CHECK_FOR(calls.back().lead == core::PhotoId{2}, text);
        }

        manager.Select({}, 1);
        for (const ui::Command command : commands) {
            CHECK_FOR(!IsButtonEnabled(bar, command), TextOfButton(bar, command));
        }
    });
    CHECK(ran);
}

// A narrower window has its buttons in two rows. The one that a new profile gets has room for
// all of them side by side, whatever the language.
TEST(ManagerHasItsButtonsInOneRowAtItsFirstSizeInEveryLanguage) {
    const bool ran = WithManager(1, [](const Manager& manager) {
        const HWND window = manager.window.hwnd();
        const HWND bar = ToolbarOf(manager);
        REQUIRE(bar != nullptr);
        const core::PhotoManagerState first;
        SetWindowPos(window, nullptr, 0, 0, manager.Px(first.width), manager.Px(first.height),
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

        const std::vector<int> buttons = ToolButtonsOf(window);
        const auto check = [&](const core::IniDocument* texts, const std::wstring& language) {
            ui::strings::SetLanguage(texts);
            SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
            RECT client{};
            GetClientRect(bar, &client);
            const RECT leftmost = RectOfButton(bar, buttons.front());
            for (const int button : buttons) {
                const RECT rect = RectOfButton(bar, button);
                CHECK_FOR(rect.top == leftmost.top && rect.right <= client.right, language);
            }
        };
        check(nullptr, L"English");
        for (const std::wstring& file : test::BuiltInNamesEndingWith(L".ini")) {
            const core::IniDocument texts = core::IniDocument::Parse(test::BuiltInText(file));
            check(&texts, file);
        }
        check(nullptr, L"English again");
    });
    CHECK(ran);
    ui::strings::SetLanguage(nullptr);
}

// What the help says about the mouse. The list itself decides which item gets
// the focus in a click, and so which photo leads.
TEST(ManagerLetsAClickChooseThePhotoThatLeads) {
    const bool ran = WithManager(5, [](const Manager& manager) {
        const auto selected = [&] { return manager.window.SelectedIds(); };
        const auto lead = [&] { return manager.window.LeadId(); };
        // Whether the tile has the thick line of the lead, or has not. A
        // contrast theme draws its own items, and nothing is asked of them.
        const auto marked = [&](int index, bool thick = true) {
            return chrome::CurrentPalette().highContrast ||
                   (manager.LineWidthOf(manager.Paint(), index) == 2 * manager.Hairline()) == thick;
        };

        // A click selects one photo, and a click with Ctrl adds another one,
        // which leads then.
        Click(manager, 0, Button::Left);
        CHECK((selected() == std::vector<core::PhotoId>{1}));
        Click(manager, 2, Button::Left, MK_CONTROL);
        Click(manager, 3, Button::Left, MK_CONTROL);
        CHECK((selected() == std::vector<core::PhotoId>{1, 3, 4}));
        CHECK(lead() == core::PhotoId{4});
        CHECK(marked(3));
        CHECK(manager.StaleAfterPainting() == 0);

        // A right click on another selected photo keeps the selection, lets
        // that photo lead and opens the menu.
        menusClosed = 0;
        Click(manager, 0, Button::Right);
        CHECK(menusClosed == 1);
        CHECK((selected() == std::vector<core::PhotoId>{1, 3, 4}));
        CHECK(lead() == core::PhotoId{1});
        CHECK(marked(0) && marked(3, false));
        CHECK(manager.StaleAfterPainting() == 0);

        // A click with Ctrl takes a photo out of the selection. It keeps the
        // focus, so the first of the others leads.
        Click(manager, 0, Button::Left, MK_CONTROL);
        CHECK((selected() == std::vector<core::PhotoId>{3, 4}));
        CHECK(lead() == core::PhotoId{3});
        CHECK(marked(2) && marked(0, false));
        CHECK(manager.StaleAfterPainting() == 0);

        // A right click on a photo outside the selection selects it alone.
        Click(manager, 4, Button::Right);
        CHECK((selected() == std::vector<core::PhotoId>{5}));
        CHECK(lead() == core::PhotoId{5});
        CHECK(marked(4, false));

        // A click with Shift selects up to the photo of the click, which leads.
        Click(manager, 1, Button::Left);
        Click(manager, 3, Button::Left, MK_SHIFT);
        CHECK((selected() == std::vector<core::PhotoId>{2, 3, 4}));
        CHECK(lead() == core::PhotoId{4});
        CHECK(marked(3) && marked(1, false));
        CHECK(manager.StaleAfterPainting() == 0);

        // "Select all" leaves the focus where it is, and the lead with it.
        manager.Run(manager.CommandOf(ui::strings::kMenuSelectAll));
        CHECK(selected().size() == 5);
        CHECK(lead() == core::PhotoId{4});
        CHECK(marked(3) && marked(0, false));
        CHECK(manager.StaleAfterPainting() == 0);
    });
    CHECK(ran);
}

// What the help and its picture say about a frame. It selects photos and
// leaves the focus where it was, so no photo of the frame was "clicked last".
TEST(ManagerLetsTheFirstPhotoOfAFrameLead) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        const auto selected = [&] { return manager.window.SelectedIds(); };
        const auto lead = [&] { return manager.window.LeadId(); };
        // Whether the tile has the thick line of the lead, or has not. A
        // contrast theme draws its own items, and nothing is asked of them.
        const auto marked = [&](int index, bool thick = true) {
            return chrome::CurrentPalette().highContrast ||
                   (manager.LineWidthOf(manager.Paint(), index) == 2 * manager.Hairline()) == thick;
        };
        const core::ManagerTileLayout first = manager.LayoutOf(0);
        const core::ManagerTileLayout second = manager.LayoutOf(1);
        const core::ManagerTileLayout third = manager.LayoutOf(2);
        const core::ManagerTileLayout fourth = manager.LayoutOf(3);
        // The photos are in one row, with nothing but the list under them.
        RECT client{};
        GetClientRect(manager.list, &client);
        const int under = first.tile.bottom + manager.Px(40);
        CHECK(fourth.tile.top == first.tile.top && under < client.bottom);
        const int across = (first.tile.top + first.tile.bottom) / 2;
        const auto middle = [](const core::ManagerTileLayout& layout) {
            return (layout.tile.left + layout.tile.right) / 2;
        };

        // A frame around the first three photos, before any click.
        DragFrame(manager, {first.tile.left + manager.Px(8), under}, {middle(third), across});
        CHECK((selected() == std::vector<core::PhotoId>{1, 2, 3}));
        CHECK(lead() == core::PhotoId{1});
        CHECK(marked(0) && marked(2, false));
        CHECK(manager.StaleAfterPainting() == 0);

        // A click gives the fourth photo the focus. A frame that leaves it out
        // lets the first of its photos lead again, whichever way it is dragged.
        Click(manager, 3, Button::Left);
        DragFrame(manager, {middle(third), under}, {first.tile.left + manager.Px(8), across});
        CHECK((selected() == std::vector<core::PhotoId>{1, 2, 3}));
        CHECK(ListView_GetNextItem(manager.list, -1, LVNI_FOCUSED) == 3);
        CHECK(lead() == core::PhotoId{1});
        CHECK(manager.StaleAfterPainting() == 0);

        // In a frame that holds the photo of the click, that photo leads.
        DragFrame(manager, {middle(fourth), under}, {middle(second), across});
        CHECK((selected() == std::vector<core::PhotoId>{2, 3, 4}));
        CHECK(lead() == core::PhotoId{4});
        CHECK(marked(3) && marked(1, false));
        CHECK(manager.StaleAfterPainting() == 0);
    });
    CHECK(ran);
}

// A window with bars shows its texts in the font of the language as a dialog
// does: the buttons of its bars, and what it has below them.
TEST(ManagerTakesTheFontThatTheLanguageAsksFor) {
    // A font that every Windows has and none shows its messages in.
    const core::IniDocument courier = core::IniDocument::Parse(L"[Main]\nFont=Courier New\n");
    const auto familyOf = [](HWND control) {
        LOGFONTW font{};
        GetObjectW(reinterpret_cast<HFONT>(SendMessageW(control, WM_GETFONT, 0, 0)), sizeof(font),
                   &font);
        return std::wstring(font.lfFaceName);
    };
    const bool ran = WithManager(3, [&](const Manager& manager) {
        const HWND window = manager.window.hwnd();
        const HWND bar = FindWindowExW(window, nullptr, TOOLBARCLASSNAMEW, nullptr);
        CHECK(bar != nullptr);
        const std::wstring ofTheSystem = familyOf(manager.list);
        CHECK(!ofTheSystem.empty() && ofTheSystem != L"Courier New");
        CHECK(familyOf(bar) == ofTheSystem);

        ui::strings::SetLanguage(&courier);
        SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(familyOf(manager.list) == L"Courier New");
        CHECK(familyOf(bar) == L"Courier New");
        CHECK(manager.StaleAfterPainting() == 0);

        ui::strings::SetLanguage(nullptr);
        SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(familyOf(manager.list) == ofTheSystem);
        CHECK(familyOf(bar) == ofTheSystem);
        CHECK(manager.StaleAfterPainting() == 0);
    });
    CHECK(ran);
    ui::strings::SetLanguage(nullptr);
}

// In Russian, "Open" and "Make same" had one letter, and so had "Paste" and "Select all". The
// item that returns a photo to the screen is in the menu only while a lost photo is selected,
// so the test selects one.
TEST(ManagerMenuItemsHaveLettersOfTheirOwnInEveryLanguage) {
    const bool ran = WithManager(2, [](const Manager& manager) {
        manager.window.Sync({{1, L"", true}, {2, L""}});
        manager.Select({0}, 0);
        CHECK(manager.CommandOf(ui::strings::kMenuReturn) != 0);
        test::CheckAccessLettersInEveryLanguage(manager.window.hwnd(), L"PhotoManager.");
    });
    CHECK(ran);
}

// A list measures the captions of new items through the same notification through which it
// draws, and hands over the DC of its window for it. What is drawn there then stays until the
// list is painted: all the captions lay over each other at its left edge.
TEST(ManagerDrawsNoCaptionWhileTheListMeasuresIt) {
    const bool ran = WithManager(
        2,
        [](const Manager& manager) {
            const std::vector<DWORD> before = manager.Shown();
            // More photos than before, and then fewer.
            for (const int photos : {5, 3}) {
                manager.window.Sync(Photos(photos, L"Sea"));
                CHECK(manager.Shown() == before);
            }
            CHECK(manager.StaleAfterPainting() == 0);
            CHECK(manager.Shown() != before);
        },
        L"Sea");
    CHECK(ran);
}

namespace {

// What the tile of an item shows in the middle of its cell.
enum class Tile { Placeholder, Thumbnail, Other };

Tile TileOf(const Manager& manager, const Painted& painted, int index) {
    const core::ManagerTileLayout layout = manager.LayoutOf(index);
    const core::ManagerTiles tiles = core::ComputeManagerTiles(
        ui::ManagerOptions{}.thumbSizeIndex, static_cast<int>(GetDpiForWindow(manager.list)), 16);
    // The middle of the cell is on a hill of the sign. Beside the sign is the quiet fill,
    // where the narrow thumbnails of these tests leave the cell free.
    const COLORREF middle = painted.At(layout.cell.x + tiles.cellSize / 2,
                                       layout.cell.y + tiles.sign.y + tiles.sign.height * 3 / 4);
    const COLORREF beside = painted.At(layout.cell.x + tiles.padding + tiles.padding / 2,
                                       layout.cell.y + tiles.cellSize / 2);
    if (middle == RGB(0, 255, 0) && beside == kWhite) {
        return Tile::Thumbnail;
    }
    const bool quiet = IsGray(beside) && beside != kWhite && test::Apart(beside, kWhite) < 24;
    const bool sign = IsGray(middle) && test::Apart(middle, kWhite) > 24;
    return quiet && sign ? Tile::Placeholder : Tile::Other;
}

// The window and everything in it has been painted: Windows has nothing more to ask for.
bool OwesNoPainting(HWND window) {
    bool painted = GetUpdateRect(window, nullptr, FALSE) == FALSE;
    EnumChildWindows(
        window,
        [](HWND child, LPARAM result) -> BOOL {
            if (IsWindowVisible(child) && GetUpdateRect(child, nullptr, FALSE)) {
                *reinterpret_cast<bool*>(result) = false;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&painted));
    return painted;
}

}  // namespace

// The window used to show before its list had a single photo, and then owed its painting until
// the last thumbnail had come. Now it comes with all of its tiles.
TEST(ManagerIsPaintedWithAllItsTilesWhenItOpens) {
    const bool ran = OnHiddenDesktop([] {
        if (chrome::CurrentPalette().highContrast) {
            return;  // a contrast theme draws the items itself
        }
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(640, 480, false, Photos(40, L"Sea")));
        // Nothing has run a message loop since.
        CHECK(OwesNoPainting(window.hwnd()));
        const HWND list = FindWindowExW(window.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        CHECK(ListView_GetItemCount(list) == 40);
        CHECK(test::StalePixels(list) == 0);
        const Manager manager{window, list, delegate};
        const Painted painted = manager.Paint();
        for (const int index : {0, 1, 2}) {
            CHECK(TileOf(manager, painted, index) == Tile::Placeholder);
        }
        CHECK(manager.LayoutOf(0).cell.x != manager.LayoutOf(1).cell.x);
        // All the thumbnails are asked for, in the order of the list.
        CHECK(delegate.asked.size() == 40);
        CHECK(std::ranges::is_sorted(delegate.asked));
    });
    CHECK(ran);
}

// The thumbnails of a profile come as posted messages, and Windows asks for painting only when
// none of them waits. So the window paints by itself while they come.
TEST(ManagerPaintsThumbnailsWhileOthersStillCome) {
    const bool ran = OnHiddenDesktop([] {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(640, 480, false, Photos(6, L"")));
        const HWND list = FindWindowExW(window.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        const Manager manager{window, list, delegate};
        const int side = delegate.needed[1];
        const core::PixelBuffer thumbnail = test::SolidPicture(side / 2, side, test::kGreen);
        window.SetThumbnail(1, thumbnail);
        Sleep(50);
        window.SetThumbnail(2, thumbnail);
        // No message loop has run: the window did it.
        CHECK(OwesNoPainting(window.hwnd()));
        CHECK(test::StalePixels(list) == 0);
        const Painted painted = manager.Paint();
        CHECK(TileOf(manager, painted, 0) == Tile::Thumbnail);
        CHECK(TileOf(manager, painted, 1) == Tile::Thumbnail);
        CHECK(TileOf(manager, painted, 2) == Tile::Placeholder);
    });
    CHECK(ran);
}

// The photos without a thumbnail share one picture of the image list, and each thumbnail has
// its own. A photo that goes takes only its own picture along.
TEST(ManagerKeepsTheThumbnailsOfTheOthersWhenAPhotoIsRemoved) {
    const bool ran = OnHiddenDesktop([] {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        std::vector<ui::ManagerItem> photos = Photos(5, L"");
        CHECK(window.Open(640, 480, false, photos));
        const HWND list = FindWindowExW(window.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        const Manager manager{window, list, delegate};
        const int side = delegate.needed[1];
        for (const core::PhotoId id : {2, 4}) {
            window.SetThumbnail(id, test::SolidPicture(side / 2, side, test::kGreen));
        }
        const auto pictures = [list] {
            return ImageList_GetImageCount(ListView_GetImageList(list, LVSIL_NORMAL));
        };
        CHECK(pictures() == 3);
        const auto shows = [&manager](std::initializer_list<Tile> tiles) {
            const Painted painted = manager.Paint();
            int index = 0;
            return std::ranges::all_of(
                tiles, [&](Tile tile) { return TileOf(manager, painted, index++) == tile; });
        };
        CHECK(shows({Tile::Placeholder, Tile::Thumbnail, Tile::Placeholder, Tile::Thumbnail,
                     Tile::Placeholder}));
        photos.erase(photos.begin());  // one without a thumbnail
        window.Sync(photos);
        CHECK(pictures() == 3);
        CHECK(shows({Tile::Thumbnail, Tile::Placeholder, Tile::Thumbnail, Tile::Placeholder}));
        photos.erase(photos.begin());  // one with its thumbnail
        window.Sync(photos);
        CHECK(pictures() == 2);
        CHECK(shows({Tile::Placeholder, Tile::Thumbnail, Tile::Placeholder}));
        // A thumbnail that comes again, as after a change of the crop, takes the same picture.
        window.SetThumbnail(4, test::SolidPicture(side / 2, side, test::kGreen));
        CHECK(pictures() == 2);
    });
    CHECK(ran);
}

// At another size, all the thumbnails are read again. Whoever has scrolled down waits for
// those that are in view, not for the hundreds above them.
TEST(ManagerAsksForTheThumbnailsInViewFirst) {
    const bool ran = WithManager(80, [](const Manager& manager) {
        ListView_EnsureVisible(manager.list, 79, FALSE);
        PaintPending();
        manager.delegate.asked.clear();
        ui::ManagerOptions options;
        options.thumbSizeIndex = 2;
        manager.window.SetOptions(options);
        CHECK(manager.delegate.asked.size() == 80);
        RECT client{};
        GetClientRect(manager.list, &client);
        std::vector<core::PhotoId> inView;
        for (int index = 0; index < 80; ++index) {
            RECT icon{};
            ListView_GetItemRect(manager.list, index, &icon, LVIR_ICON);
            if (icon.bottom > 0 && icon.top < client.bottom) {
                inView.push_back(index + 1);
            }
        }
        CHECK(!inView.empty() && inView.size() < 80 && inView.front() > 1);
        CHECK(std::ranges::equal(inView, manager.delegate.asked | std::views::take(inView.size())));
    });
    CHECK(ran);
}

// In a contrast theme the list draws the items, with the same pictures. On the black of most
// of these themes the sign must be light.
TEST(ManagerShowsThePlaceholderInAContrastTheme) {
    const test::ContrastTheme theme;
    CHECK(theme.on());
    const bool ran = OnHiddenDesktop([] {
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(640, 480, false, Photos(3, L"Sea")));
        const HWND list = FindWindowExW(window.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        const Manager manager{window, list, delegate};
        const Painted painted = manager.Paint();
        const core::ManagerTileLayout layout = manager.LayoutOf(1);
        const core::ManagerTiles tiles = core::ComputeManagerTiles(
            ui::ManagerOptions{}.thumbSizeIndex, static_cast<int>(GetDpiForWindow(list)), 16);
        const COLORREF background = painted.At(0, 0);
        const COLORREF fill = painted.At(layout.listCell.left + tiles.padding * 2,
                                         layout.listCell.top + tiles.cellSize / 2);
        const COLORREF sign =
            painted.At(layout.listCell.left + tiles.cellSize / 2,
                       layout.listCell.top + tiles.sign.y + tiles.sign.height * 3 / 4);
        CHECK(fill != background);
        CHECK(test::Apart(sign, background) >= 96);
    });
    CHECK(ran);
}

// While a profile is loaded or restored, all its photos have their tiles, and each thumbnail is
// asked for when its photo is there: that of a restored photo is made with it.
TEST(ManagerAsksForTheThumbnailOfAPhotoWhenItHasBeenLoaded) {
    const bool ran = OnHiddenDesktop([] {
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        std::vector<ui::ManagerItem> photos = Photos(4, L"Sea");
        for (const size_t index : {1, 2, 3}) {
            photos[index].loading = true;
        }
        CHECK(window.Open(640, 480, false, photos));
        const HWND list = FindWindowExW(window.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        CHECK(ListView_GetItemCount(list) == 4);
        CHECK((delegate.asked == std::vector<core::PhotoId>{1}));
        const Manager manager{window, list, delegate};
        const core::ManagerTileLayout place = manager.LayoutOf(2);
        PaintPending();

        // The third is there. No tile has moved, and the list has nothing to paint for it.
        photos[2].loading = false;
        window.Sync(photos);
        CHECK((delegate.asked == std::vector<core::PhotoId>{1, 3}));
        CHECK(OwesNoPainting(list));
        CHECK(manager.LayoutOf(2).tile == place.tile);
        window.Sync(photos);
        CHECK(delegate.asked.size() == 2);

        // At another size, only those that are there are asked for again.
        delegate.asked.clear();
        ui::ManagerOptions options;
        options.thumbSizeIndex = 2;
        window.SetOptions(options);
        CHECK((delegate.asked == std::vector<core::PhotoId>{1, 3}));

        // A photo whose picture cannot be read loses its tile, and the others move up.
        photos.erase(photos.begin() + 1);
        photos.back().loading = false;
        window.Sync(photos);
        CHECK(ListView_GetItemCount(list) == 3);
        CHECK((delegate.asked == std::vector<core::PhotoId>{1, 3, 4}));
    });
    CHECK(ran);
}

// Nothing can be done with a photo that is not on the desktop yet, so it gets into no
// selection: not by a click, not with all the others, and not from a program that reads the
// screen aloud.
TEST(ManagerSelectsNoPhotoThatIsStillLoading) {
    const bool ran = WithManager(4, [](const Manager& manager) {
        using Ids = std::vector<core::PhotoId>;
        std::vector<ui::ManagerItem> photos = Photos(4, L"");
        photos.push_back({5, L"", false, false, true});
        photos.insert(photos.begin() + 1, ui::ManagerItem{6, L"", false, false, true});
        manager.window.Sync(photos);
        PaintPending();

        manager.Run(ui::PhotoManagerWindow::kCmdSelectAll);
        CHECK((manager.window.SelectedIds() == Ids{1, 2, 3, 4}));
        ListView_SetItemState(manager.list, 1, LVIS_SELECTED, LVIS_SELECTED);
        CHECK((manager.window.SelectedIds() == Ids{1, 2, 3, 4}));

        if (!chrome::CurrentPalette().highContrast) {
            // A click on such a tile is one beside the photos.
            Click(manager, 0, Button::Left);
            CHECK((manager.window.SelectedIds() == Ids{1}));
            Click(manager, 1, Button::Left);
            CHECK(manager.window.SelectedIds().empty());
            CHECK(!manager.window.LeadId().has_value());
            Click(manager, 2, Button::Left);
            Click(manager, 1, Button::Left, MK_CONTROL);
            CHECK((manager.window.SelectedIds() == Ids{2}));
        }

        // What is selected stays so when a photo has been loaded, and that one can follow.
        manager.Run(ui::PhotoManagerWindow::kCmdSelectAll);
        photos[1].loading = false;
        manager.window.Sync(photos);
        CHECK((manager.window.SelectedIds() == Ids{1, 2, 3, 4}));
        manager.Run(ui::PhotoManagerWindow::kCmdSelectAll);
        CHECK((manager.window.SelectedIds() == Ids{1, 6, 2, 3, 4}));
        CHECK(manager.StaleAfterPainting() == 0);
    });
    CHECK(ran);
}

// A restored profile takes the place of all the photos of before, with their thumbnails.
TEST(ManagerShowsThePhotosOfARestoredProfileInPlaceOfAllTheOthers) {
    const bool ran = WithManager(
        5,
        [](const Manager& manager) {
            if (chrome::CurrentPalette().highContrast) {
                return;
            }
            manager.Select({0, 1}, 1);
            std::vector<ui::ManagerItem> restored;
            for (core::PhotoId id = 21; id <= 23; ++id) {
                restored.push_back({id, L"Sea", false, false, true});
            }
            manager.window.Sync(restored);
            CHECK(ListView_GetItemCount(manager.list) == 3);
            CHECK(ImageList_GetImageCount(ListView_GetImageList(manager.list, LVSIL_NORMAL)) == 1);
            CHECK(manager.window.SelectedIds().empty());
            CHECK(manager.StaleAfterPainting() == 0);
            Painted painted = manager.Paint();
            for (const int index : {0, 1, 2}) {
                CHECK(TileOf(manager, painted, index) == Tile::Placeholder);
            }
            // Their thumbnails get pictures of their own again.
            restored[1].loading = false;
            manager.window.Sync(restored);
            const int side = manager.delegate.needed[22];
            manager.window.SetThumbnail(22, test::SolidPicture(side / 2, side, test::kGreen));
            CHECK(manager.StaleAfterPainting() == 0);
            painted = manager.Paint();
            CHECK(TileOf(manager, painted, 0) == Tile::Placeholder);
            CHECK(TileOf(manager, painted, 1) == Tile::Thumbnail);
        },
        L"Sea");
    CHECK(ran);
}

// At the first start of the program, the window opens below the photos and not in the middle
// of the screen, where they are.
TEST(ManagerOpensAtThePlaceItIsGiven) {
    const bool ran = OnHiddenDesktop([] {
        RECT work{};
        CHECK(SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0));
        const auto dpi = static_cast<int>(GetDpiForSystem());
        const int width = MulDiv(500, dpi, 96);
        const int height = MulDiv(400, dpi, 96);
        // Near the corner of the screen, well away from its middle.
        const core::ScreenRect place{work.left + 40, work.top + 30, work.left + 40 + width,
                                     work.top + 30 + height};

        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(500, 400, false, {}, &place));
        RECT rect{};
        CHECK(GetWindowRect(window.hwnd(), &rect));
        CHECK(IsWindowVisible(window.hwnd()));
        CHECK(rect.left == place.left && rect.top == place.top);
        CHECK(rect.right == place.right && rect.bottom == place.bottom);
        CHECK(window.NormalSize().cx == 500 && window.NormalSize().cy == 400);
    });
    CHECK(ran);
}

// The program brings the selected photos forward while this window is in the foreground, and
// asks the window as well whether it still is: after a click on the desktop, Windows can name
// it there a moment longer.
TEST(ManagerKnowsWhenAnotherWindowHasBecomeTheActiveOne) {
    const bool ran = OnHiddenDesktop([] {
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(!window.active());
        CHECK(window.Open(500, 400, false, {}));
        CHECK(GetActiveWindow() == window.hwnd());
        CHECK(window.active());
        {
            const test::ActiveElsewhere elsewhere;
            CHECK(GetActiveWindow() == elsewhere.hwnd());
            CHECK(!window.active());
        }
        SetActiveWindow(window.hwnd());
        CHECK(window.active());
    });
    CHECK(ran);
}

// A window that opened in the background is the active one of its thread already. When the user
// brings it forward, Windows says nothing of activation again, only that its title is that of the
// active window now. A hidden desktop has no foreground, so the test says it instead of Windows.
// Not at once, for a click on the desktop gives the window the foreground for a moment, too.
TEST(ManagerSaysWhenItComesToTheForegroundThoughItWasActiveBefore) {
    const bool ran = OnHiddenDesktop([] {
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(500, 400, false, {}));
        CHECK(window.active());
        int news = 0;
        window.SetActivationHandler([&news] { ++news; });
        SendMessageW(window.hwnd(), WM_NCACTIVATE, TRUE, 0);
        CHECK(news == 0);
        CHECK(test::WaitUntil([&news] { return news > 0; }));
    });
    CHECK(ran);
}

// The taskbar makes a minimized window the active one first and restores it then, and Windows
// says nothing of activation after that. Whoever decided at the first news would still take the
// window for a minimized one, and leave the photos that it works on where they are.
TEST(ManagerSaysWhenItIsBackFromBeingMinimized) {
    const bool ran = OnHiddenDesktop([] {
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(500, 400, false, {}));
        const HWND hwnd = window.hwnd();
        // What the window looked like each time that it had news.
        std::vector<bool> minimized;
        window.SetActivationHandler(
            [&minimized, hwnd] { minimized.push_back(IsIconic(hwnd) != FALSE); });

        ShowWindow(hwnd, SW_MINIMIZE);
        CHECK(IsIconic(hwnd));
        CHECK(!minimized.empty() && minimized.back());

        minimized.clear();
        ShowWindow(hwnd, SW_RESTORE);
        CHECK(!IsIconic(hwnd));
        CHECK(!minimized.empty() && !minimized.back());
    });
    CHECK(ran);
}

TEST(ManagerTakesNewIconsWhenTheTaskbarOrTheScaleChanges) {
    // The taskbar only stretches the picture of a button after a change of its scale, and
    // fetches it again only when the window gets a new one.
    win::WindowIcons::SetSource(GetModuleHandleW(nullptr), IDI_APP);
    const bool ran = OnHiddenDesktop([] {
        Delegate delegate;
        ui::PhotoManagerWindow window({}, delegate);
        CHECK(window.Open(500, 400, false, {}));
        const HWND hwnd = window.hwnd();
        CHECK(test::HasIconsForItsScale(hwnd));
        CHECK(test::ClassIcon(hwnd, GCLP_HICON) != nullptr);  // for when it does not answer
        const HICON first = test::WindowIcon(hwnd, ICON_BIG);
        // As Explorer on Windows 10 announces itself after a change of the display scale.
        SendMessageW(hwnd, win::TaskbarCreatedMessage(), 0, 0);
        const HICON second = test::WindowIcon(hwnd, ICON_BIG);
        CHECK(second != first);
        CHECK(test::HasIconsForItsScale(hwnd));
        const UINT dpi = GetDpiForWindow(hwnd);
        RECT rect{};
        GetWindowRect(hwnd, &rect);
        SendMessageW(hwnd, WM_DPICHANGED, MAKEWPARAM(dpi, dpi), reinterpret_cast<LPARAM>(&rect));
        CHECK(test::WindowIcon(hwnd, ICON_BIG) != second);
        CHECK(test::HasIconsForItsScale(hwnd));
    });
    win::WindowIcons::SetSource(nullptr, 0);
    CHECK(ran);
}
