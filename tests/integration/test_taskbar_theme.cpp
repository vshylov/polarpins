// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <shellscalingapi.h>

#include <string>

#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "win/taskbar_theme.hpp"

using namespace polarpins;

namespace {

// A key of its own instead of the real settings of Windows, removed when the test ends.
class TestModeKey {
public:
    TestModeKey()
        : path_(L"Software\\PolarPinsTests\\Personalize" + std::to_wstring(GetCurrentProcessId())) {
        RegDeleteTreeW(HKEY_CURRENT_USER, path_.c_str());
    }
    ~TestModeKey() {
        RegDeleteTreeW(HKEY_CURRENT_USER, path_.c_str());
        RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\PolarPinsTests");  // only if it is empty
    }
    TestModeKey(const TestModeKey&) = delete;
    TestModeKey& operator=(const TestModeKey&) = delete;

    const std::wstring& path() const { return path_; }

    void SetLight(DWORD value) const {
        RegSetKeyValueW(HKEY_CURRENT_USER, path_.c_str(), L"SystemUsesLightTheme", REG_DWORD,
                        &value, sizeof(value));
    }

private:
    std::wstring path_;
};

bool ContrastThemeIsOn() {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
           (contrast.dwFlags & HCF_HIGHCONTRASTON) != 0;
}

// What the taskbar is when the mode of Windows says so: a contrast theme overrules the mode.
bool Expected(bool modeIsLight) {
    return ContrastThemeIsOn() ? win::IsLightColor(GetSysColor(COLOR_WINDOW)) : modeIsLight;
}

}  // namespace

TEST(LightColorsTakeDarkInk) {
    CHECK(win::IsLightColor(RGB(255, 255, 255)));
    CHECK(win::IsLightColor(RGB(243, 243, 243)));
    CHECK(win::IsLightColor(RGB(255, 250, 239)));  // the paper of the Desert contrast theme
    CHECK(!win::IsLightColor(RGB(0, 0, 0)));
    CHECK(!win::IsLightColor(RGB(28, 28, 28)));
    CHECK(!win::IsLightColor(RGB(32, 32, 96)));
    // Green weighs more than blue, as the eye has it.
    CHECK(win::IsLightColor(RGB(0, 255, 0)));
    CHECK(!win::IsLightColor(RGB(0, 0, 255)));
}

TEST(TaskbarFollowsTheModeOfWindows) {
    const TestModeKey key;
    key.SetLight(1);
    CHECK(win::TaskbarIsLight(key.path()) == Expected(true));
    key.SetLight(0);
    CHECK(win::TaskbarIsLight(key.path()) == Expected(false));
}

TEST(TaskbarIsDarkWithoutAMode) {
    const TestModeKey key;
    CHECK(win::TaskbarIsLight(key.path()) == Expected(false));  // no key at all
    const std::wstring text = L"1";
    RegSetKeyValueW(HKEY_CURRENT_USER, key.path().c_str(), L"SystemUsesLightTheme", REG_SZ,
                    text.c_str(), static_cast<DWORD>((text.size() + 1) * sizeof(wchar_t)));
    CHECK(win::TaskbarIsLight(key.path()) == Expected(false));  // not a number
}

TEST(TaskbarScaleIsTheScaleOfTheTaskbar) {
    // Where Explorer runs, the taskbar itself tells its scale.
    if (const HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr)) {
        CHECK(win::TaskbarDpi() == GetDpiForWindow(taskbar));
    }
    // Another desktop has no taskbar, and the notification area would be on the primary monitor.
    UINT primary = 0;
    UINT unused = 0;
    CHECK(SUCCEEDED(GetDpiForMonitor(MonitorFromPoint(POINT{}, MONITOR_DEFAULTTOPRIMARY),
                                     MDT_EFFECTIVE_DPI, &primary, &unused)));
    HWND taskbarThere = nullptr;
    UINT withoutTaskbar = 0;
    CHECK(test::OnHiddenDesktop([&taskbarThere, &withoutTaskbar] {
        taskbarThere = FindWindowW(L"Shell_TrayWnd", nullptr);
        withoutTaskbar = win::TaskbarDpi();
    }));
    CHECK(taskbarThere == nullptr);
    CHECK(withoutTaskbar == primary);
}

TEST(TaskbarModeIsNotTheModeOfApplications) {
    // The applications may be light on a dark taskbar: their value is another one.
    const TestModeKey key;
    const DWORD light = 1;
    RegSetKeyValueW(HKEY_CURRENT_USER, key.path().c_str(), L"AppsUseLightTheme", REG_DWORD, &light,
                    sizeof(light));
    CHECK(win::TaskbarIsLight(key.path()) == Expected(false));
}
