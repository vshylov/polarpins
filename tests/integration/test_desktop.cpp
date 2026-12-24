// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <wtsapi32.h>

#include <algorithm>
#include <cstdio>

#include "core/placement.hpp"
#include "screen_checks.hpp"
#include "stand_in_desktop.hpp"
#include "test_framework.hpp"
#include "win/desktop.hpp"

using namespace polarpins;

namespace {

// Whether somebody is connected to the session of the tests, as Windows tells it.
bool SessionIsActive() {
    LPWSTR answer = nullptr;
    DWORD size = 0;
    if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION,
                                     WTSConnectState, &answer, &size) ||
        !answer) {
        return true;  // not known, so nothing excuses a monitor without the name of a display
    }
    const bool active = *reinterpret_cast<const WTS_CONNECTSTATE_CLASS*>(answer) == WTSActive;
    WTSFreeMemory(answer);
    return active;
}

// Whether the monitor of a disconnected session is one that nobody sees. The monitors and the
// state of the session change a moment apart: a connection that came back was active 0.3
// seconds before it had a real monitor, and one that was closed had lost its monitor 0.1
// seconds before it counted as disconnected. So a session that is active is given time to get
// its monitors back, or to stop being active.
bool NobodySeesTheMonitorOfADisconnectedSession() {
    for (int attempt = 0; attempt < 50; ++attempt) {
        if (!SessionIsActive() || !core::IsDisconnected(win::EnumerateMonitors())) {
            return true;
        }
        Sleep(100);
    }
    return false;
}

}  // namespace

TEST(MonitorsAreListedWithTheirScale) {
    const auto monitors = win::EnumerateMonitors();
    CHECK(!monitors.empty());
    CHECK(static_cast<int>(monitors.size()) == GetSystemMetrics(SM_CMONITORS));
    for (const core::MonitorBounds& monitor : monitors) {
        CHECK(monitor.width > 0 && monitor.height > 0);
        CHECK(monitor.scale >= 1.0f && monitor.scale <= 5.0f);
    }
}

TEST(WorkAreasLieInsideTheirMonitors) {
    const auto monitors = win::EnumerateMonitors();
    const auto areas = win::EnumerateWorkAreas();
    CHECK(areas.size() == monitors.size());
    for (size_t i = 0; i < areas.size() && i < monitors.size(); ++i) {
        const core::MonitorBounds& monitor = monitors[i];
        CHECK(areas[i].left >= monitor.x && areas[i].top >= monitor.y);
        CHECK(areas[i].right <= monitor.x + monitor.width);
        CHECK(areas[i].bottom <= monitor.y + monitor.height);
        CHECK(areas[i].right > areas[i].left && areas[i].bottom > areas[i].top);
    }
}

TEST(MonitorIsFoundByPoint) {
    for (const core::MonitorBounds& monitor : win::EnumerateMonitors()) {
        const core::MonitorBounds found =
            win::MonitorBoundsAt(monitor.x + monitor.width / 2.0, monitor.y + monitor.height / 2.0);
        CHECK(found.x == monitor.x && found.y == monitor.y);
        CHECK(found.width == monitor.width && found.height == monitor.height);
        CHECK(found.scale == monitor.scale);
        CHECK(found.device == monitor.device);
    }
}

TEST(EveryMonitorHasItsOwnName) {
    // A photo knows its monitor by the name when another one becomes the primary monitor.
    const auto monitors = win::EnumerateMonitors();
    for (size_t i = 0; i < monitors.size(); ++i) {
        CHECK(!monitors[i].device.empty());
        for (size_t j = 0; j < i; ++j) {
            CHECK(monitors[i].device != monitors[j].device);
        }
    }
    if (core::IsDisconnected(monitors)) {
        // The tests often run so: after a Remote Desktop connection was closed, Windows has
        // one monitor of its own making, which is no display. The photos then keep the
        // monitors they had, and that is right only as long as nobody sees the screen.
        CHECK(monitors.size() == 1);
        CHECK(NobodySeesTheMonitorOfADisconnectedSession());
        std::printf("  nobody is connected to the session: its monitor is %ls\n",
                    monitors.front().device.c_str());
        return;
    }
    for (const core::MonitorBounds& monitor : monitors) {
        // The name of a display, by which a photo finds its monitor again.
        CHECK(monitor.device.starts_with(L"\\\\.\\"));
    }
}

TEST(PrimaryMonitorIsTheOneAtTheOriginOfTheScreen) {
    const core::MonitorBounds primary = win::PrimaryMonitor();
    CHECK(primary.IsValid());
    CHECK(primary.x == 0 && primary.y == 0);
    CHECK(!primary.device.empty());
    // It is one of the monitors, and the only one that Windows calls so.
    const auto monitors = win::EnumerateMonitors();
    CHECK(std::ranges::count(monitors, primary) == 1);
    MONITORINFO info{sizeof(info)};
    CHECK(GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTONULL), &info));
    CHECK((info.dwFlags & MONITORINFOF_PRIMARY) != 0);
    CHECK(primary.width == info.rcMonitor.right - info.rcMonitor.left);
}

TEST(PointOffTheScreensGivesTheNearestMonitor) {
    const core::MonitorBounds found = win::MonitorBoundsAt(-1e6, -1e6);
    CHECK(found.width > 0 && found.height > 0);
}

TEST(DesktopRootIsATopLevelWindow) {
    // Explorer may be missing on a build machine. Then the program waits for it.
    const HWND root = win::FindDesktopRoot();
    if (root) {
        CHECK(IsWindow(root));
        CHECK(GetAncestor(root, GA_ROOT) == root);
    }
}

// Explorer of Windows 10 raises the window that has the icons now over the photos, so waiting for
// a timer to look would leave them behind it meanwhile.
TEST(WatchTellsAtOnceWhenTheIconsOfTheDesktopGoIntoAnotherWindow) {
    const bool ran = test::OnHiddenDesktop([] {
        constexpr UINT kMoved = WM_APP + 1;
        test::StandInDesktop desktop;
        const HWND window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                            GetModuleHandleW(nullptr), nullptr);
        REQUIRE(window != nullptr);
        // Taken here, before the window gets it.
        const auto told = [window] {
            MSG message{};
            const ULONGLONG end = GetTickCount64() + 1000;
            do {
                if (PeekMessageW(&message, window, kMoved, kMoved, PM_REMOVE)) {
                    return true;
                }
                MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
            } while (GetTickCount64() < end);
            return false;
        };
        {
            win::DesktopWatch watch;
            REQUIRE(watch.Start(window, kMoved));
            desktop.Raise();
            CHECK(told());
            CHECK(win::FindDesktopRoot() == desktop.root());
            desktop.Lower();
            CHECK(told());
            CHECK(win::FindDesktopRoot() == desktop.root());

            // A window that is not the view with the icons.
            const HWND other =
                CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 5, 5, desktop.root(), nullptr,
                                GetModuleHandleW(nullptr), nullptr);
            REQUIRE(other != nullptr);
            SetParent(other, HWND_MESSAGE);
            CHECK(!told());
            DestroyWindow(other);

            watch.Stop();
            desktop.Raise();
            CHECK(!told());
            desktop.Lower();
            REQUIRE(watch.Start(window, kMoved));
        }
        // Nor after it has gone.
        desktop.Raise();
        CHECK(!told());
        DestroyWindow(window);
    });
    CHECK(ran);
}
