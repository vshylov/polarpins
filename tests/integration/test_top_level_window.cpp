// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "pointer_place.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/color_chooser.hpp"
#include "ui/help_window.hpp"
#include "ui/message_window.hpp"
#include "ui/options_window.hpp"
#include "ui/photo_manager.hpp"
#include "ui/properties_window.hpp"
#include "win/desktop.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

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

// Every place that a window with a title has had on this thread, also while it was hidden.
class PlacesOfWindows {
public:
    PlacesOfWindows() {
        places_.clear();
        hook_ = SetWindowsHookExW(WH_CALLWNDPROC, Noted, nullptr, GetCurrentThreadId());
    }
    ~PlacesOfWindows() { UnhookWindowsHookEx(hook_); }
    PlacesOfWindows(const PlacesOfWindows&) = delete;
    PlacesOfWindows& operator=(const PlacesOfWindows&) = delete;

    static const std::vector<RECT>& places() { return places_; }

private:
    static LRESULT CALLBACK Noted(int code, WPARAM wParam, LPARAM lParam) {
        const auto* call = reinterpret_cast<const CWPSTRUCT*>(lParam);
        if (code >= 0 && call->message == WM_WINDOWPOSCHANGED &&
            (GetWindowLongPtrW(call->hwnd, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) {
            RECT place{};
            GetWindowRect(call->hwnd, &place);
            places_.push_back(place);
        }
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }

    static inline std::vector<RECT> places_;
    HHOOK hook_ = nullptr;
};

}  // namespace

// A window has the display scale of the monitor that most of it lies on, also while it is hidden,
// and it is given its size before its place. If it waited for both at the pointer or at a photo
// near the edge of a monitor, it would lie mostly on the next one: with another scale there, its
// size and its place would be reckoned with the wrong one. A test has one monitor, so what is
// asked is whether the window ever reached out of the work area.
TEST(WindowsStayOnTheMonitorThatTheyOpenOnWhileTheyAreMade) {
    const bool ran = OnHiddenDesktop([] {
        const core::MonitorBounds monitor = win::PrimaryMonitor();
        const auto px = [&monitor](int logical) {
            return static_cast<int>(static_cast<float>(logical) * monitor.scale);
        };
        const core::ScreenRect area = ui::WorkAreaAt({monitor.x, monitor.y});
        const core::ScreenRect photo{area.right - 130, area.bottom - 130, area.right - 10,
                                     area.bottom - 10};
        const test::PointerPlace pointer;
        CHECK(pointer.placed());
        pointer.MoveTo({area.right - 10, area.bottom - 10});

        const auto openManager = [](int width, int height) {
            ManagerDelegate delegate;
            ui::PhotoManagerWindow window(ui::ManagerOptions{}, delegate);
            window.KeepHidden();
            return window.Open(width, height, false, {});
        };
        const std::pair<const char*, std::function<bool()>> windows[] = {
            {"the Photo Manager", [&] { return openManager(800, 600); }},
            // As it is remembered from a larger monitor.
            {"a Photo Manager larger than the screen",
             [&] { return openManager(area.width() * 2, area.height() * 2); }},
            {"the help",
             [] {
                 ui::HelpWindow window{ui::HelpGeometry{}};
                 window.KeepHidden();
                 return window.Open(L"");
             }},
            {"the settings",
             [] {
                 ui::OptionsWindow window(core::Settings{}, {}, {{L"", L"English"}}, true, {}, {});
                 window.KeepHidden();
                 return window.Open();
             }},
            {"a message",
             [] {
                 ui::MessageWindow window(ui::MessageIcon::None, ui::MessageButtons::Ok, nullptr);
                 window.KeepHidden();
                 return window.Open(L"Title", L"Text");
             }},
            {"a message beside a photo",
             [&] {
                 ui::MessageWindow window(ui::MessageIcon::None, ui::MessageButtons::Ok, nullptr);
                 window.KeepHidden();
                 return window.Open(L"Title", L"Text", &photo);
             }},
            {"Properties",
             [&] {
                 StyleDelegate delegate;
                 ui::PropertiesWindow window({1}, 1, delegate);
                 window.KeepHidden();
                 return window.Open(photo, area);
             }},
            {"the colors",
             [&] {
                 ui::ColorChooser window({}, {}, nullptr, nullptr);
                 window.KeepHidden();
                 return window.Open(L"Title", RECT{area.right - px(380), area.bottom - px(600),
                                                   area.right, area.bottom});
             }},
        };
        for (const auto& [name, open] : windows) {
            const PlacesOfWindows places;
            CHECK(open());
            CHECK(!PlacesOfWindows::places().empty());
            int outside = 0;
            for (const RECT& place : PlacesOfWindows::places()) {
                if (place.left < area.left || place.top < area.top || place.right > area.right ||
                    place.bottom > area.bottom) {
                    if (outside++ == 0) {
                        std::printf("%s was at %ld,%ld - %ld,%ld, outside of %d,%d - %d,%d\n", name,
                                    place.left, place.top, place.right, place.bottom, area.left,
                                    area.top, area.right, area.bottom);
                    }
                }
            }
            CHECK(outside == 0);
        }
    });
    CHECK(ran);
}
