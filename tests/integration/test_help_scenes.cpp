// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "app/language_catalog.hpp"
#include "app/resource.hpp"
#include "built_in_files.hpp"
#include "contrast_theme.hpp"
#include "core/help_page.hpp"
#include "core/screen_picture.hpp"
#include "core/window_look.hpp"
#include "render/help_pictures_ahead.hpp"
#include "render/title_bar.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "stray_frame_line.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/commands.hpp"
#include "ui/help_scenes.hpp"
#include "ui/menu_picture.hpp"
#include "ui/menus.hpp"
#include "ui/options_window.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/keyboard.hpp"
#include "ui/window_picture.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;
namespace chrome = polarpins::ui::chrome;

namespace {

ui::HelpSceneSetting Setting() {
    ui::HelpSceneSetting setting;
    setting.languages = {{L"", L"English"}};
    setting.trayIconOnLight = IDI_TRAY_ON_LIGHT;
    setting.trayIconOnDark = IDI_TRAY_ON_DARK;
    return setting;
}

// The colors of a picture as the screen has them.
COLORREF ColorAt(const core::PixelBuffer& image, int x, int y) {
    const std::uint32_t pixel = test::PixelAt(image, x, y);
    return RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF);
}

int AlphaAt(const core::PixelBuffer& image, int x, int y) {
    return static_cast<int>(test::PixelAt(image, x, y) >> 24);
}

// How many pixels of a part of a picture are far from a color.
int PixelsUnlike(const core::PixelBuffer& image, const core::PixelRect& part, COLORREF color) {
    int count = 0;
    for (int y = std::max(part.y, 0); y < std::min(part.y + part.height, image.height); ++y) {
        for (int x = std::max(part.x, 0); x < std::min(part.x + part.width, image.width); ++x) {
            count += test::Apart(ColorAt(image, x, y), color) > 60 ? 1 : 0;
        }
    }
    return count;
}

// While this lives, the palette of the program is the dark one or the light one.
class Palette {
public:
    explicit Palette(bool dark) : before_(chrome::UsesDarkPalette()) {
        chrome::UseDarkPalette(dark);
    }
    ~Palette() { chrome::UseDarkPalette(before_); }
    Palette(const Palette&) = delete;
    Palette& operator=(const Palette&) = delete;

private:
    bool before_;
};

// A window of the test that is the active one of its thread, with a control that has the
// keyboard: it counts what it is told about losing either.
class Working {
public:
    Working()
        : window_(CreateWindowExW(WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP | WS_VISIBLE, 40, 40,
                                  300, 200, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr)),
          field_(CreateWindowExW(0, L"Edit", L"", WS_CHILD | WS_VISIBLE, 10, 10, 200, 24, window_,
                                 nullptr, GetModuleHandleW(nullptr), nullptr)) {
        SetWindowSubclass(window_, Listen, 1, reinterpret_cast<DWORD_PTR>(this));
        SetWindowSubclass(field_, Listen, 1, reinterpret_cast<DWORD_PTR>(this));
        SetActiveWindow(window_);
        SetFocus(field_);
        PaintPending();
        lost_ = 0;
    }
    ~Working() { DestroyWindow(window_); }
    Working(const Working&) = delete;
    Working& operator=(const Working&) = delete;

    HWND hwnd() const { return window_; }
    bool StillWorks() const {
        return GetActiveWindow() == window_ && GetFocus() == field_ && lost_ == 0;
    }

private:
    static LRESULT CALLBACK Listen(HWND window, UINT message, WPARAM wParam, LPARAM lParam,
                                   UINT_PTR id, DWORD_PTR self) {
        auto* working = reinterpret_cast<Working*>(self);
        if ((message == WM_ACTIVATE && LOWORD(wParam) == WA_INACTIVE) ||
            (message == WM_NCACTIVATE && !wParam) || message == WM_KILLFOCUS) {
            ++working->lost_;
        }
        if (message == WM_NCDESTROY) {
            RemoveWindowSubclass(window, Listen, id);
        }
        return DefSubclassProc(window, message, wParam, lParam);
    }

    HWND window_;
    HWND field_;
    int lost_ = 0;
};

// The top-level windows of this thread that can be seen.
std::set<HWND> SeenWindows() {
    std::set<HWND> seen;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND window, LPARAM found) -> BOOL {
            if (IsWindowVisible(window)) {
                reinterpret_cast<std::set<HWND>*>(found)->insert(window);
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&seen));
    return seen;
}

// Counts the top-level windows of this thread that Windows shows while it lives, or those of
// every thread of the program. Windows tells of them when the thread next looks at its
// messages.
class ShownWindows {
public:
    enum class Of { ThisThread, EveryThread };

    explicit ShownWindows(Of threads = Of::ThisThread)
        : hook_(SetWinEventHook(
              EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr, OnShown, GetCurrentProcessId(),
              threads == Of::ThisThread ? GetCurrentThreadId() : 0, WINEVENT_OUTOFCONTEXT)) {
        count_ = 0;
    }
    ~ShownWindows() { UnhookWinEvent(hook_); }
    ShownWindows(const ShownWindows&) = delete;
    ShownWindows& operator=(const ShownWindows&) = delete;

    bool ok() const { return hook_ != nullptr; }
    int count() const {
        PaintPending();
        return count_;
    }

private:
    static void CALLBACK OnShown(HWINEVENTHOOK, DWORD, HWND window, LONG object, LONG, DWORD,
                                 DWORD) {
        if (object == OBJID_WINDOW && window && GetAncestor(window, GA_ROOT) == window) {
            ++count_;
        }
    }

    static inline int count_ = 0;
    HWINEVENTHOOK hook_;
};

// The pictures of a built-in page with the sizes that it says, by the name of the picture.
std::map<std::wstring, SIZE, std::less<>> SizesIn(const std::wstring& pageName) {
    std::map<std::wstring, SIZE, std::less<>> sizes;
    const core::HelpPage page = core::ReadHelpPage(test::BuiltInText(pageName));
    for (const core::HelpBlock& block : page.blocks) {
        if (block.kind == core::HelpBlockKind::Picture) {
            sizes.emplace(core::HelpSceneOf(block.picture),
                          SIZE{block.pictureWidth, block.pictureHeight});
        }
    }
    return sizes;
}

}  // namespace

TEST(HelpScenesAreDrawnInTheLightAndTheDarkPalette) {
    const bool ran = OnHiddenDesktop([] {
        const ui::HelpSceneSetting setting = Setting();
        REQUIRE(ui::HelpScenes().size() == 13);
        std::map<std::wstring, core::PixelBuffer, std::less<>> light;
        for (const bool dark : {false, true}) {
            const Palette palette(dark);
            for (const ui::HelpScene& scene : ui::HelpScenes()) {
                const std::wstring what = std::wstring(scene.name) + (dark ? L" dark" : L" light");
                const core::PixelBuffer picture = ui::DrawHelpScene(scene.name, nullptr, setting);
                REQUIRE(!picture.empty());
                CHECK_FOR(picture.width >= 100 && picture.height >= 100, what);
                // Nothing empty is left below and to the right of what the picture shows, and
                // its middle is not empty.
                int inLastRow = 0;
                int inLastColumn = 0;
                for (int x = 0; x < picture.width; ++x) {
                    inLastRow += AlphaAt(picture, x, picture.height - 1) != 0 ? 1 : 0;
                }
                for (int y = 0; y < picture.height; ++y) {
                    inLastColumn += AlphaAt(picture, picture.width - 1, y) != 0 ? 1 : 0;
                }
                CHECK_FOR(inLastRow > 0 && inLastColumn > 0, what);
                CHECK_FOR(AlphaAt(picture, picture.width / 2, picture.height / 2) == 255, what);
                if (!dark) {
                    light.emplace(scene.name, picture);
                    continue;
                }
                // A window and a menu are dark in the dark palette. Photos on the desktop are
                // the same in both.
                const core::PixelBuffer& other = light.at(std::wstring(scene.name));
                const bool same = other.width == picture.width && other.pixels == picture.pixels;
                const bool photos = scene.name == L"photo_wnds" || scene.name == L"photo_wnd_grip";
                CHECK_FOR(same == photos, what);
            }
        }
        CHECK(ui::DrawHelpScene(L"no_such_picture", nullptr, setting).empty());
        CHECK(ui::DrawHelpScene(L"", nullptr, setting).empty());
    });
    CHECK(ran);
}

// The help has its pictures drawn while the user reads it: the window that they work in stays
// the active one and keeps the keyboard, and no window appears.
TEST(HelpScenesShowNoWindowAndTakeNothingFromTheWindowInUse) {
    const bool ran = OnHiddenDesktop([] {
        const ui::HelpSceneSetting setting = Setting();
        const Working working;
        REQUIRE(working.StillWorks());
        const std::set<HWND> seenBefore = SeenWindows();
        const ShownWindows shown;
        REQUIRE(shown.ok());
        for (const ui::HelpScene& scene : ui::HelpScenes()) {
            const core::PixelBuffer picture =
                ui::DrawHelpScene(scene.name, working.hwnd(), setting);
            CHECK_FOR(!picture.empty(), scene.name);
            CHECK_FOR(working.StillWorks(), scene.name);
            CHECK_FOR(SeenWindows() == seenBefore, scene.name);
        }
        CHECK_EQ(shown.count(), 0);
        CHECK(working.StillWorks());
    });
    CHECK(ran);
}

// The help has the pictures near its page drawn on another thread, while the reader scrolls
// (render::HelpPicturesAhead). Windows are made there then, which are never shown either: the
// pictures are the same, and the window that the user works in on this thread keeps what it
// has.
TEST(HelpScenesDrawnOnAnotherThreadAreTheSameAndTakeNothingFromTheWindowInUse) {
    const bool ran = OnHiddenDesktop([] {
        constexpr UINT kMadeMessage = WM_APP + 6;
        const Working working;
        REQUIRE(working.StillWorks());
        const std::set<HWND> seenBefore = SeenWindows();
        const ShownWindows shown(ShownWindows::Of::EveryThread);
        REQUIRE(shown.ok());
        std::vector<std::wstring> names;
        for (const ui::HelpScene& scene : ui::HelpScenes()) {
            names.emplace_back(scene.name);
        }
        const DWORD own = GetCurrentThreadId();
        std::atomic<int> drawnHere = 0;
        render::HelpPicturesAhead ahead(
            [&drawnHere, own, beside = working.hwnd(),
             setting =
                 std::make_shared<const ui::HelpSceneSetting>(Setting())](std::wstring_view name) {
                drawnHere += GetCurrentThreadId() == own ? 1 : 0;
                return ui::DrawHelpScene(name, beside, *setting);
            },
            working.hwnd(), kMadeMessage);
        ahead.Want(names);
        // The thread of the window goes on meanwhile, as that of the help does.
        const ULONGLONG end = GetTickCount64() + 60000;
        const auto allMade = [&] {
            return std::ranges::all_of(names,
                                       [&](const std::wstring& name) { return ahead.Has(name); });
        };
        while (!allMade() && GetTickCount64() < end) {
            PaintPending();
            CHECK(working.StillWorks());
            Sleep(5);
        }
        REQUIRE(allMade());
        CHECK_EQ(drawnHere.load(), 0);
        CHECK(working.StillWorks());
        CHECK(SeenWindows() == seenBefore);
        CHECK_EQ(shown.count(), 0);
        for (const std::wstring& name : names) {
            const std::optional<core::PixelBuffer> made = ahead.Take(name);
            REQUIRE(made.has_value());
            const core::PixelBuffer here = ui::DrawHelpScene(name, working.hwnd(), Setting());
            CHECK_FOR(!made->empty() && made->width == here.width && made->pixels == here.pixels,
                      name);
        }
    });
    CHECK(ran);
}

// The thread that draws the pictures ahead may be asked for one more while the help window
// closes. A window that is gone has no scale to draw a picture at: there is none then.
TEST(HelpSceneIsNotDrawnBesideAWindowThatIsGone) {
    const bool ran = OnHiddenDesktop([] {
        const HWND gone = CreateWindowExW(WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP, 0, 0, 10, 10,
                                          nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        REQUIRE(gone != nullptr);
        const ui::HelpSceneSetting setting = Setting();
        CHECK(!ui::DrawHelpScene(L"addphotos_menu", gone, setting).empty());
        DestroyWindow(gone);
        for (const ui::HelpScene& scene : ui::HelpScenes()) {
            CHECK_FOR(ui::DrawHelpScene(scene.name, gone, setting).empty(), scene.name);
        }
    });
    CHECK(ran);
}

TEST(HelpScenesHaveASizeInWholeLogicalPixels) {
    const bool ran = OnHiddenDesktop([] {
        const ui::HelpSceneSetting setting = Setting();
        const Working working;
        const int dpi = static_cast<int>(GetDpiForWindow(working.hwnd()));
        for (const ui::HelpScene& scene : ui::HelpScenes()) {
            const core::PixelBuffer picture =
                ui::DrawHelpScene(scene.name, working.hwnd(), setting);
            REQUIRE(!picture.empty());
            CHECK_FOR(picture.width * 96 % dpi == 0 && picture.height * 96 % dpi == 0, scene.name);
        }
    });
    CHECK(ran);
}

// The page draws the taskbar on at both sides of the picture of the menu of the notification
// icon, as high as the picture has it: 48 logical pixels, and they are the last of the picture.
// At 125% the picture ended with rows of nothing, which made its size whole in logical pixels,
// and its taskbar began four pixels above the one beside it. The page has these two colors too.
TEST(PictureOfTheMenuOfTheNotificationIconEndsWithItsTaskbar) {
    const bool ran = OnHiddenDesktop([] {
        const ui::HelpSceneSetting setting = Setting();
        for (const bool dark : {false, true}) {
            const Palette palette(dark);
            const Working working;
            const int dpi = static_cast<int>(GetDpiForWindow(working.hwnd()));
            const core::PixelBuffer picture =
                ui::DrawHelpScene(L"tray_icon_menu", working.hwnd(), setting);
            REQUIRE(!picture.empty());
            const int taskbar = MulDiv(48, dpi, 96);
            REQUIRE(picture.height > taskbar + 10);
            const COLORREF ofTheLook = dark ? RGB(42, 49, 73) : RGB(238, 243, 250);
            const COLORREF ground =
                chrome::CurrentPalette().highContrast ? GetSysColor(COLOR_WINDOW) : ofTheLook;
            // Its last column is beyond the clock, and above the taskbar it has nothing but the
            // end of the shadow of the menu.
            const int x = picture.width - 1;
            for (int y = picture.height - taskbar; y < picture.height; ++y) {
                REQUIRE(AlphaAt(picture, x, y) == 255);
                REQUIRE(ColorAt(picture, x, y) == ground);
            }
            CHECK(AlphaAt(picture, x, picture.height - taskbar - 1) < 255);
        }
    });
    CHECK(ran);
}

// The network and the volume beside the icon are letters of a font of symbols, and Windows 10 has
// another one than Windows 11. In the font that it lacks each came out as the narrow box of a
// missing letter, a quarter as wide as the symbol.
TEST(PictureOfTheTaskbarHasTheSymbolsOfTheNetworkAndTheVolume) {
    const bool ran = OnHiddenDesktop([] {
        const ui::HelpSceneSetting setting = Setting();
        const Palette palette(false);
        const Working working;
        const int dpi = static_cast<int>(GetDpiForWindow(working.hwnd()));
        const core::PixelBuffer picture =
            ui::DrawHelpScene(L"tray_icon_menu", working.hwnd(), setting);
        REQUIRE(!picture.empty());
        const auto px = [dpi](int logical) { return MulDiv(logical, dpi, 96); };
        const COLORREF ground = ColorAt(picture, picture.width - 1, picture.height - 1);
        // Each has a place of 26 logical pixels, the first one 136 from the right edge.
        for (const int fromRight : {136, 110}) {
            int first = 0;
            int last = -1;
            for (int x = 0; x < px(26); ++x) {
                const core::PixelRect column{picture.width - px(fromRight) + x,
                                             picture.height - px(40), 1, px(32)};
                if (PixelsUnlike(picture, column, ground) > 0) {
                    first = last < 0 ? x : first;
                    last = x;
                }
            }
            CHECK_FOR(last - first + 1 >= px(10),
                      std::to_wstring(fromRight) + L": " + std::to_wstring(last - first + 1));
        }
    });
    CHECK(ran);
}

// The taskbar of a contrast theme has the ground of the theme, which is light in some of them:
// "High Contrast White" of Windows 10, and "Desert" of Windows 11. The icon of the program for a
// dark taskbar is white, and on such a one nobody saw it.
TEST(PictureOfTheTaskbarHasAnIconThatIsSeenOnTheGroundOfAContrastTheme) {
    const bool ran = OnHiddenDesktop([] {
        const test::ContrastTheme theme;
        REQUIRE(theme.on());
        const ui::HelpSceneSetting setting = Setting();
        const Working working;
        const int dpi = static_cast<int>(GetDpiForWindow(working.hwnd()));
        const core::PixelBuffer picture =
            ui::DrawHelpScene(L"tray_icon_menu", working.hwnd(), setting);
        REQUIRE(!picture.empty());
        const auto px = [dpi](int logical) { return MulDiv(logical, dpi, 96); };
        const COLORREF ground = ColorAt(picture, picture.width - 1, picture.height - 1);
        CHECK(ground == GetSysColor(COLOR_WINDOW));
        // The left half of the icon: the pointer has its tip in the middle and covers the rest.
        const core::PixelRect half{picture.width - px(166 + 8), picture.height - px(24 + 8), px(8),
                                   px(16)};
        CHECK(PixelsUnlike(picture, half, ground) >= px(16));
    });
    CHECK(ran);
}

// Below the tiles that are being selected the list goes on in its own color. It had that of the
// first pixel of the tiles, and with a contrast theme on Windows 10 that is the line around the
// first one, which is selected: white below the tiles on a black list, and the other way around.
TEST(PictureOfSeveralSelectedPhotosGoesOnInTheColorOfTheList) {
    const bool ran = OnHiddenDesktop([] {
        const ui::HelpSceneSetting setting = Setting();
        const Working working;
        for (const bool dark : {false, true}) {
            const Palette palette(dark);
            const core::PixelBuffer picture =
                ui::DrawHelpScene(L"mass_operations", working.hwnd(), setting);
            REQUIRE(!picture.empty());
            CHECK(ColorAt(picture, 0, picture.height - 1) == chrome::CurrentPalette().field);
        }
    });
    CHECK(ran);
}

// A picture has its place on the page before it is drawn: the page says how large it is, in
// each language. The windows are as wide as their texts and the menus as their items, at any
// scale, so the sizes of a page are near those that come out and need not be the same.
TEST(HelpScenesAreAboutAsLargeAsThePagesSayInEveryLanguage) {
    const bool ran = OnHiddenDesktop([] {
        const test::ScratchFolder folder;
        const app::LanguageCatalog catalog(folder.path() / L"no languages here");
        ui::HelpSceneSetting setting;
        setting.languages = catalog.List();
        REQUIRE(setting.languages.size() == 14);
        const Working working;
        const float scale = static_cast<float>(GetDpiForWindow(working.hwnd())) / 96.0f;
        for (const ui::strings::LanguageChoice& language : setting.languages) {
            catalog.Activate(language.id);
            setting.language = language.id;
            const std::wstring page = ui::strings::kHelpPage.str();
            const std::map<std::wstring, SIZE, std::less<>> said = SizesIn(page);
            CHECK_FOR(said.size() == ui::HelpScenes().size(), page);
            // The menus are in the font of Windows. A Windows in English that has no font
            // of a language linked to its own, as that of Windows Sandbox, writes a menu in
            // that language with other letters than a Windows in the language does, or with
            // none, and the menu is as wide as those.
            const bool ownLetters = ui::strings::FontFamily()[0] != L'\0';
            for (const ui::HelpScene& scene : ui::HelpScenes()) {
                const auto expected = said.find(scene.name);
                const bool menu = scene.name.ends_with(L"_menu") || scene.name == L"photo_crop";
                if (expected == said.end() || (menu && ownLetters)) {
                    continue;
                }
                const core::PixelBuffer picture =
                    ui::DrawHelpScene(scene.name, working.hwnd(), setting);
                REQUIRE(!picture.empty());
                const float width = static_cast<float>(picture.width) / scale;
                const float height = static_cast<float>(picture.height) / scale;
                const auto about = [](float drawn, LONG told) {
                    return std::abs(drawn - static_cast<float>(told)) <=
                           std::max(16.0f, static_cast<float>(told) * 0.1f);
                };
                CHECK_FOR(about(width, expected->second.cx) && about(height, expected->second.cy),
                          page + L" " + std::wstring(scene.name) + L": " + std::to_wstring(width) +
                              L" by " + std::to_wstring(height));
            }
        }
        catalog.Activate(L"");
    });
    CHECK(ran);
}

TEST(PictureOfAWindowHasItsTitleBarAndItsShadowAndTheWindowIsNeverSeen) {
    const bool ran = OnHiddenDesktop([] {
        const Working working;
        ui::OptionsWindow window(core::Settings{}, {}, {{L"", L"English"}}, true, {}, {});
        const POINT at{200, 200};
        window.KeepHidden();
        REQUIRE(window.keptHidden() && window.Open(&at));
        CHECK(!IsWindowVisible(window.hwnd()));
        CHECK(working.StillWorks());

        const core::PixelBuffer picture = ui::PictureOfWindow(window.hwnd());
        REQUIRE(!picture.empty());
        CHECK(!IsWindowVisible(window.hwnd()));
        CHECK(working.StillWorks());

        // The window as it is seen, without the frame at its sides that nobody sees, and the
        // room for its shadow around it.
        const UINT dpi = GetDpiForWindow(window.hwnd());
        const float scale = static_cast<float>(dpi) / 96.0f;
        const int margin = core::ShadowMargin(scale);
        const int line = core::FrameLineFor(dpi);
        RECT outer{};
        RECT client{};
        GetWindowRect(window.hwnd(), &outer);
        GetClientRect(window.hwnd(), &client);
        MapWindowPoints(window.hwnd(), nullptr, reinterpret_cast<POINT*>(&client), 2);
        const int border = client.left - outer.left;
        const int unseen = border - line;
        const int width = outer.right - outer.left - 2 * unseen;
        const int height = outer.bottom - outer.top - unseen;
        CHECK_EQ(picture.width, width + 2 * margin);
        CHECK_EQ(picture.height, height + 2 * margin);
        // Nothing is in the corner of the picture, a shadow is under the window, and the
        // window itself is opaque.
        CHECK(AlphaAt(picture, 0, 0) == 0);
        CHECK(AlphaAt(picture, margin + width / 2, margin + height + 2) > 0);
        CHECK(AlphaAt(picture, margin + width / 2, margin + height + 2) < 255);
        CHECK(AlphaAt(picture, margin + width / 2, margin + height / 2) == 255);
        // The corner of the window is round.
        CHECK(AlphaAt(picture, margin, margin) < 255);

        // The title bar has the color of the bars of the program, with the title on it and
        // the symbol to close the window, and no other button: the window is a dialog.
        const chrome::Palette palette = chrome::CurrentPalette();
        const int titleHeight = client.top - outer.top;
        const core::TitleBarParts parts =
            core::LayOutTitleBar(width, titleHeight, dpi, border, core::TitleButtons::Close, false);
        const auto inBar = [&](core::PixelRect part) {
            part.x += margin;
            part.y += margin;
            return part;
        };
        CHECK(test::Apart(ColorAt(picture, margin + width / 2, margin + titleHeight / 2),
                          palette.base) <= 2);
        CHECK(PixelsUnlike(picture, inBar(parts.close.symbol), palette.base) >=
              parts.close.symbol.width);
        const core::PixelRect title{parts.textLeft, 2,
                                    parts.textLeft + 40 * static_cast<int>(scale), titleHeight - 4};
        CHECK(PixelsUnlike(picture, inBar(title), palette.base) > 20);
        const core::PixelRect between{parts.close.symbol.x - 3 * parts.close.symbol.width, 3,
                                      2 * parts.close.symbol.width, titleHeight - 6};
        CHECK(PixelsUnlike(picture, inBar(between), palette.base) == 0);

        // Below the title bar the picture is what the window prints of itself, each control at its
        // place. Its edges, where the corners are cut round and the line lies, are left out.
        const test::Canvas canvas(outer.right - outer.left, outer.bottom - outer.top);
        SendMessageW(window.hwnd(), WM_PRINT, reinterpret_cast<WPARAM>(canvas.dc()),
                     PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND | PRF_CHILDREN);
        const std::vector<DWORD> printed = canvas.Pixels();
        const int edge = static_cast<int>(std::ceil(8 * scale)) + line + 1;
        int unlike = 0;
        for (int y = titleHeight + edge; y < height - edge; ++y) {
            for (int x = edge; x < width - edge; ++x) {
                const DWORD pixel = printed[static_cast<size_t>(y) * canvas.width() + x + unseen];
                unlike +=
                    ((pixel ^ test::PixelAt(picture, margin + x, margin + y)) & 0xFFFFFF) != 0;
            }
        }
        CHECK_EQ(unlike, 0);

        // A part of a control of the window is what the window draws there.
        const HWND child = GetWindow(window.hwnd(), GW_CHILD);
        REQUIRE(child != nullptr);
        const core::PixelBuffer part = ui::PictureOfPart(window.hwnd(), child, {0, 0, 30, 20});
        CHECK(part.width == 30 && part.height == 20);
        CHECK(AlphaAt(part, 5, 5) == 255);
        CHECK(ui::PictureOfPart(window.hwnd(), child, {-5000, 0, -4000, 20}).empty());
        CHECK(ui::PictureOfPart(window.hwnd(), nullptr, {0, 0, 30, 20}).empty());
        CHECK(ui::PictureOfWindow(nullptr).empty());
        CHECK(working.StillWorks());
    });
    CHECK(ran);
}

// Windows prints a light line with the frame of a window. In a program that was started at another
// display scale it lies a row higher or lower, and it was seen in the pictures: under the menu bar
// of a window, and at 200% under the title bar of a dialog, on the first row of its client area.
// The row where it usually is stayed black in the light palette and in a contrast theme.
TEST(PictureOfAWindowHasNoLineOfTheFrameThatWindowsPrints) {
    const bool ran = OnHiddenDesktop([] {
        const ui::HelpSceneSetting setting = Setting();
        const Working working;
        const auto draw = [&](const wchar_t* scene) {
            return ui::DrawHelpScene(scene, working.hwnd(), setting);
        };
        constexpr const wchar_t* kWithAMenuBar[] = {L"photomanager_wnd", L"cropboard_wnd"};
        if (!chrome::CurrentPalette().highContrast) {
            for (const bool dark : {false, true}) {
                const Palette palette(dark);
                for (const wchar_t* scene : {kWithAMenuBar[0], kWithAMenuBar[1], L"properties_wnd",
                                             L"defaultstyle_wnd", L"options_wnd"}) {
                    const core::PixelBuffer usual = draw(scene);
                    REQUIRE(!usual.empty());
                    for (const int row : {-2, 0}) {
                        const test::StrayFrameLine line(row);
                        REQUIRE(line.on());
                        const core::PixelBuffer picture = draw(scene);
                        CHECK(line.drawn() > 0);
                        CHECK_FOR(picture.width == usual.width && picture.pixels == usual.pixels,
                                  std::wstring(scene) + L", " + std::to_wstring(row) +
                                      (dark ? L", dark" : L", light"));
                    }
                }
            }
        }
        // In a contrast theme Windows draws the menu bar. The usual row has the color of the bar,
        // which is asked some rows higher: without a real theme its last row is a shade darker.
        const test::ContrastTheme theme;
        REQUIRE(theme.on());
        for (const wchar_t* scene : kWithAMenuBar) {
            const core::PixelBuffer usual = draw(scene);
            const test::StrayFrameLine line(0);
            const core::PixelBuffer picture = draw(scene);
            REQUIRE(!usual.empty() && picture.width == usual.width &&
                    picture.height == usual.height);
            const int x =
                picture.width -
                core::ShadowMargin(static_cast<float>(GetDpiForWindow(working.hwnd())) / 96.0f) -
                30;
            int unlike = 0;
            for (int y = 0; y < picture.height; ++y) {
                if (ColorAt(picture, x, y) != ColorAt(usual, x, y)) {
                    ++unlike;
                    CHECK_FOR(ColorAt(picture, x, y) == ColorAt(picture, x, y - 6), scene);
                }
            }
            CHECK_FOR(unlike <= 1, scene);
        }
    });
    CHECK(ran);
}

TEST(WindowKeptHiddenNotesTheControlThatWouldHaveTheKeyboard) {
    const bool ran = OnHiddenDesktop([] {
        const Working working;
        ui::OptionsWindow window(core::Settings{}, {}, {{L"", L"English"}}, true, {}, {});
        const POINT at{200, 200};
        window.KeepHidden();
        REQUIRE(window.Open(&at));
        // One control of the window is drawn as with the keyboard, and has it no more than
        // the others.
        int noted = 0;
        for (HWND child = GetWindow(window.hwnd(), GW_CHILD); child;
             child = GetWindow(child, GW_HWNDNEXT)) {
            noted += ui::HasKeyboard(child) ? 1 : 0;
            CHECK(GetFocus() != child);
        }
        CHECK_EQ(noted, 1);
        CHECK(working.StillWorks());

        // A control that has the keyboard is one, and no window is none.
        const HWND field = GetFocus();
        CHECK(ui::HasKeyboard(field));
        CHECK(!ui::HasKeyboard(working.hwnd()));
        CHECK(!ui::HasKeyboard(nullptr));
        ui::NoteKeyboard(working.hwnd(), working.hwnd());
        ui::NoteKeyboard(nullptr, field);
        ui::NoteKeyboard(window.hwnd(), nullptr);
        for (HWND child = GetWindow(window.hwnd(), GW_CHILD); child;
             child = GetWindow(child, GW_HWNDNEXT)) {
            CHECK(!ui::HasKeyboard(child));
        }
    });
    CHECK(ran);
}

TEST(MenuIsDrawnAsItIsLaidOutWithTheItemUnderThePointerMarked) {
    const bool ran = OnHiddenDesktop([] {
        ui::MenuState state;
        state.canPaste = true;
        const win::UniqueMenu menu = ui::MakeTrayMenu(state);
        REQUIRE(menu != nullptr);
        constexpr UINT kDpi = 96;
        const core::MenuLook look = core::MenuLookFor(kDpi, false);
        const auto pointed = static_cast<UINT>(ui::Command::AddPhotos);
        for (const bool dark : {false, true}) {
            const Palette palette(dark);
            const COLORREF ground = dark ? RGB(0x2B, 0x2B, 0x2B) : RGB(0xF9, 0xF9, 0xF9);
            const COLORREF highlight = dark ? RGB(0x35, 0x35, 0x35) : RGB(0xF0, 0xF0, 0xF0);
            const COLORREF separator = dark ? RGB(0x3E, 0x3E, 0x3E) : RGB(0xD7, 0xD7, 0xD7);
            const ui::MenuPicture drawn = ui::DrawMenu(menu.get(), pointed, kDpi);
            REQUIRE(!drawn.pixels.empty());
            // Nine commands and four separators, as high as Windows 11 has them.
            CHECK_EQ(drawn.pixels.height,
                     2 * look.frame + 9 * look.itemHeight + 4 * look.separatorHeight);
            CHECK(drawn.pixels.width > look.textLeft + look.textRight + 40);
            CHECK(AlphaAt(drawn.pixels, 0, 0) == 255);
            CHECK(test::Apart(ColorAt(drawn.pixels, 2, 2), ground) <= 2);

            // The third item is "Add photos...": the mark lies on it, and on no other.
            REQUIRE(drawn.pointed.has_value());
            const int top = look.frame + look.itemHeight + look.separatorHeight;
            CHECK(drawn.pointed->y > top && drawn.pointed->y < top + look.itemHeight);
            const int right = drawn.pixels.width - look.highlightInset - 6;
            CHECK(test::Apart(ColorAt(drawn.pixels, right, drawn.pointed->y), highlight) <= 2);
            CHECK(test::Apart(ColorAt(drawn.pixels, right, look.frame + look.itemHeight / 2),
                              highlight) > 2);
            // The line of the first separator.
            CHECK(test::Apart(ColorAt(drawn.pixels, drawn.pixels.width / 2,
                                      look.frame + look.itemHeight + look.separatorLine),
                              separator) <= 2);
            // The texts begin where the menus of Windows have them.
            const core::PixelRect before{look.highlightInset + 6, look.frame, look.textLeft - 16,
                                         look.itemHeight};
            CHECK(PixelsUnlike(drawn.pixels, before, ground) == 0);
            const core::PixelRect first{look.textLeft, look.frame, 60, look.itemHeight};
            CHECK(PixelsUnlike(drawn.pixels, first, ground) > 30);

            // Without the pointer nothing is marked.
            const ui::MenuPicture plain = ui::DrawMenu(menu.get(), 0, kDpi);
            CHECK(!plain.pointed.has_value());
            CHECK(plain.pixels.width == drawn.pixels.width);
            CHECK(test::Apart(ColorAt(plain.pixels, right, drawn.pointed->y), highlight) > 2 ||
                  dark);
        }
        // A larger scale is a larger menu, and no menu is no picture.
        const ui::MenuPicture large = ui::DrawMenu(menu.get(), 0, 192);
        const core::MenuLook twice = core::MenuLookFor(192, false);
        CHECK_EQ(large.pixels.height,
                 2 * twice.frame + 9 * twice.itemHeight + 4 * twice.separatorHeight);
        CHECK(ui::DrawMenu(nullptr, 0, kDpi).pixels.empty());
    });
    CHECK(ran);
}

TEST(TitleBarIsDrawnWithItsTitleAndTheSymbolsOfItsButtons) {
    const bool ran = OnHiddenDesktop([] {
        constexpr int kWidth = 506;
        constexpr int kHeight = 31;
        constexpr UINT kDpi = 96;
        const COLORREF ground = RGB(0xF3, 0xF3, 0xF3);
        const COLORREF ink = RGB(0, 0, 0);
        const COLORREF pale = RGB(0xA0, 0xA0, 0xA0);
        render::TitleBar bar;
        bar.title = L"Photo Manager";
        bar.font = L"Segoe UI";
        bar.ground = ground;
        bar.text = RGB(0x1B, 0x1B, 0x1B);
        bar.symbol = ink;
        bar.paleSymbol = pale;
        const core::TitleBarParts parts =
            core::LayOutTitleBar(kWidth, kHeight, kDpi, 8, core::TitleButtons::All, false);
        const core::PixelBuffer drawn = render::DrawTitleBar(kWidth, kHeight, kDpi, parts, bar);
        REQUIRE(drawn.width == kWidth && drawn.height == kHeight);
        CHECK(AlphaAt(drawn, 0, 0) == 255);
        CHECK(ColorAt(drawn, 250, 15) == ground);

        // The title begins with the first pixels of its first letter where Windows has them,
        // and nothing is before it: the bar has no icon here.
        const core::PixelRect before{0, 0, parts.textLeft, kHeight};
        CHECK(PixelsUnlike(drawn, before, ground) == 0);
        const core::PixelRect firstColumn{parts.textLeft, 0, 1, kHeight};
        CHECK(PixelsUnlike(drawn, firstColumn, ground) >= 4);
        // Its letters stand on their line: nothing but the tail of a "g" is below it.
        const core::PixelRect below{parts.textLeft, parts.textBaseline, 40,
                                    kHeight - parts.textBaseline};
        CHECK(PixelsUnlike(drawn, below, ground) == 0);

        // The cross goes through its corners and its middle, the square is empty inside,
        // and the line is one row.
        const core::PixelRect& close = parts.close.symbol;
        CHECK(test::Apart(ColorAt(drawn, close.x, close.y), ink) < 60);
        CHECK(test::Apart(ColorAt(drawn, close.x + 4, close.y + 4), ink) < 60);
        CHECK(ColorAt(drawn, close.x + 5, close.y) == ground);
        const core::PixelRect& maximize = parts.maximize.symbol;
        CHECK(ColorAt(drawn, maximize.x + 5, maximize.y) == ink);
        CHECK(ColorAt(drawn, maximize.x + 5, maximize.y + 5) == ground);
        const core::PixelRect& minimize = parts.minimize.symbol;
        const int row = core::TitleBarLookFor(kDpi).minimizeLine;
        CHECK(ColorAt(drawn, minimize.x + 5, minimize.y + row) == ink);
        CHECK(ColorAt(drawn, minimize.x + 5, minimize.y + row - 1) == ground);
        CHECK(ColorAt(drawn, minimize.x + 5, minimize.y + row + 1) == ground);

        // A button that cannot be pressed has a pale symbol.
        bar.canMaximize = false;
        bar.canMinimize = false;
        const core::PixelBuffer disabled = render::DrawTitleBar(kWidth, kHeight, kDpi, parts, bar);
        CHECK(ColorAt(disabled, maximize.x + 5, maximize.y) == pale);
        CHECK(ColorAt(disabled, minimize.x + 5, minimize.y + row) == pale);
        CHECK(test::Apart(ColorAt(disabled, close.x + 4, close.y + 4), ink) < 60);

        // A title that is too long for its bar ends before the buttons.
        bar.title = std::wstring(200, L'W');
        const core::PixelBuffer longer = render::DrawTitleBar(kWidth, kHeight, kDpi, parts, bar);
        const core::PixelRect beside{parts.textRight, 0, minimize.x - parts.textRight, kHeight};
        CHECK(PixelsUnlike(longer, beside, ground) == 0);

        // With a contrast theme the buttons are boxes.
        bar.contrast = true;
        bar.box = RGB(0x20, 0x20, 0x20);
        bar.symbol = RGB(0xFF, 0xFF, 0xFF);
        const core::TitleBarParts boxed =
            core::LayOutTitleBar(kWidth, kHeight, kDpi, 8, core::TitleButtons::All, true);
        const core::PixelBuffer contrast = render::DrawTitleBar(kWidth, kHeight, kDpi, boxed, bar);
        CHECK(ColorAt(contrast, boxed.close.box.x + 2, boxed.close.box.y + 2) == bar.box);
        CHECK(ColorAt(contrast, boxed.minimize.box.x + 2, boxed.minimize.box.y + 2) == bar.box);
        CHECK(ColorAt(contrast, boxed.close.box.x - 1, boxed.close.box.y + 2) == ground);
        CHECK(PixelsUnlike(contrast, boxed.close.symbol, bar.box) > 8);

        CHECK(render::DrawTitleBar(0, kHeight, kDpi, parts, bar).empty());
        CHECK(render::DrawTitleBar(kWidth, 0, kDpi, parts, bar).empty());
    });
    CHECK(ran);
}

TEST(PointerOfWindowsIsDrawnWithItsTipAtThePoint) {
    core::PixelBuffer picture = test::SolidPicture(80, 80, 0xFF808080);
    REQUIRE(ui::DrawPointer(picture, {20, 20}, 1.0f));
    // The arrow goes down and to the right of its tip, and nothing is above or left of it.
    CHECK(test::PixelAt(picture, 10, 10) == 0xFF808080);
    CHECK(test::PixelAt(picture, 19, 30) == 0xFF808080);
    int changed = 0;
    for (int y = 20; y < 52; ++y) {
        for (int x = 20; x < 52; ++x) {
            changed += test::PixelAt(picture, x, y) != 0xFF808080 ? 1 : 0;
        }
    }
    CHECK(changed > 40);
}
