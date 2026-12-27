// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <format>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "core/welcome.hpp"
#include "render/gdiplus_session.hpp"
#include "render/welcome_pictures.hpp"
#include "screen_checks.hpp"
#include "smoke_helpers.hpp"
#include "stand_in_desktop.hpp"
#include "win/ui_languages.hpp"

using namespace polarpins;
using namespace polarpins::smoke;

namespace {

// Hears what Windows tells of the programs on the desktop of this thread, for as long as this
// lives: that a window was shown, or that the pointer has another shape. A hidden desktop hears
// of the shape too, where nobody can ask for it. Only one at a time.
class News {
public:
    News(DWORD event, LONG object)
        : hook_(
              SetWinEventHook(event, event, nullptr, &News::OnEvent, 0, 0, WINEVENT_OUTOFCONTEXT)) {
        object_ = object;
        windows_.clear();
    }
    ~News() { UnhookWinEvent(hook_); }
    News(const News&) = delete;
    News& operator=(const News&) = delete;

    // The window that each piece of news is about, null for the pointer. The news wait in the
    // queue of this thread until it looks at its messages.
    const std::vector<HWND>& Windows() const {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            DispatchMessageW(&message);
        }
        return windows_;
    }

private:
    static void CALLBACK OnEvent(HWINEVENTHOOK, DWORD, HWND window, LONG object, LONG, DWORD,
                                 DWORD) {
        if (object == object_) {
            windows_.push_back(window);
        }
    }

    static inline LONG object_ = OBJID_WINDOW;
    static inline std::vector<HWND> windows_;
    HWINEVENTHOOK hook_ = nullptr;
};

// What the program writes when another copy was started and it shows its Photo Manager for it.
constexpr wchar_t kSecondStartLine[] = L"Started again: the Photo Manager is asked for";

// The top-level windows of the desktop of this thread from the top one down, as they lie at one
// moment: Windows is asked once.
std::vector<HWND> WindowsOfTheDesktop() {
    std::vector<HWND> windows;
    EnumWindows(
        [](HWND window, LPARAM found) -> BOOL {
            reinterpret_cast<std::vector<HWND>*>(found)->push_back(window);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&windows));
    return windows;
}

std::wstring ClassOf(HWND window) {
    wchar_t name[64]{};
    GetClassNameW(window, name, 64);
    return name;
}

// The windows of the photos, from the top one down. Not with one FindWindowExW for each: a window
// that the program moves between two of them is met twice or not at all. While a new photo was put
// over the one before it, two photos were counted as three that way (docs/lessons.md, "Testing").
std::vector<HWND> PhotoWindows() {
    std::vector<HWND> photos;
    for (const HWND window : WindowsOfTheDesktop()) {
        if (ClassOf(window) == L"PolarPins.Photo") {
            photos.push_back(window);
        }
    }
    return photos;
}

// The whole handle: a new window can have the end of the handle of one that is gone.
std::wstring NameOf(HWND window) {
    return std::format(L"{:X}", reinterpret_cast<std::uintptr_t>(window));
}

// For a check of the photo windows that has failed: the windows that the photos had, all the
// windows of the desktop from the top one down, each with its owner, and what the program has
// logged, where new windows for the photos are a line with "Attached". Without it, a failure
// that comes once in some hundred runs on CI leaves the line of the check and nothing to go by.
std::wstring WindowsAndLog(const std::vector<HWND>& before, const ProgramCopy& program) {
    std::wstring text = L"the photos were";
    for (const HWND photo : before) {
        text += L" " + NameOf(photo);
    }
    text += L", and the desktop has";
    for (const HWND window : WindowsOfTheDesktop()) {
        const HWND owner = GetWindow(window, GW_OWNER);
        text +=
            std::format(L" {}{} {}{},", IsWindowVisible(window) ? L"" : L"hidden ", ClassOf(window),
                        NameOf(window), owner ? L" of " + NameOf(owner) : std::wstring());
    }
    text += L" and the program has logged";
    // Each line as far in as the line of a failed check, so that tools/coverage.ps1 prints it.
    const std::wstring log = program.Log();
    for (size_t at = 0; at < log.size();) {
        const size_t end = std::min(log.find_first_of(L"\r\n", at), log.size());
        if (end > at) {
            text += L"\n    " + log.substr(at, end - at);
        }
        at = end + 1;
    }
    return text;
}

int PhotoWindowsShown() {
    return static_cast<int>(std::ranges::count_if(
        PhotoWindows(), [](HWND photo) { return IsWindowVisible(photo) != FALSE; }));
}

// How large the window of each photo that is shown is.
std::map<HWND, SIZE> SizesOfShownPhotos() {
    std::map<HWND, SIZE> shown;
    for (const HWND photo : PhotoWindows()) {
        RECT place{};
        if (IsWindowVisible(photo) && GetWindowRect(photo, &place)) {
            shown[photo] = {place.right - place.left, place.bottom - place.top};
        }
    }
    return shown;
}

// Gives every photo of the list the angle.
void SetAngleOfPhotos(const std::filesystem::path& profile, float angle) {
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    CHECK(!records.empty());
    for (core::PhotoRecord& record : records) {
        record.placement.angle = angle;
    }
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
}

// Opens the menu of the icon in the notification area, which a desktop without Explorer does not
// have: the main window gets the message that the icon would have sent. Then waits until the menu
// has been painted, and gives how much of its work the program had done by then, as `done` counts
// it. Nothing if no menu came, or if it still waits to be painted after a time in which any work
// of these tests is over.
//
// The work is counted before the menu is asked, and not after it: counted afterwards, work that
// ended between the two would make a menu that was painted in time seem late.
std::optional<int> DoneWhenMenuIsPainted(const std::function<int()>& done) {
    PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kTrayMessage, MAKEWPARAM(200, 200),
                 WM_CONTEXTMENU);
    const ULONGLONG deadline = GetTickCount64() + kStartMs;
    HWND menu = FindWindowW(L"#32768", nullptr);
    while (!menu || !IsShown(menu)) {
        if (GetTickCount64() > deadline) {
            return std::nullopt;
        }
        Sleep(1);
        menu = FindWindowW(L"#32768", nullptr);
    }
    for (;;) {
        const int soFar = done();
        // Windows tells another process too what a window still has to paint.
        if (!GetUpdateRect(menu, nullptr, FALSE)) {
            return soFar;
        }
        if (GetTickCount64() > deadline) {
            return std::nullopt;
        }
        Sleep(1);
    }
}

}  // namespace

TEST(ProgramStartsAndQuitsWithANewProfile) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    CHECK(desktop.handle() != nullptr);
    const ProgramCopy program(folder, desktop);
    CHECK(program.copied());
    const std::wstring startup = StartupEntry();
    const auto profile = folder / L"profile";

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
    CHECK(running.Running());
    Quit(program, running);

    const std::wstring log = program.Log();
    CHECK(log.ends_with(L" Exit\r\n"));  // the log is written in text mode
    CHECK(log.find(L"failed") == std::wstring::npos);
    CHECK(log.find(TrayIconLine()) != std::wstring::npos);
    // The profile was asked to start empty, and so it stays.
    CHECK(log.find(L"New profile") == std::wstring::npos);
    CHECK(std::filesystem::is_directory(profile / L"images"));
    CHECK(std::filesystem::is_directory(profile / L"thumbs"));
    CHECK(std::filesystem::exists(profile / L"photos.ini"));
    CHECK(PhotosOf(profile).empty());
    CHECK(std::filesystem::exists(profile / L"options.ini"));
    CHECK(OptionsOf(profile).photoIdCounter == 1);
    CHECK(StartupEntry() == startup);
}

// Only a path that begins with \\?\ reaches a folder this deep, and the program
// started by it gets the whole path, longer than MAX_PATH, back from Windows.
TEST(ProgramLogsNextToItselfInADeepFolder) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const std::filesystem::path deep = L"\\\\?\\" + (folder / std::wstring(80, L'a')).wstring();
    const std::filesystem::path home = deep / std::wstring(80, L'b') / std::wstring(80, L'c');
    std::error_code error;
    std::filesystem::create_directories(home, error);
    const ProgramCopy program(folder, desktop, home);
    CHECK(program.copied());
    CHECK((home / L"PolarPins.exe").wstring().size() > MAX_PATH + 4);

    const Process running = program.Start(ProfileArgument(folder / L"profile"));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
    Quit(program, running);
    CHECK(program.Log().ends_with(L" Exit\r\n"));

    // The scratch folder cannot remove what lies this deep.
    std::filesystem::remove_all(deep, error);
}

// Windows may hide the icon of the program, and a start that showed nothing would look like
// one that has failed. So the copy that runs shows its Photo Manager, as for a click on the icon.
TEST(SecondCopyShowsThePhotoManagerOfTheFirst) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"first";
    const Process first = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(first, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 0 photo(s)", first, kStartMs));
    test::OnDesktop(desktop, [] { CHECK(FindWindowW(L"PolarPins.Sdi", nullptr) == nullptr); });

    CHECK(program.Run(ProfileArgument(folder / L"second"), kExitMs) == 0u);
    CHECK(!std::filesystem::exists(folder / L"second"));
    CHECK(first.Running());
    test::OnDesktop(desktop, [&first] {
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        DWORD owner = 0;
        GetWindowThreadProcessId(manager, &owner);
        CHECK(owner == first.id());
    });

    // Once more, with the window open: it stays the only one.
    CHECK(program.Run(L"", kExitMs) == 0u);
    program.HasProfileIn(profile);  // the log is that of the first copy
    Quit(program, first);
    CHECK(TimesInLog(program, kSecondStartLine) == 2);
    CHECK(program.Log().find(L"failed") == std::wstring::npos);
}

// The second copy looks for the first on its own desktop only. The copies of these tests are on
// hidden ones, so they never open a window of the copy that the person at the computer runs.
TEST(SecondCopyOnAnotherDesktopLeavesTheFirstAlone) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const HiddenDesktop other;
    const ProgramCopy program(folder, desktop);
    std::filesystem::create_directories(folder / L"elsewhere");
    const ProgramCopy elsewhere(folder, other, folder / L"elsewhere");
    CHECK(elsewhere.copied());
    const Process first = program.Start(ProfileArgument(folder / L"first"));
    CHECK(program.WaitForMainWindow(first, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 0 photo(s)", first, kStartMs));

    CHECK(elsewhere.Run(ProfileArgument(folder / L"second"), kExitMs) == 0u);
    CHECK(!std::filesystem::exists(folder / L"second"));
    CHECK(first.Running());
    // What the second copy had asked of the first would be done before the first closes.
    Quit(program, first);
    CHECK(TimesInLog(program, kSecondStartLine) == 0);
    CHECK(program.Log().ends_with(L" Exit\r\n"));
}

TEST(QuitWithoutARunningCopySaysSo) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    // Looks for a copy on the hidden desktop only, so one on the screen is never closed.
    CHECK(program.Run(L"--quit", kExitMs) == 3u);
}

TEST(ProgramLoadsItsProfileAndKeepsIt) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 2);
    const std::string first = test::ReadBytes(profile / L"images" / L"00001.jpg");
    const std::string second = test::ReadBytes(profile / L"images" / L"00002.png");
    {
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
        CHECK(WaitForFile(profile / L"thumbs" / L"00001.jpg", running, kStartMs));
        CHECK(WaitForFile(profile / L"thumbs" / L"00002.jpg", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 2);
    if (photos.size() == 2) {
        CHECK(photos[0].id == 1 && photos[0].pictureFile == L"00001.jpg");
        CHECK(photos[1].id == 2 && photos[1].pictureFile == L"00002.png");
        CHECK_NEAR(photos[0].placement.sideLength, 220, 1e-3);
        CHECK_NEAR(photos[0].placement.angle, 10, 1e-3);
        CHECK_NEAR(photos[1].placement.sideLength, 180, 1e-3);
    }
    CHECK(!first.empty() && test::ReadBytes(profile / L"images" / L"00001.jpg") == first);
    CHECK(!second.empty() && test::ReadBytes(profile / L"images" / L"00002.png") == second);
    CHECK(std::filesystem::exists(profile / L"photos.ini.bak"));
    const core::AppOptions options = OptionsOf(profile);
    CHECK(options.photoIdCounter == 3);
    CHECK(!options.settings.naturalShuffling);
}

// The Photo Manager has an order of its own, that of the sections of the list, which is not the
// order in which the photos lie on the desktop. The program keeps both.
TEST(ProgramKeepsTheOrderOfThePhotoManagerBesideThatOfTheDesktop) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 3);
    SetListOrder(profile, {3, 1, 2});
    CHECK((ListOrderOf(profile) == std::vector<core::PhotoId>{3, 1, 2}));
    {
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForLog(L"Profile has 3 photo(s)", running, kStartMs));
        for (const wchar_t* thumb : {L"00001.jpg", L"00002.jpg", L"00003.jpg"}) {
            CHECK(WaitForFile(profile / L"thumbs" / thumb, running, kStartMs));
        }
        Quit(program, running);
    }
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
    CHECK((ListOrderOf(profile) == std::vector<core::PhotoId>{3, 1, 2}));
    // From the bottom photo to the top one, as they were.
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 3);
    if (photos.size() == 3) {
        CHECK(photos[0].id == 1 && photos[1].id == 2 && photos[2].id == 3);
    }
}

// The Photo Manager shows the photos in that order. A picture that is dropped on its first tile
// makes a photo with the look of the one that the list has first, and the new photo is the
// last of the list.
TEST(PhotoManagerShowsThePhotosInTheOrderOfTheList) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 3);
    SetListOrder(profile, {3, 1, 2});
    core::PhotoStyle own;
    own.frameWidth = 2;
    own.text = L"Third";
    SetStyleOfPhoto(profile, 3, own);
    CHECK((ListOrderOf(profile) == std::vector<core::PhotoId>{3, 1, 2}));
    const auto source = MakeSourcePicture(folder, L"new.jpg");

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // Once all three are on the desk: nothing goes on from a photo that is still loading.
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 3); }, kStartMs));
        DropFile(manager, source, FirstTileOf(manager));
    });
    CHECK(program.WaitForLog(L"Batch finished: 0 of 1 failed", running, kStartMs));
    Quit(program, running);

    CHECK(PhotosOf(profile).size() == 4);
    own.text.clear();
    CHECK(StyleOfPhoto(profile, 4) == own);
    CHECK((ListOrderOf(profile) == std::vector<core::PhotoId>{3, 1, 2, 4}));
}

// Randomize turns, resizes and moves each photo that is selected a little, and the list keeps it.
TEST(PhotoManagerRandomizesTheSelectedPhotos) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 2);
    const std::vector<core::PhotoRecord> before = PhotosOf(profile);
    REQUIRE(before.size() == 2);

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // This selects them all as well.
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 2); }, kStartMs));
        for (const ui::Command command : {ui::Command::RandomizeAngle, ui::Command::RandomizeSize,
                                          ui::Command::RandomizePosition}) {
            SendMessageW(manager, WM_COMMAND, ui::CommandId(command), 0);
        }
    });
    Quit(program, running);

    for (const core::PhotoRecord& after : PhotosOf(profile)) {
        const auto was = std::ranges::find(before, after.id, &core::PhotoRecord::id);
        REQUIRE(was != before.end());
        const core::PhotoPlacement& from = was->placement;
        const core::PhotoPlacement& to = after.placement;
        const std::wstring which = std::to_wstring(after.id);
        const float turn = std::fmod(to.angle - from.angle + 540.0f, 360.0f) - 180.0f;
        CHECK_FOR(std::abs(turn) >= 2 - 1e-3f && std::abs(turn) <= 6 + 1e-3f, which);
        const float resized = std::abs(to.sideLength / from.sideLength - 1);
        CHECK_FOR(resized >= 0.04f - 1e-5f && resized <= 0.10f + 1e-5f, which);
        // By a part of the side that it has by then.
        const double side = to.sideLength * after.monitor.scale;
        const double moved = std::hypot(to.centerX - from.centerX, to.centerY - from.centerY);
        CHECK_FOR(moved >= 0.04 * side - 0.71 && moved <= 0.10 * side + 0.71, which);
    }
}

// The photos that a command of the Photo Manager changes together are drawn after it, a part at a
// time, when the program comes back for them (PhotoDesk::DrawWaiting).
TEST(PhotoManagerDrawsThePhotosThatItChangesTogether) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 3);
    test::OnDesktop(desktop, [&] {
        // With it the photos get windows, and are drawn.
        const test::StandInDesktop explorer;
        CHECK(explorer.root() != nullptr);
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // This selects them all as well.
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 3); }, kStartMs));
        CHECK(WaitUntil([] { return SizesOfShownPhotos().size() == 3; }, kStartMs));
        const std::map<HWND, SIZE> before = SizesOfShownPhotos();

        SendMessageW(manager, WM_COMMAND, ui::CommandId(ui::Command::RandomizeSize), 0);
        CHECK(WaitUntil(
            [&] {
                const std::map<HWND, SIZE> now = SizesOfShownPhotos();
                return now.size() == 3 && std::ranges::all_of(now, [&](const auto& photo) {
                           const auto was = before.find(photo.first);
                           return was != before.end() && was->second.cx != photo.second.cx &&
                                  was->second.cy != photo.second.cy;
                       });
            },
            kStartMs));
        Quit(program, running);
    });
}

// The properties change the look of their photos and leave the drawing to the program, as "Make
// same" does.
TEST(PropertiesDrawThePhotosWhoseLookTheyChange) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 3);
    int width = 0;  // of the shadow, as the slider sets it
    test::OnDesktop(desktop, [&] {
        // With it the photos get windows, and are drawn.
        const test::StandInDesktop explorer;
        CHECK(explorer.root() != nullptr);
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // This selects them all as well.
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 3); }, kStartMs));
        CHECK(WaitUntil([] { return SizesOfShownPhotos().size() == 3; }, kStartMs));
        const std::map<HWND, SIZE> before = SizesOfShownPhotos();

        SendMessageW(manager, WM_COMMAND, ui::CommandId(ui::Command::Properties), 0);
        const HWND window = WaitForWindow(kDialogClass, L"Photo properties");
        REQUIRE(window != nullptr);
        // A wider or narrower shadow makes the window of each photo larger or smaller.
        const HWND shadow = GetDlgItem(window, ui::PropertiesWindow::kIdShadowSize);
        REQUIRE(shadow != nullptr);
        width = static_cast<int>(SendMessageW(shadow, TBM_GETPOS, 0, 0)) == 2 ? 9 : 2;
        SendMessageW(shadow, TBM_SETPOS, TRUE, width);
        SendMessageW(window, WM_HSCROLL, MAKEWPARAM(TB_THUMBTRACK, width),
                     reinterpret_cast<LPARAM>(shadow));
        CHECK(WaitUntil(
            [&] {
                const std::map<HWND, SIZE> now = SizesOfShownPhotos();
                return now.size() == 3 && std::ranges::all_of(now, [&](const auto& photo) {
                           const auto was = before.find(photo.first);
                           return was != before.end() && was->second.cx != photo.second.cx &&
                                  was->second.cy != photo.second.cy;
                       });
            },
            kStartMs));
        PressButtons(window, {IDOK});
        Quit(program, running);
    });
    for (const core::PhotoId id : {1, 2, 3}) {
        CHECK_FOR(StyleOfPhoto(profile, id).shadowWidth == width, std::to_wstring(id));
    }
}

// Small pictures are read quicker than their photos are drawn, so the results of the loader pile
// up. The program handles them a part at a time and has to come back for the rest by itself:
// after the last one, the loader has no news that would remind it. The Photo Manager stays
// closed, since the thumbnails that it asks for would be such news.
TEST(AllPhotosComeWhenTheyAreReadQuickerThanDrawn) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 60);
    test::OnDesktop(desktop, [&] {
        // With it the photos get windows, and are drawn.
        const test::StandInDesktop explorer;
        CHECK(explorer.root() != nullptr);
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(WaitUntil([] { return PhotoWindows().size() == 60; }, kStartMs));
        Quit(program, running);
    });
    CHECK(PhotosOf(profile).size() == 60);
}

// Windows asks a window to paint only when no message waits for its thread, and while the photos
// of a profile come, a message of the loader or one of the program's own always does. A menu that
// was opened meanwhile was shown and stayed a plain light rectangle until the last photo was
// there: the owner saw that with the menu of the icon, right after the start.
TEST(MenuIsPaintedWhileThePhotosOfTheProfileStillCome) {
    constexpr int kPhotos = 120;
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, kPhotos);
    test::OnDesktop(desktop, [&] {
        // With it the photos get windows, and are drawn: that is what takes the time.
        const test::StandInDesktop explorer;
        CHECK(explorer.root() != nullptr);
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        const std::optional<int> photos =
            DoneWhenMenuIsPainted([] { return static_cast<int>(PhotoWindows().size()); });
        CHECK(photos.has_value());
        CHECK_FOR(photos.value_or(kPhotos) < kPhotos, std::to_wstring(photos.value_or(-1)));
        // The photos go on coming under the menu, and closing ends it.
        CHECK(
            WaitUntil([] { return static_cast<int>(PhotoWindows().size()) == kPhotos; }, kStartMs));
        Quit(program, running);
    });
    CHECK_EQ(static_cast<int>(PhotosOf(profile).size()), kPhotos);
}

// The same while the photos that a command has changed together are drawn, a part at a time: each
// part comes with a message that the program posts to itself (Application::DrawWaitingPhotos).
TEST(MenuIsPaintedWhilePhotosThatChangedTogetherAreStillDrawn) {
    constexpr int kPhotos = 120;
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, kPhotos);
    // The test turns each photo twice, by 2 to 6 degrees either way, and tells by the size of
    // its window that it has been drawn. From 15 degrees every turn gives a window of another
    // size. An upright photo could be turned back to the size that it had: by 3 degrees, and
    // then by 6 the other way.
    SetAngleOfPhotos(profile, 15.0f);
    test::OnDesktop(desktop, [&] {
        // With it the photos get windows, and are drawn.
        const test::StandInDesktop explorer;
        CHECK(explorer.root() != nullptr);
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // This selects them all as well.
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, kPhotos); }, kStartMs));
        CHECK(WaitUntil([] { return static_cast<int>(SizesOfShownPhotos().size()) == kPhotos; },
                        kStartMs));
        // How many photos have a window of another size than they had: each has, once it has
        // been drawn at its new angle.
        const auto drawnAnewSince = [](const std::map<HWND, SIZE>& before) {
            const std::map<HWND, SIZE> now = SizesOfShownPhotos();
            return static_cast<int>(std::ranges::count_if(now, [&before](const auto& photo) {
                const auto was = before.find(photo.first);
                return was != before.end() &&
                       (was->second.cx != photo.second.cx || was->second.cy != photo.second.cy);
            }));
        };
        // Turned, a photo has a window of another size, and needs no other pixels than it has: a
        // larger photo asks the loader for sharper ones, and then the results of the loader
        // have the menu painted, which is what the test before this one is about.
        const auto turn = [manager] {
            SendMessageW(manager, WM_COMMAND, ui::CommandId(ui::Command::RandomizeAngle), 0);
        };

        // The photos of a profile keep no pixels once they are drawn, so for the first change
        // the loader brings them, and each is drawn as it comes. They are there for a second
        // change soon after, and only that one is drawn in the way that this test is about.
        const std::map<HWND, SIZE> atFirst = SizesOfShownPhotos();
        turn();
        CHECK(WaitUntil([&] { return drawnAnewSince(atFirst) == kPhotos; }, kStartMs));

        const std::map<HWND, SIZE> before = SizesOfShownPhotos();
        turn();
        const std::optional<int> drawn =
            DoneWhenMenuIsPainted([&] { return drawnAnewSince(before); });
        CHECK(drawn.has_value());
        CHECK_FOR(drawn.value_or(kPhotos) < kPhotos, std::to_wstring(drawn.value_or(-1)));
        CHECK(WaitUntil([&] { return drawnAnewSince(before) == kPhotos; }, kStartMs));
        Quit(program, running);
    });
}

// What keeps the pointer from flickering (win::EndStartFeedback). With an empty profile the
// program shows no other window of its own. Windows shows some after it on a hidden desktop, for
// its text services. This is seen also on a computer where the next test sees nothing.
TEST(ProgramShowsAWindowAndTakesItAwayBeforeAllOthers) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    test::OnDesktop(desktop, [&] {
        const News shown(EVENT_OBJECT_SHOW, OBJID_WINDOW);
        const Process running =
            program.Start(ProfileArgument(folder / L"profile"), STARTF_FORCEONFEEDBACK);
        CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
        CHECK(WaitUntil([&] { return !shown.Windows().empty(); }, kExitMs));
        const std::vector<HWND>& windows = shown.Windows();
        CHECK(!windows.empty() && !IsWindow(windows.front()));
        Quit(program, running);
    });
}

// Explorer of Windows 10 moves the icons into another window for each Win+D and back, and raises
// that window over the photos. The program follows when Windows tells it: the timer that looks for
// a new Explorer comes every two seconds, and six changes would take it more than ten.
TEST(PhotosFollowTheIconsOfTheDesktopAtOnce) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 3);
    test::OnDesktop(desktop, [&] {
        test::StandInDesktop explorer;
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(WaitUntil([] { return PhotoWindowsShown() == 3; }, kStartMs));
        const std::vector<HWND> before = PhotoWindows();
        const auto followed = [&explorer] {
            const std::vector<HWND> photos = PhotoWindows();
            return std::ranges::all_of(photos, [&explorer](HWND photo) {
                return GetWindow(photo, GW_OWNER) == explorer.root() &&
                       test::LiesOver(photo, explorer.root());
            });
        };
        CHECK(followed());
        const ULONGLONG started = GetTickCount64();
        for (int round = 0; round < 3; ++round) {
            explorer.Raise();
            CHECK(WaitUntil(followed, kStartMs));
            explorer.Lower();
            CHECK(WaitUntil(followed, kStartMs));
        }
        const ULONGLONG took = GetTickCount64() - started;
        CHECK_FOR(took < 5000, std::to_wstring(took) + L" ms");
        // The same windows, and not new ones, in whatever order they lie at this moment.
        const std::vector<HWND> after = PhotoWindows();
        const bool same = std::ranges::is_permutation(after, before);
        CHECK_FOR(same, WindowsAndLog(before, program));
        // And in the order that they had, once the desk has seen to it. The photos have followed
        // as soon as the last one has its new owner, which is before that: the desk puts them in
        // order next, and looks again 30 ms later (PhotoDesk::EnsureAttached, KeepOrder).
        if (same) {
            CHECK_FOR(WaitUntil([&before] { return PhotoWindows() == before; }, kStartMs),
                      WindowsAndLog(before, program));
        }
        CHECK(PhotoWindowsShown() == 3);
        Quit(program, running);
    });
}

// Started as Explorer starts programs, the program had Windows put the ring of a starting program
// to the pointer and take it away again with nearly every photo that came.
TEST(PointerDoesNotFlickerWhileThePhotosCome) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 30);
    test::OnDesktop(desktop, [&] {
        const test::StandInDesktop explorer;
        CHECK(explorer.root() != nullptr);
        const News shapes(EVENT_OBJECT_NAMECHANGE, OBJID_CURSOR);
        const Process running = program.Start(ProfileArgument(profile), STARTF_FORCEONFEEDBACK);
        CHECK(WaitUntil([] { return PhotoWindowsShown() == 30; }, kStartMs));
        const size_t changes = shapes.Windows().size();
        CHECK_FOR(changes <= 3, std::to_wstring(changes));
        if (changes == 0) {
            // Not even the ring of the start, which goes once: so it is on the runners of GitHub.
            // tools/coverage.ps1 prints this line, so the report shows what was not checked.
            std::printf("  not checked: Windows tells nothing of the pointer in this session\n");
        }
        Quit(program, running);
    });
}

// A photo has its tile while its picture is being read. If that cannot be read, the tile goes:
// there is nothing to do with such a photo. It stays in the list of the profile.
TEST(PhotoWhosePictureCannotBeReadLosesItsTile) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 3);
    // The last one to come, so that nothing after it brings news to the window. The others are
    // so large that it waits for them, and is seen among them.
    render::ImageCodec codec;
    for (const wchar_t* name : {L"00001.jpg", L"00002.png"}) {
        CHECK(codec.SavePng(profile / L"images" / name,
                            test::SplitPicture(4000, 3000, test::kBlue, test::kRed)));
    }
    test::WriteBytes(profile / L"images" / L"00003.jpg", "no picture");

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 3 photo(s)", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        bool allSelected = false;
        CHECK(WaitUntil(
            [&] {
                allSelected = allSelected || HasLoadedPhotos(manager, 3);
                return HasLoadedPhotos(manager, 2);
            },
            kStartMs));
        CHECK(!allSelected);
    });
    CHECK(program.WaitForLog(L"Photo 3: cannot load the picture", running, kStartMs));
    Quit(program, running);
    CHECK((ListOrderOf(profile) == std::vector<core::PhotoId>{1, 2, 3}));
}

// A photo that is deleted without a question leaves the list, the Photo Manager and the desk,
// and its picture and its thumbnail leave the folder. The others stay as they were.
TEST(DeletedPhotoLeavesTheListAndItsFilesLeaveTheFolder) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 3);
    SetListOrder(profile, {3, 2, 1});
    core::AppOptions options = OptionsOf(profile);
    options.settings.confirmDelete = false;
    CHECK(win::WriteTextFileAtomic(profile / L"options.ini",
                                   core::WriteOptions(options).Serialize()));

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 3 photo(s)", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        PostMessageW(main, kDeferredCommandMessage, kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // Once all three are on the desk: a photo that is still loading cannot be deleted.
        const HWND list = FindWindowExW(manager, nullptr, WC_LISTVIEWW, nullptr);
        CHECK(list != nullptr);
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 3); }, kStartMs));
        PostMessageW(main, kDeferredCommandMessage, kMenuDelete, 2);
        CHECK(WaitUntil([&] { return SendMessageW(list, LVM_GETITEMCOUNT, 0, 0) == 2; }, kStartMs));
    });
    CHECK(WaitUntil([&] { return !std::filesystem::exists(profile / L"images" / L"00002.png"); },
                    kStartMs));
    // The list has lost the photo by then: it goes first, so that no record is without a picture.
    CHECK((ListOrderOf(profile) == std::vector<core::PhotoId>{3, 1}));
    Quit(program, running);

    CHECK((ListOrderOf(profile) == std::vector<core::PhotoId>{3, 1}));
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 2);
    if (photos.size() == 2) {
        // The photo that lay on the deleted one lies on the bottom one now.
        CHECK(photos[0].id == 1 && photos[0].order == 0);
        CHECK(photos[1].id == 3 && photos[1].order == 1);
    }
    CHECK((FilesIn(profile / L"images") == std::vector<std::wstring>{L"00001.jpg", L"00003.jpg"}));
    CHECK((FilesIn(profile / L"thumbs") == std::vector<std::wstring>{L"00001.jpg", L"00003.jpg"}));
    CHECK(OptionsOf(profile).photoIdCounter == 4);
}

// The program is closed while the photos of its profile are still loading. Closing keeps the
// new photos that the loader has finished, and these are not new: they are in the list whether
// they have been loaded or not, and stay there as they were.
TEST(PhotosThatAreLoadingWhenTheProgramClosesStayAsTheyWere) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto images = profile / L"images";
    MakeProfile(profile, 6);
    // Pictures so large that the loader is still at work on them when the program closes.
    render::ImageCodec codec;
    const auto large = folder / L"large.png";
    CHECK(codec.SavePng(large, test::SplitPicture(4000, 3000, test::kBlue, test::kRed)));
    const std::vector<core::PhotoRecord> before = PhotosOf(profile);
    REQUIRE(before.size() == 6);
    for (const core::PhotoRecord& photo : before) {
        std::filesystem::copy_file(large, images / photo.pictureFile,
                                   std::filesystem::copy_options::overwrite_existing);
    }
    const std::vector<std::wstring> pictures = FilesIn(images);
    {
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has 6 photo(s)", running, kStartMs));
        test::OnDesktop(
            desktop, [] { PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), WM_CLOSE, 0, 0); });
        CHECK(running.WaitForExit(kExitMs) == 0u);
    }
    CHECK(program.Log().find(L"added while the program was closing") == std::wstring::npos);

    // From the bottom photo to the top one, as before.
    const std::vector<core::PhotoRecord> after = PhotosOf(profile);
    REQUIRE(after.size() == before.size());
    for (size_t i = 0; i < after.size(); ++i) {
        const std::wstring name = before[i].pictureFile;
        CHECK_FOR(after[i].id == before[i].id && after[i].pictureFile == name, name);
        CHECK_FOR(after[i].listIndex == before[i].listIndex, name);
        CHECK_FOR(std::abs(after[i].placement.sideLength - before[i].placement.sideLength) < 1e-3,
                  name);
        CHECK_FOR(std::abs(after[i].placement.angle - before[i].placement.angle) < 1e-3, name);
    }
    CHECK(FilesIn(images) == pictures);
    CHECK(OptionsOf(profile).photoIdCounter == 7);
}

TEST(NewPhotoTakesTheDefaultStyleAndTheOthersKeepTheirs) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    SetDefaultStyle(profile, ChosenLook());
    const auto source = MakeSourcePicture(folder, L"new.jpg");

    const Process running = program.Start(ProfileArgument(profile));
    AddPhoto(program, desktop, running, source);
    Quit(program, running);

    CHECK(PhotosOf(profile).size() == 2);
    CHECK(StyleOfPhoto(profile, 1) == core::PhotoStyle{});
    CHECK(StyleOfPhoto(profile, 2) == ChosenLook());
    // The program saves the style that it has read.
    CHECK(OptionsOf(profile).defaultStyle == ChosenLook());
}

// A photo added from another one continues its look, as it always did.
TEST(PhotoAddedToAPhotoTakesItsLookNotTheDefaultStyle) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    core::PhotoStyle own;
    own.frameWidth = 2;
    own.text = L"Kept";
    SetStyleOfFirstPhoto(profile, own);
    SetDefaultStyle(profile, ChosenLook());
    const auto source = MakeSourcePicture(folder, L"new.jpg");

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // On its tile in the Photo Manager: a desktop without a shell has no
        // windows of photos to drop anything on.
        DropFile(manager, source, FirstTileOf(manager));
    });
    CHECK(program.WaitForLog(L"Batch finished: 0 of 1 failed", running, kStartMs));
    Quit(program, running);

    CHECK(PhotosOf(profile).size() == 2);
    CHECK(StyleOfPhoto(profile, 1) == own);
    // The look of the first photo, without its caption.
    own.text.clear();
    CHECK(StyleOfPhoto(profile, 2) == own);
    // It lies there turned a little, also when it is the only one that was dropped.
    CHECK_NEAR(AngleOfPhoto(profile, 2), AngleOfPhoto(profile, 1) - 3, 1e-3);
}

// A photo that is pasted over another one is turned from it as a dropped one is.
TEST(PhotosPastedOverAPhotoAreTurnedFromIt) {
    const ScratchFolder folder;
    const test::OwnWindowStation station;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    const float below = AngleOfPhoto(profile, 1);
    const std::vector<std::filesystem::path> files{MakeSourcePicture(folder, L"first.jpg"),
                                                   MakeSourcePicture(folder, L"second.jpg")};

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        PostMessageW(main, kDeferredCommandMessage, kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        // Once it is on the desk: nothing goes on from a photo that is still loading.
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 1); }, kStartMs));

        // As the menu of the photo asks for it: a picture first, and then two files.
        Copy(station, CF_DIB, BlackBitmap(40, 30));
        PostMessageW(main, kDeferredCommandMessage, kMenuPaste, 1);
        CHECK(program.WaitForLog(L"Batch finished: 0 of 1 failed", running, kStartMs));
        Copy(station, CF_HDROP, ListOfFiles(files));
        PostMessageW(main, kDeferredCommandMessage, kMenuPaste, 1);
        CHECK(program.WaitForLog(L"Batch finished: 0 of 2 failed", running, kStartMs));
    });
    Quit(program, running);

    CHECK(PhotosOf(profile).size() == 4);
    CHECK_NEAR(AngleOfPhoto(profile, 1), below, 1e-3);
    CHECK_NEAR(AngleOfPhoto(profile, 2), below - 3, 1e-3);
    // Several are fanned out, and the first of them does not cover the photo either.
    CHECK_NEAR(AngleOfPhoto(profile, 3), below - 3, 1e-3);
    CHECK_NEAR(AngleOfPhoto(profile, 4), below - 6, 1e-3);
}

// Each was turned by three degrees more than the one before, so the sixtieth lay upside down.
TEST(ManyPhotosDroppedOnAPhotoAreAHeapThatStaysOnTheScreen) {
    constexpr int kDropped = 70;
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    // So near the corner that the heap has room on one side only.
    const core::MonitorBounds monitor = PhotosOf(profile).front().monitor;
    const core::ScreenRect area = core::WorkAreaOf(monitor, WorkAreasOfTheProgram());
    SetPlaceOfFirstPhoto(profile, area.right - 100, area.bottom - 100);
    const std::vector<std::filesystem::path> files(kDropped, MakeSourcePicture(folder, L"new.jpg"));

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 1); }, kStartMs));
        DropFiles(manager, files, FirstTileOf(manager));
    });
    CHECK(program.WaitForLog(std::format(L"Batch finished: 0 of {} failed", kDropped), running,
                             kStartMs));
    Quit(program, running);

    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    REQUIRE(photos.size() == kDropped + 1);
    const auto below = std::ranges::find(photos, 1, &core::PhotoRecord::id);
    REQUIRE(below != photos.end());
    double widest = 0;
    for (const core::PhotoRecord& photo : photos) {
        const std::wstring which = std::to_wstring(photo.id);
        CHECK_FOR(photo.placement.angle <= 12.01f || photo.placement.angle >= 347.99f, which);
        // Its side in pixels reaches further than half of it, however it is turned.
        const double side = photo.placement.sideLength * monitor.scale;
        CHECK_FOR(photo.placement.centerX <= below->placement.centerX + 0.01 &&
                      photo.placement.centerX >= area.left + side,
                  which);
        CHECK_FOR(photo.placement.centerY <= below->placement.centerY + 0.01 &&
                      photo.placement.centerY >= area.top + side,
                  which);
        widest = std::max(widest, std::hypot(photo.placement.centerX - below->placement.centerX,
                                             photo.placement.centerY - below->placement.centerY) /
                                      side);
    }
    // Some of each can be seen, and they are a heap on the photo still.
    CHECK(widest > 0.4 && widest < 0.65);
}

// The monitor that the list names is not there. While somebody is connected to the session, the
// photo takes one that is, and the new ones lie there with it. While nobody is, it keeps its own,
// and the new ones have to take that too: they took the stand-in that Windows has then, and lay
// elsewhere once the real monitors were back. So only a run with -Disconnected of
// tools\tests_in_sandbox.ps1 shows that.
TEST(NewPhotosAreOnTheMonitorOfThePhotosThatAreThere) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    const core::MonitorBounds left{-1920, 0, 1920, 1080, 1.0f, L"\\\\.\\DISPLAY9999"};
    SetMonitorOfFirstPhoto(profile, left);
    SetPlaceOfFirstPhoto(profile, -900, 500);
    const auto source = MakeSourcePicture(folder, L"new.jpg");

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 1); }, kStartMs));
        // On the photo, as many as make a fan and the beginning of a heap, and then one on no
        // photo, which comes among those that are there.
        DropFiles(manager, std::vector<std::filesystem::path>(6, source), FirstTileOf(manager));
        CHECK(program.WaitForLog(L"Batch finished: 0 of 6 failed", running, kStartMs));
        DropFile(manager, source);
        CHECK(program.WaitForLog(L"Batch finished: 0 of 1 failed", running, kStartMs));
    });
    Quit(program, running);

    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    REQUIRE(photos.size() == 8);
    const auto first = std::ranges::find(photos, 1, &core::PhotoRecord::id);
    REQUIRE(first != photos.end());
    CHECK((first->monitor == left) == core::IsDisconnected(win::EnumerateMonitors()));
    for (const core::PhotoRecord& photo : photos) {
        const std::wstring which = std::to_wstring(photo.id);
        CHECK_FOR(photo.monitor == first->monitor, which);
        CHECK_FOR(photo.monitor.Contains(photo.placement.centerX, photo.placement.centerY), which);
    }
}

TEST(DefaultStyleWindowSavesTheLookOnOkAlone) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    SetDefaultStyle(profile, ChosenLook());
    const wchar_t kAdded[] = L"Batch finished: 0 of 1 failed";

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
    // Cancel leaves the style, whatever was pressed before it.
    UseDefaultStyleWindow(desktop, {kPropertiesDefaults, IDCANCEL});
    AddPhoto(program, desktop, running, MakeSourcePicture(folder, L"first.jpg"));
    // Defaults in this window are the built-in look, and OK saves it at once.
    UseDefaultStyleWindow(desktop, {kPropertiesDefaults, IDOK});
    CHECK(
        WaitUntil([&] { return OptionsOf(profile).defaultStyle == core::PhotoStyle{}; }, kStartMs));
    AddPhoto(program, desktop, running, MakeSourcePicture(folder, L"second.jpg"));
    CHECK(WaitUntil([&] { return TimesInLog(program, kAdded) == 2; }, kStartMs));
    Quit(program, running);

    CHECK(PhotosOf(profile).size() == 2);
    // The photo that was added before keeps the look that it was given.
    CHECK(StyleOfPhoto(profile, 1) == ChosenLook());
    CHECK(StyleOfPhoto(profile, 2) == core::PhotoStyle{});
    CHECK(OptionsOf(profile).defaultStyle == core::PhotoStyle{});
}

// OK in the Settings window gives the program all of its settings at once. What a row was
// changed to is kept and saved at once, and a setting whose row nobody touched stays as it was.
TEST(OptionsWindowSetsWhatItsRowsHaveOnOk) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    core::Settings expected = OptionsOf(profile).settings;
    CHECK(!expected.naturalShuffling);  // as the profile has it, which is not the built-in value

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForLog(L"Profile has 1 photo(s)", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage, kMenuOptions,
                     0);
        const HWND options = WaitForWindow(kDialogClass, L"Settings");
        const HWND confirmDelete = ControlWithText(options, L"Confirm delete");
        const HWND dropping = ControlWithText(options, L"Allow dropping photos on the desktop");
        const HWND autoClose = ControlWithText(options, L"Auto close");
        CHECK(options && confirmDelete && dropping && autoClose);
        SendMessageW(confirmDelete, BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(dropping, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(autoClose, BM_SETCHECK, BST_UNCHECKED, 0);
        PressButtons(options, {IDOK});
    });
    expected.confirmDelete = false;
    expected.photoManager.dropping = true;
    expected.cropBoard.autoClose = false;
    CHECK(WaitUntil([&] { return OptionsOf(profile).settings == expected; }, kStartMs));
    Quit(program, running);

    CHECK(OptionsOf(profile).settings == expected);
    CHECK(OptionsOf(profile).photoIdCounter == 2);
    CHECK(PhotosOf(profile).size() == 1);
}

TEST(DefaultsOfAPhotoGiveItTheDefaultStyleOfTheProfile) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    core::PhotoStyle own;
    own.text = L"Kept";
    SetStyleOfFirstPhoto(profile, own);
    SetDefaultStyle(profile, ChosenLook());

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        HWND window = nullptr;
        // The command does nothing until the photo has been loaded.
        CHECK(WaitUntil(
            [&] {
                PostMessageW(main, kDeferredCommandMessage, kMenuProperties, 1);
                window = FindWindowW(kDialogClass, L"Photo properties");
                return window && IsWindowVisible(window);
            },
            kStartMs));
        PressButtons(window, {kPropertiesDefaults, IDOK});
    });
    Quit(program, running);

    core::PhotoStyle expected = ChosenLook();
    expected.text = L"Kept";
    CHECK(StyleOfPhoto(profile, 1) == expected);
}

namespace {

const wchar_t kWelcomeLine[] = L"New profile: 5 photos to start with";

// The main display and its work area, as the program finds them on the hidden desktop. These
// tests are not aware of scales, so they ask as the program does.
struct MainDisplay {
    core::MonitorBounds monitor;
    core::ScreenRect workArea;
};

MainDisplay MainDisplayOn(const HiddenDesktop& desktop) {
    MainDisplay display;
    test::OnDesktop(desktop, [&display] {
        const DPI_AWARENESS_CONTEXT before =
            SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        display.monitor = win::PrimaryMonitor();
        display.workArea = core::WorkAreaOf(display.monitor, win::EnumerateWorkAreas());
        SetThreadDpiAwarenessContext(before);
    });
    return display;
}

// Where the Photo Manager is on the hidden desktop, in physical pixels, once it lists so many
// photos. Nothing if it does not open by itself, or does not get the photos.
std::optional<core::ScreenRect> PlaceOfManagerWith(const HiddenDesktop& desktop, int photos) {
    std::optional<core::ScreenRect> place;
    test::OnDesktop(desktop, [&] {
        const DPI_AWARENESS_CONTEXT before =
            SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi", L"Photo Manager");
        const HWND list =
            manager ? FindWindowExW(manager, nullptr, WC_LISTVIEWW, nullptr) : nullptr;
        if (list && WaitUntil([&] { return ListView_GetItemCount(list) == photos; }, kStartMs)) {
            RECT rect{};
            GetWindowRect(manager, &rect);
            place = core::ScreenRect{rect.left, rect.top, rect.right, rect.bottom};
        }
        SetThreadDpiAwarenessContext(before);
    });
    return place;
}

std::vector<std::wstring> NamesOfFirstPictures() {
    return {L"00001.png", L"00002.png", L"00003.png", L"00004.png", L"00005.png"};
}

// What the program writes about the language that a new profile starts in.
const wchar_t kLanguageLine[] = L"Language of a new profile: ";

}  // namespace

// The first start of the program. No test sees the photos themselves: the hidden desktop has
// no Explorer to show them on. What is tested is what the program keeps of them, the pictures
// that it draws, and the window that it opens.
TEST(NewProfileStartsWithFivePhotosAndThePhotoManager) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const std::wstring startup = StartupEntry();
    const MainDisplay display = MainDisplayOn(desktop);
    CHECK(display.monitor.IsValid());
    const core::AppOptions defaults;
    const core::WelcomeLayout expected =
        core::MakeWelcomeLayout(display.monitor, display.workArea, core::PhotoStyle{},
                                defaults.photoManager.width, defaults.photoManager.height);

    const Process running = program.Start(WelcomingProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(kWelcomeLine, running, kStartMs));
    // The Photo Manager opens by itself, below the photos, and lists them once they are drawn.
    const std::optional<core::ScreenRect> manager = PlaceOfManagerWith(desktop, 5);
    CHECK(manager.has_value());
    if (manager) {
        CHECK_NEAR(manager->left, expected.manager.left, 1);
        CHECK_NEAR(manager->top, expected.manager.top, 1);
        CHECK_NEAR(manager->right, expected.manager.right, 1);
        CHECK_NEAR(manager->bottom, expected.manager.bottom, 1);
    }
    CHECK(program.WaitForLog(L"Batch finished: 0 of 5 failed", running, kStartMs));
    for (int id = 1; id <= 5; ++id) {
        CHECK(std::filesystem::exists(profile / L"thumbs" / (core::PhotoIdString(id) + L".jpg")));
    }
    // The photos are saved as soon as they are there, not only when the program closes.
    CHECK(WaitUntil([&profile] { return PhotosOf(profile).size() == 5; }, kStartMs));
    Quit(program, running);

    const std::wstring log = program.Log();
    CHECK(log.find(L"cannot load") == std::wstring::npos);
    CHECK(StartupEntry() == startup);

    // They are photos of the profile like any other, each with its picture.
    CHECK(FilesIn(profile / L"images") == NamesOfFirstPictures());
    CHECK(OptionsOf(profile).photoIdCounter == 6);
    std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 5);
    if (photos.size() != 5) {
        return;
    }
    // As the list has them, which is their order in the Photo Manager.
    std::ranges::sort(photos, [](const core::PhotoRecord& a, const core::PhotoRecord& b) {
        return a.listIndex < b.listIndex;
    });
    const render::GdiplusSession gdiplus;
    CHECK(gdiplus.ok());
    render::ImageCodec codec;
    for (size_t i = 0; i < photos.size(); ++i) {
        const core::PhotoRecord& photo = photos[i];
        const auto picture = static_cast<core::WelcomePicture>(i);
        const std::wstring name = L"photo " + std::to_wstring(i + 1);
        // The list goes from left to right, as the photos do.
        CHECK_FOR(photo.id == static_cast<core::PhotoId>(i + 1), name);
        CHECK_FOR(photo.pictureFile == NamesOfFirstPictures()[i], name);
        // On the desktop they lie as the fan has them, the polar night on top.
        const auto inStack = std::ranges::find(core::kWelcomeStack, picture);
        CHECK_FOR(photo.order == inStack - core::kWelcomeStack.begin(), name);

        const core::PhotoPlacement& placement = expected.photos[i];
        CHECK_FOR(std::abs(photo.placement.centerX - placement.centerX) < 0.05, name);
        CHECK_FOR(std::abs(photo.placement.centerY - placement.centerY) < 0.05, name);
        CHECK_FOR(photo.placement.sideLength == placement.sideLength, name);
        CHECK_FOR(std::abs(photo.placement.angle - placement.angle) < 1e-3, name);
        CHECK_FOR(photo.monitor.SameArea(display.monitor), name);
        CHECK_FOR(display.monitor.Contains(photo.placement.centerX, photo.placement.centerY), name);

        // The built-in look, and a caption on two of them.
        core::PhotoStyle look;
        if (picture == core::WelcomePicture::PolarNight) {
            look.text = L"Polar night";
        } else if (picture == core::WelcomePicture::Lighthouse) {
            look.text = L"Lighthouse";
        }
        CHECK_FOR(photo.style == look, name);

        // The picture in the profile is the one that the program draws, pixel for pixel.
        const render::DecodedImage stored =
            codec.Decode(profile / L"images" / photo.pictureFile, 4000, {});
        const core::PixelBuffer drawn = render::DrawWelcomePicture(picture, 1280);
        CHECK_FOR(std::max(stored.fullWidth, stored.fullHeight) == 1280, name);
        CHECK_FOR(!drawn.empty() && stored.pixels.pixels == drawn.pixels, name);
    }
}

TEST(FirstPhotosComeOnlyOnce) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    {
        const Process running = program.Start(WelcomingProfileArgument(profile));
        CHECK(program.WaitForLog(kWelcomeLine, running, kStartMs));
        CHECK(PlaceOfManagerWith(desktop, 5).has_value());
        Quit(program, running);
    }
    CHECK(PhotosOf(profile).size() == 5);
    const auto pictures = ContentsOf(profile / L"images");
    CHECK(pictures.size() == 5);

    // The second start finds a profile and shows what is in it: nothing is added.
    {
        const Process running = program.Start(WelcomingProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has 5 photo(s)", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(L"New profile") == std::wstring::npos);
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
    CHECK(PhotosOf(profile).size() == 5);
    CHECK(OptionsOf(profile).photoIdCounter == 6);
    CHECK(ContentsOf(profile / L"images") == pictures);

    // Nor do the photos come back when all of them have been deleted. That leaves an empty
    // list and no pictures, but still a profile.
    CHECK(
        win::WriteTextFileAtomic(profile / L"photos.ini", core::WritePhotoRecords({}).Serialize()));
    for (const std::wstring& name : NamesOfFirstPictures()) {
        CHECK(std::filesystem::remove(profile / L"images" / name));
    }
    {
        const Process running = program.Start(WelcomingProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(L"New profile") == std::wstring::npos);
    CHECK(PhotosOf(profile).empty());
    CHECK(FilesIn(profile / L"images").empty());
    CHECK(OptionsOf(profile).photoIdCounter == 6);
}

// The program is closed while it makes its first photos. Those whose pictures are in the
// profile by then are kept, as photos that are being added are, and the next start shows them.
// The others do not come anymore: the profile is no longer new.
TEST(FirstPhotosThatAreMadeWhenTheProgramClosesAreKept) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto images = profile / L"images";
    {
        const Process running = program.Start(WelcomingProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        test::OnDesktop(desktop, [&] {
            // Once the first picture is being written, the loader is at work on the photos.
            const ULONGLONG deadline = GetTickCount64() + kStartMs;
            while ((!std::filesystem::exists(images) || FilesIn(images).empty()) &&
                   GetTickCount64() < deadline) {
                Sleep(1);
            }
            PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), WM_CLOSE, 0, 0);
        });
        CHECK(running.WaitForExit(kExitMs) == 0u);
    }

    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK_FOR(!photos.empty() && photos.size() <= 5, std::to_wstring(photos.size()));
    std::vector<std::wstring> pictures;
    for (const core::PhotoRecord& photo : photos) {
        pictures.push_back(photo.pictureFile);
        // Each is one of the five, with its own picture, on the main display.
        const std::wstring name = photo.pictureFile;
        CHECK_FOR(photo.id >= 1 && photo.id <= 5, name);
        if (photo.id >= 1 && photo.id <= 5) {
            CHECK_FOR(name == NamesOfFirstPictures()[static_cast<size_t>(photo.id - 1)], name);
        }
        CHECK_FOR(photo.placement.sideLength > 0 && photo.monitor.width > 0, name);
    }
    std::ranges::sort(pictures);
    // Every picture in the folder has its photo, and every photo its picture.
    CHECK(FilesIn(images) == pictures);

    {
        const Process running = program.Start(WelcomingProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(std::format(L"Profile has {} photo(s)", photos.size()), running,
                                 kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(L"New profile") == std::wstring::npos);
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
    CHECK(PhotosOf(profile).size() == photos.size());
    CHECK(FilesIn(images) == pictures);
}

// Nobody has chosen a language for a new profile, so Windows is asked for its own. Which one
// that is depends on the computer. So the test puts a language into the profile that is for
// the language of this Windows, whatever it is: the program has to find it, without being
// told, and keep it.
TEST(NewProfileTakesTheLanguageOfWindows) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    // Without the language that every other test asks for.
    const std::wstring arguments = L"--no-welcome" + PathArgument(L"--profile", profile);
    const std::vector<std::wstring> languages = win::PreferredUiLanguages();
    CHECK(!languages.empty());
    if (languages.empty()) {
        return;
    }
    std::wstring ofWindows;
    for (const std::wstring& name : languages) {
        ofWindows += (ofWindows.empty() ? L"" : L", ") + name;
    }
    // A translation in its folder does not make a profile: there are no settings yet. Of two
    // languages for the same one of Windows the first by the name of its file is taken, and
    // some built-in ones name a country, as `zh-CN`. So the name of this file comes before
    // all of theirs.
    std::filesystem::create_directories(profile / L"languages");
    CHECK(win::WriteTextFileAtomic(profile / L"languages" / L"Ahead.ini",
                                   L"[Main]\r\nName=Ahead\r\nLocale=" + languages.front() +
                                       L"\r\n[Strings]\r\nMain.BtnOk.Caption=Fine\r\n"));
    {
        const Process running = program.Start(arguments);
        CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
        Quit(program, running);
    }
    const std::wstring language = OptionsOf(profile).settings.language;
    CHECK_FOR(language == L"Ahead", language);
    const std::wstring line =
        std::wstring(kLanguageLine) + L"Ahead (Windows has " + ofWindows + L")";
    CHECK_FOR(program.Log().find(line) != std::wstring::npos, line);

    // From then on the language is that of the profile, and Windows is not asked again. The
    // log of the first start is there until the program has begun a new one, with the line
    // that is waited for, so the window comes first.
    {
        const Process running = program.Start(arguments);
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(kLanguageLine) == std::wstring::npos);
    CHECK(OptionsOf(profile).settings.language == language);
}

// The command line can name the language instead, in whatever case. The first photos have
// their captions in it, the windows their titles, and the profile keeps it.
TEST(NewProfileStartsInTheLanguageThatIsAskedFor) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const std::wstring arguments = L"--language=RUSSIAN" + PathArgument(L"--profile", profile);
    {
        const Process running = program.Start(arguments);
        CHECK(program.WaitForLog(std::wstring(kLanguageLine) + L"russian (asked for at start)",
                                 running, kStartMs));
        HWND manager = nullptr;
        test::OnDesktop(desktop, [&manager] {
            manager = WaitForWindow(L"PolarPins.Sdi", L"Менеджер фотографий");
        });
        CHECK(manager != nullptr);
        CHECK(program.WaitForLog(L"Batch finished: 0 of 5 failed", running, kStartMs));
        CHECK(WaitUntil([&profile] { return PhotosOf(profile).size() == 5; }, kStartMs));
        Quit(program, running);
    }
    CHECK(OptionsOf(profile).settings.language == L"russian");
    std::vector<std::wstring> captions;
    for (const core::PhotoRecord& photo : PhotosOf(profile)) {
        if (!photo.style.text.empty()) {
            captions.push_back(photo.style.text);
        }
    }
    std::ranges::sort(captions);
    CHECK((captions == std::vector<std::wstring>{L"Маяк", L"Полярная ночь"}));

    // Another language at a later start is not for a profile that is there.
    {
        const Process running = program.Start(WelcomingProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has 5 photo(s)", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(kLanguageLine) == std::wstring::npos);
    CHECK(OptionsOf(profile).settings.language == L"russian");
}

// A language file is read on the thread of the windows: at the start, and each file once more
// when the options list the languages, while the desktop waits for that thread. Anyone can put
// one into a profile, and a backup brings its own. So a file with far more texts than the
// program has must not take longer for each of them. With these 50 000, all in the one
// section, the program once had not read its profile 20 seconds after its start.
TEST(ProgramStartsInALanguageWithFarMoreTextsThanItHas) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    std::wstring language = L"[Main]\r\nName=Long\r\n[Strings]\r\n";
    for (int i = 0; i < 50000; ++i) {
        language += std::format(L"Main.Text.{}=A text\r\n", i);
    }
    language += L"OptionsWnd.Form.Caption=Options of the long language\r\n";
    std::filesystem::create_directories(profile / L"languages");
    CHECK(win::WriteTextFileAtomic(profile / L"languages" / L"Long.ini", language));

    const Process running =
        program.Start(L"--no-welcome --language=long" + PathArgument(L"--profile", profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
    test::OnDesktop(desktop, [] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage, kMenuOptions,
                     0);
        const HWND options = WaitForWindow(kDialogClass, L"Options of the long language");
        CHECK(options != nullptr);
        PressButtons(options, {IDCANCEL});
    });
    Quit(program, running);
    CHECK(OptionsOf(profile).settings.language == L"Long");
    CHECK(program.Log().ends_with(L" Exit\r\n"));
}
