// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

#include "core/help_contents.hpp"
#include "dark_palette.hpp"
#include "help_checks.hpp"
#include "menu_letters.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/help_window.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/push_button.hpp"

using namespace polarpins;
using test::ChosenHelpTopic;
using test::OnHiddenDesktop;
using test::PaintPending;
using test::PlaceOfHelpTopic;

namespace {

// The items of the Navigation menu, by their places in it.
enum Navigation : int {
    kBack = 0,
    kForward = 1,
    kHome = 2,
    kSearch = 4,
    kFindNext = 5,
    kFindPrevious = 6,
};

UINT CommandOf(HWND window, Navigation item) {
    return GetMenuItemID(GetSubMenu(GetMenu(window), 1), item);
}

void Run(HWND window, Navigation item) {
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(CommandOf(window, item), 0), 0);
}

bool IsEnabled(HWND window, Navigation item) {
    return (GetMenuState(GetMenu(window), CommandOf(window, item), MF_BYCOMMAND) &
            (MF_GRAYED | MF_DISABLED)) == 0;
}

// Types into the search box, which tells its window as it does for a key.
void Type(HWND window, HWND searchBox, const wchar_t* text) {
    SetWindowTextW(searchBox, text);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(searchBox), CBN_EDITCHANGE),
                 reinterpret_cast<LPARAM>(searchBox));
}

// The earlier searches in the list of the search box, the latest first.
std::vector<std::wstring> Searches(HWND searchBox) {
    std::vector<std::wstring> searches;
    const auto count = static_cast<int>(SendMessageW(searchBox, CB_GETCOUNT, 0, 0));
    for (int i = 0; i < count; ++i) {
        const LRESULT length = SendMessageW(searchBox, CB_GETLBTEXTLEN, i, 0);
        std::wstring text(static_cast<size_t>(length), L'\0');
        SendMessageW(searchBox, CB_GETLBTEXT, i, reinterpret_cast<LPARAM>(text.data()));
        searches.push_back(text);
    }
    return searches;
}

int HeightOf(HWND window) {
    RECT bounds{};
    GetWindowRect(window, &bounds);
    return bounds.bottom - bounds.top;
}

// Where the page of the window begins when it opens a topic: where the view has the topic, or
// as far down as the page goes.
float TopFor(const ui::HelpWindow& window, std::wstring_view topic) {
    const ui::HelpPane& pane = *window.pane();
    return std::clamp(pane.view()->TopOf(topic).value_or(-1.0f), 0.0f, pane.LastTop());
}

// Whether the window is at a topic: its contents show it as chosen, and its page begins there.
bool Shows(const ui::HelpWindow& window, const wchar_t* topic) {
    return ChosenHelpTopic(window.hwnd()) == PlaceOfHelpTopic(topic) &&
           std::abs(window.pane()->top() - TopFor(window, topic)) < 0.01f;
}

// How often a watched window was moved, and the tallest it has been.
struct Watched {
    int moves = 0;
    int tallest = 0;
};

LRESULT CALLBACK WatchHeight(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                             DWORD_PTR data) {
    if (message == WM_WINDOWPOSCHANGED) {
        auto& watched = *reinterpret_cast<Watched*>(data);
        if (!(reinterpret_cast<const WINDOWPOS*>(lParam)->flags & SWP_NOMOVE)) {
            ++watched.moves;
        }
        watched.tallest = std::max(watched.tallest, HeightOf(window));
    }
    return DefSubclassProc(window, message, wParam, lParam);
}

// How high the list of the search box opens. With no earlier searches in it,
// that is the height that the window gave it.
int OpenListHeight(HWND searchBox) {
    SendMessageW(searchBox, CB_SHOWDROPDOWN, TRUE, 0);
    COMBOBOXINFO info{sizeof(info)};
    GetComboBoxInfo(searchBox, &info);
    const int height = IsWindowVisible(info.hwndList) ? HeightOf(info.hwndList) : 0;
    SendMessageW(searchBox, CB_SHOWDROPDOWN, FALSE, 0);
    return height;
}

}  // namespace

// A drop-down list takes any height that it is given for a moment, before it
// goes back to its field without repainting what it covered. Given its field
// and its list at every layout, the search box left a light box over the page
// at each step of a drag of the window's frame.
TEST(HelpSearchBoxDoesNotCoverThePageWhenTheWindowChangesSize) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        PaintPending();
        const HWND searchBox = FindWindowExW(window.hwnd(), nullptr, WC_COMBOBOXW, nullptr);
        CHECK(searchBox != nullptr);
        if (!searchBox) {
            return;
        }
        const int field = HeightOf(searchBox);
        const int dpi = static_cast<int>(GetDpiForWindow(window.hwnd()));
        const int list = OpenListHeight(searchBox);
        CHECK(list > MulDiv(100, dpi, 96));  // a list, not a sliver under the field

        Watched watched;
        SetWindowSubclass(searchBox, WatchHeight, 1, reinterpret_cast<DWORD_PTR>(&watched));
        RECT frame{};
        GetWindowRect(window.hwnd(), &frame);
        constexpr UINT kResize = SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE;
        // Wider and narrower, so that the search moves along the bar.
        for (const int step : {40, 80, -60}) {
            SetWindowPos(window.hwnd(), nullptr, 0, 0, frame.right - frame.left + step,
                         frame.bottom - frame.top + step, kResize);
            PaintPending();
        }
        RemoveWindowSubclass(searchBox, WatchHeight, 1);
        CHECK(watched.moves >= 3);  // along the bar, at every step
        CHECK(watched.tallest == field);
        CHECK(HeightOf(searchBox) == field);
        CHECK(OpenListHeight(searchBox) == list);

        // At a new scale, as on another monitor, the list gets the height of
        // that scale. The test cannot change the scale, so it spoils the
        // height first: one pixel more than the field becomes the list.
        RECT box{};
        GetWindowRect(searchBox, &box);
        SetWindowPos(searchBox, nullptr, 0, 0, box.right - box.left, field + 1, kResize);
        CHECK(OpenListHeight(searchBox) < list / 2);
        SendMessageW(window.hwnd(), WM_DPICHANGED, MAKEWPARAM(dpi, dpi),
                     reinterpret_cast<LPARAM>(&frame));
        PaintPending();
        CHECK(HeightOf(searchBox) == field);
        CHECK(OpenListHeight(searchBox) == list);
    });
    CHECK(ran);
}

// With the dark palette the contents, the search box and the sheet of the page are dark, and
// light again when the palette is, while the window is open.
TEST(HelpHasItsContentsItsSearchAndItsPageInTheColorsOfThePalette) {
    const bool ran = OnHiddenDesktop([] {
        if (ui::chrome::CurrentPalette().highContrast) {
            return;
        }
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(core::kHelpAbout));
        PaintPending();
        const HWND tree = FindWindowExW(window.hwnd(), nullptr, WC_TREEVIEWW, nullptr);
        const HWND searchBox = FindWindowExW(window.hwnd(), nullptr, WC_COMBOBOXW, nullptr);
        REQUIRE(tree != nullptr && searchBox != nullptr && window.pane() != nullptr);
        COMBOBOXINFO box{sizeof(box)};
        REQUIRE(GetComboBoxInfo(searchBox, &box));

        // What a part of the search box is told to draw with: its ground and its letters.
        struct Colors {
            COLORREF ground;
            COLORREF text;
            bool operator==(const Colors&) const = default;
        };
        const auto asked = [&window](UINT message, HWND part) {
            const test::Canvas canvas(4, 4);
            SendMessageW(window.hwnd(), message, reinterpret_cast<WPARAM>(canvas.dc()),
                         reinterpret_cast<LPARAM>(part));
            return Colors{GetBkColor(canvas.dc()), GetTextColor(canvas.dc())};
        };
        // The sheet of the page just left of the heading that the window has opened at.
        const auto sheet = [&window] {
            const ui::HelpPane& pane = *window.pane();
            const std::vector<core::HelpBlock>& blocks = pane.view()->page().blocks;
            const auto opened = std::ranges::find_if(blocks, [](const core::HelpBlock& block) {
                return block.anchor == core::kHelpAbout;
            });
            REQUIRE(opened != blocks.end());
            const core::RectF heading =
                pane.view()->BoxOf(static_cast<size_t>(opened - blocks.begin()));
            const float scale = static_cast<float>(GetDpiForWindow(pane.hwnd())) / 96.0f;
            RECT client{};
            GetClientRect(pane.hwnd(), &client);
            const test::Canvas canvas(client.right, client.bottom);
            SendMessageW(pane.hwnd(), WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_CLIENT);
            return canvas.At(static_cast<int>((heading.x - 8) * scale),
                             static_cast<int>((heading.y + 8 - pane.top()) * scale));
        };
        const Colors ofWindows{GetSysColor(COLOR_WINDOW), GetSysColor(COLOR_WINDOWTEXT)};
        const auto isLight = [&] {
            // A tree answers with -1 for a color that Windows chooses.
            return TreeView_GetBkColor(tree) == static_cast<COLORREF>(-1) &&
                   TreeView_GetTextColor(tree) == static_cast<COLORREF>(-1) &&
                   asked(WM_CTLCOLOREDIT, box.hwndItem) == ofWindows &&
                   asked(WM_CTLCOLORLISTBOX, box.hwndList) == ofWindows &&
                   sheet() == RGB(255, 255, 255);
        };

        CHECK(isLight());
        // The search box keeps its height and that of its list through its changes of theme.
        const int field = HeightOf(searchBox);
        const int list = OpenListHeight(searchBox);
        {
            const test::DarkPalette dark;
            SendMessageW(window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
            const ui::chrome::Palette palette = ui::chrome::CurrentPalette();
            CHECK(HeightOf(searchBox) == field && OpenListHeight(searchBox) == list);
            CHECK(TreeView_GetBkColor(tree) == palette.field);
            CHECK(TreeView_GetTextColor(tree) == palette.fieldText);
            CHECK(
                (asked(WM_CTLCOLOREDIT, box.hwndItem) == Colors{palette.field, palette.fieldText}));
            CHECK((asked(WM_CTLCOLORLISTBOX, box.hwndList) ==
                   Colors{ui::chrome::OpenListColor(palette), palette.fieldText}));
            CHECK(sheet() == RGB(28, 32, 49));
        }
        SendMessageW(window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        CHECK(isLight());
        CHECK(HeightOf(searchBox) == field && OpenListHeight(searchBox) == list);
    });
    CHECK(ran);
}

// The program draws the search box itself, as one of its text fields with an arrow, in the light
// palette and in the dark one. The box that Windows draws looked like none of the program's
// fields, and its dark theme gives it a frame far brighter than anything around it, with a
// lighter band inside.
TEST(HelpDrawsItsSearchBoxAsATextField) {
    const bool ran = OnHiddenDesktop([] {
        if (ui::chrome::CurrentPalette().highContrast) {
            return;  // the system draws the box there
        }
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        PaintPending();
        const HWND searchBox = FindWindowExW(window.hwnd(), nullptr, WC_COMBOBOXW, nullptr);
        REQUIRE(searchBox != nullptr && window.pane() != nullptr);
        COMBOBOXINFO box{sizeof(box)};
        REQUIRE(GetComboBoxInfo(searchBox, &box));
        RECT client{};
        GetClientRect(searchBox, &client);
        const int width = client.right;
        const int height = client.bottom;
        const int middle = width / 2;
        const int hairline = ui::chrome::HairlineWidth(GetDpiForWindow(searchBox));
        test::Canvas canvas(width, height);
        const auto print = [&] {
            SendMessageW(searchBox, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_CLIENT);
        };
        // What the box has of its own on the screen, beside its field: the arrow, and the frame
        // under the field.
        const RECT arrow = box.rcButton;
        const RECT below{0, box.rcItem.bottom, width, height};
        // In the arrow, above the chevron.
        const POINT onArrow{(arrow.left + arrow.right) / 2,
                            arrow.top + (arrow.bottom - arrow.top) / 4};
        const auto alike = [](COLORREF one, COLORREF other) {
            return test::Apart(one, other) <= 1;
        };

        // Everything that makes the box a text field of the program, in the palette of the moment.
        const auto isATextField = [&](const std::wstring& in) {
            const ui::chrome::Palette palette = ui::chrome::CurrentPalette();
            const COLORREF outline =
                ui::chrome::Mix(palette.field, palette.ink, ui::kButtonEdgeAlpha);
            const auto arrowIs = [&](COLORREF color) {
                print();
                return canvas.At(onArrow.x, onArrow.y) == color;
            };
            const auto lineBelow = [&] {
                print();
                return canvas.At(middle, height - 1);
            };

            // At rest: the field on the bar, round at the corners, with the quiet outline of the
            // program's controls and no band of another color inside it.
            print();
            CHECK_FOR(canvas.At(0, 0) == palette.base, in);
            CHECK_FOR(canvas.At(width - 1, 0) == palette.base, in);
            CHECK_FOR(canvas.At(0, height - 1) == palette.base, in);
            CHECK_FOR(canvas.At(width - 1, height - 1) == palette.base, in);
            CHECK_FOR(alike(canvas.At(middle, 0), outline), in);
            CHECK_FOR(alike(canvas.At(0, height / 2), outline), in);
            CHECK_FOR(alike(canvas.At(width - 1, height / 2), outline), in);
            CHECK_FOR(canvas.At(hairline, height / 2) == palette.field, in);
            CHECK_FOR(canvas.At(middle, hairline) == palette.field, in);
            CHECK_FOR(canvas.At(onArrow.x, onArrow.y) == palette.field, in);
            // The line of a resting text field along the bottom, and a chevron for the arrow.
            const COLORREF restLine = canvas.At(middle, height - 1);
            CHECK_FOR(test::Apart(restLine, outline) > 40 && restLine != palette.control, in);
            bool chevron = false;
            for (int y = arrow.top; y < arrow.bottom; ++y) {
                for (int x = arrow.left; x < arrow.right; ++x) {
                    chevron = chevron || test::Apart(canvas.At(x, y), palette.field) > 60;
                }
            }
            CHECK_FOR(chevron, in);
            CHECK_FOR(test::StalePixels(searchBox, arrow) == 0, in);
            CHECK_FOR(test::StalePixels(searchBox, below) == 0, in);

            // With the keyboard in the field the line is that of the control color, at once.
            Run(window.hwnd(), kSearch);
            CHECK_FOR(GetParent(GetFocus()) == searchBox, in);
            CHECK_FOR(lineBelow() == palette.control, in);
            CHECK_FOR(test::StalePixels(searchBox, below) == 0, in);
            SetFocus(window.pane()->hwnd());
            CHECK_FOR(lineBelow() == restLine, in);
            CHECK_FOR(test::StalePixels(searchBox, below) == 0, in);
            // A click gives the keyboard to the field itself, and not through the box.
            SetFocus(box.hwndItem);
            CHECK_FOR(lineBelow() == palette.control, in);
            CHECK_FOR(test::StalePixels(searchBox, below) == 0, in);
            SetFocus(window.pane()->hwnd());
            CHECK_FOR(lineBelow() == restLine, in);
            CHECK_FOR(test::StalePixels(searchBox, below) == 0, in);

            // The box paints around its field, whose text stays on the screen.
            Type(window.hwnd(), searchBox, L"photo");
            PaintPending();
            RedrawWindow(searchBox, nullptr, nullptr,
                         RDW_INVALIDATE | RDW_NOCHILDREN | RDW_UPDATENOW);
            CHECK_FOR(test::StalePixels(box.hwndItem) == 0, in);
            Type(window.hwnd(), searchBox, L"");
            PaintPending();

            // Under the pointer the arrow has the tone of a button, and that of a pressed one
            // for as long as the list is open.
            SendMessageW(searchBox, WM_MOUSEMOVE, 0, MAKELPARAM(onArrow.x, onArrow.y));
            const COLORREF hot = ui::PlainButtonColor({.hot = true}, palette, palette.field);
            CHECK_FOR(test::Apart(hot, palette.field) > 12, in);
            CHECK_FOR(arrowIs(hot), in);
            // The tone is as large as what takes a press for the list: from where Windows has
            // the arrow to the end of the box, at its whole height, under the outline and round
            // at the corners.
            CHECK_FOR(canvas.At(arrow.left, height / 2) == hot, in);
            CHECK_FOR(canvas.At(arrow.left - 1, height / 2) == palette.field, in);
            CHECK_FOR(canvas.At(width - hairline - 1, height / 2) == hot, in);
            CHECK_FOR(canvas.At(onArrow.x, hairline) == hot, in);
            CHECK_FOR(alike(canvas.At(onArrow.x, 0),
                            ui::chrome::Mix(hot, palette.ink, ui::kButtonEdgeAlpha)),
                      in);
            CHECK_FOR(canvas.At(width - 1, 0) == palette.base, in);
            CHECK_FOR(canvas.At(width - 1, height - 1) == palette.base, in);
            UpdateWindow(searchBox);
            CHECK_FOR(test::StalePixels(searchBox, arrow) == 0, in);
            SendMessageW(searchBox, WM_MOUSELEAVE, 0, 0);
            CHECK_FOR(arrowIs(palette.field), in);
            // Only there. A press on the frame, on the line along the bottom or in the gap before
            // the arrow opens no list, whether the pointer comes from outside or from the arrow.
            const auto moveTo = [&](const POINT& to) {
                SendMessageW(searchBox, WM_MOUSEMOVE, 0, MAKELPARAM(to.x, to.y));
            };
            for (const POINT& beside :
                 {POINT{middle, 0}, POINT{middle, height - 1}, POINT{0, height / 2},
                  POINT{arrow.left - 1, height / 2}, POINT{onArrow.x, arrow.top - 1},
                  POINT{onArrow.x, arrow.bottom}, POINT{arrow.right, height / 2}}) {
                const std::wstring at =
                    in + L", " + std::to_wstring(beside.x) + L"/" + std::to_wstring(beside.y);
                moveTo(beside);
                CHECK_FOR(arrowIs(palette.field), at);
                moveTo(onArrow);
                CHECK_FOR(arrowIs(hot), at);
                UpdateWindow(searchBox);
                moveTo(beside);
                CHECK_FOR(arrowIs(palette.field), at);
                UpdateWindow(searchBox);
                CHECK_FOR(test::StalePixels(searchBox, arrow) == 0, at);
            }
            SendMessageW(searchBox, WM_MOUSELEAVE, 0, 0);
            SendMessageW(searchBox, CB_SHOWDROPDOWN, TRUE, 0);
            const COLORREF pressed =
                ui::PlainButtonColor({.pressed = true}, palette, palette.field);
            CHECK_FOR(test::Apart(pressed, hot) > 8, in);
            CHECK_FOR(arrowIs(pressed), in);
            UpdateWindow(searchBox);
            CHECK_FOR(test::StalePixels(searchBox, arrow) == 0, in);
            SendMessageW(searchBox, CB_SHOWDROPDOWN, FALSE, 0);
            CHECK_FOR(arrowIs(palette.field), in);
            UpdateWindow(searchBox);
            CHECK_FOR(test::StalePixels(searchBox, arrow) == 0, in);
        };

        isATextField(L"the light palette");
        {
            const test::DarkPalette dark;
            SendMessageW(window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
            PaintPending();
            isATextField(L"the dark palette");
        }
        SendMessageW(window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        PaintPending();
        isATextField(L"the light palette again");
    });
    CHECK(ran);
}

TEST(HelpMenuItemsHaveLettersOfTheirOwnInEveryLanguage) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        test::CheckAccessLettersInEveryLanguage(window.hwnd(), L"HelpBrowser.");
    });
    CHECK(ran);
}

TEST(HelpShowsTheTopicItIsAskedFor) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(core::kHelpCropBoard));
        REQUIRE(window.pane() != nullptr && window.pane()->view() != nullptr);
        CHECK(Shows(window, core::kHelpCropBoard));
        // It has only just opened: there is no way back yet, and the commands change nothing.
        CHECK(!IsEnabled(window.hwnd(), kBack) && !IsEnabled(window.hwnd(), kForward));
        Run(window.hwnd(), kBack);
        Run(window.hwnd(), kForward);
        CHECK(Shows(window, core::kHelpCropBoard));

        // Asked while it is minimized, it comes back with the new topic.
        ShowWindow(window.hwnd(), SW_MINIMIZE);
        window.ShowTopic(core::kHelpPhotoManager);
        CHECK(!IsIconic(window.hwnd()));
        CHECK(Shows(window, core::kHelpPhotoManager));

        // Activated, it gives the keyboard to its page, which the keys move about.
        SetFocus(window.hwnd());
        SendMessageW(window.hwnd(), WM_ACTIVATE, MAKEWPARAM(WA_ACTIVE, 0), 0);
        CHECK(GetFocus() == window.pane()->hwnd());

        // The way back leads to the topic before, and the way forward to this one again.
        CHECK(IsEnabled(window.hwnd(), kBack) && !IsEnabled(window.hwnd(), kForward));
        Run(window.hwnd(), kBack);
        CHECK(Shows(window, core::kHelpCropBoard));
        CHECK(!IsEnabled(window.hwnd(), kBack) && IsEnabled(window.hwnd(), kForward));
        Run(window.hwnd(), kForward);
        CHECK(Shows(window, core::kHelpPhotoManager));
        CHECK(IsEnabled(window.hwnd(), kBack) && !IsEnabled(window.hwnd(), kForward));

        Run(window.hwnd(), kHome);
        CHECK(Shows(window, core::kHelpHome));
        CHECK_NEAR(window.pane()->top(), 0.0f, 0.01f);
        // The same topic once more is no new stop of the way: one step back leaves it.
        Run(window.hwnd(), kHome);
        Run(window.hwnd(), kBack);
        CHECK(Shows(window, core::kHelpPhotoManager));
    });
    CHECK(ran);
}

TEST(HelpSearchBoxKeepsTheLatestSearchFirst) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        const HWND searchBox = FindWindowExW(window.hwnd(), nullptr, WC_COMBOBOXW, nullptr);
        REQUIRE(searchBox != nullptr);
        CHECK(!IsEnabled(window.hwnd(), kFindNext) && !IsEnabled(window.hwnd(), kFindPrevious));
        Run(window.hwnd(), kFindNext);
        CHECK(Searches(searchBox).empty());

        Type(window.hwnd(), searchBox, L"photo");
        CHECK(IsEnabled(window.hwnd(), kFindNext) && IsEnabled(window.hwnd(), kFindPrevious));
        Run(window.hwnd(), kFindNext);
        CHECK((Searches(searchBox) == std::vector<std::wstring>{L"photo"}));
        // Once more is still one search.
        Run(window.hwnd(), kFindNext);
        CHECK((Searches(searchBox) == std::vector<std::wstring>{L"photo"}));

        Type(window.hwnd(), searchBox, L"frame");
        Run(window.hwnd(), kFindNext);
        CHECK((Searches(searchBox) == std::vector<std::wstring>{L"frame", L"photo"}));
        Type(window.hwnd(), searchBox, L"photo");
        Run(window.hwnd(), kFindNext);
        CHECK((Searches(searchBox) == std::vector<std::wstring>{L"photo", L"frame"}));

        // Finding the one before goes back through the page, and the list
        // stays as it is.
        Type(window.hwnd(), searchBox, L"caption");
        Run(window.hwnd(), kFindPrevious);
        CHECK((Searches(searchBox) == std::vector<std::wstring>{L"photo", L"frame"}));

        // Enter in the box finds the next one, as the button does.
        COMBOBOXINFO info{sizeof(info)};
        GetComboBoxInfo(searchBox, &info);
        CHECK(window.HandleKey(MSG{info.hwndItem, WM_KEYDOWN, VK_RETURN, 0}));
        CHECK((Searches(searchBox) == std::vector<std::wstring>{L"caption", L"photo", L"frame"}));
        // Other keys and other windows are left to the box.
        CHECK(!window.HandleKey(MSG{info.hwndItem, WM_KEYDOWN, 'A', 0}));
        CHECK(!window.HandleKey(MSG{window.hwnd(), WM_KEYDOWN, VK_RETURN, 0}));

        // A new search starts with the whole text chosen, to be typed over.
        Type(window.hwnd(), searchBox, L"crop");
        SendMessageW(searchBox, CB_SETEDITSEL, 0, MAKELPARAM(4, 4));
        Run(window.hwnd(), kSearch);
        DWORD start = 0;
        DWORD end = 0;
        SendMessageW(searchBox, CB_GETEDITSEL, reinterpret_cast<WPARAM>(&start),
                     reinterpret_cast<LPARAM>(&end));
        CHECK(start == 0 && end == 4);

        Type(window.hwnd(), searchBox, L"");
        CHECK(!IsEnabled(window.hwnd(), kFindNext) && !IsEnabled(window.hwnd(), kFindPrevious));
    });
    CHECK(ran);
}

TEST(HelpWindowFollowsALinkOfItsPage) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        std::vector<std::wstring> opened;
        window.SetLinkOpener([&opened](const std::wstring& url) { opened.push_back(url); });
        CHECK(window.Open(L""));
        REQUIRE(window.pane() != nullptr && window.pane()->view() != nullptr);
        CHECK(Shows(window, core::kHelpHome));

        // The first link of the page leads to one of its topics. The keyboard goes to it, and
        // Enter follows it: the contents show the topic, and there is a way back.
        const ui::HelpPane& pane = *window.pane();
        SendMessageW(pane.hwnd(), WM_KEYDOWN, VK_TAB, 0);
        REQUIRE(pane.focusedLink().has_value());
        const std::wstring target = pane.view()->Link(*pane.focusedLink())->target;
        REQUIRE(target.starts_with(L'#'));
        const std::wstring topic = target.substr(1);
        SendMessageW(pane.hwnd(), WM_KEYDOWN, VK_RETURN, 0);
        CHECK(Shows(window, topic.c_str()));
        CHECK(IsEnabled(window.hwnd(), kBack) && !IsEnabled(window.hwnd(), kForward));
        CHECK(opened.empty());

        // A topic chosen in the contents is a stop of the same way.
        const HWND tree = FindWindowExW(window.hwnd(), nullptr, WC_TREEVIEWW, nullptr);
        REQUIRE(tree != nullptr);
        TreeView_SelectItem(tree, TreeView_GetRoot(tree));
        CHECK(Shows(window, core::kHelpHome));
        Run(window.hwnd(), kBack);
        CHECK(Shows(window, topic.c_str()));
        Run(window.hwnd(), kBack);
        CHECK(Shows(window, core::kHelpHome));
        CHECK(!IsEnabled(window.hwnd(), kBack) && IsEnabled(window.hwnd(), kForward));
    });
    CHECK(ran);
}

// The help opens nothing but a site on the web, and that in the default browser.
TEST(HelpWindowGivesOnlyLinksToTheWebToTheBrowser) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        std::vector<std::wstring> opened;
        window.SetLinkOpener([&opened](const std::wstring& url) { opened.push_back(url); });
        CHECK(window.Open(core::kHelpAbout));
        REQUIRE(window.pane() != nullptr && window.pane()->view() != nullptr);

        for (const wchar_t* target : {L"http://example.com/", L"file:///C:/Windows/notepad.exe",
                                      L"C:\\Windows\\notepad.exe", L"mailto:someone@example.com",
                                      L"ms-settings:", L"javascript:alert(1)", L""}) {
            window.OnHelpLinkOut(target);
            CHECK_FOR(opened.empty(), target);
        }
        window.OnHelpLinkOut(L"https://example.com/page");
        CHECK(opened == std::vector<std::wstring>{L"https://example.com/page"});

        // A link of the page that leads to the web, with the keyboard.
        opened.clear();
        const ui::HelpPane& pane = *window.pane();
        std::wstring target;
        for (int presses = 0; presses < 100 && !target.starts_with(L"https://"); ++presses) {
            SendMessageW(pane.hwnd(), WM_KEYDOWN, VK_TAB, 0);
            REQUIRE(pane.focusedLink().has_value());
            target = pane.view()->Link(*pane.focusedLink())->target;
        }
        REQUIRE(target.starts_with(L"https://"));
        const LPARAM chosen = ChosenHelpTopic(window.hwnd());
        SendMessageW(pane.hwnd(), WM_KEYDOWN, VK_RETURN, 0);
        CHECK(opened == std::vector<std::wstring>{target});
        // The window stays at its topic, and this is no stop of its way.
        CHECK(ChosenHelpTopic(window.hwnd()) == chosen);
        CHECK(!IsEnabled(window.hwnd(), kBack));
    });
    CHECK(ran);
}

TEST(HelpWindowMarksInItsPageWhatTheSearchBoxHas) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        REQUIRE(window.pane() != nullptr && window.pane()->view() != nullptr);
        const ui::HelpPane& pane = *window.pane();
        const HWND searchBox = FindWindowExW(window.hwnd(), nullptr, WC_COMBOBOXW, nullptr);
        REQUIRE(searchBox != nullptr);

        Type(window.hwnd(), searchBox, L"photo manager");
        CHECK(pane.marks() == 0);  // nothing is marked until the search is asked for
        Run(window.hwnd(), kFindNext);
        const size_t found = pane.marks();
        CHECK(found > 5);
        CHECK(pane.currentMark() == size_t{0});
        Run(window.hwnd(), kFindNext);
        CHECK(pane.currentMark() == size_t{1});
        Run(window.hwnd(), kFindPrevious);
        Run(window.hwnd(), kFindPrevious);
        CHECK(pane.currentMark() == found - 1);  // around, from the first to the last
        CHECK(pane.marks() == found);

        // Other words are another search, which begins at its first place.
        Type(window.hwnd(), searchBox, L"CROP BOARD");
        Run(window.hwnd(), kFindNext);
        CHECK(pane.marks() > 0 && pane.marks() != found);
        CHECK(pane.currentMark() == size_t{0});

        // A new search takes the marks of the last one away.
        Run(window.hwnd(), kSearch);
        CHECK(pane.marks() == 0);
        CHECK(GetFocus() == searchBox || GetParent(GetFocus()) == searchBox);
        // Spaces alone mark nothing.
        Type(window.hwnd(), searchBox, L"   ");
        Run(window.hwnd(), kFindNext);
        CHECK(pane.marks() == 0);
    });
    CHECK(ran);
}

// The page of every language has the same blocks, so a reader who changes the language stays
// where they were, at the same place of the other page.
TEST(HelpWindowStaysAtItsPlaceInAnotherLanguage) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(core::kHelpCropBoard));
        REQUIRE(window.pane() != nullptr && window.pane()->view() != nullptr);
        const ui::HelpPane& pane = *window.pane();
        window.ShowTopic(core::kHelpPhotoManager);
        const HWND searchBox = FindWindowExW(window.hwnd(), nullptr, WC_COMBOBOXW, nullptr);
        // The name of the program is in the page of every language.
        Type(window.hwnd(), searchBox, L"polar pins");
        Run(window.hwnd(), kFindNext);
        CHECK(pane.marks() > 0);
        window.ShowTopic(core::kHelpPhotoManager);
        CHECK(pane.view()->page().language == L"en");

        const core::IniDocument german = core::IniDocument::Parse(test::BuiltInText(L"german.ini"));
        ui::strings::SetLanguage(&german);
        SendMessageW(window.hwnd(), ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(pane.view()->page().language == L"de");
        CHECK(Shows(window, core::kHelpPhotoManager));
        // The way back is still there, and what was found in the other page is not.
        CHECK(pane.marks() == 0);
        CHECK(IsEnabled(window.hwnd(), kBack));
        Run(window.hwnd(), kBack);
        CHECK(Shows(window, core::kHelpCropBoard));

        ui::strings::SetLanguage(nullptr);
        SendMessageW(window.hwnd(), ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(pane.view()->page().language == L"en");
        CHECK(Shows(window, core::kHelpCropBoard));
        // The same words again are a new search, in the page that is there now.
        Run(window.hwnd(), kFindNext);
        CHECK(pane.marks() > 0);
    });
    CHECK(ran);
}

// The version stands beside the name at the top of the page, also after a change of the language,
// and not in the contents. A smoke test compares it with that of the program file.
TEST(HelpWindowNamesTheVersionOfTheProgram) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        REQUIRE(window.pane() != nullptr && window.pane()->view() != nullptr);
        const auto check = [&window](const wchar_t* language) {
            const core::HelpPage& page = window.pane()->view()->page();
            CHECK_FOR(page.language == language, language);
            const auto title =
                std::ranges::find(page.blocks, core::HelpBlockKind::Title, &core::HelpBlock::kind);
            REQUIRE(title != page.blocks.end() && title->quiet.size() == 1);
            const std::wstring version = title->text.substr(title->quiet[0].start);
            CHECK_FOR(title->text == L"Polar Pins " + version, title->text);
            CHECK_FOR(version.starts_with(L"v ") && std::ranges::count(version, L'.') == 2 &&
                          version.find_first_not_of(L"0123456789.", 2) == std::wstring::npos,
                      version);
            // No mark is left in the page.
            for (const core::HelpBlock& block : page.blocks) {
                CHECK_FOR(block.text.find(L"%APPNAME%") == std::wstring::npos &&
                              block.text.find(L"%VERSION%") == std::wstring::npos,
                          block.text);
            }
        };
        check(L"en");
        const core::IniDocument german = core::IniDocument::Parse(test::BuiltInText(L"german.ini"));
        ui::strings::SetLanguage(&german);
        SendMessageW(window.hwnd(), ui::strings::LanguageChangedMessage(), 0, 0);
        check(L"de");
        ui::strings::SetLanguage(nullptr);

        const HWND tree = FindWindowExW(window.hwnd(), nullptr, WC_TREEVIEWW, nullptr);
        REQUIRE(tree != nullptr);
        wchar_t text[64] = {};
        TVITEMW item{};
        item.mask = TVIF_TEXT;
        item.hItem = TreeView_GetRoot(tree);
        item.pszText = text;
        item.cchTextMax = static_cast<int>(std::size(text));
        CHECK(TreeView_GetItem(tree, &item) != FALSE);
        CHECK_FOR(std::wstring_view(text) == L"Polar Pins", text);
    });
    CHECK(ran);
}

// The page fills the window beside the contents, and follows the bar between them.
TEST(HelpWindowGivesItsPageTheRoomBesideTheContents) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        REQUIRE(window.pane() != nullptr);
        PaintPending();
        const HWND tree = FindWindowExW(window.hwnd(), nullptr, WC_TREEVIEWW, nullptr);
        RECT contents{};
        RECT page{};
        RECT client{};
        GetWindowRect(tree, &contents);
        GetWindowRect(window.pane()->hwnd(), &page);
        GetClientRect(window.hwnd(), &client);
        MapWindowPoints(window.hwnd(), nullptr, reinterpret_cast<POINT*>(&client), 2);
        CHECK(page.left > contents.right);
        CHECK_EQ(page.right, client.right);
        CHECK_EQ(page.top, contents.top);
        CHECK_EQ(page.bottom, contents.bottom);
        CHECK(IsWindowVisible(window.pane()->hwnd()));

        // Wider, the window gives the room to the page.
        RECT frame{};
        GetWindowRect(window.hwnd(), &frame);
        SetWindowPos(window.hwnd(), nullptr, 0, 0, frame.right - frame.left + 120,
                     frame.bottom - frame.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        PaintPending();
        RECT wider{};
        GetWindowRect(window.pane()->hwnd(), &wider);
        CHECK_EQ(wider.left, page.left);
        CHECK_EQ(wider.right, page.right + 120);
    });
    CHECK(ran);
}

// A page is drawn in a tenth of a second the first time, most of it for the wallpaper. Left
// to the first paint, that was while Windows let the window appear: with an empty page.
TEST(HelpWindowHasItsPageDrawnWhenItAppears) {
    const bool ran = OnHiddenDesktop([] {
        for (const bool maximized : {false, true}) {
            ui::HelpGeometry geometry;
            geometry.maximized = maximized;
            ui::HelpWindow window{geometry};
            CHECK(window.Open(L""));
            REQUIRE(window.pane() != nullptr);
            CHECK_EQ(IsZoomed(window.hwnd()) != FALSE, maximized);
            // Nothing has been painted yet, and the pane has its page as a picture of its size.
            RECT pane{};
            GetClientRect(window.pane()->hwnd(), &pane);
            const SIZE drawn = window.pane()->drawn();
            const wchar_t* where = maximized ? L"maximized" : L"at its own size";
            CHECK_FOR(pane.right > 0 && drawn.cx == pane.right, where);
            CHECK_FOR(pane.bottom > 0 && drawn.cy == pane.bottom, where);
        }
    });
    CHECK(ran);
}

// A tree makes its indent as wide as its pictures when it gets wider ones, and keeps it when
// it gets narrower ones. After a change of the scale from 200 % to 100 %, every level of the
// contents stood twice as far to the right as it should.
TEST(HelpContentsHaveTheIndentOfTheirScaleAfterALargerOne) {
    const bool ran = OnHiddenDesktop([] {
        ui::HelpWindow window{ui::HelpGeometry{}};
        CHECK(window.Open(L""));
        const HWND tree = FindWindowExW(window.hwnd(), nullptr, WC_TREEVIEWW, nullptr);
        REQUIRE(tree != nullptr);
        const UINT indent = TreeView_GetIndent(tree);
        // As wide as a picture of the contents and the gap beside it, not as two of them.
        const UINT picture = static_cast<UINT>(MulDiv(16, GetDpiForWindow(tree), 96));
        CHECK(indent >= picture && indent < picture * 3 / 2);

        // The test cannot change the scale, so it leaves the indent that twice the scale had.
        TreeView_SetIndent(tree, indent * 2);
        CHECK_EQ(TreeView_GetIndent(tree), indent * 2);
        const UINT dpi = GetDpiForWindow(window.hwnd());
        RECT frame{};
        GetWindowRect(window.hwnd(), &frame);
        SendMessageW(window.hwnd(), WM_DPICHANGED, MAKEWPARAM(dpi, dpi),
                     reinterpret_cast<LPARAM>(&frame));
        CHECK_EQ(TreeView_GetIndent(tree), indent);
    });
    CHECK(ran);
}
