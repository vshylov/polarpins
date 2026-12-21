// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "core/help_contents.hpp"
#include "help_checks.hpp"
#include "menu_letters.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/help_window.hpp"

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
