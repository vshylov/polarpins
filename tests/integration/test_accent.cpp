// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <atomic>
#include <optional>
#include <thread>
#include <vector>

#include "core/color.hpp"
#include "dark_palette.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/combo_box.hpp"
#include "ui/toolkit/push_button.hpp"
#include "win/accent_color.hpp"

using namespace polarpins;
using test::Canvas;
namespace chrome = polarpins::ui::chrome;

namespace {

// The palette takes the accent of Windows for as long as the test runs, and
// is as the other tests expect it afterwards.
class AccentInUse {
public:
    AccentInUse() { chrome::UseSystemAccent(true); }
    ~AccentInUse() { chrome::UseSystemAccent(false); }
    AccentInUse(const AccentInUse&) = delete;
    AccentInUse& operator=(const AccentInUse&) = delete;
};

// What Windows keeps of the accent: eight shades of four bytes each, red,
// green and blue first, from the lightest to the darkest, and the accent
// itself fourth.
std::optional<win::AccentColors> AccentFromTheRegistry() {
    BYTE shades[32]{};
    DWORD size = sizeof(shades);
    if (RegGetValueW(
            HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent",
            L"AccentPalette", RRF_RT_REG_BINARY, nullptr, shades, &size) != ERROR_SUCCESS ||
        size != sizeof(shades)) {
        return std::nullopt;
    }
    return win::AccentColors{RGB(shades[12], shades[13], shades[14]),
                             RGB(shades[16], shades[17], shades[18]),
                             RGB(shades[4], shades[5], shades[6])};
}

core::Color ToColor(COLORREF color) {
    return {255, GetRValue(color), GetGValue(color), GetBValue(color)};
}

// A light accent, as yellow is: white text would hardly show on it.
constexpr win::AccentColors kYellow{RGB(255, 185, 0), RGB(222, 160, 0)};
constexpr win::AccentColors kGreen{RGB(16, 124, 16), RGB(16, 100, 16)};

NMCUSTOMDRAW PrePaint(HWND button, const Canvas& canvas) {
    NMCUSTOMDRAW draw{};
    draw.hdr.hwndFrom = button;
    draw.hdr.code = static_cast<UINT>(NM_CUSTOMDRAW);
    draw.dwDrawStage = CDDS_PREPAINT;
    draw.hdc = canvas.dc();
    draw.rc = canvas.rect();
    return draw;
}

// Counts the times Windows, or the program, says that the colors have changed.
std::atomic<int> g_colorChanges{0};

LRESULT CALLBACK CountingProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_SYSCOLORCHANGE) {
        ++g_colorChanges;
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

HWND CreateCountingWindow() {
    static const ATOM atom = [] {
        WNDCLASSW type{};
        type.lpfnWndProc = CountingProc;
        type.hInstance = GetModuleHandleW(nullptr);
        type.lpszClassName = L"PolarPinsTestColorChanges";
        return RegisterClassW(&type);
    }();
    return atom ? CreateWindowExW(WS_EX_TOOLWINDOW, L"PolarPinsTestColorChanges", L"", WS_POPUP, 0,
                                  0, 10, 10, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr)
                : nullptr;
}

void PumpMessages() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

}  // namespace

TEST(WindowsTellsItsAccentColorAndItsDarkerShade) {
    const std::optional<win::AccentColors> colors = win::ReadAccentColors();
    CHECK(colors.has_value());
    if (!colors) {
        return;
    }
    CHECK(core::RelativeLuminance(ToColor(colors->darker)) <
          core::RelativeLuminance(ToColor(colors->accent)));
    // The same colors as Windows keeps for itself.
    if (const std::optional<win::AccentColors> kept = AccentFromTheRegistry()) {
        CHECK(*colors == *kept);
    }
}

TEST(PaletteTakesTheAccentWhereTheProgramHasItsBlue) {
    chrome::Palette usual = chrome::CurrentPalette();
    usual.highContrast = false;
    const chrome::Palette blue =
        chrome::WithSystemAccent(usual, {RGB(0, 120, 212), RGB(0, 103, 192)});
    CHECK(blue.accent == RGB(0, 120, 212));
    CHECK(blue.control == RGB(0, 103, 192));
    CHECK(blue.onAccent == RGB(255, 255, 255));
    CHECK(blue.onControl == RGB(255, 255, 255));
    // The neutral colors stay.
    CHECK(blue.base == usual.base);
    CHECK(blue.text == usual.text);
    CHECK(blue.hover == usual.hover);
    CHECK(blue.pressed == usual.pressed);
    CHECK(blue.track == usual.track);
    CHECK(blue.card == usual.card);
    CHECK(blue.cardEdge == usual.cardEdge);

    // Text on a light accent is dark.
    const chrome::Palette yellow = chrome::WithSystemAccent(usual, kYellow);
    CHECK(yellow.control == kYellow.darker);
    CHECK(yellow.onAccent == RGB(0, 0, 0));
    CHECK(yellow.onControl == RGB(0, 0, 0));

    // A contrast theme keeps its own colors.
    chrome::Palette contrast = usual;
    contrast.highContrast = true;
    contrast.control = RGB(26, 235, 255);
    contrast.accent = RGB(26, 235, 255);
    const chrome::Palette kept = chrome::WithSystemAccent(contrast, kGreen);
    CHECK(kept.control == contrast.control);
    CHECK(kept.accent == contrast.accent);
    CHECK(kept.onControl == contrast.onControl);
}

// The numbers are the dark look of the windows: the bars of a dark title bar of Windows 11,
// its gray of a menu for a sheet, and its blue of a checked box. Whoever changes one changes
// that look.
TEST(DarkPaletteHasTheTonesOfADarkWindowOfWindows) {
    if (chrome::CurrentPalette().highContrast) {
        return;  // a contrast theme keeps its own colors
    }
    CHECK(!chrome::UsesDarkPalette());  // off until it is asked for
    CHECK(!chrome::CurrentPalette().dark);
    {
        const test::DarkPalette dark;
        CHECK(chrome::UsesDarkPalette());
        const chrome::Palette palette = chrome::CurrentPalette();
        CHECK(palette.dark && !palette.highContrast);
        CHECK(palette.ink == RGB(255, 255, 255));
        CHECK(palette.paper == RGB(0, 0, 0));
        CHECK(palette.base == RGB(32, 32, 32));
        CHECK(palette.divider == RGB(51, 51, 51));
        CHECK(palette.text == RGB(255, 255, 255));
        CHECK(palette.mutedText == RGB(176, 176, 176));
        CHECK(palette.hover == RGB(49, 49, 49));
        CHECK(palette.pressed == RGB(65, 65, 65));
        CHECK(palette.track == RGB(128, 128, 128));
        CHECK(palette.control == RGB(96, 205, 255));
        CHECK(palette.onControl == RGB(0, 0, 0));
        CHECK(palette.card == RGB(43, 43, 43));
        CHECK(palette.cardEdge == RGB(60, 60, 60));
        CHECK(palette.thumb == RGB(69, 69, 69));
        CHECK(palette.field == RGB(25, 25, 25));
        CHECK(palette.fieldText == palette.text);
        CHECK(chrome::DisabledText(palette) == RGB(112, 112, 112));
        // Where Windows keeps a light color in its dark mode, the palette has its own.
        CHECK(chrome::GrayText(palette) == chrome::DisabledText(palette));
        CHECK(chrome::OpenListColor(palette) == palette.card);
        // A handle lies on a picture, on a white disc as ever.
        CHECK(palette.handle == RGB(0, 95, 184));
        // The selection is that of Windows in both palettes.
        CHECK(palette.accent == GetSysColor(COLOR_HIGHLIGHT));
    }
    const chrome::Palette light = chrome::CurrentPalette();
    CHECK(!light.dark && light.base == RGB(243, 243, 243));
    CHECK(chrome::GrayText(light) == GetSysColor(COLOR_GRAYTEXT));
    CHECK(chrome::OpenListColor(light) == light.field);
}

// Text at 4.5 to 1 at least, as a text of its size has to be to be read with ease, and a
// text that says less at 3 to 1.
TEST(DarkPaletteKeepsItsTextsReadable) {
    const test::DarkPalette dark;
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    const auto contrast = [](COLORREF first, COLORREF second) {
        return core::ContrastRatio(ToColor(first), ToColor(second));
    };
    for (const COLORREF ground : {palette.base, palette.card, palette.field, palette.hover,
                                  palette.pressed, chrome::OpenListColor(palette)}) {
        CHECK(contrast(palette.text, ground) >= 7);
        CHECK(contrast(palette.mutedText, ground) >= 4.5);
    }
    CHECK(contrast(palette.onControl, palette.control) >= 4.5);
    CHECK(contrast(palette.onAccent, palette.accent) >= 3);
    CHECK(contrast(palette.fieldText, palette.field) >= 7);
    CHECK(contrast(chrome::DisabledText(palette), palette.base) >= 3);
    // A control stands out from a sheet, and a sheet from the bars.
    CHECK(contrast(palette.control, palette.card) >= 4.5);
    CHECK(palette.card != palette.base && palette.field != palette.base);
}

TEST(DarkPaletteTakesTheLighterShadeOfTheAccentForItsControls) {
    const test::DarkPalette dark;
    chrome::Palette usual = chrome::CurrentPalette();
    usual.highContrast = false;
    usual.dark = true;
    const win::AccentColors blue{RGB(0, 120, 212), RGB(0, 103, 192), RGB(76, 194, 255)};
    const chrome::Palette accented = chrome::WithSystemAccent(usual, blue);
    CHECK(accented.accent == blue.accent);
    CHECK(accented.control == blue.lighter);
    CHECK(accented.onControl == RGB(0, 0, 0));
    CHECK(accented.handle == blue.darker);
    CHECK(accented.base == usual.base && accented.card == usual.card);
    // Without the dark palette, the darker one as before.
    usual.dark = false;
    CHECK(chrome::WithSystemAccent(usual, blue).control == blue.darker);
    CHECK(chrome::WithSystemAccent(usual, blue).handle == blue.darker);
}

TEST(PaletteTakesTheAccentOfWindowsOnlyWhileTheSettingIsOn) {
    CHECK(!chrome::UsesSystemAccent());  // the setting starts off
    const chrome::Palette usual = chrome::CurrentPalette();
    if (!usual.highContrast) {
        CHECK(usual.control == RGB(0, 95, 184));
        CHECK(usual.accent == GetSysColor(COLOR_HIGHLIGHT));
        CHECK(usual.onAccent == GetSysColor(COLOR_HIGHLIGHTTEXT));
    }
    CHECK(!chrome::RefreshSystemAccent());  // nothing to read while off

    const std::optional<win::AccentColors> colors = win::ReadAccentColors();
    {
        const AccentInUse inUse;
        CHECK(chrome::UsesSystemAccent());
        const chrome::Palette accented = chrome::CurrentPalette();
        if (colors && !usual.highContrast) {
            CHECK(accented.accent == colors->accent);
            CHECK(accented.control == colors->darker);
            CHECK(accented.base == usual.base);
        } else {
            CHECK(accented.control == usual.control);
        }
        // Read again with nothing changed in Windows, the palette stays.
        CHECK(!chrome::RefreshSystemAccent());
        CHECK(chrome::CurrentPalette().control == accented.control);
    }
    CHECK(!chrome::UsesSystemAccent());
    CHECK(chrome::CurrentPalette().control == usual.control);
    CHECK(chrome::CurrentPalette().accent == usual.accent);
}

TEST(PaletteChangeReachesTheWindowsOfEveryThread) {
    g_colorChanges = 0;
    const HWND here = CreateCountingWindow();
    CHECK(here != nullptr);

    // A window on a thread of its own, as the help has.
    const DWORD mainThread = GetCurrentThreadId();
    std::atomic<DWORD> otherThread{0};
    std::atomic<bool> created{false};
    std::thread other([&] {
        const HWND there = CreateCountingWindow();
        created = there != nullptr;
        otherThread = GetCurrentThreadId();
        otherThread.notify_all();
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            DispatchMessageW(&message);
        }
        DestroyWindow(there);
    });
    otherThread.wait(0);
    CHECK(created);
    CHECK(otherThread != mainThread);

    chrome::NotifyPaletteChanged();
    PumpMessages();
    for (int waited = 0; waited < 200 && g_colorChanges < 2; ++waited) {
        Sleep(5);
    }
    CHECK(g_colorChanges == 2);

    PostThreadMessageW(otherThread, WM_QUIT, 0, 0);
    other.join();
    DestroyWindow(here);
}

TEST(ControlsPutDarkInkOnALightAccent) {
    chrome::Palette usual = chrome::CurrentPalette();
    usual.highContrast = false;
    const chrome::Palette yellow = chrome::WithSystemAccent(usual, kYellow);

    // The main button: filled with the darker shade, its caption in black.
    const HWND button = CreateWindowExW(0, WC_BUTTONW, L"OK", WS_POPUP | BS_DEFPUSHBUTTON, 0, 0, 90,
                                        30, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    CHECK(button != nullptr);
    Canvas face(90, 30);
    CHECK(ui::DrawPushButton(PrePaint(button, face), yellow, true) == CDRF_SKIPDEFAULT);
    CHECK(face.At(8, 15) == kYellow.darker);
    int darkest = 255 * 3;
    int lightest = 0;
    for (int x = 30; x < 60; ++x) {
        for (int y = 8; y < 22; ++y) {
            const COLORREF pixel = face.At(x, y);
            const int sum = GetRValue(pixel) + GetGValue(pixel) + GetBValue(pixel);
            darkest = std::min(darkest, sum);
            lightest = std::max(lightest, sum);
        }
    }
    CHECK(darkest < 120);  // the caption is there, and dark
    const int fill =
        GetRValue(kYellow.darker) + GetGValue(kYellow.darker) + GetBValue(kYellow.darker);
    CHECK(lightest <= fill + 3);  // with nothing lighter than the fill, as white text would be
    DestroyWindow(button);

    // A checked box: the same fill, and a dark check mark on it.
    Canvas box(16, 16);
    const RECT all = box.rect();
    const HBRUSH back = CreateSolidBrush(yellow.base);
    FillRect(box.dc(), &all, back);
    DeleteObject(back);
    const ui::CheckBoxStatus checked{ui::CheckMark::Check, false, false, false};
    ui::PaintCheckBoxMark(box.dc(), all, checked, yellow.base, yellow, 96);
    CHECK(box.At(3, 3) == kYellow.darker);
    bool darkMark = false;
    for (int x = 3; x < 13 && !darkMark; ++x) {
        for (int y = 3; y < 13 && !darkMark; ++y) {
            const COLORREF pixel = box.At(x, y);
            darkMark = GetRValue(pixel) + GetGValue(pixel) + GetBValue(pixel) < 120;
        }
    }
    CHECK(darkMark);
}

TEST(OpenListMarksTheChosenItemWithTheAccent) {
    const HWND parent = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 200, 200,
                                        nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    const HWND list = CreateWindowExW(
        0, WC_COMBOBOXW, L"", WS_CHILD | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0,
        0, 150, 200, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    CHECK(list != nullptr);
    SendMessageW(list, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Rule of thirds"));

    // An item of the open list, chosen, and the color of its background.
    const auto chosenColor = [list] {
        Canvas canvas(150, 20);
        DRAWITEMSTRUCT item{};
        item.CtlType = ODT_COMBOBOX;
        item.itemID = 0;
        item.itemAction = ODA_DRAWENTIRE;
        item.itemState = ODS_SELECTED;
        item.hwndItem = list;
        item.hDC = canvas.dc();
        item.rcItem = canvas.rect();
        ui::DrawComboBoxItem(item, nullptr, 4);
        return canvas.At(1, 1);
    };
    const chrome::Palette usual = chrome::CurrentPalette();
    CHECK(chosenColor() == usual.accent);
    if (!usual.highContrast) {
        CHECK(chosenColor() == GetSysColor(COLOR_HIGHLIGHT));
    }
    const std::optional<win::AccentColors> colors = win::ReadAccentColors();
    {
        const AccentInUse inUse;
        const chrome::Palette accented = chrome::CurrentPalette();
        CHECK(chosenColor() == accented.accent);
        if (colors && !usual.highContrast) {
            CHECK(chosenColor() == colors->accent);
        }
    }
    DestroyWindow(parent);
}
