// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

#include "core/font_families.hpp"
#include "core/ini_document.hpp"
#include "core/photo_style.hpp"
#include "core/recent_colors.hpp"
#include "dark_palette.hpp"
#include "draw_text_calls.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "text_room.hpp"
#include "ui/properties_window.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/font_faces.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;
using test::StalePixels;
namespace chrome = polarpins::ui::chrome;

namespace {

// The identifiers of the window's controls, in the order of its own list.
enum : int {
    kText = 100,
    kAlignLeft,
    kAlignCenter,
    kAlignRight,
    kFontSize,
    kTextColor,
    kFont,
    kBold,
    kItalic,
    kUnderline,
    kFrameSize,
    kFrameColor,
    kShadowSize,
    kShadowColor,
    kDefaults,
    kWeight,
};

// Stands in for the program: keeps the styles that the window edits.
class Photos final : public ui::PropertiesDelegate {
public:
    std::map<core::PhotoId, core::PhotoStyle> styles;
    int committed = 0;

    std::optional<core::PhotoStyle> StyleOf(core::PhotoId id) const override {
        const auto found = styles.find(id);
        return found == styles.end() ? std::nullopt : std::optional(found->second);
    }
    void ApplyStyle(core::PhotoId id, const core::PhotoStyle& style) override {
        styles[id] = style;
    }
    void OnStylesChanged(const ui::PropertiesWindow&) override {}
    void OnStylesCommitted() override { ++committed; }
    void OnEditorActivationChanged() override {}
    void OnEditorClosed() override {}
    core::PhotoStyle DefaultStyle() const override { return defaults; }
    std::vector<core::Color> RecentColors() const override { return recent; }
    void OnColorChosen(core::Color color) override { core::RememberColor(recent, color); }

    core::PhotoStyle defaults;  // what the Defaults button gives
    std::vector<core::Color> recent;
};

// Holds or lets go the keys that change what other keys do, as far as this
// thread knows. The keyboard itself is not touched.
void SetModifierKeys(bool held) {
    BYTE keys[256]{};
    GetKeyboardState(keys);
    for (const int key : {VK_SHIFT, VK_LSHIFT, VK_RSHIFT, VK_CONTROL, VK_LCONTROL, VK_RCONTROL,
                          VK_MENU, VK_LMENU, VK_RMENU, VK_LWIN, VK_RWIN}) {
        // The high bit is down, the low one is the toggle of Caps Lock and the like.
        keys[key] = static_cast<BYTE>(held ? keys[key] | 0x80 : keys[key] & 0x7F);
    }
    SetKeyboardState(keys);
}

// A properties window on a desktop of its own, where it can be shown.
struct Opened {
    Photos& photos;
    ui::PropertiesWindow& window;

    HWND Control(int id) const { return GetDlgItem(window.hwnd(), id); }
    void Click(int id) const {
        SendMessageW(window.hwnd(), WM_COMMAND, MAKEWPARAM(id, BN_CLICKED),
                     reinterpret_cast<LPARAM>(Control(id)));
    }
    bool IsChecked(int id) const {
        return SendMessageW(Control(id), BM_GETCHECK, 0, 0) == BST_CHECKED;
    }
    // A key, the way the message loop of the program hands it on, with no
    // other key held. The dialog manager reads Shift from the key state of
    // this thread, which can change by itself: while somebody worked at the
    // computer, Tab now and then went backwards, as with Shift held.
    void Key(WPARAM key) const {
        SetModifierKeys(false);
        for (const UINT kind : {WM_KEYDOWN, WM_KEYUP}) {
            MSG message{};
            message.hwnd = GetFocus();
            message.message = kind;
            message.wParam = key;
            if (!ui::DialogWindow::RouteMessage(message)) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }
    }
    std::vector<std::wstring> LinesOf(int listId) const {
        const HWND list = Control(listId);
        std::vector<std::wstring> lines;
        const LRESULT count = SendMessageW(list, CB_GETCOUNT, 0, 0);
        for (LRESULT line = 0; line < count; ++line) {
            wchar_t text[64]{};
            SendMessageW(list, CB_GETLBTEXT, static_cast<WPARAM>(line),
                         reinterpret_cast<LPARAM>(text));
            lines.emplace_back(text);
        }
        return lines;
    }
    std::wstring ChosenLine(int listId) const {
        const LRESULT line = SendMessageW(Control(listId), CB_GETCURSEL, 0, 0);
        return line == CB_ERR ? L"" : LinesOf(listId)[static_cast<size_t>(line)];
    }
    // Chooses a line of the list of fonts as a click on it does.
    void ChooseFont(const wchar_t* name) const {
        const HWND list = Control(kFont);
        const LRESULT line = SendMessageW(list, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
                                          reinterpret_cast<LPARAM>(name));
        CHECK_FOR(line != CB_ERR, name);
        SendMessageW(list, CB_SETCURSEL, static_cast<WPARAM>(line), 0);
        SendMessageW(window.hwnd(), WM_COMMAND, MAKEWPARAM(kFont, CBN_SELCHANGE),
                     reinterpret_cast<LPARAM>(list));
    }
    bool WeightsOpen() const {
        return SendMessageW(Control(kWeight), CB_GETDROPPEDSTATE, 0, 0) != 0;
    }
    // The window of the open list of weights.
    HWND WeightList() const {
        COMBOBOXINFO parts{sizeof(parts)};
        GetComboBoxInfo(Control(kWeight), &parts);
        return parts.hwndList;
    }
    // The pointer at a line of the open list of weights: a move, or a click.
    void PointAtWeight(size_t line, bool click) const {
        const HWND list = WeightList();
        RECT place{};
        SendMessageW(list, LB_GETITEMRECT, line, reinterpret_cast<LPARAM>(&place));
        const LPARAM at =
            MAKELPARAM((place.left + place.right) / 2, (place.top + place.bottom) / 2);
        SendMessageW(list, WM_MOUSEMOVE, 0, at);
        if (click) {
            SendMessageW(list, WM_LBUTTONDOWN, MK_LBUTTON, at);
            SendMessageW(list, WM_LBUTTONUP, 0, at);
        }
    }
    // A press of the mouse on the bold button and its release there.
    void PressBold() const {
        SendMessageW(Control(kBold), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5, 5));
        // Whatever has taken the mouse gets the release, as from the system.
        const HWND holder = GetCapture();
        SendMessageW(holder ? holder : Control(kBold), WM_LBUTTONUP, 0, MAKELPARAM(5, 5));
    }
    RECT RectOf(HWND control) const {
        RECT rect{};
        GetWindowRect(control, &rect);
        MapWindowPoints(nullptr, window.hwnd(), reinterpret_cast<POINT*>(&rect), 2);
        return rect;
    }
    // The value shown beside a slider is the control that follows it.
    std::wstring NumberBeside(int sliderId) const {
        wchar_t text[16]{};
        GetWindowTextW(GetWindow(Control(sliderId), GW_HWNDNEXT), text, 16);
        return text;
    }
    // The background that the dialog gives a control.
    COLORREF BackgroundOf(HWND control, UINT message = WM_CTLCOLORSTATIC) const {
        const HDC dc = GetDC(window.hwnd());
        SendMessageW(window.hwnd(), message, reinterpret_cast<WPARAM>(dc),
                     reinterpret_cast<LPARAM>(control));
        const COLORREF color = GetBkColor(dc);
        ReleaseDC(window.hwnd(), dc);
        return color;
    }
};

// Opens the window for the given photos, the first of them leading, and runs
// the body with it.
bool WithWindow(Photos& photos, const std::function<void(const Opened&)>& body) {
    return OnHiddenDesktop([&] {
        std::vector<core::PhotoId> ids;
        for (const core::PhotoId id : photos.styles | std::views::keys) {
            ids.push_back(id);
        }
        ui::PropertiesWindow window(ids, ids.front(), photos);
        CHECK(window.Open({200, 200, 500, 500}, {0, 0, 1600, 900}));
        PaintPending();
        body({photos, window});
    });
}

Photos OnePhoto() {
    Photos photos;
    photos.styles[1].text = L"Test";
    return photos;
}

// The look of new photos, which the delegate keeps as the style of no photo.
Photos NoPhotoButALook() {
    Photos photos;
    photos.styles[ui::kNoPhoto] = {};
    return photos;
}

// Opens the window on that look and runs the body with it. Beside a photo,
// this window would end beyond the screen of a CI runner, and what lies there
// cannot be read back: it goes to the corner of the screen.
bool WithDefaultStyle(Photos& photos, const std::function<void(const Opened&)>& body) {
    return OnHiddenDesktop([&] {
        ui::PropertiesWindow window({ui::kNoPhoto}, ui::kNoPhoto, photos,
                                    ui::PropertiesSubject::DefaultStyle);
        CHECK(window.Open({200, 200, 500, 500}, {0, 0, 1600, 900}));
        SetWindowPos(window.hwnd(), nullptr, 0, 0, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        PaintPending();
        CHECK(test::IsWhollyOnScreen(window.hwnd()));
        body({photos, window});
    });
}

// The title above the sample, if the window has one.
HWND SampleTitle(HWND window) {
    const std::wstring title = ui::strings::kSampleSection.str();
    return FindWindowExW(window, nullptr, L"Static", title.c_str());
}

// A part of the window that only the sample is drawn in: under its title,
// beside the rows and as high as they are.
RECT SamplePlace(const Opened& opened) {
    const HWND title = SampleTitle(opened.window.hwnd());
    CHECK(title != nullptr);
    return {opened.RectOf(title).left, opened.RectOf(opened.Control(kText)).top,
            opened.RectOf(opened.Control(IDCANCEL)).right,
            opened.RectOf(opened.Control(kShadowSize)).bottom};
}

// What the window shows in the area, row after row.
std::vector<DWORD> Shown(HWND window, const RECT& area) {
    PaintPending();
    CHECK(area.right > area.left && area.bottom > area.top);
    if (area.right <= area.left || area.bottom <= area.top) {
        return {};
    }
    test::Canvas canvas(area.right - area.left, area.bottom - area.top);
    const HDC screen = GetDC(window);
    BitBlt(canvas.dc(), 0, 0, area.right - area.left, area.bottom - area.top, screen, area.left,
           area.top, SRCCOPY);
    ReleaseDC(window, screen);
    return canvas.Pixels();
}

// How many of the pixels have the color, as nearly as the tolerance says.
int CountOf(const std::vector<DWORD>& pixels, core::Color color, int tolerance = 0) {
    int count = 0;
    for (const DWORD pixel : pixels) {
        // The bytes of a bitmap, not of a COLORREF: red is the third one.
        const COLORREF shown = RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF);
        count += test::Apart(shown, RGB(color.r, color.g, color.b)) <= tolerance;
    }
    return count;
}

Photos OnePhotoIn(const wchar_t* font, bool bold = false) {
    Photos photos = OnePhoto();
    photos.styles[1].font.name = font;
    photos.styles[1].font.bold = bold;
    return photos;
}

// The installed fonts, as the window has them.
core::FontCatalog InstalledFonts() {
    return core::FontCatalog(win::ListFontFaces());
}

const core::FontFamily* FamilyNamed(const core::FontCatalog& catalog, const wchar_t* name) {
    for (const core::FontFamily& family : catalog.families()) {
        if (family.name == name) {
            return &family;
        }
    }
    return nullptr;
}

std::optional<size_t> WeightLabeled(const core::FontFamily& family, const wchar_t* label) {
    for (size_t i = 0; i < family.weights.size(); ++i) {
        if (family.weights[i].label == label) {
            return i;
        }
    }
    return std::nullopt;
}

bool Has(const core::PhotoFont& font, const core::FontWeight& weight) {
    return font.name == weight.face && font.bold == weight.bold;
}

// The color of the face of the bold button, and the columns that what is
// drawn on it spans, its edges left out: the letter, and the arrow if any.
struct BoldButtonLook {
    COLORREF face = 0;
    int left = 0;
    int right = 0;
    int width = 0;

    // How far the middle of the drawing stands from that of the button.
    int OffMiddle() const { return std::abs((left + right) / 2 - width / 2); }
};

BoldButtonLook LookOfBold(HWND button) {
    RECT client{};
    GetClientRect(button, &client);
    test::Canvas canvas(client.right, client.bottom);
    SendMessageW(button, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    const int dpi = static_cast<int>(GetDpiForWindow(button));
    const int edge = MulDiv(4, dpi, 96);
    BoldButtonLook look;
    look.face = canvas.At(edge, edge);
    look.left = client.right;
    look.width = client.right;
    for (int x = edge; x < client.right - edge; ++x) {
        for (int y = edge; y < client.bottom - edge; ++y) {
            if (test::Apart(canvas.At(x, y), look.face) > 40) {
                look.left = std::min(look.left, x);
                look.right = std::max(look.right, x);
            }
        }
    }
    return look;
}

HWND FindTooltips() {
    HWND found = nullptr;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND window, LPARAM result) -> BOOL {
            wchar_t className[32]{};
            GetClassNameW(window, className, 32);
            if (wcscmp(className, TOOLTIPS_CLASSW) != 0) {
                return TRUE;
            }
            *reinterpret_cast<HWND*>(result) = window;
            return FALSE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found;
}

std::wstring HintOf(HWND tooltips, HWND owner, HWND control) {
    wchar_t text[128]{};
    TOOLINFOW tool{sizeof(tool)};
    tool.hwnd = owner;
    tool.uId = reinterpret_cast<UINT_PTR>(control);
    tool.lpszText = text;
    SendMessageW(tooltips, TTM_GETTEXTW, std::size(text), reinterpret_cast<LPARAM>(&tool));
    return text;
}

}  // namespace

TEST(PropertiesWindowVisitsItsControlsInTheOrderOfTheRows) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const HWND window = opened.window.hwnd();
        std::vector<int> order;
        const HWND first = GetNextDlgTabItem(window, nullptr, FALSE);
        for (HWND at = first; at && order.size() < 40;) {
            order.push_back(GetDlgCtrlID(at));
            at = GetNextDlgTabItem(window, at, FALSE);
            if (at == first) {
                break;
            }
        }
        const std::vector<int> expected{
            kText,       kFont,        kAlignLeft, kAlignCenter, kAlignRight, kBold,
            kItalic,     kUnderline,   kFontSize,  kTextColor,   kFrameSize,  kFrameColor,
            kShadowSize, kShadowColor, kDefaults,  IDOK,         IDCANCEL};
        CHECK(order == expected);
        // With one photo the caption is ready to be typed.
        CHECK(GetFocus() == opened.Control(kText));
    });
    CHECK(ran);
}

TEST(PropertiesWindowLaysItsRowsOnCards) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const chrome::Palette palette = chrome::CurrentPalette();
        // What lies on a card takes the card's color for its background, and
        // the buttons below keep that of the dialog.
        for (const int id : {kAlignLeft, kBold, kFontSize, kTextColor, kShadowSize, kShadowColor}) {
            CHECK(opened.BackgroundOf(opened.Control(id), WM_CTLCOLORBTN) == palette.card);
        }
        const HWND number = GetWindow(opened.Control(kFrameSize), GW_HWNDNEXT);
        CHECK(opened.BackgroundOf(number) == palette.card);
        if (palette.highContrast) {
            return;  // there a card is an outline, not a color
        }
        CHECK(opened.BackgroundOf(opened.Control(IDOK), WM_CTLCOLORBTN) == palette.base);
        // The first control is the title of the first section, above its card.
        const HWND title = GetWindow(opened.window.hwnd(), GW_CHILD);
        CHECK(opened.BackgroundOf(title) == palette.base);

        // On the screen: the card around a control, and the dialog beside the card.
        const RECT slider = opened.RectOf(opened.Control(kFrameSize));
        const RECT swatch = opened.RectOf(opened.Control(kFrameColor));
        RECT client{};
        GetClientRect(opened.window.hwnd(), &client);
        const HDC screen = GetDC(opened.window.hwnd());
        const int rowMiddle = (slider.top + slider.bottom) / 2;
        CHECK(GetPixel(screen, swatch.right + 3, rowMiddle) == palette.card);
        CHECK(GetPixel(screen, client.right - 3, rowMiddle) == palette.base);
        CHECK(GetPixel(screen, 3, rowMiddle) == palette.base);
        ReleaseDC(opened.window.hwnd(), screen);
    });
    CHECK(ran);
}

TEST(PropertiesWindowNamesItsSectionsInALargerSemibold) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const auto fontOf = [](HWND control) {
            return reinterpret_cast<HFONT>(SendMessageW(control, WM_GETFONT, 0, 0));
        };
        const auto described = [](HFONT font) {
            LOGFONTW description{};
            GetObjectW(font, sizeof(description), &description);
            return description;
        };
        // The first control is the title of the first section.
        const HWND title = GetWindow(opened.window.hwnd(), GW_CHILD);
        const LOGFONTW heading = described(fontOf(title));
        const LOGFONTW text = described(fontOf(opened.Control(IDOK)));
        // 10.5 points to the 9 of the text.
        CHECK(heading.lfHeight == MulDiv(text.lfHeight, 7, 6));
        CHECK(heading.lfWeight > text.lfWeight);

        // The system draws it with a face that it has. One that it makes up,
        // by thickening the face of the text, is not of the weight asked for.
        const HDC dc = GetDC(title);
        const HGDIOBJ previous = SelectObject(dc, fontOf(title));
        TEXTMETRICW metrics{};
        GetTextMetricsW(dc, &metrics);
        wchar_t face[LF_FACESIZE]{};
        GetTextFaceW(dc, LF_FACESIZE, face);
        SelectObject(dc, previous);
        ReleaseDC(title, dc);
        CHECK(metrics.tmWeight == heading.lfWeight);
        CHECK(std::wstring(face) == heading.lfFaceName);
        // A line of it has room in the place of the title.
        const RECT place = opened.RectOf(title);
        CHECK(metrics.tmHeight <= place.bottom - place.top);
    });
    CHECK(ran);
}

TEST(PropertiesWindowFramesItsTextLikeTheListBelowIt) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const chrome::Palette palette = chrome::CurrentPalette();
        if (palette.highContrast) {
            return;  // there the system draws both
        }
        const HWND edit = opened.Control(kText);
        const HWND list = opened.Control(kFont);
        const RECT field = opened.RectOf(edit);
        const RECT closed = opened.RectOf(list);
        CHECK(field.left == closed.left && field.right == closed.right);
        const int width = field.right - field.left;
        const int height = field.bottom - field.top;
        CHECK(height == closed.bottom - closed.top);
        // The text has one line of the field, in the middle of its height.
        RECT text{};
        GetClientRect(edit, &text);
        MapWindowPoints(edit, opened.window.hwnd(), reinterpret_cast<POINT*>(&text), 2);
        CHECK(text.bottom - text.top < height);
        CHECK(std::abs((text.top - field.top) - (field.bottom - text.bottom)) <= 1);

        // On the screen both have round corners, where the card shows, and
        // the same outline.
        SetFocus(opened.Control(IDOK));
        PaintPending();
        const HDC onField = GetWindowDC(edit);
        const HDC onList = GetWindowDC(list);
        CHECK(GetPixel(onField, 0, 0) == palette.card);
        CHECK(GetPixel(onField, width - 1, height - 1) == palette.card);
        CHECK(GetPixel(onList, 0, 0) == palette.card);
        const COLORREF outline = GetPixel(onField, width / 2, 0);
        CHECK(test::Apart(outline, palette.card) > 12);
        CHECK(test::Apart(outline, GetPixel(onList, width / 2, 0)) <= 2);
        CHECK(test::Apart(GetPixel(onField, 0, height / 2), GetPixel(onList, 0, height / 2)) <= 2);
        // The field keeps the line of a text field along its bottom: dark at
        // rest, and in the control color while the caret is in it.
        const COLORREF restLine = GetPixel(onField, width / 2, height - 1);
        CHECK(test::Apart(restLine, GetPixel(onList, width / 2, height - 1)) > 40);
        SetFocus(edit);
        CHECK(GetFocus() == edit);
        CHECK(GetPixel(onField, width / 2, height - 1) == palette.control);
        SetFocus(opened.Control(IDOK));
        CHECK(GetPixel(onField, width / 2, height - 1) == restLine);
        ReleaseDC(list, onList);
        ReleaseDC(edit, onField);
    });
    CHECK(ran);
}

// Windows answers for the colors of a field with its white, also in its dark mode. In the
// dark palette the window answers itself, as soon as the palette changes.
TEST(PropertiesWindowGivesItsFieldsTheColorsOfTheDarkPalette) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        if (chrome::CurrentPalette().highContrast) {
            return;
        }
        const HWND window = opened.window.hwnd();
        const HWND edit = opened.Control(kText);
        const HDC dc = CreateCompatibleDC(nullptr);
        const auto asked = [window, edit, dc] {
            return reinterpret_cast<HBRUSH>(SendMessageW(window, WM_CTLCOLOREDIT,
                                                         reinterpret_cast<WPARAM>(dc),
                                                         reinterpret_cast<LPARAM>(edit)));
        };
        asked();
        CHECK(GetBkColor(dc) == GetSysColor(COLOR_WINDOW));
        {
            const test::DarkPalette dark;
            SendMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
            const chrome::Palette palette = chrome::CurrentPalette();
            LOGBRUSH brush{};
            CHECK(GetObjectW(asked(), sizeof(brush), &brush) == sizeof(brush));
            CHECK(brush.lbColor == palette.field);
            CHECK(GetBkColor(dc) == palette.field);
            CHECK(GetTextColor(dc) == palette.fieldText);
        }
        SendMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
        asked();
        CHECK(GetBkColor(dc) == GetSysColor(COLOR_WINDOW));
        CHECK(GetTextColor(dc) == GetSysColor(COLOR_WINDOWTEXT));
        DeleteDC(dc);
    });
    CHECK(ran);
}

TEST(PropertiesWindowShowsTheValueBesideEachSlider) {
    Photos photos = OnePhoto();
    photos.styles[1].font.size = 9;
    photos.styles[1].frameWidth = 4;
    photos.styles[1].shadowWidth = 2;
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        CHECK(opened.NumberBeside(kFontSize) == L"9");
        CHECK(opened.NumberBeside(kFrameSize) == L"4");
        CHECK(opened.NumberBeside(kShadowSize) == L"2");

        // A key moves the slider, the photo and the number together, and the
        // screen shows it at once.
        const HWND frame = opened.Control(kFrameSize);
        const HWND number = GetWindow(frame, GW_HWNDNEXT);
        SendMessageW(frame, WM_KEYDOWN, VK_RIGHT, 0);
        CHECK(opened.photos.styles[1].frameWidth == 5);
        CHECK(opened.NumberBeside(kFrameSize) == L"5");
        CHECK(StalePixels(frame) == 0);
        CHECK(StalePixels(number) == 0);

        // The same for every step of a drag.
        RECT client{};
        GetClientRect(frame, &client);
        const int y = client.bottom / 2;
        SendMessageW(frame, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(client.right / 2, y));
        const int width = client.right;
        const int stops[] = {width / 4, width * 3 / 4, width * 2, -width};
        for (const int x : stops) {
            PaintPending();
            SendMessageW(frame, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x, y));
            const int frameWidth = opened.photos.styles[1].frameWidth;
            CHECK(opened.NumberBeside(kFrameSize) == std::to_wstring(frameWidth));
            CHECK(StalePixels(frame) == 0);
            CHECK(StalePixels(number) == 0);
        }
        SendMessageW(frame, WM_LBUTTONUP, 0, MAKELPARAM(0, y));
        CHECK(opened.photos.styles[1].frameWidth == core::kMinFrameWidth);
        CHECK(opened.NumberBeside(kFrameSize) == std::to_wstring(core::kMinFrameWidth));

        // Defaults bring the numbers back with everything else.
        opened.Click(kDefaults);
        const core::PhotoStyle fresh;
        CHECK(opened.NumberBeside(kFontSize) == std::to_wstring(fresh.font.size));
        CHECK(opened.NumberBeside(kFrameSize) == std::to_wstring(fresh.frameWidth));
        CHECK(opened.photos.styles[1].text == L"Test");
    });
    CHECK(ran);
}

TEST(PropertiesWindowChoosesOneAlignmentAndAnyStyles) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        core::PhotoStyle& style = opened.photos.styles[1];
        CHECK(opened.IsChecked(kAlignCenter));
        CHECK(!opened.IsChecked(kAlignLeft) && !opened.IsChecked(kAlignRight));

        opened.Click(kAlignRight);
        CHECK(style.textAlign == core::TextAlign::Right);
        CHECK(opened.IsChecked(kAlignRight));
        CHECK(!opened.IsChecked(kAlignLeft) && !opened.IsChecked(kAlignCenter));
        opened.Click(kAlignLeft);
        CHECK(style.textAlign == core::TextAlign::Left);
        CHECK(opened.IsChecked(kAlignLeft) && !opened.IsChecked(kAlignRight));

        opened.Click(kBold);
        opened.Click(kUnderline);
        CHECK(style.font.bold && style.font.underline && !style.font.italic);
        CHECK(opened.IsChecked(kBold) && opened.IsChecked(kUnderline));
        CHECK(!opened.IsChecked(kItalic));
        opened.Click(kBold);
        CHECK(!style.font.bold && !opened.IsChecked(kBold));
    });
    CHECK(ran);
}

TEST(PropertiesWindowNamesItsPicturesInHints) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const HWND tooltips = FindTooltips();
        CHECK(tooltips != nullptr);
        const HWND window = opened.window.hwnd();
        const auto hint = [&](int id) { return HintOf(tooltips, window, opened.Control(id)); };
        CHECK(SendMessageW(tooltips, TTM_GETTOOLCOUNT, 0, 0) == 6);
        CHECK(hint(kAlignLeft) == ui::strings::kAlignLeft.str());
        CHECK(hint(kAlignCenter) == ui::strings::kAlignCenter.str());
        CHECK(hint(kAlignRight) == ui::strings::kAlignRight.str());
        CHECK(hint(kTextColor) == ui::strings::kCaptionColorTitle.str());
        CHECK(hint(kFrameColor) == ui::strings::kFrameColorTitle.str());
        CHECK(hint(kShadowColor) == ui::strings::kShadowColorTitle.str());
        // Screen readers get the same names from the controls themselves.
        wchar_t name[64]{};
        GetWindowTextW(opened.Control(kAlignRight), name, 64);
        CHECK(ui::strings::kAlignRight.str() == name);
        GetWindowTextW(opened.Control(kFrameColor), name, 64);
        CHECK(ui::strings::kFrameColorTitle.str() == name);
    });
    CHECK(ran);
}

TEST(PropertiesWindowMakesRoomForALongAlignmentLabel) {
    const wchar_t* const labels[] = {L"Align:", L"Text alignment here:",
                                     L"A label that is far too long for the row it is in:"};
    for (const wchar_t* label : labels) {
        const core::IniDocument language = core::IniDocument::Parse(
            std::wstring(L"[Strings]\nPhotoPropertiesWnd.LblCaptionAlign.Caption=") + label +
            L"\nPhotoPropertiesWnd.TbCaptionAlign.Left.Caption=To the left\n");
        ui::strings::SetLanguage(&language);
        Photos photos = OnePhoto();
        const bool ran = WithWindow(photos, [](const Opened& opened) {
            // The label is the control just before the first button of its row.
            const RECT text = opened.RectOf(GetWindow(opened.Control(kAlignLeft), GW_HWNDPREV));
            const RECT left = opened.RectOf(opened.Control(kAlignLeft));
            const RECT center = opened.RectOf(opened.Control(kAlignCenter));
            const RECT right = opened.RectOf(opened.Control(kAlignRight));
            const RECT bold = opened.RectOf(opened.Control(kBold));
            CHECK(text.right <= left.left);
            // The three buttons form one control, clear of the style buttons.
            CHECK(left.right == center.left && center.right == right.left);
            CHECK(right.right < bold.left);
            // A short label leaves the buttons in the column of the other rows.
            const RECT font = opened.RectOf(opened.Control(kFont));
            CHECK(left.left >= font.left);
            // The list of fonts is as high as the field of the caption above it.
            const RECT caption = opened.RectOf(opened.Control(kText));
            CHECK(font.bottom - font.top == caption.bottom - caption.top);
            // The hints follow the language.
            CHECK(HintOf(FindTooltips(), opened.window.hwnd(), opened.Control(kAlignLeft)) ==
                  L"To the left");
        });
        CHECK(ran);
        ui::strings::SetLanguage(nullptr);
    }
}

TEST(PropertiesWindowKeepsTheCaptionOfSeveralPhotosFromEditing) {
    // A notice longer than the field, as its Russian translation is.
    const core::IniDocument language = core::IniDocument::Parse(
        L"[Strings]\nPhotoPropertiesWnd.CaptionMultiple=This cannot be changed while several "
        L"photos are chosen, however much one would like to\n");
    ui::strings::SetLanguage(&language);
    Photos photos = OnePhoto();
    photos.styles[2].text = L"Another";
    photos.styles[2].font.name = L"Georgia";
    photos.styles[2].font.italic = true;
    photos.styles[2].textAlign = core::TextAlign::Left;
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const HWND edit = opened.Control(kText);
        CHECK(!IsWindowEnabled(edit));
        wchar_t text[128]{};
        GetWindowTextW(edit, text, 128);
        CHECK(ui::strings::kCaptionMultiple.str() == text);
        // So is its label, written smooth on the card in the disabled color,
        // not embossed with a light copy as by the system.
        const HWND label = GetWindow(edit, GW_HWNDPREV);
        CHECK(!IsWindowEnabled(label));
        RECT area{};
        GetClientRect(label, &area);
        test::Canvas canvas(area.right, area.bottom);
        SendMessageW(label, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
        const COLORREF ink = chrome::DisabledText(chrome::CurrentPalette());
        const COLORREF card = opened.BackgroundOf(label);
        const std::vector<DWORD> pixels = canvas.Pixels();
        CHECK(std::ranges::all_of(pixels, [&](DWORD pixel) {
            return test::IsBlendOf(test::ColorOfPixel(pixel), ink, card);
        }));
        CHECK(std::ranges::any_of(
            pixels, [&](DWORD pixel) { return test::Apart(test::ColorOfPixel(pixel), ink) <= 2; }));
        // The notice is shown from its start, however long it is.
        CHECK(LOWORD(SendMessageW(edit, EM_CHARFROMPOS, 0, MAKELPARAM(1, 4))) == 0);
        // What differs between the photos is shown as not chosen, a style that
        // any of them has as chosen.
        CHECK(SendMessageW(opened.Control(kFont), CB_GETCURSEL, 0, 0) == CB_ERR);
        CHECK(!opened.IsChecked(kAlignLeft) && !opened.IsChecked(kAlignCenter));
        CHECK(opened.IsChecked(kItalic));
        // A change goes to all of them.
        opened.Click(kAlignRight);
        CHECK(opened.photos.styles[1].textAlign == core::TextAlign::Right);
        CHECK(opened.photos.styles[2].textAlign == core::TextAlign::Right);
        CHECK(opened.photos.styles[2].text == L"Another");
    });
    CHECK(ran);
    ui::strings::SetLanguage(nullptr);
}

TEST(PropertiesWindowRemembersAChosenColor) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        constexpr int kChooserHex = 100;
        constexpr int kChooserFirstQuick = 105;
        constexpr core::Color kRose{255, 200, 90, 120};
        // The color at the end of a row opens a chooser named after what it colors.
        const auto openChooser = [&opened](int swatchId, ui::strings::Text title) {
            opened.Click(swatchId);
            const HWND chooser = test::FindWindowOfThread(title.str());
            CHECK(chooser != nullptr && chooser != opened.window.hwnd());
            return chooser;
        };
        const auto press = [](HWND chooser, int id) {
            SendMessageW(chooser, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), 0);
        };
        core::PhotoStyle& style = opened.photos.styles[1];

        const HWND caption = openChooser(kTextColor, ui::strings::kCaptionColorTitle);
        SetDlgItemTextW(caption, kChooserHex, L"#C85A78");
        CHECK(style.textColor != kRose);  // the preview is off, so not before OK
        press(caption, IDOK);
        CHECK(style.textColor == kRose);
        CHECK((opened.photos.recent == std::vector<core::Color>{kRose}));
        CHECK(!IsWindowVisible(caption));
        opened.window.DestroyClosedChoosers();

        // A canceled choice changes nothing and is not remembered.
        const HWND frame = openChooser(kFrameColor, ui::strings::kFrameColorTitle);
        SetDlgItemTextW(frame, kChooserHex, L"#00FF00");
        press(frame, IDCANCEL);
        CHECK(style.background == core::PhotoStyle{}.background);
        CHECK(opened.photos.recent.size() == 1);
        opened.window.DestroyClosedChoosers();

        // The next chooser offers the remembered color first.
        const HWND shadow = openChooser(kShadowColor, ui::strings::kShadowColorTitle);
        wchar_t name[16]{};
        GetDlgItemTextW(shadow, kChooserFirstQuick, name, 16);
        CHECK(std::wstring(name) == L"#C85A78");
        press(shadow, kChooserFirstQuick);
        // Closing the window closes its chooser and takes everything back.
        opened.Click(IDCANCEL);
        CHECK(!IsWindowVisible(shadow));
        CHECK(style.shadow == core::PhotoStyle{}.shadow);
        CHECK(style.textColor == core::PhotoStyle{}.textColor);
    });
    CHECK(ran);
}

TEST(PropertiesWindowAppliesAtOnceAndCancelTakesItBack) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        opened.Click(kItalic);
        SendMessageW(opened.Control(kShadowSize), WM_KEYDOWN, VK_END, 0);
        CHECK(opened.photos.styles[1].font.italic);
        CHECK(opened.photos.styles[1].shadowWidth == core::kMaxShadowWidth);
        opened.Click(IDCANCEL);
        CHECK(opened.window.closed());
        CHECK(opened.photos.committed == 0);
        CHECK(!opened.photos.styles[1].font.italic);
        CHECK(opened.photos.styles[1].shadowWidth == core::PhotoStyle{}.shadowWidth);
    });
    CHECK(ran);

    Photos kept = OnePhoto();
    const bool ranAgain = WithWindow(kept, [](const Opened& opened) {
        opened.Click(kItalic);
        opened.Click(IDOK);
        CHECK(opened.window.closed());
        CHECK(opened.photos.committed == 1);
        CHECK(opened.photos.styles[1].font.italic);
    });
    CHECK(ranAgain);
}

TEST(PropertiesWindowListsAFontOnceWhateverItsWeights) {
    Photos photos = OnePhotoIn(L"Segoe UI Semibold");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::FontCatalog catalog = InstalledFonts();
        const std::vector<std::wstring> lines = opened.LinesOf(kFont);
        CHECK(lines.size() == catalog.families().size());
        const auto listed = [&lines](const wchar_t* name) {
            return std::ranges::find(lines, name) != lines.end();
        };
        CHECK(listed(L"Segoe UI") && listed(L"Arial") && listed(L"Tahoma"));
        for (const wchar_t* weight : {L"Segoe UI Light", L"Segoe UI Semilight",
                                      L"Segoe UI Semibold", L"Segoe UI Black", L"Arial Black"}) {
            CHECK_FOR(!listed(weight), weight);
        }
        // A photo in one of those weights shows the family, and the bold
        // button that it is heavier than plain text.
        CHECK(opened.ChosenLine(kFont) == L"Segoe UI");
        CHECK(opened.IsChecked(kBold));
        // The list of weights is there to be opened, not to be seen.
        CHECK(!IsWindowVisible(opened.Control(kWeight)));
    });
    CHECK(ran);

    Photos light = OnePhotoIn(L"Segoe UI Light");
    const bool ranLight = WithWindow(light, [](const Opened& opened) {
        CHECK(opened.ChosenLine(kFont) == L"Segoe UI");
        CHECK(!opened.IsChecked(kBold));
    });
    CHECK(ranLight);
}

TEST(PropertiesWindowOpensTheWeightsOfAFamilyFromTheBoldButton) {
    Photos photos = OnePhotoIn(L"Segoe UI");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::FontCatalog catalog = InstalledFonts();
        const core::FontFamily* family = FamilyNamed(catalog, L"Segoe UI");
        CHECK(family && family->HasWeightChoice());
        if (!family) {
            return;
        }
        const core::PhotoFont& font = opened.photos.styles[1].font;
        const HWND bold = opened.Control(kBold);
        const HWND weights = opened.Control(kWeight);
        SetFocus(bold);
        opened.Key(VK_SPACE);
        CHECK(opened.WeightsOpen());
        // Opening changes nothing yet.
        CHECK(font.name == L"Segoe UI" && !font.bold && !opened.IsChecked(kBold));

        // The weights of the family, the one of the photo chosen.
        std::vector<std::wstring> labels;
        for (const core::FontWeight& weight : family->weights) {
            labels.push_back(weight.label);
        }
        CHECK(opened.LinesOf(kWeight) == labels);
        CHECK(SendMessageW(weights, CB_GETCURSEL, 0, 0) == static_cast<LRESULT>(family->regular));

        // The list hangs from the three style buttons, all its lines in view.
        const HWND list = opened.WeightList();
        CHECK(list && IsWindowVisible(list));
        RECT hung{}, first{}, last{}, room{};
        GetWindowRect(list, &hung);
        GetWindowRect(bold, &first);
        GetWindowRect(opened.Control(kUnderline), &last);
        GetClientRect(list, &room);
        CHECK(hung.left == first.left && hung.top == first.bottom);
        CHECK(hung.right == last.right);
        const LRESULT lineHeight = SendMessageW(list, LB_GETITEMHEIGHT, 0, 0);
        CHECK(room.bottom == lineHeight * static_cast<LRESULT>(labels.size()));
        CHECK(SendMessageW(list, LB_GETTOPINDEX, 0, 0) == 0);

        // The list has the keyboard. An arrow goes to the next weight, which
        // the photo gets at once, and the list stays open.
        CHECK(GetFocus() == weights);
        opened.Key(VK_DOWN);
        const core::FontWeight& heavier = family->weights[family->regular + 1];
        CHECK(Has(font, heavier));
        CHECK(opened.IsChecked(kBold));
        CHECK(opened.WeightsOpen());
        // Enter closes the list and not the window, and the keyboard is back
        // at the button.
        opened.Key(VK_RETURN);
        CHECK(!opened.WeightsOpen());
        CHECK(!opened.window.closed() && opened.photos.committed == 0);
        CHECK(GetFocus() == bold);
        CHECK(Has(font, heavier));

        // So does Escape, which takes nothing back that an arrow has chosen,
        // as in the list of fonts.
        opened.Key(VK_SPACE);
        CHECK(opened.WeightsOpen());
        CHECK(SendMessageW(weights, CB_GETCURSEL, 0, 0) ==
              static_cast<LRESULT>(family->regular + 1));
        opened.Key(VK_UP);
        opened.Key(VK_ESCAPE);
        CHECK(!opened.WeightsOpen() && !opened.window.closed());
        CHECK(GetFocus() == bold);
        CHECK(Has(font, family->weights[family->regular]));

        // The keys that open a list open this one.
        opened.Key(VK_F4);
        CHECK(opened.WeightsOpen());
        opened.Key(VK_ESCAPE);
        SendMessageW(bold, WM_SYSKEYDOWN, VK_DOWN, 1 << 29);
        CHECK(opened.WeightsOpen());
        // Tab leaves the list for the button after the bold one, also when
        // this thread has taken a Shift for held.
        SetModifierKeys(true);
        opened.Key(VK_TAB);
        CHECK(!opened.WeightsOpen());
        CHECK(GetFocus() == opened.Control(kItalic));
        CHECK(Has(font, family->weights[family->regular]));
    });
    CHECK(ran);
}

TEST(PropertiesWindowChoosesAWeightWithTheMouse) {
    Photos photos = OnePhotoIn(L"Segoe UI");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::FontCatalog catalog = InstalledFonts();
        const core::FontFamily* family = FamilyNamed(catalog, L"Segoe UI");
        if (!family) {
            return;
        }
        const std::optional<size_t> light = WeightLabeled(*family, L"Light");
        const std::optional<size_t> black = WeightLabeled(*family, L"Black");
        CHECK(light && black);
        if (!light || !black) {
            return;
        }
        const core::PhotoFont& font = opened.photos.styles[1].font;
        const HWND bold = opened.Control(kBold);

        // The list opens on the press, like a drop-down list, and the release
        // over the button leaves it open.
        SendMessageW(bold, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5, 5));
        CHECK(opened.WeightsOpen());
        const HWND holder = GetCapture();
        CHECK(holder != nullptr && holder != bold);
        SendMessageW(holder, WM_LBUTTONUP, 0, MAKELPARAM(5, 5));
        CHECK(opened.WeightsOpen());
        // The pointer over a line changes nothing, a click on it does.
        opened.PointAtWeight(*black, false);
        CHECK(font.name == L"Segoe UI" && !font.bold);
        opened.PointAtWeight(*black, true);
        CHECK(Has(font, family->weights[*black]));
        CHECK(!opened.WeightsOpen());
        CHECK(opened.IsChecked(kBold));
        CHECK(GetFocus() == bold);
        CHECK(GetCapture() == nullptr);

        // A lighter weight than plain text is no bold.
        opened.PressBold();
        CHECK(SendMessageW(opened.Control(kWeight), CB_GETCURSEL, 0, 0) ==
              static_cast<LRESULT>(*black));
        opened.PointAtWeight(*light, true);
        CHECK(Has(font, family->weights[*light]));
        CHECK(!opened.IsChecked(kBold));

        // A press outside the list closes it and changes nothing.
        SendMessageW(bold, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(5, 5));
        CHECK(opened.WeightsOpen());
        SendMessageW(GetCapture(), WM_LBUTTONUP, 0, MAKELPARAM(5, 5));
        SendMessageW(opened.WeightList(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(-60, -60));
        CHECK(!opened.WeightsOpen());
        CHECK(Has(font, family->weights[*light]));
        CHECK(!opened.window.closed());
    });
    CHECK(ran);
}

TEST(PropertiesWindowSwitchesAFontOfTwoWeightsTheOldWay) {
    Photos photos = OnePhotoIn(L"Tahoma");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::PhotoFont& font = opened.photos.styles[1].font;
        const HWND bold = opened.Control(kBold);
        // A press and a release: bold, with no list in between.
        SendMessageW(bold, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5, 5));
        CHECK(!opened.WeightsOpen());
        SendMessageW(bold, WM_LBUTTONUP, 0, MAKELPARAM(5, 5));
        CHECK(font.name == L"Tahoma" && font.bold);
        CHECK(opened.IsChecked(kBold) && !opened.WeightsOpen());
        // The keys of a list open nothing.
        SetFocus(bold);
        opened.Key(VK_F4);
        SendMessageW(bold, WM_SYSKEYDOWN, VK_DOWN, 1 << 29);
        CHECK(!opened.WeightsOpen());
        opened.Key(VK_SPACE);
        CHECK(font.name == L"Tahoma" && !font.bold && !opened.IsChecked(kBold));
        CHECK(!opened.WeightsOpen());
    });
    CHECK(ran);

    // A font that is not installed is switched by its name alone.
    Photos missing = OnePhotoIn(L"No Such Font Anywhere");
    const bool ranMissing = WithWindow(missing, [](const Opened& opened) {
        const core::PhotoFont& font = opened.photos.styles[1].font;
        CHECK(SendMessageW(opened.Control(kFont), CB_GETCURSEL, 0, 0) == 0);
        CHECK(!opened.IsChecked(kBold));
        opened.Click(kBold);
        CHECK(font.name == L"No Such Font Anywhere" && font.bold);
        CHECK(opened.IsChecked(kBold) && !opened.WeightsOpen());
    });
    CHECK(ranMissing);
}

TEST(PropertiesWindowKeepsTheWeightWhenTheFamilyChanges) {
    Photos photos = OnePhotoIn(L"Segoe UI Black");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::PhotoFont& font = opened.photos.styles[1].font;
        // Arial has a face of that weight, under a name of its own.
        opened.ChooseFont(L"Arial");
        CHECK(font.name == L"Arial Black" && !font.bold);
        CHECK(opened.ChosenLine(kFont) == L"Arial" && opened.IsChecked(kBold));
        // Tahoma has not, and there bold is its bold face.
        opened.ChooseFont(L"Tahoma");
        CHECK(font.name == L"Tahoma" && font.bold);
        CHECK(opened.IsChecked(kBold));
        opened.ChooseFont(L"Segoe UI");
        CHECK(font.name == L"Segoe UI" && font.bold);
        // Plain text stays plain.
        opened.Click(kDefaults);
        opened.ChooseFont(L"Segoe UI");
        CHECK(font.name == L"Segoe UI" && !font.bold && !opened.IsChecked(kBold));
    });
    CHECK(ran);
}

TEST(PropertiesWindowSwitchesTheBoldOfPhotosInDifferentFamilies) {
    Photos photos = OnePhotoIn(L"Segoe UI Light");
    photos.styles[2].font.name = L"Tahoma";
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::PhotoFont& first = opened.photos.styles[1].font;
        const core::PhotoFont& second = opened.photos.styles[2].font;
        CHECK(opened.ChosenLine(kFont).empty());
        CHECK(!opened.IsChecked(kBold));
        // There is no one family whose weights to offer, so the button
        // switches: every photo to the bold of its own family, and back.
        opened.PressBold();
        CHECK(!opened.WeightsOpen());
        CHECK(first.name == L"Segoe UI" && first.bold);
        CHECK(second.name == L"Tahoma" && second.bold);
        CHECK(opened.IsChecked(kBold));
        opened.Click(kBold);
        CHECK(first.name == L"Segoe UI" && !first.bold);
        CHECK(second.name == L"Tahoma" && !second.bold);
        // One family for both, each photo in the weight it had.
        opened.Click(kBold);
        opened.ChooseFont(L"Arial");
        CHECK(first.name == L"Arial" && first.bold && second.name == L"Arial" && second.bold);
    });
    CHECK(ran);

    // Photos of one family in two weights: the list opens with none chosen,
    // and a choice goes to both.
    Photos family = OnePhotoIn(L"Segoe UI Light");
    family.styles[2].font.name = L"Segoe UI";
    family.styles[2].font.bold = true;
    const bool ranFamily = WithWindow(family, [](const Opened& opened) {
        CHECK(opened.ChosenLine(kFont) == L"Segoe UI");
        CHECK(opened.IsChecked(kBold));
        opened.Click(kBold);
        CHECK(opened.WeightsOpen());
        CHECK(SendMessageW(opened.Control(kWeight), CB_GETCURSEL, 0, 0) == CB_ERR);
        opened.PointAtWeight(1, true);
        const core::FontCatalog catalog = InstalledFonts();
        const core::FontFamily* segoe = FamilyNamed(catalog, L"Segoe UI");
        if (segoe) {
            CHECK(Has(opened.photos.styles[1].font, segoe->weights[1]));
            CHECK(Has(opened.photos.styles[2].font, segoe->weights[1]));
        }
    });
    CHECK(ranFamily);
}

TEST(PropertiesWindowMarksTheBoldButtonThatOpensWeights) {
    Photos photos = OnePhotoIn(L"Tahoma");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const HWND bold = opened.Control(kBold);
        // The button is wider than its neighbors by the room of its arrow.
        const RECT place = opened.RectOf(bold);
        const RECT next = opened.RectOf(opened.Control(kItalic));
        CHECK(place.right == next.left);
        CHECK(place.right - place.left > next.right - next.left);

        // A font of two weights has nothing to open: the button has no
        // arrow, and its letter stands in the middle. A family with weights
        // to choose shows the arrow of a list, and the letter moves aside.
        SetFocus(opened.Control(IDOK));
        PaintPending();
        const int dpi = static_cast<int>(GetDpiForWindow(bold));
        const BoldButtonLook plain = LookOfBold(bold);
        CHECK(plain.OffMiddle() <= MulDiv(2, dpi, 96));
        opened.ChooseFont(L"Segoe UI");
        PaintPending();
        const BoldButtonLook ready = LookOfBold(bold);
        CHECK(ready.left < plain.left);
        CHECK(ready.right > plain.right + MulDiv(4, dpi, 96));
        CHECK(ready.OffMiddle() <= MulDiv(2, dpi, 96));
        CHECK(ready.face == plain.face);
        CHECK(StalePixels(bold) == 0);

        // While the list is open the button stays pressed, on the screen too.
        opened.Click(kBold);
        PaintPending();
        CHECK(opened.WeightsOpen());
        const BoldButtonLook open = LookOfBold(bold);
        if (!chrome::CurrentPalette().highContrast) {
            CHECK(test::Apart(open.face, ready.face) >= 16);
        }
        CHECK(StalePixels(bold) == 0);
        opened.Key(VK_ESCAPE);
        PaintPending();
        CHECK(LookOfBold(bold).face == ready.face);
        CHECK(StalePixels(bold) == 0);
        // Back in a font of two weights the arrow is gone again.
        opened.ChooseFont(L"Tahoma");
        PaintPending();
        const BoldButtonLook back = LookOfBold(bold);
        CHECK(back.left == plain.left && back.right == plain.right);
        CHECK(StalePixels(bold) == 0);
    });
    CHECK(ran);
}

TEST(PropertiesWindowKeepsTheKeyboardOffTheClosedListOfWeights) {
    Photos photos = OnePhotoIn(L"Segoe UI");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const HWND bold = opened.Control(kBold);
        const HWND weights = opened.Control(kWeight);
        // The list is not shown, so whatever gives it the keyboard, as the
        // window does when it comes back to the front, gives it to the button.
        SetFocus(weights);
        CHECK(GetFocus() == bold);

        // An open list is of the family that the photos have. When that
        // changes under it, it closes.
        opened.Click(kBold);
        CHECK(opened.WeightsOpen());
        opened.photos.styles[1].font.name = L"Tahoma";
        opened.window.RefreshControls();
        CHECK(!opened.WeightsOpen());
        CHECK(opened.ChosenLine(kFont) == L"Tahoma");
        // And a click finds nothing to open there.
        opened.Click(kBold);
        CHECK(!opened.WeightsOpen());
        CHECK(opened.photos.styles[1].font.bold);
    });
    CHECK(ran);
}

namespace {

// How many pixels of the area stand far off its background, which is the
// color of its top left corner: the ink of what is written there.
int InkIn(const test::Canvas& canvas, const RECT& area) {
    const std::vector<DWORD> pixels = canvas.Pixels();
    const auto at = [&](int x, int y) {
        const DWORD pixel = pixels[static_cast<size_t>(y) * canvas.width() + x];
        return RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF);
    };
    const COLORREF back = at(area.left, area.top);
    int ink = 0;
    for (int y = area.top; y < area.bottom; ++y) {
        for (int x = area.left; x < area.right; ++x) {
            ink += test::Apart(at(x, y), back) > 80;
        }
    }
    return ink;
}

// What a window paints, by itself.
int InkOf(HWND window, const std::function<RECT(const RECT&)>& areaOf) {
    RECT client{};
    GetClientRect(window, &client);
    test::Canvas canvas(client.right, client.bottom);
    SendMessageW(window, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    return InkIn(canvas, areaOf(client));
}

// The first and the last row of the area that hold ink, or nothing.
std::optional<std::pair<int, int>> InkedRows(const test::Canvas& canvas, const RECT& area) {
    const std::vector<DWORD> pixels = canvas.Pixels();
    const DWORD back = pixels[static_cast<size_t>(area.top) * canvas.width() + area.left];
    const auto apart = [](DWORD a, DWORD b) {
        return test::Apart(RGB((a >> 16) & 0xFF, (a >> 8) & 0xFF, a & 0xFF),
                           RGB((b >> 16) & 0xFF, (b >> 8) & 0xFF, b & 0xFF));
    };
    std::optional<std::pair<int, int>> rows;
    for (int y = area.top; y < area.bottom; ++y) {
        for (int x = area.left; x < area.right; ++x) {
            if (apart(pixels[static_cast<size_t>(y) * canvas.width() + x], back) > 80) {
                rows = rows ? std::pair(rows->first, y) : std::pair(y, y);
                break;
            }
        }
    }
    return rows;
}

}  // namespace

// The field is lower than the cell of many fonts, which leaves room above and
// below the letters. Centered by that cell, the names of fonts with tall cells,
// such as Segoe Print, lost the bottom of their letters.
TEST(PropertiesWindowShowsTheNameOfEveryFontWhole) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const HWND fonts = opened.Control(kFont);
        COMBOBOXINFO parts{sizeof(parts)};
        CHECK(GetComboBoxInfo(fonts, &parts));
        RECT client{};
        GetClientRect(fonts, &client);
        // The field, clear of the chevron.
        RECT field = parts.rcItem;
        const int dpi = static_cast<int>(GetDpiForWindow(fonts));
        field.right = std::min(field.right, client.right - MulDiv(20, dpi, 96));
        // A line three times as high as the field, where any name is whole.
        const RECT whole{0, 0, field.right, (field.bottom - field.top) * 3};
        const core::FontCatalog catalog = InstalledFonts();
        for (const core::FontFamily& family : catalog.families()) {
            opened.ChooseFont(family.name.c_str());
            PaintPending();
            test::Canvas shown(client.right, client.bottom);
            SendMessageW(fonts, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(shown.dc()), PRF_CLIENT);
            const auto inField = InkedRows(shown, field);

            test::Canvas apart(whole.right, whole.bottom);
            DRAWITEMSTRUCT line{};
            line.CtlType = ODT_COMBOBOX;
            line.CtlID = kFont;
            line.itemID = static_cast<UINT>(SendMessageW(fonts, CB_GETCURSEL, 0, 0));
            line.itemData =
                static_cast<ULONG_PTR>(SendMessageW(fonts, CB_GETITEMDATA, line.itemID, 0));
            line.itemAction = ODA_DRAWENTIRE;
            line.hwndItem = fonts;
            line.hDC = apart.dc();
            line.rcItem = whole;
            SendMessageW(opened.window.hwnd(), WM_DRAWITEM, kFont, reinterpret_cast<LPARAM>(&line));
            const auto inLine = InkedRows(apart, {field.left, 0, field.right, whole.bottom});

            // A font without letters for its own name shows nothing either way.
            CHECK_FOR(inField.has_value() == inLine.has_value(), family.name);
            if (inField && inLine) {
                CHECK_FOR(inField->second - inField->first == inLine->second - inLine->first,
                          family.name);
            }
        }
    });
    CHECK(ran);
}

TEST(PropertiesWindowShowsAWeightInItself) {
    Photos photos = OnePhotoIn(L"Segoe UI");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::FontCatalog catalog = InstalledFonts();
        const core::FontFamily* family = FamilyNamed(catalog, L"Segoe UI");
        if (!family) {
            return;
        }
        const std::optional<size_t> light = WeightLabeled(*family, L"Light");
        const std::optional<size_t> black = WeightLabeled(*family, L"Black");
        if (!light || !black) {
            return;
        }
        // The lines of the list: each weight is named in that weight, so the
        // heaviest takes far more ink than the lightest, in words of one length.
        opened.Click(kBold);
        const HWND list = opened.WeightList();
        const auto lineInk = [&](size_t line) {
            return InkOf(list, [&](const RECT&) {
                RECT place{};
                SendMessageW(list, LB_GETITEMRECT, line, reinterpret_cast<LPARAM>(&place));
                return place;
            });
        };
        const int lightLine = lineInk(*light);
        const int blackLine = lineInk(*black);
        CHECK(lightLine > 20);
        CHECK(blackLine * 2 > lightLine * 3);

        // The field of the list of fonts: the family in the weight chosen.
        const HWND fonts = opened.Control(kFont);
        const auto fieldInk = [&] {
            PaintPending();
            return InkOf(fonts, [&](const RECT& client) {
                // Clear of the outline, and of the chevron at the right end.
                const int inset = client.bottom / 6;
                return RECT{inset, inset, client.right / 2, client.bottom - inset};
            });
        };
        opened.PointAtWeight(*light, true);
        const int lightField = fieldInk();
        opened.Click(kBold);
        opened.PointAtWeight(*black, true);
        const int blackField = fieldInk();
        CHECK(lightField > 20);
        CHECK(blackField * 2 > lightField * 3);
        CHECK(opened.ChosenLine(kFont) == L"Segoe UI");
    });
    CHECK(ran);
}

// A page of the open list is in thirty fonts, and DrawTextW takes milliseconds
// for every font that the program has not written in before, on the thread of
// the windows. So the names are written letter after letter, in the list and
// in its field, which would else show the chosen name a pixel off its line.
TEST(PropertiesWindowWritesTheNamesOfFontsLetterAfterLetter) {
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const HWND fonts = opened.Control(kFont);
        RECT client{};
        GetClientRect(fonts, &client);
        const core::FontCatalog catalog = InstalledFonts();
        int tried = 0;
        for (const wchar_t* name : {L"Arial", L"Courier New", L"Segoe UI", L"Times New Roman"}) {
            if (!FamilyNamed(catalog, name)) {
                continue;
            }
            ++tried;
            opened.ChooseFont(name);
            PaintPending();

            // A line of the open list.
            test::Canvas apart(400, 40);
            DRAWITEMSTRUCT line{};
            line.CtlType = ODT_COMBOBOX;
            line.CtlID = kFont;
            line.itemID = static_cast<UINT>(SendMessageW(fonts, CB_GETCURSEL, 0, 0));
            line.itemData =
                static_cast<ULONG_PTR>(SendMessageW(fonts, CB_GETITEMDATA, line.itemID, 0));
            line.itemAction = ODA_DRAWENTIRE;
            line.hwndItem = fonts;
            line.hDC = apart.dc();
            line.rcItem = apart.rect();
            {
                const test::DrawTextCalls calls;
                REQUIRE(calls.placed());
                SendMessageW(opened.window.hwnd(), WM_DRAWITEM, kFont,
                             reinterpret_cast<LPARAM>(&line));
                CHECK_FOR(calls.count() == 0, name);
            }
            CHECK_FOR(InkedRows(apart, apart.rect()).has_value(), name);

            // The field of the closed list.
            test::Canvas shown(client.right, client.bottom);
            {
                const test::DrawTextCalls calls;
                SendMessageW(fonts, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(shown.dc()),
                             PRF_CLIENT);
                CHECK_FOR(calls.count() == 0, name);
            }
            COMBOBOXINFO parts{sizeof(parts)};
            CHECK(GetComboBoxInfo(fonts, &parts));
            CHECK_FOR(InkedRows(shown, parts.rcItem).has_value(), name);
        }
        CHECK(tried > 0);
    });
    CHECK(ran);
}

TEST(PropertiesWindowWritesTheWeightsOfAFamilyLetterAfterLetter) {
    Photos photos = OnePhotoIn(L"Segoe UI");
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        const core::FontCatalog catalog = InstalledFonts();
        const core::FontFamily* family = FamilyNamed(catalog, L"Segoe UI");
        if (!family || !family->HasWeightChoice()) {
            return;
        }
        opened.Click(kBold);
        CHECK(opened.WeightsOpen());
        const HWND list = opened.WeightList();
        RECT room{};
        GetClientRect(list, &room);
        test::Canvas canvas(room.right, room.bottom);
        {
            const test::DrawTextCalls calls;
            REQUIRE(calls.placed());
            SendMessageW(list, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
            CHECK(calls.count() == 0);
        }
        // Every weight has its line.
        for (size_t weight = 0; weight < family->weights.size(); ++weight) {
            RECT place{};
            SendMessageW(list, LB_GETITEMRECT, weight, reinterpret_cast<LPARAM>(&place));
            CHECK_FOR(InkIn(canvas, place) > 20, family->weights[weight].label);
        }
    });
    CHECK(ran);
}

TEST(PropertiesWindowGivesAPhotoTheLookOfNewPhotosOnDefaults) {
    Photos photos = OnePhoto();
    photos.styles[1].texturedBackground = false;
    core::PhotoStyle& look = photos.defaults;
    look.frameWidth = 9;
    look.shadowWidth = 3;
    look.background = core::Color{255, 30, 160, 60};
    look.font.size = 14;
    look.font.italic = true;
    look.textAlign = core::TextAlign::Right;
    look.text = L"Not the caption of a photo";
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        // The window of a photo has no sample: the photo itself is one.
        CHECK(SampleTitle(opened.window.hwnd()) == nullptr);
        opened.Click(kDefaults);
        // Everything but the caption, which is the photo's own, and the
        // texture of the frame, which is a setting of the program.
        core::PhotoStyle expected = opened.photos.defaults;
        expected.text = L"Test";
        expected.texturedBackground = false;
        CHECK(opened.photos.styles[1] == expected);
        CHECK(opened.NumberBeside(kFrameSize) == L"9");
        CHECK(opened.NumberBeside(kShadowSize) == L"3");
        CHECK(opened.NumberBeside(kFontSize) == L"14");
        CHECK(opened.IsChecked(kItalic) && opened.IsChecked(kAlignRight));
        wchar_t text[32]{};
        GetWindowTextW(opened.Control(kText), text, 32);
        CHECK(std::wstring(text) == L"Test");
        // It is a change like any other, and Cancel takes it back.
        opened.Click(IDCANCEL);
        CHECK(opened.photos.styles[1].frameWidth == core::PhotoStyle{}.frameWidth);
        CHECK(!opened.photos.styles[1].font.italic);
    });
    CHECK(ran);
}

TEST(DefaultStyleWindowHasNoCaptionToType) {
    Photos photos = NoPhotoButALook();
    const bool ran = WithDefaultStyle(photos, [](const Opened& opened) {
        const HWND window = opened.window.hwnd();
        wchar_t title[64]{};
        GetWindowTextW(window, title, 64);
        CHECK(ui::strings::kDefaultStyleTitle.str() == title);
        // The field says why it is not for typing.
        const HWND edit = opened.Control(kText);
        CHECK(!IsWindowEnabled(edit));
        wchar_t text[128]{};
        GetWindowTextW(edit, text, 128);
        CHECK(ui::strings::kCaptionOfEachPhoto.str() == text);
        // The keys start at the button that closes, and pass the field by.
        CHECK(GetFocus() == opened.Control(IDOK));
        CHECK(GetDlgCtrlID(GetNextDlgTabItem(window, nullptr, FALSE)) == kFont);
        CHECK(GetDlgCtrlID(GetNextDlgTabItem(window, opened.Control(IDCANCEL), FALSE)) == kFont);
        // Whatever is changed, the look gets no caption: neither the notice
        // nor the words that the sample shows.
        opened.Click(kItalic);
        SendMessageW(window, WM_COMMAND, MAKEWPARAM(kText, EN_CHANGE),
                     reinterpret_cast<LPARAM>(edit));
        const core::PhotoStyle& look = opened.photos.styles[ui::kNoPhoto];
        CHECK(look.font.italic && look.text.empty());
    });
    CHECK(ran);
}

TEST(DefaultStyleWindowKeepsTheLookOnOkAndDropsItOnCancel) {
    Photos photos = NoPhotoButALook();
    photos.styles[ui::kNoPhoto].frameWidth = 2;
    const bool ran = WithDefaultStyle(photos, [](const Opened& opened) {
        // Defaults give what the delegate names, here the built-in look.
        opened.Click(kDefaults);
        CHECK(opened.photos.styles[ui::kNoPhoto] == core::PhotoStyle{});
        CHECK(opened.NumberBeside(kFrameSize) == std::to_wstring(core::PhotoStyle{}.frameWidth));
        opened.Click(IDCANCEL);
        CHECK(opened.window.closed());
        CHECK(opened.photos.committed == 0);
        CHECK(opened.photos.styles[ui::kNoPhoto].frameWidth == 2);
    });
    CHECK(ran);

    const bool ranAgain = WithDefaultStyle(photos, [](const Opened& opened) {
        opened.Click(kDefaults);
        opened.Click(IDOK);
        CHECK(opened.window.closed());
        CHECK(opened.photos.committed == 1);
        CHECK(opened.photos.styles[ui::kNoPhoto] == core::PhotoStyle{});
    });
    CHECK(ranAgain);
}

TEST(DefaultStyleWindowIsWiderByItsSampleAlone) {
    RECT clientOfPhoto{};
    RECT swatchOfPhoto{};
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [&](const Opened& opened) {
        GetClientRect(opened.window.hwnd(), &clientOfPhoto);
        swatchOfPhoto = opened.RectOf(opened.Control(kShadowColor));
    });
    CHECK(ran);

    Photos look = NoPhotoButALook();
    const bool ranLook = WithDefaultStyle(look, [&](const Opened& opened) {
        const HWND window = opened.window.hwnd();
        RECT client{};
        GetClientRect(window, &client);
        CHECK(client.bottom == clientOfPhoto.bottom && client.right > clientOfPhoto.right);
        // The rows are where the window of a photo has them.
        const RECT swatch = opened.RectOf(opened.Control(kShadowColor));
        CHECK(EqualRect(&swatch, &swatchOfPhoto));
        // The sample has the room that was added, under a title at the height
        // of the first one.
        const RECT place = SamplePlace(opened);
        CHECK(place.left >= clientOfPhoto.right && place.right <= client.right);
        const RECT title = opened.RectOf(SampleTitle(window));
        const RECT first = opened.RectOf(GetWindow(window, GW_CHILD));
        CHECK(title.top == first.top && title.bottom == first.bottom);
        CHECK(title.right <= place.right);
        // The buttons keep to the edges of the wider window.
        const RECT defaults = opened.RectOf(opened.Control(kDefaults));
        const RECT ok = opened.RectOf(opened.Control(IDOK));
        const RECT cancel = opened.RectOf(opened.Control(IDCANCEL));
        CHECK(client.right - cancel.right == defaults.left);
        CHECK(ok.right < cancel.left && ok.left > clientOfPhoto.right);
    });
    CHECK(ranLook);
}

TEST(DefaultStyleWindowShowsAPhotoInTheLookThatItEdits) {
    constexpr core::Color kFrame{255, 30, 160, 60};
    constexpr core::Color kInk{255, 200, 0, 200};
    constexpr core::Color kPicture{255, 0, 255, 0};  // test::kGreen
    Photos photos = NoPhotoButALook();
    core::PhotoStyle& look = photos.styles[ui::kNoPhoto];
    // A frame without its texture still shades from one edge to the other,
    // by five steps of its color each way. At 200% hardly a pixel of it had
    // the color of the look. More would take in the gray of the window.
    constexpr int kShade = 5;
    look.texturedBackground = false;
    look.background = kFrame;
    look.textColor = kInk;
    look.font.size = core::kMaxFontSize;
    look.font.bold = true;
    look.frameWidth = 4;
    const bool ran = WithDefaultStyle(photos, [&](const Opened& opened) {
        const HWND window = opened.window.hwnd();
        const RECT place = SamplePlace(opened);
        const std::vector<DWORD> first = Shown(window, place);
        const int frame = CountOf(first, kFrame, kShade);
        CHECK(frame > 0);
        // It has a caption to show the font with, which the look has not.
        CHECK(CountOf(first, kInk, 40) > 0);
        CHECK(opened.photos.styles[ui::kNoPhoto].text.empty());
        CHECK(CountOf(first, kPicture, 8) == 0);

        // A step of a slider shows at once, as it does on a photo.
        SendMessageW(opened.Control(kFrameSize), WM_KEYDOWN, VK_END, 0);
        CHECK(StalePixels(window, place) == 0);
        CHECK(CountOf(Shown(window, place), kFrame, kShade) > frame);

        // The shadow grows and shrinks around the photo, which stays as large
        // as it is. Once a wider shadow took its room from the photo, and the
        // frame of the sample lost pixels with every step.
        const HWND shadowSize = opened.Control(kShadowSize);
        SendMessageW(shadowSize, WM_KEYDOWN, VK_HOME, 0);
        CHECK(opened.photos.styles[ui::kNoPhoto].shadowWidth == core::kMinShadowWidth);
        const int narrow = CountOf(Shown(window, place), kFrame, kShade);
        SendMessageW(shadowSize, WM_KEYDOWN, VK_END, 0);
        CHECK(opened.photos.styles[ui::kNoPhoto].shadowWidth == core::kMaxShadowWidth);
        CHECK(StalePixels(window, place) == 0);
        const int wide = CountOf(Shown(window, place), kFrame, kShade);
        CHECK(narrow > 0 && std::abs(wide - narrow) * 100 < narrow);

        // A picture of the user's takes the place of the drawing, and one
        // that could not be read leaves what is there.
        opened.window.SetSamplePicture(test::SolidPicture(90, 60, test::kGreen));
        CHECK(CountOf(Shown(window, place), kPicture, 8) > 0);
        opened.window.SetSamplePicture({});
        CHECK(CountOf(Shown(window, place), kPicture, 8) > 0);

        // Defaults show in it like any other change. The shadow has grays
        // like the frame of the built-in look, so their number has to grow.
        const core::Color builtIn = core::PhotoStyle{}.background;
        const int grays = CountOf(Shown(window, place), builtIn, kShade);
        opened.Click(kDefaults);
        const std::vector<DWORD> reset = Shown(window, place);
        CHECK(CountOf(reset, kFrame, kShade) == 0);
        CHECK(CountOf(reset, builtIn, kShade) > grays + frame);
    });
    CHECK(ran);
}

TEST(PropertiesWindowsHaveRoomForTheirTextsInEveryLanguage) {
    for (const test::TestLanguage& language : test::LanguagesToFit()) {
        ui::strings::SetLanguage(&language.texts);
        Photos photos = OnePhoto();
        const bool ran = WithWindow(photos, [&](const Opened& opened) {
            test::CheckTextRoom(opened.window.hwnd(), L"photo properties in " + language.name);
        });
        CHECK(ran);
        Photos look = NoPhotoButALook();
        const bool ranLook = WithDefaultStyle(look, [&](const Opened& opened) {
            test::CheckTextRoom(opened.window.hwnd(), L"the default style in " + language.name);
        });
        CHECK(ranLook);
        ui::strings::SetLanguage(nullptr);
    }

    // And when the language changes under an open window.
    Photos photos = OnePhoto();
    const bool ran = WithWindow(photos, [](const Opened& opened) {
        test::CheckTextRoomAsLanguagesChange(opened.window.hwnd(), L"photo properties");
    });
    CHECK(ran);
    Photos look = NoPhotoButALook();
    const bool ranLook = WithDefaultStyle(look, [](const Opened& opened) {
        test::CheckTextRoomAsLanguagesChange(opened.window.hwnd(), L"the default style");
    });
    CHECK(ranLook);
}
