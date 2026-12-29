// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "app/resource.hpp"
#include "icon_checks.hpp"
#include "test_framework.hpp"
#include "win/window_icons.hpp"

using namespace polarpins;
using test::ClassIcon;
using test::IconSide;
using test::WindowIcon;

namespace {

constexpr wchar_t kWindowClass[] = L"PolarPinsWindowIconTests";

// A top-level window with a title bar and a taskbar button, as those of the program have.
class Framed {
public:
    Framed() {
        static const bool registered = [] {
            WNDCLASSW windowClass{};
            windowClass.lpfnWndProc = DefWindowProcW;
            windowClass.hInstance = GetModuleHandleW(nullptr);
            windowClass.lpszClassName = kWindowClass;
            return RegisterClassW(&windowClass) != 0;
        }();
        if (registered) {
            hwnd_ =
                CreateWindowExW(WS_EX_APPWINDOW, kWindowClass, L"Icons", WS_OVERLAPPEDWINDOW, 0, 0,
                                300, 200, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        }
    }
    ~Framed() {
        if (hwnd_) {
            DestroyWindow(hwnd_);
        }
    }
    Framed(const Framed&) = delete;
    Framed& operator=(const Framed&) = delete;

    HWND get() const { return hwnd_; }

private:
    HWND hwnd_ = nullptr;
};

// The icon of the program, built into the tests as well, for the windows of one test.
class ProgramIcon {
public:
    ProgramIcon() { win::WindowIcons::SetSource(GetModuleHandleW(nullptr), IDI_APP); }
    ~ProgramIcon() { win::WindowIcons::SetSource(nullptr, 0); }
    ProgramIcon(const ProgramIcon&) = delete;
    ProgramIcon& operator=(const ProgramIcon&) = delete;
};

// What a taskbar hears: the windows whose buttons Windows has told it to draw again, which makes
// it fetch their icons.
struct TestShell {
    UINT hookMessage = RegisterWindowMessageW(L"SHELLHOOK");
    std::vector<HWND> redrawn;

    bool Redrew(HWND window) const { return std::ranges::find(redrawn, window) != redrawn.end(); }
};

TestShell* g_shell = nullptr;

LRESULT CALLBACK ShellProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (g_shell && message == g_shell->hookMessage) {
        if ((wParam & 0x7FFF) == HSHELL_REDRAW) {
            g_shell->redrawn.push_back(reinterpret_cast<HWND>(lParam));
        }
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

// Delivers what Windows has posted to the windows of this thread.
void DeliverPosted() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        DispatchMessageW(&message);
    }
}

using SetWindowFunction = BOOL(WINAPI*)(HWND);

SetWindowFunction User32Function(const char* name) {
    return reinterpret_cast<SetWindowFunction>(
        reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), name)));
}

// Runs the body on a desktop of its own, where a window of the test is the shell, as the
// taskbar of Explorer is on the desktop of the user. Without a shell and a task manager, which
// user32 sets with functions it does not document, Windows tells nobody about buttons.
bool WithTestShell(const std::function<void(TestShell&)>& body) {
    bool ran = false;
    const HDESK desktop =
        CreateDesktopW(L"PolarPinsShellTests", nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop) {
        return false;
    }
    std::thread([&] {
        if (!SetThreadDesktop(desktop)) {
            return;
        }
        WNDCLASSW shellClass{};
        shellClass.lpfnWndProc = ShellProc;
        shellClass.hInstance = GetModuleHandleW(nullptr);
        shellClass.lpszClassName = L"PolarPinsTestShell";
        RegisterClassW(&shellClass);
        const HWND shellWindow =
            CreateWindowExW(WS_EX_TOOLWINDOW, shellClass.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1,
                            nullptr, nullptr, shellClass.hInstance, nullptr);
        const SetWindowFunction setShell = User32Function("SetShellWindow");
        const SetWindowFunction setTaskman = User32Function("SetTaskmanWindow");
        TestShell shell;
        if (shellWindow && setShell && setTaskman && setShell(shellWindow) &&
            setTaskman(shellWindow) && RegisterShellHookWindow(shellWindow)) {
            g_shell = &shell;
            body(shell);
            g_shell = nullptr;
            DeregisterShellHookWindow(shellWindow);
            ran = true;
        }
        if (shellWindow) {
            DestroyWindow(shellWindow);
        }
    }).join();
    CloseDesktop(desktop);
    return ran;
}

}  // namespace

TEST(WindowIconsHaveTheSizesForTheScale) {
    // From 100% to 300%, with sides between two frames of the icon at 175%.
    const ProgramIcon source;
    for (const UINT dpi : {96u, 120u, 144u, 168u, 192u, 240u, 288u}) {
        const std::wstring at = L"at " + std::to_wstring(dpi);
        const Framed window;
        win::WindowIcons icons;
        CHECK_FOR(icons.Give(window.get(), dpi), at);
        CHECK_FOR(IconSide(WindowIcon(window.get(), ICON_SMALL)) ==
                      GetSystemMetricsForDpi(SM_CXSMICON, dpi),
                  at);
        CHECK_FOR(
            IconSide(WindowIcon(window.get(), ICON_BIG)) == GetSystemMetricsForDpi(SM_CXICON, dpi),
            at);
    }
}

TEST(WindowIconsFollowAChangeOfScale) {
    const ProgramIcon source;
    const Framed window;
    win::WindowIcons icons;
    CHECK(icons.Give(window.get(), 96));
    CHECK(icons.Give(window.get(), 192));
    CHECK(IconSide(WindowIcon(window.get(), ICON_SMALL)) == 32);
    CHECK(IconSide(WindowIcon(window.get(), ICON_BIG)) == 64);
    CHECK(icons.Give(window.get(), 96));
    CHECK(IconSide(WindowIcon(window.get(), ICON_SMALL)) == 16);
    CHECK(IconSide(WindowIcon(window.get(), ICON_BIG)) == 32);
}

TEST(WindowIconsAreNewPicturesEvenAtTheSameScale) {
    const ProgramIcon source;
    const Framed window;
    win::WindowIcons icons;
    CHECK(icons.Give(window.get(), 120));
    const HICON small = WindowIcon(window.get(), ICON_SMALL);
    const HICON big = WindowIcon(window.get(), ICON_BIG);
    CHECK(icons.Give(window.get(), 120));
    CHECK(WindowIcon(window.get(), ICON_SMALL) != small);
    CHECK(WindowIcon(window.get(), ICON_BIG) != big);
    CHECK(IconSide(WindowIcon(window.get(), ICON_BIG)) == 40);
}

TEST(WindowIconsAreNewPicturesWhereWindowsSharesTheIcon) {
    // At a system scale of 100%, which a thread unaware of scales sees at any scale, Windows
    // hands out the 32-pixel icon that LoadIcon shares, the same each time.
    const ProgramIcon source;
    const Framed window;
    const DPI_AWARENESS_CONTEXT before =
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE);
    CHECK(before != nullptr);
    win::WindowIcons icons;
    CHECK(icons.Give(window.get(), 96));
    const HICON big = WindowIcon(window.get(), ICON_BIG);
    CHECK(icons.Give(window.get(), 96));
    CHECK(WindowIcon(window.get(), ICON_BIG) != big);
    CHECK(IconSide(WindowIcon(window.get(), ICON_BIG)) == 32);
    SetThreadDpiAwarenessContext(before);
}

TEST(WindowIconsMakeTheTaskbarFetchTheIconAgain) {
    const ProgramIcon source;
    const bool ran = WithTestShell([](TestShell& shell) {
        const Framed window;
        ShowWindow(window.get(), SW_SHOWNOACTIVATE);  // Windows tells nothing of a hidden one
        DeliverPosted();
        win::WindowIcons icons;
        const UINT dpi = GetDpiForWindow(window.get());
        // The same scale each time, as when the taskbar announces itself.
        for (int time = 1; time <= 3; ++time) {
            shell.redrawn.clear();
            CHECK(icons.Give(window.get(), dpi));
            DeliverPosted();
            CHECK_FOR(shell.Redrew(window.get()), L"time " + std::to_wstring(time));
        }
        // What makes new pictures necessary: Windows tells the shell nothing when a window gets
        // the picture that it already has.
        shell.redrawn.clear();
        SendMessageW(window.get(), WM_SETICON, ICON_BIG,
                     reinterpret_cast<LPARAM>(WindowIcon(window.get(), ICON_BIG)));
        DeliverPosted();
        CHECK(!shell.Redrew(window.get()));
    });
    CHECK(ran);
}

TEST(ABusyWindowHasAnIconForTheTaskbar) {
    // The taskbar asks a window for its icon once it has opened, and waits half a second for the
    // answer. Then it takes the icon of the class, or, if that has none, the one that Windows
    // gives a program without an icon, and leaves it at that.
    const ProgramIcon source;
    const Framed window;
    win::WindowIcons icons;
    CHECK(icons.Give(window.get(), 96));
    bool answered = true;
    HICON icon = nullptr;
    // The thread of the window waits for this one, and looks at no message meanwhile.
    std::thread([&] {
        DWORD_PTR answer = 0;
        answered = SendMessageTimeoutW(window.get(), WM_GETICON, ICON_BIG, 0, SMTO_NORMAL, 50,
                                       &answer) != 0;
        icon = ClassIcon(window.get(), GCLP_HICON);
    }).join();
    CHECK(!answered);
    CHECK(IconSide(icon) > 0);
}

TEST(TheIconsOfAClassStayWhenItsWindowsGo) {
    const ProgramIcon source;
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = DefWindowProcW;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = L"PolarPinsClassIconTests";
    CHECK(RegisterClassW(&windowClass) != 0);
    const auto open = [&windowClass] {
        return CreateWindowExW(0, windowClass.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 300,
                               200, nullptr, nullptr, windowClass.hInstance, nullptr);
    };
    const HWND first = open();
    CHECK(!ClassIcon(first, GCLP_HICON) && !ClassIcon(first, GCLP_HICONSM));
    {
        win::WindowIcons icons;
        CHECK(icons.Give(first, 192));
        DestroyWindow(first);
    }
    const HWND second = open();
    const HICON big = ClassIcon(second, GCLP_HICON);
    const HICON little = ClassIcon(second, GCLP_HICONSM);
    CHECK(IconSide(big) == 64);
    CHECK(IconSide(little) == 32);
    // Another window of the class, or another scale, does not load them again.
    win::WindowIcons icons;
    CHECK(icons.Give(second, 96));
    CHECK(icons.Give(second, 192));
    CHECK(ClassIcon(second, GCLP_HICON) == big);
    CHECK(ClassIcon(second, GCLP_HICONSM) == little);
    CHECK(WindowIcon(second, ICON_BIG) != big);
    DestroyWindow(second);
    UnregisterClassW(windowClass.lpszClassName, windowClass.hInstance);
    DestroyIcon(big);
    DestroyIcon(little);
}

TEST(WindowIconsWithoutTheirSourceLeaveTheWindowAsItIs) {
    win::WindowIcons::SetSource(nullptr, 0);
    const Framed window;
    win::WindowIcons icons;
    CHECK(!icons.Give(window.get(), 96));
    CHECK(!WindowIcon(window.get(), ICON_SMALL) && !WindowIcon(window.get(), ICON_BIG));

    // A resource that the program does not have.
    win::WindowIcons::SetSource(GetModuleHandleW(nullptr), 0x7FFF);
    CHECK(!icons.Give(window.get(), 96));
    CHECK(!WindowIcon(window.get(), ICON_BIG));
    win::WindowIcons::SetSource(nullptr, 0);
}
