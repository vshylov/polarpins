// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/profile_format.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "text_room.hpp"
#include "ui/options_window.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/accent_color.hpp"

using namespace polarpins;
using test::Canvas;
using test::OnHiddenDesktop;
using test::PaintPending;
namespace chrome = polarpins::ui::chrome;

namespace {

// The identifiers of the window's controls, in the order of its own list.
enum : int {
    kChevron = 100,  // of the first section, the others follow
    kAutoStart = 110,
    kLanguage,
    kNaturalShuffling,
    kAdaptToResolution,
    kBringForward,
    kConfirmDelete,
    kThumbSize,
    kReordering,
    kDropping,
    kManagerBringForward,
    kAutoClose,
    kWheelAction,
    kGrid,
    kSystemAccent,
};

constexpr int kPhotos = 1;  // the index of that section
constexpr int kRowsOfPhotos[] = {kNaturalShuffling, kAdaptToResolution, kBringForward,
                                 kConfirmDelete};
// The rows that are a check box with two states.
constexpr int kCheckBoxes[] = {kSystemAccent, kNaturalShuffling,    kAdaptToResolution,
                               kBringForward, kConfirmDelete,       kReordering,
                               kDropping,     kManagerBringForward, kAutoClose};

struct Reports {
    std::vector<core::Settings> applied;
    std::vector<std::pair<ui::OptionsSection, bool>> collapsed;
};

// A Settings window on the hidden desktop, with what it has reported so far.
struct Opened {
    ui::OptionsWindow& window;
    Reports& reports;

    HWND hwnd() const { return window.hwnd(); }
    // The rows live in a panel inside the window, so a control is looked for
    // among all the descendants.
    HWND Control(int id) const {
        struct Search {
            int id;
            HWND found;
        } search{id, nullptr};
        EnumChildWindows(
            hwnd(),
            [](HWND child, LPARAM data) -> BOOL {
                auto& wanted = *reinterpret_cast<Search*>(data);
                if (GetDlgCtrlID(child) != wanted.id) {
                    return TRUE;
                }
                wanted.found = child;
                return FALSE;
            },
            reinterpret_cast<LPARAM>(&search));
        return search.found;
    }
    HWND Panel() const { return GetParent(Control(kAutoStart)); }
    void Click(int id) const {
        SendMessageW(hwnd(), WM_COMMAND, MAKEWPARAM(id, BN_CLICKED),
                     reinterpret_cast<LPARAM>(Control(id)));
    }
    RECT RectOf(HWND control) const {
        RECT rect{};
        GetWindowRect(control, &rect);
        MapWindowPoints(nullptr, hwnd(), reinterpret_cast<POINT*>(&rect), 2);
        return rect;
    }
    RECT RectOf(int id) const { return RectOf(Control(id)); }
    int Px(int logical) const {
        return MulDiv(logical, static_cast<int>(GetDpiForWindow(hwnd())), 96);
    }
    int ClientHeight() const {
        RECT client{};
        GetClientRect(hwnd(), &client);
        return client.bottom;
    }
    LRESULT Check(int id) const { return SendMessageW(Control(id), BM_GETCHECK, 0, 0); }
    LRESULT Chosen(int id) const { return SendMessageW(Control(id), CB_GETCURSEL, 0, 0); }
    // The background that the dialog gives a control.
    COLORREF BackgroundOf(HWND control) const {
        const HDC dc = GetDC(hwnd());
        SendMessageW(hwnd(), WM_CTLCOLORBTN, reinterpret_cast<WPARAM>(dc),
                     reinterpret_cast<LPARAM>(control));
        const COLORREF color = GetBkColor(dc);
        ReleaseDC(hwnd(), dc);
        return color;
    }
    int ScrollPosition() const {
        SCROLLINFO info{sizeof(info), SIF_POS};
        GetScrollInfo(Panel(), SB_VERT, &info);
        return info.nPos;
    }
    bool Scrolls() const {
        SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE};
        GetScrollInfo(Panel(), SB_VERT, &info);
        return info.nMax - info.nMin + 1 > static_cast<int>(info.nPage);
    }
    // Makes the window as high as the given share of what it is now.
    void Shorten(int numerator, int denominator) const {
        RECT bounds{};
        GetWindowRect(hwnd(), &bounds);
        SetWindowPos(hwnd(), nullptr, 0, 0, bounds.right - bounds.left,
                     (bounds.bottom - bounds.top) * numerator / denominator,
                     SWP_NOMOVE | SWP_NOZORDER);
        PaintPending();
    }
};

// What the control paints at this moment.
std::vector<DWORD> PictureOf(HWND control) {
    RECT client{};
    GetClientRect(control, &client);
    Canvas canvas(client.right, client.bottom);
    SendMessageW(control, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    return canvas.Pixels();
}

LPARAM MiddleOf(HWND control) {
    RECT client{};
    GetClientRect(control, &client);
    return MAKELPARAM(client.right / 2, client.bottom / 2);
}

bool WithOptions(const core::AppOptions& options, Reports& reports,
                 const std::function<void(const Opened&)>& body, bool canStartWithWindows = true) {
    return OnHiddenDesktop([&] {
        ui::OptionsWindow window(
            options.settings, options.optionsCollapsed,
            {{L"", ui::strings::kLanguageDefault}, {L"russian", L"Russian"}}, canStartWithWindows,
            [&reports](const core::Settings& settings) { reports.applied.push_back(settings); },
            [&reports](ui::OptionsSection section, bool collapsed) {
                reports.collapsed.emplace_back(section, collapsed);
            });
        CHECK(window.Open());
        PaintPending();
        body({window, reports});
    });
}

}  // namespace

TEST(OptionsWindowShowsTheSettingsAndReturnsThemOnOk) {
    core::AppOptions options;
    options.settings.autoStart = core::AutoStartMode::Smart;
    options.settings.language = L"russian";
    options.settings.naturalShuffling = false;
    options.settings.photoManager.thumbSizeIndex = 5;
    options.settings.photoManager.dropping = true;
    options.settings.cropBoard.wheelAction = core::CropWheelAction::ScrollHorizontal;
    options.settings.cropBoard.grid = core::CropGrid::GoldenRatio;
    Reports reports;
    const bool ran = WithOptions(options, reports, [](const Opened& opened) {
        // The window is found by its title, by a person and by the smoke tests alike.
        wchar_t title[64]{};
        GetWindowTextW(opened.hwnd(), title, static_cast<int>(std::size(title)));
        CHECK(std::wstring_view(title) == L"Settings");
        // Starting with Windows has a third state, shown as a dash.
        CHECK(opened.Check(kAutoStart) == BST_INDETERMINATE);
        CHECK(opened.Chosen(kLanguage) == 1);
        CHECK(opened.Check(kSystemAccent) == BST_UNCHECKED);  // off unless turned on
        CHECK(opened.Check(kNaturalShuffling) == BST_UNCHECKED);
        CHECK(opened.Check(kAdaptToResolution) == BST_CHECKED);
        CHECK(opened.Chosen(kThumbSize) == 5);
        CHECK(opened.Check(kDropping) == BST_CHECKED);
        CHECK(opened.Chosen(kWheelAction) == 2);
        CHECK(opened.Chosen(kGrid) == 2);
        CHECK(GetFocus() == opened.Control(IDOK));

        SendMessageW(opened.Control(kAutoStart), BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(opened.Control(kLanguage), CB_SETCURSEL, 0, 0);
        SendMessageW(opened.Control(kSystemAccent), BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(opened.Control(kConfirmDelete), BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(opened.Control(kThumbSize), CB_SETCURSEL, 1, 0);
        SendMessageW(opened.Control(kAutoClose), BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(opened.Control(kGrid), CB_SETCURSEL, 1, 0);
        // Nothing is applied before OK.
        CHECK(opened.reports.applied.empty());
        opened.Click(IDOK);
        CHECK(opened.window.closed());
    });
    CHECK(ran);
    CHECK(reports.applied.size() == 1);
    if (reports.applied.size() == 1) {
        const core::Settings& values = reports.applied.front();
        CHECK(values.autoStart == core::AutoStartMode::Always);
        CHECK(values.language.empty());
        CHECK(values.systemAccentColor);
        CHECK(!values.naturalShuffling && values.adaptToResolution && values.bringForward);
        CHECK(!values.confirmDelete);
        CHECK(values.photoManager.thumbSizeIndex == 1);
        CHECK(values.photoManager.reordering && values.photoManager.dropping);
        CHECK(!values.photoManager.bringForward);
        CHECK(!values.cropBoard.autoClose);
        CHECK(values.cropBoard.wheelAction == core::CropWheelAction::ScrollHorizontal);
        CHECK(values.cropBoard.grid == core::CropGrid::Thirds);
    }

    // Cancel and the close button apply nothing.
    Reports canceled;
    CHECK(WithOptions(options, canceled, [](const Opened& opened) {
        SendMessageW(opened.Control(kAutoStart), BM_SETCHECK, BST_UNCHECKED, 0);
        opened.Click(IDCANCEL);
    }));
    CHECK(WithOptions(options, canceled,
                      [](const Opened& opened) { SendMessageW(opened.hwnd(), WM_CLOSE, 0, 0); }));
    CHECK(canceled.applied.empty());
}

// OK gives the settings back as a whole, each as its row has it. Every row is changed here: a
// setting that the window did not ask its row for would come back as it was shown.
TEST(OptionsWindowGivesBackEveryRowThatWasChanged) {
    Reports reports;
    CHECK(WithOptions({}, reports, [](const Opened& opened) {
        SendMessageW(opened.Control(kAutoStart), BM_SETCHECK, BST_INDETERMINATE, 0);
        SendMessageW(opened.Control(kLanguage), CB_SETCURSEL, 1, 0);
        for (const int box : kCheckBoxes) {
            const bool checked = opened.Check(box) == BST_CHECKED;
            SendMessageW(opened.Control(box), BM_SETCHECK, checked ? BST_UNCHECKED : BST_CHECKED,
                         0);
        }
        SendMessageW(opened.Control(kThumbSize), CB_SETCURSEL, 0, 0);
        SendMessageW(opened.Control(kWheelAction), CB_SETCURSEL, 1, 0);
        SendMessageW(opened.Control(kGrid), CB_SETCURSEL, 2, 0);
        opened.Click(IDOK);
    }));
    core::Settings changed;
    changed.autoStart = core::AutoStartMode::Smart;
    changed.language = L"russian";
    changed.systemAccentColor = true;
    changed.naturalShuffling = false;
    changed.adaptToResolution = false;
    changed.bringForward = false;
    changed.confirmDelete = false;
    changed.photoManager.thumbSizeIndex = 0;
    changed.photoManager.reordering = false;
    changed.photoManager.dropping = true;
    changed.photoManager.bringForward = true;
    changed.cropBoard.autoClose = false;
    changed.cropBoard.wheelAction = core::CropWheelAction::ScrollVertical;
    changed.cropBoard.grid = core::CropGrid::GoldenRatio;
    REQUIRE(reports.applied.size() == 1);
    const core::Settings& given = reports.applied.front();
    CHECK(given.autoStart == changed.autoStart);
    CHECK(given.language == changed.language);
    CHECK(given.systemAccentColor);
    CHECK(!given.naturalShuffling && !given.adaptToResolution && !given.bringForward);
    CHECK(!given.confirmDelete);
    CHECK(given.photoManager == changed.photoManager);
    CHECK(given.cropBoard == changed.cropBoard);
    CHECK(given == changed);

    // The other way round: the window shows each of these settings in its row, and gives them
    // back when nothing was touched.
    core::AppOptions options;
    options.settings = changed;
    Reports untouched;
    CHECK(WithOptions(options, untouched, [](const Opened& opened) {
        CHECK(opened.Check(kAutoStart) == BST_INDETERMINATE);
        CHECK(opened.Chosen(kLanguage) == 1);
        for (const int box : kCheckBoxes) {
            const bool on = box == kSystemAccent || box == kDropping || box == kManagerBringForward;
            CHECK_FOR(opened.Check(box) == (on ? BST_CHECKED : BST_UNCHECKED),
                      std::to_wstring(box));
        }
        CHECK(opened.Chosen(kThumbSize) == 0);
        CHECK(opened.Chosen(kWheelAction) == 1);
        CHECK(opened.Chosen(kGrid) == 2);
        opened.Click(IDOK);
    }));
    CHECK(untouched.applied.size() == 1 && untouched.applied.front() == changed);
}

// A portable copy does not start with Windows, whatever its profile says. The check box took
// clicks there all the same, and nothing came of them.
TEST(OptionsWindowHasNoUseForStartingWithWindowsWhereThatCannotBe) {
    core::AppOptions options;
    options.settings.autoStart = core::AutoStartMode::Always;
    Reports reports;
    CHECK(WithOptions(
        options, reports,
        [](const Opened& opened) {
            CHECK(!IsWindowEnabled(opened.Control(kAutoStart)));
            CHECK(opened.Check(kAutoStart) == BST_UNCHECKED);
            for (const int box : kCheckBoxes) {
                CHECK_FOR(IsWindowEnabled(opened.Control(box)), std::to_wstring(box));
            }
            SendMessageW(opened.Control(kAutoClose), BM_SETCHECK, BST_UNCHECKED, 0);
            opened.Click(IDOK);
        },
        false));
    // The setting is still that of the profile, for the day when the photos move back.
    core::Settings expected = options.settings;
    expected.cropBoard.autoClose = false;
    CHECK(reports.applied.size() == 1 && reports.applied.front() == expected);

    CHECK(WithOptions(options, reports, [](const Opened& opened) {
        CHECK(IsWindowEnabled(opened.Control(kAutoStart)));
        CHECK(opened.Check(kAutoStart) == BST_CHECKED);
    }));
}

TEST(OptionsWindowShowsTheAccentSettingThatIsOn) {
    core::AppOptions options;
    options.settings.systemAccentColor = true;
    Reports reports;
    const bool ran = WithOptions(options, reports, [](const Opened& opened) {
        CHECK(opened.Check(kSystemAccent) == BST_CHECKED);
        SendMessageW(opened.Control(kSystemAccent), BM_SETCHECK, BST_UNCHECKED, 0);
        opened.Click(IDOK);
    });
    CHECK(ran);
    CHECK(reports.applied.size() == 1 && !reports.applied.front().systemAccentColor);
}

// The program tells its windows of a new palette as Windows tells of new
// colors, and an open window paints its main button in the color it has now.
TEST(OptionsWindowTakesTheAccentWhenToldOfNewColors) {
    const std::optional<win::AccentColors> colors = win::ReadAccentColors();
    Reports reports;
    const bool ran = WithOptions({}, reports, [&colors](const Opened& opened) {
        const HWND ok = opened.Control(IDOK);
        const auto okFill = [ok] {
            RECT client{};
            GetClientRect(ok, &client);
            Canvas canvas(client.right, client.bottom);
            SendMessageW(ok, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
            return canvas.At(client.right / 6, client.bottom / 2);
        };
        const chrome::Palette usual = chrome::CurrentPalette();
        if (usual.highContrast) {
            return;  // the system draws the buttons
        }
        CHECK(okFill() == usual.control);

        chrome::UseSystemAccent(true);
        CHECK(okFill() == usual.control);  // until the window is told
        SendMessageW(opened.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        PaintPending();
        if (colors) {
            CHECK(okFill() == colors->darker);
        }

        chrome::UseSystemAccent(false);
        SendMessageW(opened.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        PaintPending();
        CHECK(okFill() == usual.control);
    });
    chrome::UseSystemAccent(false);
    CHECK(ran);
}

TEST(OptionsWindowLaysItsRowsOnCards) {
    Reports reports;
    const bool ran = WithOptions({}, reports, [](const Opened& opened) {
        const chrome::Palette palette = chrome::CurrentPalette();
        // Tab goes down the sections: the chevron of each, then its rows.
        std::vector<int> order;
        const HWND first = GetNextDlgTabItem(opened.hwnd(), nullptr, FALSE);
        for (HWND at = first; at && order.size() < 40;) {
            order.push_back(GetDlgCtrlID(at));
            at = GetNextDlgTabItem(opened.hwnd(), at, FALSE);
            if (at == first) {
                break;
            }
        }
        // clang-format off: a table, with a section of the options in each row
        const std::vector<int> expected{
            kChevron,     kAutoStart,  kLanguage,          kSystemAccent,        kChevron + 1,
            kNaturalShuffling, kAdaptToResolution, kBringForward, kConfirmDelete, kChevron + 2,
            kThumbSize,   kReordering, kDropping,   kManagerBringForward, kChevron + 3,
            kAutoClose,   kWheelAction, kGrid,      IDOK,                 IDCANCEL};
        // clang-format on
        CHECK(order == expected);

        // The rows take the color of their card, the chevrons beside the
        // titles and the buttons that of the dialog.
        const HWND languageLabel = GetWindow(opened.Control(kLanguage), GW_HWNDPREV);
        for (const HWND control : {opened.Control(kAutoStart), opened.Control(kLanguage),
                                   languageLabel, opened.Control(kWheelAction)}) {
            CHECK(opened.BackgroundOf(control) == palette.card);
        }
        if (!palette.highContrast) {  // there a card is an outline, not a color
            CHECK(opened.BackgroundOf(opened.Control(kChevron)) == palette.base);
            CHECK(opened.BackgroundOf(opened.Control(IDOK)) == palette.base);
        }

        // The boxes of the check boxes and the labels of the lists start at
        // one line, the lists end at another, and so do the chevrons.
        const RECT autoStart = opened.RectOf(kAutoStart);
        const RECT label = opened.RectOf(languageLabel);
        const RECT language = opened.RectOf(kLanguage);
        CHECK(autoStart.left + opened.Px(ui::kCheckBoxPadding) == label.left);
        CHECK(opened.RectOf(kNaturalShuffling).left == autoStart.left);
        CHECK(opened.RectOf(kSystemAccent).left == autoStart.left);
        CHECK(opened.RectOf(kThumbSize).right == language.right);
        CHECK(opened.RectOf(kWheelAction).right == language.right);
        CHECK(opened.RectOf(kGrid).right == language.right);
        CHECK(opened.RectOf(kChevron).right == opened.RectOf(kChevron + 3).right);
        CHECK(label.right <= language.left);
        // A list is as high as the other fields of the dialogs.
        CHECK(language.bottom - language.top == opened.Px(ui::kComboBoxHeight));
        // The rows of one card follow each other at one distance.
        const auto topOf = [&](int id) { return opened.RectOf(id).top; };
        const int step = topOf(kAdaptToResolution) - topOf(kNaturalShuffling);
        CHECK(step > 0);
        CHECK(topOf(kBringForward) - topOf(kAdaptToResolution) == step);
        CHECK(topOf(kConfirmDelete) - topOf(kBringForward) == step);

        if (palette.highContrast) {
            return;
        }
        // On the screen: the card between a label and its list, the dialog
        // beside the card.
        const RECT panel = opened.RectOf(opened.Panel());
        const HDC screen = GetDC(opened.Panel());
        const int y = (language.top + language.bottom) / 2 - panel.top;
        CHECK(GetPixel(screen, language.left - 4 - panel.left, y) == palette.card);
        CHECK(GetPixel(screen, 3, y) == palette.base);
        ReleaseDC(opened.Panel(), screen);
    });
    CHECK(ran);
}

TEST(OptionsWindowListsCarryTheFocusRing) {
    Reports reports;
    const bool ran = WithOptions({}, reports, [](const Opened& opened) {
        const chrome::Palette palette = chrome::CurrentPalette();
        const HWND list = opened.Control(kThumbSize);
        // The program draws the list, so that its field has no dotted rectangle.
        CHECK((GetWindowLongPtrW(list, GWL_STYLE) & CBS_OWNERDRAWFIXED) != 0);
        if (palette.highContrast) {
            return;  // the system marks the focus there
        }
        RECT client{};
        GetClientRect(list, &client);
        Canvas canvas(client.right, client.bottom);
        const auto ringed = [&] {
            SendMessageW(list, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
            return canvas.At(client.right / 2, 0) == palette.text &&
                   canvas.At(0, client.bottom / 2) == palette.text;
        };
        // The chosen value is written in the field.
        const auto written = [&] {
            for (int x = 4; x < client.right / 2; ++x) {
                for (int y = 4; y < client.bottom - 4; ++y) {
                    if (test::Apart(canvas.At(x, y), RGB(255, 255, 255)) > 120) {
                        return true;
                    }
                }
            }
            return false;
        };
        CHECK(!ringed());
        CHECK(written());
        SendMessageW(opened.hwnd(), WM_UPDATEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS), 0);
        SetFocus(list);
        CHECK(GetFocus() == list);
        CHECK(ringed());
        CHECK(test::StalePixels(list) == 0);
        SetFocus(opened.Control(IDOK));
        CHECK(!ringed());
    });
    CHECK(ran);
}

TEST(OptionsWindowCollapsesASectionToItsTitle) {
    // With these sections collapsed, the rest fits on the screen at 200% too.
    // A window that does not fit gets lower by less than the section.
    core::AppOptions low;
    low.optionsCollapsed.program = true;
    low.optionsCollapsed.cropBoard = true;
    Reports reports;
    const bool ran = WithOptions(low, reports, [](const Opened& opened) {
        CHECK(!opened.Scrolls());
        const int whole = opened.ClientHeight();
        const int managerTop = opened.RectOf(kThumbSize).top;
        for (const int id : kRowsOfPhotos) {
            CHECK(IsWindowVisible(opened.Control(id)));
        }

        opened.Click(kChevron + kPhotos);
        CHECK(opened.reports.collapsed.size() == 1);
        CHECK(opened.reports.collapsed.back() == std::make_pair(ui::OptionsSection::Photos, true));
        for (const int id : kRowsOfPhotos) {
            CHECK(!IsWindowVisible(opened.Control(id)));
        }
        // The sections below move up, and the window gets as much lower.
        const int moved = managerTop - opened.RectOf(kThumbSize).top;
        CHECK(moved > 0);
        CHECK(whole - opened.ClientHeight() == moved);
        CHECK(IsWindowVisible(opened.Control(kThumbSize)));

        opened.Click(kChevron + kPhotos);
        CHECK(opened.reports.collapsed.back() == std::make_pair(ui::OptionsSection::Photos, false));
        CHECK(opened.ClientHeight() == whole);
        CHECK(opened.RectOf(kThumbSize).top == managerTop);
        CHECK(IsWindowVisible(opened.Control(kConfirmDelete)));
    });
    CHECK(ran);

    // A section that was left collapsed opens that way.
    core::AppOptions options;
    options.optionsCollapsed.photos = true;
    Reports collapsed;
    CHECK(WithOptions(options, collapsed, [](const Opened& opened) {
        CHECK(!IsWindowVisible(opened.Control(kNaturalShuffling)));
        CHECK(IsWindowVisible(opened.Control(kAutoStart)));
    }));
    CHECK(collapsed.collapsed.empty());
}

TEST(OptionsWindowChevronCountsEveryQuickClick) {
    Reports reports;
    const bool ran = WithOptions({}, reports, [](const Opened& opened) {
        const HWND chevron = opened.Control(kChevron + kPhotos);
        const LPARAM middle = MiddleOf(chevron);
        // The system makes the second of two quick clicks a double click. A
        // push button that reports its focus answered it with a notice of the
        // double click and no press, and so every other click went unheard.
        for (const UINT press : {WM_LBUTTONDOWN, WM_LBUTTONDBLCLK, WM_LBUTTONDOWN}) {
            SendMessageW(chevron, press, MK_LBUTTON, middle);
            CHECK((SendMessageW(chevron, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0);
            SendMessageW(chevron, WM_LBUTTONUP, 0, middle);
            PaintPending();
        }
        CHECK(opened.reports.collapsed.size() == 3);
        CHECK(!IsWindowVisible(opened.Control(kNaturalShuffling)));
    });
    CHECK(ran);
}

TEST(OptionsWindowChevronChangesWithoutFading) {
    const chrome::Palette palette = chrome::CurrentPalette();

    // The chevron of a section that opens collapsed.
    std::vector<DWORD> pointingDown;
    core::AppOptions options;
    options.optionsCollapsed.photos = true;
    Reports collapsed;
    CHECK(WithOptions(options, collapsed, [&](const Opened& opened) {
        SendMessageW(opened.hwnd(), WM_UPDATEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
        PaintPending();
        pointingDown = PictureOf(opened.Control(kChevron + kPhotos));
    }));

    Reports reports;
    const bool ran = WithOptions({}, reports, [&](const Opened& opened) {
        SendMessageW(opened.hwnd(), WM_UPDATEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
        const HWND chevron = opened.Control(kChevron + kPhotos);
        const LPARAM middle = MiddleOf(chevron);
        RECT client{};
        GetClientRect(chevron, &client);
        // A pixel of a picture, which holds them as 0x00RRGGBB.
        const auto at = [&client](const std::vector<DWORD>& picture, int x, int y) {
            const DWORD pixel = picture[static_cast<size_t>(y) * client.right + x];
            return RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF);
        };

        // The system fades a themed button from one state to the next, also
        // when the program draws it, and a click faded the chevron pointing
        // one way into the one pointing the other way: halfway, a cross. The
        // chevron has no theme, and the program draws all of it.
        CHECK(GetWindowTheme(chevron) == nullptr);
        PaintPending();
        const std::vector<DWORD> resting = PictureOf(chevron);
        CHECK(resting != pointingDown);
        if (!palette.highContrast) {
            CHECK(at(resting, 0, 0) == palette.base);
            CHECK(at(resting, client.right - 1, client.bottom - 1) == palette.base);
        }

        // Each state shows at once and stays as it is while no message runs.
        // The messages are not let run here: the pointer is not really there,
        // and the system would report it gone.
        const auto steady = [chevron] {
            UpdateWindow(chevron);
            const std::vector<DWORD> now = PictureOf(chevron);
            Sleep(150);
            return PictureOf(chevron) == now && test::StalePixels(chevron) == 0;
        };
        SendMessageW(chevron, WM_MOUSEMOVE, 0, middle);
        const bool steadyUnderPointer = steady();
        CHECK(steadyUnderPointer);
        const std::vector<DWORD> hot = PictureOf(chevron);
        CHECK(hot != resting);
        if (!palette.highContrast) {
            CHECK(at(hot, client.right / 2, 3) != palette.base);  // the face under the pointer
        }
        SendMessageW(chevron, WM_LBUTTONDOWN, MK_LBUTTON, middle);
        const bool steadyPressed = steady();
        CHECK(steadyPressed);
        CHECK(PictureOf(chevron) != hot);
        SendMessageW(chevron, WM_LBUTTONUP, 0, middle);
        const bool steadyReleased = steady();
        CHECK(steadyReleased);
        CHECK(opened.reports.collapsed.size() == 1);

        // Without the pointer, the chevron points down as in a section that
        // opens collapsed, and the second click turns it back.
        PaintPending();
        CHECK(PictureOf(chevron) == pointingDown);
        CHECK(test::StalePixels(chevron) == 0);
        SendMessageW(chevron, WM_LBUTTONDOWN, MK_LBUTTON, middle);
        SendMessageW(chevron, WM_LBUTTONUP, 0, middle);
        PaintPending();
        CHECK(opened.reports.collapsed.size() == 2);
        CHECK(PictureOf(chevron) == resting);
        CHECK(test::StalePixels(chevron) == 0);

        // Coming from the keyboard, it carries the ring of the other controls
        // and nothing more, and Enter still opens and closes the section.
        SendMessageW(opened.hwnd(), WM_UPDATEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS), 0);
        SetFocus(opened.Control(IDOK));
        SetFocus(chevron);
        UpdateWindow(chevron);
        CHECK(test::StalePixels(chevron) == 0);
        const std::vector<DWORD> focused = PictureOf(chevron);
        CHECK(at(focused, client.right / 2, 0) == palette.text);
        CHECK(at(focused, 0, client.bottom / 2) == palette.text);
        opened.Click(IDOK);  // what the dialog manager sends for Enter
        CHECK(!opened.window.closed());
        CHECK(opened.reports.collapsed.size() == 3);
        CHECK(opened.reports.applied.empty());
    });
    CHECK(ran);
}

TEST(OptionsWindowScrollsWhenItIsTooLow) {
    // With these sections collapsed, the window fits on the screen at 200%
    // too, so it scrolls only once it is made lower.
    core::AppOptions low;
    low.optionsCollapsed.photos = true;
    low.optionsCollapsed.photoManager = true;
    Reports reports;
    const bool ran = WithOptions(low, reports, [](const Opened& opened) {
        CHECK(!opened.Scrolls());
        const int listRight = opened.RectOf(kLanguage).right;
        const int whole = opened.ClientHeight();

        opened.Shorten(3, 5);
        CHECK(opened.ClientHeight() < whole);
        CHECK(opened.Scrolls());
        CHECK(opened.ScrollPosition() == 0);
        // The cards make room for the scroll bar instead of going under it.
        RECT panelClient{};
        GetClientRect(opened.Panel(), &panelClient);
        const RECT panel = opened.RectOf(opened.Panel());
        CHECK(opened.RectOf(kLanguage).right < listRight);
        CHECK(opened.RectOf(kLanguage).right < panel.left + panelClient.right);

        // The keyboard brings a row out of view into it.
        const HWND last = opened.Control(kGrid);
        CHECK(opened.RectOf(last).top >= panel.bottom);
        SetFocus(last);
        CHECK(opened.ScrollPosition() > 0);
        CHECK(opened.RectOf(last).top + opened.Px(ui::kComboBoxHeight) <= panel.bottom);
        // The first row comes with the title of its section and the margin above.
        SetFocus(opened.Control(kAutoStart));
        CHECK(opened.RectOf(kAutoStart).top >= panel.top);
        CHECK(opened.ScrollPosition() == 0);
        // A chevron out of view is brought in like a row.
        const HWND lastChevron = opened.Control(kChevron + 3);
        CHECK(opened.RectOf(lastChevron).top >= panel.bottom);
        SetFocus(lastChevron);
        CHECK(opened.ScrollPosition() > 0);
        CHECK(opened.RectOf(lastChevron).bottom <= panel.bottom);
        SetFocus(opened.Control(kChevron));
        CHECK(opened.ScrollPosition() == 0);

        // So does the wheel, also when the pointer is over the buttons.
        SendMessageW(opened.hwnd(), WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA), 0);
        const int scrolled = opened.ScrollPosition();
        CHECK(scrolled > 0);
        SendMessageW(opened.hwnd(), WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA * 20), 0);
        CHECK(opened.ScrollPosition() == 0);
        // Over a list without the focus, the wheel scrolls past it and leaves
        // its choice alone.
        const LRESULT language = opened.Chosen(kLanguage);
        CHECK(GetFocus() != opened.Control(kLanguage));
        SendMessageW(opened.Control(kLanguage), WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA), 0);
        CHECK(opened.ScrollPosition() == scrolled);
        CHECK(opened.Chosen(kLanguage) == language);
        SendMessageW(opened.Control(kLanguage), WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
        CHECK(opened.ScrollPosition() == 0);

        // The window does not get higher than its sections need.
        RECT bounds{};
        GetWindowRect(opened.hwnd(), &bounds);
        SetWindowPos(opened.hwnd(), nullptr, 0, 0, bounds.right - bounds.left, 5000,
                     SWP_NOMOVE | SWP_NOZORDER);
        CHECK(opened.ClientHeight() == whole);
        CHECK(!opened.Scrolls());
        CHECK(opened.RectOf(kLanguage).right == listRight);
    });
    CHECK(ran);
}

TEST(OptionsWindowIsAsWideAsItsLongestSectionTitle) {
    int usual = 0;
    Reports reports;
    const bool ran = WithOptions({}, reports, [&](const Opened& opened) {
        RECT client{};
        GetClientRect(opened.hwnd(), &client);
        usual = client.right;
    });
    CHECK(ran);

    // The titles are painted, not controls, so they are measured here: in the
    // font of a section title, which is larger than that of the rows.
    const std::wstring title =
        L"The name of a section that is longer than any of the rows below it";
    const core::IniDocument language =
        core::IniDocument::Parse(L"[Strings]\nOptionsWnd.SectionPhotos.Caption=" + title + L"\n");
    ui::strings::SetLanguage(&language);
    const bool ranLong = WithOptions({}, reports, [&](const Opened& opened) {
        RECT client{};
        GetClientRect(opened.hwnd(), &client);
        const RECT chevron = opened.RectOf(kChevron + kPhotos);
        const int rowFont = test::text_room::WidthOfText(opened.Control(kAutoStart), title, false);
        CHECK(client.right > usual);
        // A title in the larger font is wider than in that of the rows, and
        // it ends before its chevron.
        CHECK_FOR(chevron.left > rowFont, std::to_wstring(chevron.left) +
                                              L" for a title of more than " +
                                              std::to_wstring(rowFont));
        CHECK(chevron.right <= client.right);
    });
    CHECK(ranLong);
    ui::strings::SetLanguage(nullptr);
}

// A translation decides which list has the longest line. The lists of words
// are as wide as the widest of them needs, so that they begin at one line as
// they end at one, in every language.
TEST(OptionsWindowListsOfWordsAreAsWideAsEachOther) {
    constexpr int kTextInset = 4;  // of a line in its list, in logical pixels
    for (const test::TestLanguage& language : test::LanguagesToFit()) {
        ui::strings::SetLanguage(&language.texts);
        Reports reports;
        const bool ran = WithOptions({}, reports, [&](const Opened& opened) {
            const int left = opened.RectOf(kLanguage).left;
            int widestLine = 0;
            for (const int id : {kLanguage, kWheelAction, kGrid}) {
                const HWND list = opened.Control(id);
                CHECK_FOR(opened.RectOf(id).left == left,
                          language.name + L", list " + std::to_wstring(id));
                // Every line has room in the field, beside the arrow.
                COMBOBOXINFO parts{sizeof(parts)};
                CHECK(GetComboBoxInfo(list, &parts));
                const int room = parts.rcItem.right - parts.rcItem.left - opened.Px(kTextInset);
                const int lines = static_cast<int>(SendMessageW(list, CB_GETCOUNT, 0, 0));
                CHECK(lines > 1);
                for (int line = 0; line < lines; ++line) {
                    std::wstring text(
                        static_cast<size_t>(SendMessageW(list, CB_GETLBTEXTLEN, line, 0)), L'\0');
                    SendMessageW(list, CB_GETLBTEXT, line, reinterpret_cast<LPARAM>(text.data()));
                    const int width = test::text_room::WidthOfText(list, text, false);
                    CHECK_FOR(width <= room, language.name + L": \"" + text + L"\" needs " +
                                                 std::to_wstring(width) + L" pixels and has " +
                                                 std::to_wstring(room));
                    widestLine = std::max(widestLine, width);
                }
            }
            // The lists are not wider than the longest line of them all needs:
            // its text, and the arrow with the margins, 34 logical pixels.
            const RECT languages = opened.RectOf(kLanguage);
            CHECK_FOR(languages.right - languages.left <= widestLine + opened.Px(34 + 2),
                      language.name);
            // The sizes of the thumbnails are numbers, in every language. Their
            // list stays as narrow as they are.
            CHECK_FOR(opened.RectOf(kThumbSize).left > left, language.name);
        });
        CHECK(ran);
        ui::strings::SetLanguage(nullptr);
    }
}

TEST(OptionsWindowHasRoomForItsTextsInEveryLanguage) {
    // The window closes when it has changed the language, so it only ever
    // opens in one.
    for (const test::TestLanguage& language : test::LanguagesToFit()) {
        ui::strings::SetLanguage(&language.texts);
        Reports reports;
        const bool ran = WithOptions({}, reports, [&](const Opened& opened) {
            test::CheckTextRoom(opened.hwnd(), L"the options in " + language.name);
        });
        CHECK(ran);
        ui::strings::SetLanguage(nullptr);
    }
}
