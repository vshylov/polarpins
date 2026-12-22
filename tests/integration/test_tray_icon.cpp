// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <cstdint>
#include <string>

#include "app/resource.hpp"
#include "notification_area.hpp"
#include "test_framework.hpp"
#include "win/tray_icon.hpp"

using namespace polarpins;
using test::Examine;

namespace {

constexpr std::uint32_t kWhite = 0xFFFFFF;
constexpr std::uint32_t kNearBlack = 0x1A1A1A;

// The glyphs of the program, built into the tests as well.
win::TrayGlyph ProgramGlyph() {
    return win::TrayGlyph(GetModuleHandleW(nullptr), IDI_TRAY_ON_DARK, IDI_TRAY_ON_LIGHT);
}

test::NotificationArea& g_tray = test::g_notificationArea;

// Two pictures that Windows shares, which nobody destroys.
HICON FirstPicture() {
    return LoadIconW(nullptr, IDI_APPLICATION);
}

HICON SecondPicture() {
    return LoadIconW(nullptr, IDI_INFORMATION);
}

}  // namespace

TEST(TrayGlyphIsASmallIconAtTheScaleOfTheTaskbar) {
    // From 100% to 300%, with 175% between two frames of the glyph.
    for (const UINT dpi : {96u, 120u, 144u, 168u, 192u, 240u, 288u}) {
        win::TrayGlyph glyph = ProgramGlyph();
        const win::UniqueIcon icon = glyph.Refit(false, dpi);
        CHECK_FOR(Examine(icon.get()).side == GetSystemMetricsForDpi(SM_CXSMICON, dpi),
                  L"at " + std::to_wstring(dpi));
    }
}

TEST(TrayGlyphFollowsAChangeOfScale) {
    // The taskbar only stretches the old picture, so it has to have a new one.
    win::TrayGlyph glyph = ProgramGlyph();
    CHECK(Examine(glyph.Refit(false, 120).get()).side == 20);
    CHECK(!glyph.Refit(false, 120));  // nothing new for the same taskbar
    CHECK(Examine(glyph.Refit(false, 144).get()).side == 24);
    CHECK(!glyph.Refit(false, 144));
    CHECK(Examine(glyph.Refit(false, 96).get()).side == 16);
}

TEST(TrayGlyphFollowsTheColorOfTheTaskbar) {
    win::TrayGlyph glyph = ProgramGlyph();
    CHECK(Examine(glyph.Refit(false, 120).get()).ink == kWhite);
    const test::IconPicture onLight = Examine(glyph.Refit(true, 120).get());
    CHECK(onLight.ink == kNearBlack);
    CHECK(onLight.side == 20);
    CHECK(!glyph.Refit(true, 120));
    CHECK(Examine(glyph.Refit(false, 120).get()).ink == kWhite);
}

TEST(TrayGlyphWithoutItsPictureGivesNothing) {
    // The caller then keeps the picture that the tray has.
    win::TrayGlyph missing(GetModuleHandleW(nullptr), 0x7FFE, 0x7FFF);
    CHECK(!missing.Refit(false, 96));
    CHECK(!missing.Refit(true, 144));
}

TEST(TrayIconTakesPicturesAfterTheTaskbarAnnouncesItselfWithTheIconStillThere) {
    // Explorer on Windows 10 sends TaskbarCreated also after a change of the display scale,
    // and then still has the icon.
    g_tray = test::NotificationArea{};
    const test::IconOwner owner;
    {
        win::TrayIcon tray(&test::TakeNotifyIcon);
        CHECK(tray.Show(owner.get(), WM_APP, FirstPicture(), L"Polar Pins"));
        CHECK(g_tray.version == NOTIFYICON_VERSION_4);
        CHECK(tray.Restore() == win::TrayIcon::Restored::Kept);
        CHECK(g_tray.hasIcon && g_tray.picture == FirstPicture());
        // The picture for the new scale.
        tray.SetIcon(SecondPicture());
        CHECK(g_tray.picture == SecondPicture());
    }
    CHECK(!g_tray.hasIcon);  // nothing is left beside the clock
}

TEST(TrayIconIsAddedAgainAfterExplorerRestarts) {
    g_tray = test::NotificationArea{};
    const test::IconOwner owner;
    {
        win::TrayIcon tray(&test::TakeNotifyIcon);
        CHECK(tray.Show(owner.get(), WM_APP, FirstPicture(), L"Polar Pins"));
        g_tray = test::NotificationArea{};  // the new Explorer has no icons
        CHECK(tray.Restore() == win::TrayIcon::Restored::Added);
        CHECK(g_tray.hasIcon && g_tray.picture == FirstPicture());
        CHECK(g_tray.version == NOTIFYICON_VERSION_4);
        tray.SetIcon(SecondPicture());
        CHECK(g_tray.picture == SecondPicture());
    }
    CHECK(!g_tray.hasIcon);
}

TEST(TrayIconWaitsForATaskbarThatIsNotThereYet) {
    g_tray = test::NotificationArea{};
    g_tray.refuses = true;
    const test::IconOwner owner;
    win::TrayIcon tray(&test::TakeNotifyIcon);
    CHECK(!tray.Show(owner.get(), WM_APP, FirstPicture(), L"Polar Pins"));
    CHECK(tray.Restore() == win::TrayIcon::Restored::Refused);
    const int tried = g_tray.calls;
    tray.SetIcon(SecondPicture());  // kept for later, with no taskbar to send it to
    CHECK(g_tray.calls == tried);
    g_tray.refuses = false;
    CHECK(tray.Restore() == win::TrayIcon::Restored::Added);
    CHECK(g_tray.hasIcon && g_tray.picture == SecondPicture());
    tray.Hide();
    CHECK(!g_tray.hasIcon);
}

// Explorer can answer too late, as when it is busy right after a sign-in: the program is told
// that the icon was refused, and the icon is there all the same. It was never told how to
// report then, and would report in the old way, which the program does not read.
TEST(TrayIconThatWasTakenAfterAllIsToldHowToReport) {
    g_tray = test::NotificationArea{};
    g_tray.refuses = true;
    const test::IconOwner owner;
    win::TrayIcon tray(&test::TakeNotifyIcon);
    CHECK(!tray.Show(owner.get(), WM_APP, FirstPicture(), L"Polar Pins"));
    g_tray.refuses = false;
    g_tray.hasIcon = true;  // Explorer has it
    CHECK(tray.Restore() == win::TrayIcon::Restored::Kept);
    CHECK(g_tray.version == NOTIFYICON_VERSION_4);
    tray.Hide();
    CHECK(!g_tray.hasIcon);
}
