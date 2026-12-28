// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "contrast_theme.hpp"
#include "dark_palette.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/color_chooser.hpp"
#include "ui/crop_board.hpp"
#include "ui/help_window.hpp"
#include "ui/message_window.hpp"
#include "ui/options_window.hpp"
#include "ui/photo_manager.hpp"
#include "ui/progress_window.hpp"
#include "ui/properties_window.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;
namespace chrome = ui::chrome;

namespace {

// What a window has on the screen at a moment: its client area with the controls.
struct Shown {
    int width = 0;
    int height = 0;
    std::vector<DWORD> pixels;  // 0x00RRGGBB
};

Shown WhatIsShown(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    if (client.right <= 0 || client.bottom <= 0) {
        return {};
    }
    const test::Canvas canvas(client.right, client.bottom);
    // Of Windows, and not of the window, which would leave its controls out.
    const HDC dc = GetDCEx(window, nullptr, DCX_CACHE);
    BitBlt(canvas.dc(), 0, 0, client.right, client.bottom, dc, 0, 0, SRCCOPY);
    ReleaseDC(window, dc);
    return {client.right, client.bottom, canvas.Pixels()};
}

// Looks at the first window with a title that this thread shows, at the first moment when that
// window can have drawn something: when it has handled the first message that it got as a visible
// one. And once more when Windows has asked it for its background, which could wipe what is there.
// The controls are asked to paint only much later. One at a time.
class FirstLook {
public:
    FirstLook() {
        first_.reset();
        background_.reset();
        hook_ = SetWindowsHookExW(WH_CALLWNDPROCRET, Heard, nullptr, GetCurrentThreadId());
    }
    ~FirstLook() { UnhookWindowsHookEx(hook_); }
    FirstLook(const FirstLook&) = delete;
    FirstLook& operator=(const FirstLook&) = delete;

    static const std::optional<Shown>& first() { return first_; }
    static const std::optional<Shown>& background() { return background_; }
    // The border at the left, by which the window is resized. Nobody sees it later on.
    static COLORREF border() { return border_; }

private:
    static LRESULT CALLBACK Heard(int code, WPARAM wParam, LPARAM lParam) {
        const auto* call = reinterpret_cast<const CWPRETSTRUCT*>(lParam);
        const bool ofTheWindow =
            code >= 0 && (GetWindowLongPtrW(call->hwnd, GWL_STYLE) & WS_CAPTION) == WS_CAPTION &&
            IsWindowVisible(call->hwnd);
        if (ofTheWindow && !background_ && call->message == WM_ERASEBKGND) {
            background_ = WhatIsShown(call->hwnd);
        }
        if (ofTheWindow && !first_) {
            first_ = WhatIsShown(call->hwnd);
            RECT frame{};
            GetWindowRect(call->hwnd, &frame);
            const HDC dc = GetWindowDC(call->hwnd);
            border_ = GetPixel(dc, 1, (frame.bottom - frame.top) / 2);
            ReleaseDC(call->hwnd, dc);
        }
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }

    static inline std::optional<Shown> first_;
    static inline std::optional<Shown> background_;
    static inline COLORREF border_ = CLR_INVALID;
    HHOOK hook_ = nullptr;
};

// How many pixels of the two differ, or -1 if they do not have the same size.
int Unlike(const Shown& one, const Shown& other) {
    if (one.width != other.width || one.height != other.height) {
        return -1;
    }
    int count = 0;
    for (size_t i = 0; i < one.pixels.size(); ++i) {
        count += ((one.pixels[i] ^ other.pixels[i]) & 0xFFFFFF) != 0;
    }
    return count;
}

int Unlike(const Shown& shown, COLORREF color) {
    return static_cast<int>(std::ranges::count_if(
        shown.pixels, [color](DWORD pixel) { return test::ColorOfPixel(pixel) != color; }));
}

struct ManagerDelegate final : ui::PhotoManagerDelegate {
    void OnManagerCommand(ui::Command, std::vector<core::PhotoId>,
                          std::optional<core::PhotoId>) override {}
    void OnManagerMoved(std::vector<core::PhotoId>, int, bool) override {}
    void OnManagerDroppedOnDesktop(std::vector<core::PhotoId>, POINT) override {}
    void OnManagerFilesDropped(std::vector<std::wstring>, std::optional<core::PhotoId>) override {}
    void OnManagerOptionsChanged(const ui::ManagerOptions&) override {}
    void OnManagerSelectionChanged() override {}
    void OnManagerThumbnailNeeded(core::PhotoId, int) override {}
    bool IsDesktopWindow(HWND) const override { return false; }
    bool CanPastePhotos() const override { return false; }
    void OnManagerHelp(const wchar_t*) override {}
};

struct StyleDelegate final : ui::PropertiesDelegate {
    std::optional<core::PhotoStyle> StyleOf(core::PhotoId) const override { return style; }
    void ApplyStyle(core::PhotoId, const core::PhotoStyle& value) override { style = value; }
    void OnStylesChanged(const ui::PropertiesWindow&) override {}
    void OnStylesCommitted() override {}
    void OnEditorActivationChanged() override {}
    void OnEditorClosed() override {}
    core::PhotoStyle DefaultStyle() const override { return {}; }
    std::vector<core::Color> RecentColors() const override { return {}; }
    void OnColorChosen(core::Color) override {}

    core::PhotoStyle style;
};

struct BoardDelegate final : ui::CropBoardDelegate {
    void OnCropPictureNeeded(ui::CropBoardWindow&, const std::filesystem::path&,
                             int token) override {
        needed = token;
    }
    bool OnCropApplied(core::PhotoId, ui::PictureEdit) override { return true; }
    void OnCropOptionsChanged(const ui::CropBoardOptions&) override {}
    void OnCropLoadFailed(const std::wstring&) override {}
    void OnCropTooNarrow() override {}
    void OnCropHelp(const wchar_t*) override {}
    void OnEditorActivationChanged() override {}
    void OnEditorClosed() override {}

    int needed = 0;
};

// Opens a window and hands it on while it is open.
using Opened = std::function<void(HWND)>;
struct Opening {
    const wchar_t* name;
    std::function<void(const Opened&)> open;
    bool maximized = false;
};

std::vector<Opening> AllWindows() {
    const core::ScreenRect area = ui::WorkAreaAt({0, 0});
    const core::ScreenRect photo{area.left + 40, area.top + 40, area.left + 240, area.top + 240};
    const auto manager = [](bool maximized) {
        return [maximized](const Opened& opened) {
            ManagerDelegate delegate;
            ui::PhotoManagerWindow window(ui::ManagerOptions{}, delegate);
            CHECK(window.Open(600, 400, maximized, {{1, L"One"}, {2, L"Two"}, {3, L"Three"}}));
            opened(window.hwnd());
        };
    };
    const auto help = [](bool maximized) {
        return [maximized](const Opened& opened) {
            ui::HelpGeometry geometry;
            geometry.maximized = maximized;
            ui::HelpWindow window{geometry};
            CHECK(window.Open(L""));
            opened(window.hwnd());
        };
    };
    return {
        {L"the Photo Manager", manager(false)},
        {L"a maximized Photo Manager", manager(true), true},
        {L"the help", help(false)},
        {L"a maximized help", help(true), true},
        {L"the options",
         [](const Opened& opened) {
             ui::OptionsWindow window(core::Settings{}, {}, {{L"", L"English"}}, true, {}, {});
             CHECK(window.Open());
             opened(window.hwnd());
         }},
        {L"the properties",
         [photo, area](const Opened& opened) {
             StyleDelegate delegate;
             ui::PropertiesWindow window({1}, 1, delegate);
             CHECK(window.Open(photo, area));
             opened(window.hwnd());
         }},
        {L"the default style",
         [photo, area](const Opened& opened) {
             StyleDelegate delegate;
             ui::PropertiesWindow window({1}, 1, delegate, ui::PropertiesSubject::DefaultStyle);
             CHECK(window.Open(photo, area));
             opened(window.hwnd());
         }},
        {L"the Crop Board",
         [photo, area](const Opened& opened) {
             BoardDelegate delegate;
             ui::CropBoardWindow window(1, {0.1f, 0.1f, 0.5f, 0.5f}, ui::CropBoardOptions{},
                                        delegate);
             CHECK(window.Open(photo, area, true));
             window.DeliverPicture(delegate.needed, test::SolidPicture(300, 400, test::kGreen), 300,
                                   400);
             opened(window.hwnd());
         }},
        {L"the colors",
         [](const Opened& opened) {
             ui::ColorChooser window({}, {}, nullptr, nullptr);
             CHECK(window.Open(L"Title", RECT{100, 100, 500, 500}));
             opened(window.hwnd());
         }},
        {L"a message",
         [](const Opened& opened) {
             ui::MessageWindow window(ui::MessageIcon::None, ui::MessageButtons::YesNo, nullptr);
             CHECK(window.Open(L"Title", L"Text"));
             opened(window.hwnd());
         }},
        {L"the progress",
         [](const Opened& opened) {
             ui::ProgressWindow window(ui::strings::kProgressCaption, 3, [] {});
             CHECK(window.Open());
             opened(window.hwnd());
         }},
    };
}

}  // namespace

// Windows shows a window before anything is painted in it, white, and its controls paint one after
// another. On a slower computer the white was seen while the window opened, as boxes in the places
// of the controls, most of all in the dark palette.
TEST(WindowsOpenWithAllTheirControlsDrawn) {
    const bool ran = OnHiddenDesktop([] {
        const auto openAll = [](const std::wstring& palette) {
            for (const Opening& opening : AllWindows()) {
                const std::wstring name = opening.name + palette;
                PaintPending();
                const FirstLook look;
                opening.open([&](HWND window) {
                    const Shown opened = WhatIsShown(window);
                    // The ring around the control that has the keyboard comes when Windows wants
                    // it to be seen, and the caret comes and goes.
                    SendMessageW(window, WM_UPDATEUISTATE,
                                 MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
                    HideCaret(nullptr);
                    PaintPending();
                    const Shown painted = WhatIsShown(window);
                    REQUIRE(!painted.pixels.empty());
                    CHECK_FOR(Unlike(painted, chrome::CurrentPalette().base) > 1000, name);
                    CHECK_FOR(Unlike(opened, painted) == 0,
                              name + L": " + std::to_wstring(Unlike(opened, painted)));
                    for (const auto& shown : {FirstLook::first(), FirstLook::background()}) {
                        REQUIRE(shown.has_value() && !shown->pixels.empty());
                        // A maximized window has its size only now, and nothing is laid out for it.
                        const int unlike = opening.maximized
                                               ? Unlike(*shown, chrome::CurrentPalette().base)
                                               : Unlike(*shown, painted);
                        CHECK_FOR(unlike == 0, name + L" at first: " + std::to_wstring(unlike));
                    }
                    // Those of a maximized window are outside of the screen.
                    CHECK_FOR(
                        opening.maximized || FirstLook::border() == chrome::CurrentPalette().base,
                        name + L" at its border");
                });
            }
        };
        openAll(L", light");
        {
            const test::DarkPalette dark;
            openAll(L", dark");
        }
        const test::ContrastTheme theme;
        REQUIRE(theme.on());
        openAll(L", with a contrast theme");
    });
    CHECK(ran);
}
