// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

#include "app/program_tray_icon.hpp"
#include "app/resource.hpp"
#include "notification_area.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/logger.hpp"
#include "win/taskbar_theme.hpp"
#include "win/tray_icon.hpp"

using namespace polarpins;
using test::Examine;
using test::g_notificationArea;

namespace {

constexpr std::uint32_t kWhite = 0xFFFFFF;
constexpr std::uint32_t kNearBlack = 0x1A1A1A;
constexpr UINT kTrayMessage = WM_APP + 31;

// The icon of the program beside the clock of a taskbar that the test recolors and rescales,
// with a notification area that the test looks into.
struct Bench {
    explicit Bench(win::TrayGlyph glyph = win::TrayGlyph(GetModuleHandleW(nullptr),
                                                         IDI_TRAY_ON_DARK, IDI_TRAY_ON_LIGHT))
        : icon(
              log, [this] { return taskbar; }, &test::TakeNotifyIcon, glyph,
              [this] { return taskbarAnswers; }) {
        g_notificationArea = test::NotificationArea{};
    }

    // How often the log has the line by now.
    int Logged(std::string_view line) {
        log.Flush(std::chrono::seconds(10));
        const std::string lines = test::ReadBytes(folder / L"log.txt");
        int count = 0;
        for (size_t at = lines.find(line); at != std::string::npos;
             at = lines.find(line, at + line.size())) {
            ++count;
        }
        return count;
    }

    test::ScratchFolder folder;
    win::Logger log{folder / L"log.txt"};
    test::IconOwner owner;
    app::TaskbarLook taskbar{false, 120};
    bool taskbarAnswers = true;
    app::ProgramTrayIcon icon;
};

}  // namespace

TEST(ProgramTrayIconHasTheGlyphForTheTaskbarThatItIsShownOn) {
    Bench bench;
    bench.icon.Show(bench.owner.get(), kTrayMessage);
    CHECK(g_notificationArea.hasIcon);
    CHECK(g_notificationArea.version == NOTIFYICON_VERSION_4);
    const test::IconPicture picture = Examine(g_notificationArea.picture);
    CHECK_EQ(picture.side, 20);  // a small icon at 125%
    CHECK(picture.ink == kWhite);
    CHECK_EQ(bench.Logged("Tray icon for a dark taskbar at 120 DPI"), 1);
    CHECK_EQ(bench.Logged("Tray icon is not available yet"), 0);

    bench.icon.Hide();
    CHECK(!g_notificationArea.hasIcon);
}

TEST(ProgramTrayIconGetsAnotherPictureOnlyWhenTheTaskbarHasChanged) {
    Bench bench;
    bench.icon.Show(bench.owner.get(), kTrayMessage);
    const HICON first = g_notificationArea.picture;
    const int calls = g_notificationArea.calls;

    // Windows reports many changes that are none for the taskbar.
    bench.icon.Refresh();
    CHECK(g_notificationArea.picture == first);
    CHECK_EQ(g_notificationArea.calls, calls);
    CHECK_EQ(bench.Logged("Tray icon for"), 1);

    // The mode of Windows goes light: the glyph takes dark ink.
    bench.taskbar.light = true;
    bench.icon.Refresh();
    CHECK(g_notificationArea.picture != first);
    CHECK(Examine(g_notificationArea.picture).ink == kNearBlack);
    CHECK_EQ(Examine(g_notificationArea.picture).side, 20);
    CHECK_EQ(bench.Logged("Tray icon for a light taskbar at 120 DPI"), 1);

    // The scale of the taskbar changes: it would only stretch the picture that it has.
    bench.taskbar.dpi = 192;
    bench.icon.Refresh();
    CHECK_EQ(Examine(g_notificationArea.picture).side, 32);
    CHECK(Examine(g_notificationArea.picture).ink == kNearBlack);
    CHECK_EQ(bench.Logged("Tray icon for a light taskbar at 192 DPI"), 1);
    CHECK_EQ(bench.Logged("Tray icon for"), 3);
}

TEST(ProgramTrayIconMadeBeforeItIsShownIsTheOneThatIsShown) {
    // The main window hears of a change of the display before the profile is open.
    Bench bench;
    bench.icon.Refresh();
    CHECK_EQ(g_notificationArea.calls, 0);  // nothing is beside the clock yet
    bench.taskbar.dpi = 144;
    bench.icon.Refresh();
    CHECK_EQ(g_notificationArea.calls, 0);

    bench.icon.Show(bench.owner.get(), kTrayMessage);
    CHECK(g_notificationArea.hasIcon);
    CHECK_EQ(Examine(g_notificationArea.picture).side, 24);
}

TEST(ProgramTrayIconSaysWhatTheNewTaskbarDidWithIt) {
    Bench bench;
    bench.icon.Show(bench.owner.get(), kTrayMessage);

    // Explorer on Windows 10 announces its taskbar also after a change of the display scale,
    // and then still has the icon, which gets the picture for the new scale.
    bench.taskbar.dpi = 144;
    bench.icon.OnTaskbarCreated();
    CHECK(g_notificationArea.hasIcon);
    CHECK_EQ(Examine(g_notificationArea.picture).side, 24);
    CHECK_EQ(bench.Logged("Taskbar created, the tray still had the icon"), 1);

    // Explorer has restarted: the new one has no icons.
    g_notificationArea = test::NotificationArea{};
    bench.icon.OnTaskbarCreated();
    CHECK(g_notificationArea.hasIcon);
    CHECK_EQ(Examine(g_notificationArea.picture).side, 24);
    CHECK(g_notificationArea.version == NOTIFYICON_VERSION_4);
    CHECK_EQ(bench.Logged("Taskbar created, the icon was added again"), 1);

    g_notificationArea = test::NotificationArea{};
    g_notificationArea.refuses = true;
    bench.icon.OnTaskbarCreated();
    CHECK(!g_notificationArea.hasIcon);
    CHECK_EQ(bench.Logged("Taskbar created, the tray refused the icon"), 1);
    CHECK_EQ(bench.Logged("Tray icon for"), 2);  // at 120 and at 144 DPI, and no third time
}

TEST(ProgramTrayIconComesWhenTheTaskbarThatWasNotThereAnnouncesItself) {
    // At logon the program may start before Explorer has its taskbar.
    Bench bench;
    g_notificationArea.refuses = true;
    bench.icon.Show(bench.owner.get(), kTrayMessage);
    CHECK(!g_notificationArea.hasIcon);
    CHECK_EQ(bench.Logged("Tray icon is not available yet"), 1);

    g_notificationArea.refuses = false;
    bench.icon.OnTaskbarCreated();
    CHECK(g_notificationArea.hasIcon);
    CHECK_EQ(Examine(g_notificationArea.picture).side, 20);
    CHECK_EQ(bench.Logged("Taskbar created, the icon was added again"), 1);
}

// Right after a sign-in Explorer can have its taskbar and be too busy to take the icon. No
// TaskbarCreated follows then, and the icon stayed away until Explorer was started again, and
// with it the menu of the program, which no photo has.
TEST(ProgramTrayIconIsOfferedAgainToATaskbarThatRefusedIt) {
    Bench bench;
    g_notificationArea.refuses = true;
    bench.icon.Show(bench.owner.get(), kTrayMessage);
    CHECK_EQ(bench.Logged("Tray icon is not available yet"), 1);

    // A taskbar that does not answer is asked nothing: the thread of the photos would wait.
    bench.taskbarAnswers = false;
    const int calls = g_notificationArea.calls;
    bench.icon.OfferAgain();
    CHECK_EQ(g_notificationArea.calls, calls);

    bench.taskbarAnswers = true;
    bench.icon.OfferAgain();
    CHECK(g_notificationArea.calls > calls);
    CHECK(!g_notificationArea.hasIcon);
    CHECK_EQ(bench.Logged("Tray icon came at a later try"), 0);

    g_notificationArea.refuses = false;
    bench.icon.OfferAgain();
    CHECK(g_notificationArea.hasIcon);
    CHECK(g_notificationArea.version == NOTIFYICON_VERSION_4);
    CHECK_EQ(Examine(g_notificationArea.picture).side, 20);
    CHECK_EQ(bench.Logged("Tray icon came at a later try"), 1);

    // It is there, and is offered no more.
    const int after = g_notificationArea.calls;
    bench.icon.OfferAgain();
    CHECK_EQ(g_notificationArea.calls, after);
    CHECK_EQ(bench.Logged("Tray icon came at a later try"), 1);
}

TEST(ProgramTrayIconIsOfferedAgainOnlyWhileItIsAwaited) {
    Bench bench;
    // Before the profile is open, the icon has not been shown at all.
    bench.icon.OfferAgain();
    CHECK_EQ(g_notificationArea.calls, 0);

    bench.icon.Show(bench.owner.get(), kTrayMessage);
    const int calls = g_notificationArea.calls;
    bench.icon.OfferAgain();
    CHECK_EQ(g_notificationArea.calls, calls);

    // A new taskbar that refuses the icon is offered it again as well.
    g_notificationArea = test::NotificationArea{};
    g_notificationArea.refuses = true;
    bench.icon.OnTaskbarCreated();
    g_notificationArea.refuses = false;
    bench.icon.OfferAgain();
    CHECK(g_notificationArea.hasIcon);

    // The program closes while it waits for a taskbar: the icon does not come after that.
    g_notificationArea = test::NotificationArea{};
    g_notificationArea.refuses = true;
    bench.icon.OnTaskbarCreated();
    bench.icon.Hide();
    g_notificationArea.refuses = false;
    bench.icon.OfferAgain();
    CHECK(!g_notificationArea.hasIcon);
}

TEST(ProgramTrayIconWithoutItsGlyphIsTheIconOfTheProgram) {
    Bench bench(win::TrayGlyph(GetModuleHandleW(nullptr), 0x7FFE, 0x7FFF));
    bench.icon.Show(bench.owner.get(), kTrayMessage);
    CHECK(g_notificationArea.hasIcon);
    // A small icon at the scale that the program started with, in more than one color.
    CHECK_EQ(Examine(g_notificationArea.picture).side, GetSystemMetrics(SM_CXSMICON));
    CHECK_EQ(bench.Logged("Tray icon for"), 0);

    const HICON shown = g_notificationArea.picture;
    bench.taskbar.light = true;
    bench.icon.Refresh();  // there is still no glyph to take its place
    CHECK(g_notificationArea.picture == shown);
}

TEST(TaskbarLookIsTheColorAndTheScaleThatWindowsHasNow) {
    const app::TaskbarLook look = app::CurrentTaskbarLook();
    CHECK(look.light == win::TaskbarIsLight());
    CHECK_EQ(look.dpi, win::TaskbarDpi());
}
