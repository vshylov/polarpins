// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <windowsx.h>

#include <functional>
#include <set>
#include <vector>

#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "win/wheel_grab.hpp"
#include "win/window.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

// The keyboard and the mouse of these tests.
std::set<int> heldKeys;
POINT pointer;

constexpr win::WheelGrab::Input kInput{[](int key) { return heldKeys.contains(key); },
                                       [] { return pointer; }};

struct MouseMessage {
    UINT message;
    WPARAM wParam;
    int x;
    int y;
    bool operator==(const MouseMessage&) const = default;
};

// Remembers what the mouse has told it.
class Listener final : public win::Window {
public:
    Listener() {
        RegisterWindowClass(L"PolarPinsTests.Listener", 0, nullptr);
        CreateNative(L"PolarPinsTests.Listener", WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, WS_POPUP,
                     nullptr);
    }

    void ShowAt(int x, int y, int width, int height) {
        SetWindowPos(hwnd(), HWND_TOP, x, y, width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }

    // Everything posted to it so far.
    std::vector<MouseMessage> Heard() {
        MSG message;
        while (PeekMessageW(&message, hwnd(), 0, 0, PM_REMOVE)) {
            DispatchMessageW(&message);
        }
        return heard_;
    }

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override {
        if (message == WM_MOUSEWHEEL || message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN) {
            heard_.push_back({message, wParam, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
            return 0;
        }
        return Window::OnMessage(message, wParam, lParam);
    }

private:
    std::vector<MouseMessage> heard_;
};

bool WithHeldKeys(std::set<int> keys, const std::function<void()>& body) {
    return OnHiddenDesktop([&] {
        heldKeys = std::move(keys);
        pointer = {100, 150};
        body();
        heldKeys.clear();
    });
}

RECT BoundsOf(HWND window) {
    RECT bounds{};
    GetWindowRect(window, &bounds);
    return bounds;
}

bool IsRect(const RECT& rect, int left, int top, int right, int bottom) {
    const RECT expected{left, top, right, bottom};
    return EqualRect(&rect, &expected) != FALSE;
}

// Lets the timer of the grab work until the grab ends or the time is up.
void Wait(const win::WheelGrab& grab, ULONGLONG milliseconds) {
    const ULONGLONG end = GetTickCount64() + milliseconds;
    while (grab.active() && GetTickCount64() < end) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            DispatchMessageW(&message);
        }
        Sleep(5);
    }
}

constexpr ULONGLONG kSeveralChecksMs = 350;
constexpr ULONGLONG kLongEnoughMs = 3000;

}  // namespace

TEST(WheelGrabLiesUnseenUnderThePointer) {
    const bool ran = WithHeldKeys({VK_CONTROL}, [] {
        Listener window;
        win::WheelGrab grab(kInput);
        CHECK(!grab.active());
        const HWND activeBefore = GetActiveWindow();

        grab.Take(window.hwnd(), VK_CONTROL, {100, 150}, 10);
        CHECK(grab.active());
        const HWND hwnd = grab.hwnd();
        CHECK(IsWindowVisible(hwnd));
        CHECK(IsRect(BoundsOf(hwnd), 90, 140, 111, 161));
        CHECK(WindowFromPoint({90, 140}) == hwnd && WindowFromPoint({110, 160}) == hwnd);
        CHECK(WindowFromPoint({89, 150}) != hwnd && WindowFromPoint({100, 161}) != hwnd);

        // Almost transparent: the mouse would go through it otherwise.
        BYTE alpha = 0;
        DWORD flags = 0;
        CHECK(GetLayeredWindowAttributes(hwnd, nullptr, &alpha, &flags));
        CHECK(flags == LWA_ALPHA && alpha == 1);
        CHECK((GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0);

        // It leaves the active window alone, also when it is pressed.
        CHECK(GetActiveWindow() == activeBefore);
        CHECK(SendMessageW(hwnd, WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE);

        // Taken again, it follows the pointer.
        grab.Take(window.hwnd(), VK_CONTROL, {105, 145}, 10);
        CHECK(grab.hwnd() == hwnd);
        CHECK(IsRect(BoundsOf(hwnd), 95, 135, 116, 156));

        grab.Release();
        CHECK(!grab.active());
        CHECK(!IsWindow(hwnd));
        grab.Release();  // nothing to release
    });
    CHECK(ran);
}

TEST(WheelGrabGivesTheWheelToItsWindow) {
    const bool ran = WithHeldKeys({VK_CONTROL}, [] {
        Listener window;
        Listener other;
        win::WheelGrab grab(kInput);
        const auto roll = [&grab](int delta, WPARAM keys, int x, int y) {
            SendMessageW(grab.hwnd(), WM_MOUSEWHEEL, MAKEWPARAM(keys, delta), MAKELPARAM(x, y));
        };
        grab.Take(window.hwnd(), VK_CONTROL, {100, 150}, 10);
        roll(WHEEL_DELTA, MK_CONTROL, 101, 152);
        // The position stays that on the screen, here on a monitor to the left
        // of the main one and above it.
        roll(-30, MK_CONTROL | MK_SHIFT, -700, -20);
        SendMessageW(grab.hwnd(), WM_MOUSEHWHEEL, MAKEWPARAM(MK_CONTROL, WHEEL_DELTA), 0);

        const std::vector<MouseMessage> expected{
            {WM_MOUSEWHEEL, MAKEWPARAM(MK_CONTROL, WHEEL_DELTA), 101, 152},
            {WM_MOUSEWHEEL, MAKEWPARAM(MK_CONTROL | MK_SHIFT, -30), -700, -20}};
        CHECK(window.Heard() == expected);

        // Only the one that has taken the wheel last.
        grab.Take(other.hwnd(), VK_CONTROL, {100, 150}, 10);
        roll(WHEEL_DELTA, MK_CONTROL, 100, 150);
        CHECK(window.Heard().size() == 2);
        CHECK(other.Heard().size() == 1);

        // A window that is gone hears nothing, and nothing breaks.
        other.Destroy();
        roll(WHEEL_DELTA, MK_CONTROL, 100, 150);
        CHECK(grab.active());
    });
    CHECK(ran);
}

TEST(WheelGrabEndsWithItsKey) {
    const bool ran = WithHeldKeys({VK_SHIFT}, [] {
        Listener window;
        win::WheelGrab grab(kInput);
        grab.Take(window.hwnd(), VK_CONTROL, {100, 150}, 10);  // another key is held
        CHECK(!grab.active());

        // Released before the window gets to a roll that was on its way.
        grab.Take(window.hwnd(), VK_SHIFT, {100, 150}, 10);
        CHECK(grab.active());
        heldKeys.clear();
        grab.Take(window.hwnd(), VK_SHIFT, {100, 150}, 10);
        CHECK(!grab.active());

        // Released, and the wheel is left alone: the grab finds out by itself.
        heldKeys = {VK_SHIFT};
        grab.Take(window.hwnd(), VK_SHIFT, {100, 150}, 10);
        Wait(grab, kSeveralChecksMs);
        CHECK(grab.active());
        heldKeys = {VK_CONTROL};
        Wait(grab, kLongEnoughMs);
        CHECK(!grab.active());
    });
    CHECK(ran);
}

TEST(WheelGrabEndsWhenThePointerGoesAway) {
    const bool ran = WithHeldKeys({VK_CONTROL}, [] {
        Listener window;
        win::WheelGrab grab(kInput);
        for (const POINT away :
             {POINT{89, 150}, POINT{111, 150}, POINT{100, 139}, POINT{100, 161}}) {
            pointer = {100, 150};
            grab.Take(window.hwnd(), VK_CONTROL, pointer, 10);
            pointer = away;
            Wait(grab, kLongEnoughMs);
            CHECK(!grab.active());
        }
        // A hand that is not quite still does not end it.
        pointer = {100, 150};
        grab.Take(window.hwnd(), VK_CONTROL, pointer, 10);
        pointer = {110, 140};
        Wait(grab, kSeveralChecksMs);
        CHECK(grab.active());
    });
    CHECK(ran);
}

TEST(WheelGrabPassesAPressToTheWindowUnderIt) {
    const bool ran = WithHeldKeys({VK_CONTROL}, [] {
        Listener window;
        Listener below;
        below.ShowAt(40, 60, 200, 200);
        win::WheelGrab grab(kInput);
        const auto press = [&](UINT message, WPARAM keys) {
            grab.Take(window.hwnd(), VK_CONTROL, {100, 150}, 10);
            CHECK(WindowFromPoint({100, 150}) == grab.hwnd());
            SendMessageW(grab.hwnd(), message, keys, MAKELPARAM(13, 8));  // at 103, 148
            CHECK(!grab.active());
        };
        press(WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL);
        press(WM_RBUTTONDOWN, MK_RBUTTON);
        const std::vector<MouseMessage> expected{{WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL, 63, 88},
                                                 {WM_RBUTTONDOWN, MK_RBUTTON, 63, 88}};
        CHECK(below.Heard() == expected);

        // With no window of the program there, the press has nowhere to go.
        below.Destroy();
        press(WM_LBUTTONDOWN, MK_LBUTTON);
        CHECK(window.Heard().empty());
    });
    CHECK(ran);
}
