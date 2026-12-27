// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <shlobj.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <optional>
#include <random>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/photo_layout.hpp"
#include "core/photo_list.hpp"
#include "core/placement.hpp"
#include "order_moves.hpp"
#include "pointer_place.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "stand_in_desktop.hpp"
#include "stand_in_displays.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/photo_desk.hpp"
#include "win/desktop.hpp"
#include "win/logger.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

constexpr wchar_t kPhotoClass[] = L"PolarPins.Photo";
constexpr wchar_t kWallClass[] = L"PolarPins.ShadeWall";

// In a list of windows, the layer that dims the photos under it.
constexpr core::PhotoId kWall = -1;

using Order = std::vector<core::PhotoId>;

struct Listener final : ui::PhotoDeskListener {
    void OnPhotoMenuRequested(core::PhotoId id, POINT) override { menus.push_back(id); }
    void OnPhotoFilesDropped(core::PhotoId id, std::vector<std::wstring> files) override {
        dropped.emplace_back(id, std::move(files));
    }
    void OnPhotoPixelsNeeded(const core::PhotoRecord& record, int side) override {
        asked.emplace_back(record.id, side);
    }
    void OnDeskChanged() override { ++changes; }
    void OnPhotosWaitToBeDrawn() override { ++waits; }
    void OnDeskDisturbed() override { ++disturbed; }

    Order menus;
    std::vector<std::pair<core::PhotoId, std::vector<std::wstring>>> dropped;
    std::vector<std::pair<core::PhotoId, int>> asked;  // the photo, and the side of the picture
    int changes = 0;
    int waits = 0;      // how often photos waited to be drawn
    int disturbed = 0;  // how often the desk asked to be settled
};

std::wstring ClassOf(HWND window) {
    wchar_t name[64]{};
    GetClassNameW(window, name, 64);
    return name;
}

// The windows of the photos and of the dimming layer that the desktop of this thread shows,
// from the top one down.
std::vector<HWND> WindowsOfTheDesk() {
    std::vector<HWND> found;
    EnumWindows(
        [](HWND window, LPARAM result) -> BOOL {
            const std::wstring name = ClassOf(window);
            if (IsWindowVisible(window) && (name == kPhotoClass || name == kWallClass)) {
                reinterpret_cast<std::vector<HWND>*>(result)->push_back(window);
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found;
}

// The top-level windows from the highest one down, by their classes and the ends of their handles:
// for a test that finds them in another order.
std::wstring Lying() {
    std::wstring all;
    EnumWindows(
        [](HWND window, LPARAM result) -> BOOL {
            *reinterpret_cast<std::wstring*>(result) +=
                std::format(L"{}{} {:X}, ", IsWindowVisible(window) ? L"" : L"hidden ",
                            ClassOf(window), reinterpret_cast<std::uintptr_t>(window) & 0xFFFF);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&all));
    return all;
}

int Count(std::string_view text, std::string_view part) {
    int count = 0;
    for (size_t at = text.find(part); at != std::string_view::npos;
         at = text.find(part, at + part.size())) {
        ++count;
    }
    return count;
}

// A desk on the hidden desktop of the tests, with a log of its own. The photos lie around the
// middle of the main display, and no two of them at the same place: a test tells the window of
// a photo by where it is.
struct Bench {
    test::ScratchFolder folder;
    win::Logger log{folder / L"log.txt"};
    Listener listener;
    core::PhotoList photos;
    ui::PhotoDesk desk{log, listener, photos};
    core::MonitorBounds monitor = win::PrimaryMonitor();

    // Photos of 120 logical pixels. The place is given in logical pixels right of and below
    // the middle of the display.
    core::PhotoRecord RecordAt(core::PhotoId id, int right, int down) const {
        core::PhotoRecord record;
        record.id = id;
        record.pictureFile = std::to_wstring(id) + L".jpg";
        record.placement.centerX = monitor.x + monitor.width / 2.0 + right * monitor.scale;
        record.placement.centerY = monitor.y + monitor.height / 2.0 + down * monitor.scale;
        record.placement.sideLength = 120;
        record.monitor = monitor;
        return record;
    }
    // With the whole picture in memory, so that the photo asks for no other pixels.
    void Add(core::PhotoId id, int right, int down, int pictureWidth = 400, int pictureHeight = 400,
             ui::PixelsAfterDrawing after = ui::PixelsAfterDrawing::KeptForAWhile) {
        desk.AddPhoto(RecordAt(id, right, down),
                      test::SolidPicture(pictureWidth, pictureHeight, test::kRed), pictureWidth,
                      pictureHeight, after);
    }
    // Three photos that lie on one another, 1 at the bottom and 3 on top.
    void AddThree() {
        Add(1, -50, -10);
        Add(2, 0, 0);
        Add(3, 50, 10);
    }

    core::PhotoRecord Record(core::PhotoId id) const {
        const std::optional<core::PhotoRecord> record = photos.ShownRecord(id);
        REQUIRE(record.has_value());
        return *record;
    }
    // Where the window of the photo is, as the desk tells it.
    RECT Place(core::PhotoId id) const {
        const std::optional<core::ScreenRect> bounds = desk.BoundsOf({id});
        REQUIRE(bounds.has_value());
        return {bounds->left, bounds->top, bounds->right, bounds->bottom};
    }
    // Which photo the window shows: kWall for the dimming layer, and 0 for a window of none.
    core::PhotoId PhotoOf(HWND window) const {
        if (ClassOf(window) == kWallClass) {
            return kWall;
        }
        RECT place{};
        GetWindowRect(window, &place);
        for (const core::PhotoRecord& record : photos.ShownRecords()) {
            const RECT expected = Place(record.id);
            if (EqualRect(&place, &expected)) {
                return record.id;
            }
        }
        return 0;
    }
    // What the desktop shows of the desk, from the top one down.
    Order Shown() const {
        Order shown;
        for (const HWND window : WindowsOfTheDesk()) {
            shown.push_back(PhotoOf(window));
        }
        return shown;
    }
    HWND WindowOf(core::PhotoId id) const {
        for (const HWND window : WindowsOfTheDesk()) {
            if (PhotoOf(window) == id) {
                return window;
            }
        }
        REQUIRE(false);
        return nullptr;
    }
    // The order on the desktop that the desk would save, from the bottom photo up.
    Order Saved() const {
        std::vector<core::PhotoRecord> records = photos.ShownRecords();
        std::ranges::sort(records, {}, &core::PhotoRecord::order);
        Order saved;
        for (size_t i = 0; i < records.size(); ++i) {
            CHECK(records[i].order == static_cast<int>(i));
            saved.push_back(records[i].id);
        }
        return saved;
    }
    // Draws all the photos that wait to be drawn, as the program does a part at a time.
    void DrawAll() { CHECK(!desk.DrawWaiting(std::chrono::hours(1))); }
    // The photos that have asked for pixels, each once.
    Order AskedFor() const {
        Order ids;
        for (const core::PhotoId id : listener.asked | std::views::keys) {
            ids.push_back(id);
        }
        std::ranges::sort(ids);
        const auto [first, last] = std::ranges::unique(ids);
        ids.erase(first, last);
        return ids;
    }
    // What the log has in its file by now.
    std::string Logged() {
        log.Flush(std::chrono::seconds(10));
        return test::ReadBytes(folder / L"log.txt");
    }
};

LPARAM MiddleOf(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    return MAKELPARAM(client.right / 2, client.bottom / 2);
}

// The left button goes down on the middle of the photo, with the pointer at this place.
void Press(HWND window, const test::PointerPlace& pointer, POINT at) {
    pointer.MoveTo(at);
    SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MiddleOf(window));
}

void MoveHeld(HWND window, const test::PointerPlace& pointer, POINT to) {
    pointer.MoveTo(to);
    SendMessageW(window, WM_MOUSEMOVE, MK_LBUTTON, MiddleOf(window));
}

void Release(HWND window) {
    SendMessageW(window, WM_LBUTTONUP, 0, MiddleOf(window));
}

// Rolls the wheel over the middle of the photo.
void Wheel(HWND window, WPARAM keys) {
    RECT place{};
    GetWindowRect(window, &place);
    SendMessageW(window, WM_MOUSEWHEEL, MAKEWPARAM(keys, WHEEL_DELTA),
                 MAKELPARAM((place.left + place.right) / 2, (place.top + place.bottom) / 2));
}

// Drops a file on the window, as Explorer does.
void DropFile(HWND window, const std::wstring& name) {
    // The memory is zeroed, and an empty name ends the list.
    const HGLOBAL memory =
        GlobalAlloc(GHND, sizeof(DROPFILES) + (name.size() + 2) * sizeof(wchar_t));
    auto* drop = memory ? static_cast<DROPFILES*>(GlobalLock(memory)) : nullptr;
    REQUIRE(drop != nullptr);
    drop->pFiles = sizeof(DROPFILES);
    drop->fWide = TRUE;
    std::ranges::copy(name, reinterpret_cast<wchar_t*>(drop + 1));
    GlobalUnlock(memory);
    // The window frees the memory.
    SendMessageW(window, WM_DROPFILES, reinterpret_cast<WPARAM>(memory), 0);
}

}  // namespace

TEST(StandInForExplorerIsWhatTheProgramTakesForTheDesktop) {
    const bool ran = OnHiddenDesktop([] {
        // No Explorer shows this desktop.
        CHECK(win::FindDesktopRoot() == nullptr);
        test::StandInDesktop desktop;
        const HWND first = desktop.root();
        REQUIRE(first != nullptr);
        CHECK(win::FindDesktopRoot() == first);

        // A window that it owns, as it owns the photos.
        const HWND owned = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 10, 10,
                                           first, nullptr, GetModuleHandleW(nullptr), nullptr);
        REQUIRE(owned != nullptr);
        CHECK(GetWindow(owned, GW_OWNER) == first);

        // When Explorer ends, such a window stays, and nothing tells it.
        desktop.Leave();
        CHECK(desktop.root() == nullptr);
        CHECK(win::FindDesktopRoot() == nullptr);
        CHECK(!IsWindow(first));
        CHECK(IsWindow(owned));
        CHECK(GetWindow(owned, GW_OWNER) == nullptr);

        desktop.Return();
        CHECK(desktop.root() != nullptr);
        CHECK(win::FindDesktopRoot() == desktop.root());
        DestroyWindow(owned);
    });
    CHECK(ran);
}

TEST(DeskPutsEveryNewPhotoOnTop) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        CHECK(bench.photos.shownCount() == 0);
        bench.AddThree();

        CHECK(bench.photos.shownCount() == 3);
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        CHECK(bench.Saved() == (Order{1, 2, 3}));
        for (const HWND window : WindowsOfTheDesk()) {
            CHECK(GetWindow(window, GW_OWNER) == desktop.root());
            CHECK(bench.desk.IsPhotoWindow(window));
        }
        CHECK(!bench.desk.IsPhotoWindow(desktop.root()));
        CHECK(bench.photos.IsShown(2) && !bench.photos.IsShown(4));
        CHECK(!bench.photos.ShownRecord(4).has_value());
        CHECK(bench.Record(2).pictureFile == L"2.jpg");
        // The list has them as the desk shows them, and nothing besides.
        CHECK(bench.photos.waitingCount() == 0);
        CHECK(bench.photos.All().size() == 3);
        // Adding a photo is not a change by itself: who adds it knows what to save.
        CHECK(bench.listener.changes == 0);
        CHECK(bench.listener.asked.empty());
    });
    CHECK(ran);
}

TEST(DeskKeepsItsPhotosUntilTheDesktopIsThere) {
    const bool ran = OnHiddenDesktop([] {
        Bench bench;
        bench.Add(1, -50, -10);
        bench.Add(2, 0, 0);
        // Explorer has not started yet. The photos are there, and are saved as they are.
        CHECK(WindowsOfTheDesk().empty());
        CHECK(bench.photos.shownCount() == 2);
        CHECK(bench.Saved() == (Order{1, 2}));
        bench.desk.SetAttended({2});
        bench.desk.EnsureAttached();
        bench.desk.EnsureAttached();
        CHECK(WindowsOfTheDesk().empty());
        // Said once, however long it takes.
        CHECK(Count(bench.Logged(), "Desktop not found, waiting for Explorer") == 1);

        test::StandInDesktop desktop;
        bench.desk.EnsureAttached();
        CHECK(bench.Shown() == (Order{2, kWall, 1}));
        CHECK(Count(bench.Logged(), "Attached 2 photo(s) to desktop") == 1);
        // And nothing more while it stays.
        const std::vector<HWND> windows = WindowsOfTheDesk();
        bench.desk.EnsureAttached();
        CHECK(WindowsOfTheDesk() == windows);
        CHECK(Count(bench.Logged(), "Attached") == 1);

        // The next time that it is missing is said again.
        desktop.Leave();
        bench.desk.EnsureAttached();
        bench.desk.EnsureAttached();
        CHECK(Count(bench.Logged(), "Desktop not found, waiting for Explorer") == 2);
    });
    CHECK(ran);
}

// The photos of a profile that is opened come all at once, hundreds of them, and nobody works
// with them yet. A photo that the user has just added is often turned or resized next.
TEST(DeskKeepsNoPixelsOfThePhotosOfAProfileOnceTheyHaveBeenDrawn) {
    const bool ran = OnHiddenDesktop([] {
        Bench bench;
        // As at logon, when the program may read the profile before Explorer is there.
        bench.Add(1, -50, -10, 400, 400, ui::PixelsAfterDrawing::Dropped);
        test::StandInDesktop desktop;
        bench.desk.EnsureAttached();
        bench.Add(2, 0, 0, 400, 400, ui::PixelsAfterDrawing::Dropped);
        bench.Add(3, 50, 10);
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        CHECK(bench.listener.asked.empty());

        // Drawn again with their grips, they need their pictures once more.
        bench.desk.SetResizeAndRotateEnabled(true);
        CHECK(bench.AskedFor() == (Order{1, 2}));

        // From then on they keep them for a while, as every photo does.
        bench.desk.DeliverPixels(1, test::SolidPicture(400, 400, test::kRed));
        bench.desk.DeliverPixels(2, test::SolidPicture(400, 400, test::kRed));
        bench.listener.asked.clear();
        bench.desk.SetResizeAndRotateEnabled(false);
        CHECK(bench.listener.asked.empty());
        CHECK(bench.Shown() == (Order{3, 2, 1}));
    });
    CHECK(ran);
}

TEST(DeskMakesItsWindowsAgainWhenExplorerHasStartedAgain) {
    const bool ran = OnHiddenDesktop([] {
        test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        bench.desk.SetAttended({2});
        CHECK(bench.Shown() == (Order{2, kWall, 3, 1}));
        const std::vector<HWND> before = WindowsOfTheDesk();
        const std::vector<core::PhotoRecord> records = bench.photos.ShownRecords();

        desktop.Leave();
        bench.desk.EnsureAttached();  // nothing to own them yet
        desktop.Return();
        bench.desk.EnsureAttached();

        CHECK(bench.Shown() == (Order{2, kWall, 3, 1}));
        const std::vector<HWND> after = WindowsOfTheDesk();
        for (const HWND window : after) {
            CHECK(GetWindow(window, GW_OWNER) == desktop.root());
        }
        // The windows of before are gone, and not left behind without an owner.
        for (const HWND window : before) {
            CHECK(!IsWindow(window) || std::ranges::find(after, window) != after.end());
        }
        // The photos themselves are as they were.
        const std::vector<core::PhotoRecord> now = bench.photos.ShownRecords();
        REQUIRE(now.size() == records.size());
        for (size_t i = 0; i < now.size(); ++i) {
            CHECK(now[i].id == records[i].id && now[i].order == records[i].order);
            CHECK(now[i].placement.centerX == records[i].placement.centerX);
        }
        const std::string logged = bench.Logged();
        CHECK(Count(logged, "Desktop not found, waiting for Explorer") == 1);
        CHECK(Count(logged, "Attached 3 photo(s) to desktop") == 1);
        CHECK(bench.listener.changes == 0);
    });
    CHECK(ran);
}

// When Explorer has started again, every photo is drawn again, all at once, and nobody works with
// them yet: as with the photos of a profile that is opened.
TEST(DeskKeepsNoPixelsOfThePhotosThatItDrawsAgainForANewExplorer) {
    const bool ran = OnHiddenDesktop([] {
        test::StandInDesktop desktop;
        Bench bench;
        // One that still has its pixels, and one that has none.
        bench.Add(1, -50, -10);
        bench.Add(2, 0, 0, 400, 400, ui::PixelsAfterDrawing::Dropped);
        CHECK(bench.listener.asked.empty());

        desktop.Leave();
        bench.desk.EnsureAttached();
        desktop.Return();
        bench.desk.EnsureAttached();
        // The one without them is shown once they have come.
        CHECK(bench.AskedFor() == (Order{2}));
        CHECK(bench.Shown() == (Order{1}));
        bench.desk.DeliverPixels(2, test::SolidPicture(400, 400, test::kRed));
        CHECK(bench.Shown() == (Order{2, 1}));

        // Drawn again with their grips, both need their pictures once more.
        bench.listener.asked.clear();
        bench.desk.SetResizeAndRotateEnabled(true);
        CHECK(bench.AskedFor() == (Order{1, 2}));
    });
    CHECK(ran);
}

// Explorer of Windows 10 moves the icons into another window whenever Win+D shows the desktop, and
// back when a window is opened, and the window that had them stays. Windows raises the one with the
// icons and leaves the photos behind it. The desk used to make every photo anew for the other
// window, as for a new Explorer: they were gone from the screen for seconds, twice for each Win+D.
TEST(DeskKeepsItsWindowsWhenTheIconsGoIntoAnotherWindowAndBack) {
    const bool ran = OnHiddenDesktop([] {
        test::StandInDesktop desktop;
        Bench bench;
        // Without pixels, so that a photo that is drawn again asks for them.
        for (core::PhotoId id = 1; id <= 3; ++id) {
            bench.Add(id, 50 * id, 10 * id, 400, 400, ui::PixelsAfterDrawing::Dropped);
        }
        bench.desk.SetAttended({2});
        REQUIRE(bench.Shown() == (Order{2, kWall, 3, 1}));
        const std::vector<HWND> windows = WindowsOfTheDesk();
        const HWND first = desktop.root();
        const test::Bystander other;
        const auto allOwnedBy = [&windows](HWND owner) {
            return std::ranges::all_of(
                windows, [owner](HWND window) { return GetWindow(window, GW_OWNER) == owner; });
        };

        for (int round = 0; round < 2; ++round) {
            desktop.Raise();
            const HWND raised = desktop.root();
            REQUIRE(raised != first && IsWindow(first));
            REQUIRE(win::FindDesktopRoot() == raised);
            REQUIRE(test::LiesOver(raised, windows.front()));
            const int disturbed = bench.listener.disturbed;
            bench.desk.EnsureAttached();
            // The same windows in the same order, over the desktop that covers all programs.
            CHECK(WindowsOfTheDesk() == windows);
            CHECK(allOwnedBy(raised));
            CHECK_FOR(test::LiesOver(windows.back(), raised), Lying());
            CHECK(test::LiesOver(raised, other.hwnd()));
            // Windows may still be raising it: the desk asks to be looked at again.
            CHECK(bench.listener.disturbed > disturbed);

            desktop.Lower();
            bench.desk.EnsureAttached();
            CHECK(WindowsOfTheDesk() == windows);
            CHECK(allOwnedBy(first));
            CHECK(test::LiesOver(other.hwnd(), windows.front()));
            CHECK(test::LiesOver(windows.back(), first));
        }
        CHECK(bench.listener.asked.empty());
        CHECK(bench.listener.changes == 0);
        const std::string logged = bench.Logged();
        CHECK(Count(logged, "Attached") == 0);
        CHECK(Count(logged, "Moved 3 photo(s) to desktop") == 4);
        // Nothing to move, nothing said.
        bench.desk.EnsureAttached();
        CHECK(Count(bench.Logged(), "Moved") == 4);
    });
    CHECK(ran);
}

// The layer keeps its window while nothing is dimmed, and it is asked for again by a window that
// comes forward, which may be before the desk has heard where the icons are now.
TEST(LayerGoesWithTheIconsIntoAnotherWindowToo) {
    const bool ran = OnHiddenDesktop([] {
        test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        bench.desk.SetAttended({2});
        const HWND layer = bench.WindowOf(kWall);
        bench.desk.SetAttended({});

        // Hidden.
        desktop.Raise();
        bench.desk.EnsureAttached();
        CHECK(IsWindow(layer) && GetWindow(layer, GW_OWNER) == desktop.root());
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        bench.desk.SetAttended({1});
        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));
        CHECK(bench.WindowOf(kWall) == layer);
        CHECK_FOR(test::LiesOver(bench.WindowOf(2), desktop.root()), Lying());

        // Before the photos.
        desktop.Lower();
        bench.desk.SetAttended({2});
        CHECK(IsWindow(layer) && GetWindow(layer, GW_OWNER) == desktop.root());
        bench.desk.EnsureAttached();
        CHECK(bench.Shown() == (Order{2, kWall, 3, 1}));
        CHECK(bench.WindowOf(kWall) == layer);
        CHECK(test::LiesOver(bench.WindowOf(1), desktop.root()));
    });
    CHECK(ran);
}

TEST(DeskBringsAPhotoToTheFrontAndSendsItToTheBack) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();

        bench.desk.BringToFront(1);
        CHECK(bench.Shown() == (Order{1, 3, 2}));
        CHECK(bench.Saved() == (Order{2, 3, 1}));
        CHECK(bench.listener.changes == 1);

        bench.desk.SendToBack(3);
        CHECK(bench.Shown() == (Order{1, 2, 3}));
        CHECK(bench.Saved() == (Order{3, 2, 1}));
        CHECK(bench.listener.changes == 2);
    });
    CHECK(ran);
}

TEST(DeskTakesAPhotoAwayWithItsWindow) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        const HWND second = bench.WindowOf(2);

        const std::optional<core::PhotoRecord> removed = bench.desk.RemovePhoto(2);
        REQUIRE(removed.has_value());
        // As it was on the desk, for whoever puts it back or deletes its files.
        CHECK(removed->id == 2 && removed->order == 1 && removed->pictureFile == L"2.jpg");
        CHECK(!IsWindow(second));
        CHECK(bench.Shown() == (Order{3, 1}));
        // The others close the gap.
        CHECK(bench.Saved() == (Order{1, 3}));
        CHECK(bench.photos.shownCount() == 2 && !bench.photos.IsShown(2));
        CHECK(!bench.desk.RemovePhoto(2).has_value());
        // A photo of the list that has no window is not the desk's to take away.
        bench.photos.KeepWaiting(bench.RecordAt(8, 0, 0));
        CHECK(!bench.desk.RemovePhoto(8).has_value());
        CHECK(bench.photos.waitingCount() == 1);
        CHECK(bench.photos.Remove(8).has_value());

        bench.desk.RemoveAll();
        CHECK(WindowsOfTheDesk().empty());
        CHECK(bench.photos.shownCount() == 0 && bench.photos.ShownRecords().empty());
    });
    CHECK(ran);
}

TEST(DeskDimsThePhotosThatNobodyWorksOn) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        const test::PointerPlace pointer;
        REQUIRE(pointer.placed());
        bench.AddThree();

        // The photos of the window in front come forward, and the layer lies under them.
        bench.desk.SetAttended({2});
        CHECK(bench.Shown() == (Order{2, kWall, 3, 1}));
        // That is how they are shown, not how they lie.
        CHECK(bench.Saved() == (Order{1, 2, 3}));
        CHECK(bench.listener.changes == 0);

        // A dimmed photo in the user's hand is bright until it is let go.
        const HWND third = bench.WindowOf(3);
        Press(third, pointer, {500, 500});
        CHECK(bench.Shown() == (Order{3, 2, kWall, 1}));
        Release(third);
        CHECK(bench.Shown() == (Order{2, kWall, 3, 1}));

        bench.desk.SetAttended({1, 3});
        CHECK(bench.Shown() == (Order{3, 1, kWall, 2}));
        // One that is not on the desk anymore does not count.
        bench.desk.SetAttended({3, 7});
        CHECK(bench.Shown() == (Order{3, kWall, 2, 1}));
        // With all of them worked on, there is nothing to dim.
        bench.desk.SetAttended({1, 2, 3});
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        bench.desk.SetAttended({2});
        CHECK(bench.Shown() == (Order{2, kWall, 3, 1}));
        bench.desk.SetAttended({});
        CHECK(bench.Shown() == (Order{3, 2, 1}));

        // The layer lies where the dimmed photos are, also after a command has moved one.
        bench.desk.SetAttended({2});
        const auto layerCovers = [&bench](core::PhotoId id) {
            RECT layer{};
            GetWindowRect(bench.WindowOf(kWall), &layer);
            const RECT place = bench.Place(id);
            return PtInRect(&layer, {(place.left + place.right) / 2,
                                     (place.top + place.bottom) / 2}) != FALSE;
        };
        CHECK(layerCovers(1) && layerCovers(3));
        const std::vector<core::ScreenRect> areas = win::EnumerateWorkAreas();
        const core::ScreenRect area = core::WorkAreaOf(bench.monitor, areas);
        const RECT before = bench.Place(1);
        bench.desk.MoveTopCenterTo({1}, {area.left + 5, area.top + 5}, areas);
        CHECK(bench.Place(1).left < before.left - 100);
        CHECK(layerCovers(1) && layerCovers(3));
        CHECK(bench.Shown() == (Order{2, kWall, 3, 1}));

        // A dimmed photo gets another look, and is taken away while it is in the hand.
        core::PhotoStyle look = bench.Record(1).style;
        look.shadowWidth += 4;
        bench.desk.SetStyle(1, look);
        bench.DrawAll();
        CHECK(layerCovers(1) && bench.Shown() == (Order{2, kWall, 3, 1}));
        Press(bench.WindowOf(3), pointer, {500, 500});
        CHECK(bench.Shown() == (Order{3, 2, kWall, 1}));
        bench.desk.RemovePhoto(3);
        CHECK(bench.Shown() == (Order{2, kWall, 1}));

        // The photo that was worked on is taken away: the other is bright again.
        bench.desk.RemovePhoto(2);
        CHECK(bench.Shown() == (Order{1}));
    });
    CHECK(ran);
}

// When the desktop becomes the active window, as after a click on it, Windows puts every window
// that it owns under the one before it, in the order that they had when it began. What the desk
// has done meanwhile would be undone: a photo that had come forward would go back under the
// others. With 153 photos the screen showed that, one window after another. Nothing is lifted
// over the window of another program by it, so the desk keeps its windows where they are. No
// test has Explorer to do that, so the test moves the windows as Windows then does.
TEST(DeskKeepsItsWindowsInPlaceWhenWindowsMovesThemWithoutLiftingThem) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        bench.desk.SetAttended({1});
        REQUIRE(bench.Shown() == (Order{1, kWall, 3, 2}));
        const HWND one = bench.WindowOf(1);
        const HWND two = bench.WindowOf(2);
        const HWND three = bench.WindowOf(3);
        const HWND layer = bench.WindowOf(kWall);

        // As they lay before the photo came forward, under the window that lies over them all.
        int disturbed = bench.listener.disturbed;
        CHECK(test::MoveAsWindows(GetWindow(one, GW_HWNDPREV), {layer, three, two, one}));
        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));
        // The desk asks to be looked at later, and nothing is to do then.
        CHECK(bench.listener.disturbed > disturbed);
        {
            const test::OrderMoves moves;
            REQUIRE(moves.placed());
            bench.desk.Settle();
            CHECK(moves.Take() == 0);
        }
        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));

        // Nobody works on the photo anymore, and Windows comes with the order in which it was
        // on top.
        bench.desk.SetAttended({});
        REQUIRE(bench.Shown() == (Order{3, 2, 1}));
        CHECK(test::MoveAsWindows(GetWindow(three, GW_HWNDPREV), {one, three, two}));
        CHECK(bench.Shown() == (Order{3, 2, 1}));

        // Down past the window of another program that lies between them and the desktop, as
        // when the desktop that Win+D had raised goes down again. From the top one down, each
        // photo would lie under the others for a while, or behind the desktop.
        const test::Bystander other;
        SetWindowPos(other.hwnd(), one, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        REQUIRE(test::LiesOver(one, other.hwnd()));
        disturbed = bench.listener.disturbed;
        CHECK(test::MoveAsWindows(other.hwnd(), {three, two, one}));
        CHECK(test::LiesOver(one, other.hwnd()));
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        CHECK(bench.listener.disturbed > disturbed);
        // Keeping the windows in place is not a change of the photos.
        CHECK(bench.listener.changes == 0);
    });
    CHECK(ran);
}

// Win+D raises the desktop over the windows of all programs, and the photos have to go with
// it: Windows lifts them first. The desk lets that be. The order in which Windows puts them is
// the one that they had when it began, so the desk puts its own order back when it settles.
TEST(DeskLetsWindowsLiftItsWindowsOverThoseOfOtherPrograms) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        bench.desk.SetAttended({1});
        REQUIRE(bench.Shown() == (Order{1, kWall, 3, 2}));
        const HWND one = bench.WindowOf(1);
        const HWND two = bench.WindowOf(2);
        const HWND three = bench.WindowOf(3);
        const HWND layer = bench.WindowOf(kWall);
        const test::Bystander other;
        REQUIRE(test::LiesOver(other.hwnd(), one));

        const int disturbed = bench.listener.disturbed;
        CHECK(test::MoveAsWindows(HWND_TOP, {layer, three, two, one}));
        for (const HWND window : {one, two, three, layer}) {
            CHECK(test::LiesOver(window, other.hwnd()));
        }
        // And the desktop after them, as Explorer raises it.
        SetWindowPos(desktop.root(), one, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        CHECK(bench.listener.disturbed > disturbed);
        CHECK(bench.Shown() == (Order{kWall, 3, 2, 1}));
        bench.desk.KeepOrder();
        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));
        // Over the other window still: only Windows knows when the desktop goes down again.
        bench.desk.Settle();
        CHECK(test::LiesOver(two, other.hwnd()));
        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));
        CHECK(bench.listener.changes == 0);
    });
    CHECK(ran);
}

namespace {

// Notes the windows of the photos in the order in which they are given another place in the
// Z-order.
struct WatchedPhotos {
    static inline WNDPROC procedure = nullptr;
    static inline std::vector<HWND> moved;

    static LRESULT CALLBACK Watch(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == WM_WINDOWPOSCHANGED &&
            !(reinterpret_cast<const WINDOWPOS*>(lParam)->flags & SWP_NOZORDER)) {
            moved.push_back(window);
        }
        return CallWindowProcW(procedure, window, message, wParam, lParam);
    }
    static void Begin(const std::vector<HWND>& windows) {
        moved.clear();
        for (const HWND window : windows) {
            procedure = reinterpret_cast<WNDPROC>(
                SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Watch)));
        }
    }
    static void End(const std::vector<HWND>& windows) {
        for (const HWND window : windows) {
            SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(procedure));
        }
    }
};

}  // namespace

// When the desktop goes down again after Win+D, the photos lie over the windows of other
// programs: the desk has kept them from going down as Windows takes them, from the top one
// down. It goes down by itself then, from the lowest window up: at no moment does a photo lie
// over one that it belongs under.
TEST(DeskGoesDownToTheDesktopFromItsLowestWindowUp) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        for (core::PhotoId id = 1; id <= 5; ++id) {
            bench.Add(id, 20 * id, 10 * id);
        }
        REQUIRE(bench.Shown() == (Order{5, 4, 3, 2, 1}));
        std::vector<HWND> windows;
        for (core::PhotoId id = 1; id <= 5; ++id) {
            windows.push_back(bench.WindowOf(id));
        }
        // The window of another program between the photos and the desktop.
        const test::Bystander other;
        SetWindowPos(other.hwnd(), windows[0], 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        REQUIRE(test::LiesOver(windows[0], other.hwnd()));
        REQUIRE(test::LiesOver(other.hwnd(), desktop.root()));

        // Putting the order right is not enough for that, and does not try.
        bench.desk.KeepOrder();
        CHECK(test::LiesOver(windows[0], other.hwnd()));
        WatchedPhotos::Begin(windows);
        bench.desk.Settle();
        WatchedPhotos::End(windows);
        CHECK(test::LiesOver(other.hwnd(), windows[4]));
        CHECK(test::LiesOver(windows[0], desktop.root()));
        CHECK(bench.Shown() == (Order{5, 4, 3, 2, 1}));
        CHECK(WatchedPhotos::moved == windows);

        // Where they belong, nothing is moved again.
        const test::OrderMoves moves;
        REQUIRE(moves.placed());
        bench.desk.Settle();
        CHECK(moves.Take() == 0);
        CHECK(bench.listener.changes == 0);
    });
    CHECK(ran);
}

// The desk follows the icons while Windows is raising the window that they went into. Photos that
// become its own after Windows has looked for those to take along stay behind it. They are seen
// again as soon as the desk puts its order right, and not only when it settles.
TEST(DeskComesOverADesktopThatWasRaisedWithoutItsWindows) {
    const bool ran = OnHiddenDesktop([] {
        test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        const std::vector<HWND> windows = WindowsOfTheDesk();
        const test::Bystander other;
        desktop.Raise();
        for (const HWND window : windows) {
            SetWindowLongPtrW(window, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(desktop.root()));
        }
        REQUIRE(test::LiesOver(desktop.root(), windows.front()));

        const test::OrderMoves moves;
        REQUIRE(moves.placed());
        bench.desk.KeepOrder();
        CHECK(WindowsOfTheDesk() == windows);
        CHECK_FOR(test::LiesOver(windows.back(), desktop.root()), Lying());
        // From the top one down: at no moment does a photo lie over one that it belongs under.
        const std::vector<HWND> asked = moves.Windows();
        CHECK(asked.size() >= windows.size() &&
              std::equal(windows.begin(), windows.end(), asked.begin()));
        CHECK(test::LiesOver(desktop.root(), other.hwnd()));
        CHECK(bench.listener.changes == 0);
    });
    CHECK(ran);
}

// A move that got through, as one that lifts the windows, is put right when the desk is told to
// keep its order, and not from inside the message that tells of the move: Windows sends one
// for every photo, and the desk looked through all the windows for each.
TEST(DeskPutsItsWindowsBackInOrderOnceWindowsHasMovedThem) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        const auto putUnder = [&bench](core::PhotoId moved, core::PhotoId above) {
            SetWindowPos(bench.WindowOf(moved), bench.WindowOf(above), 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        };

        int disturbed = bench.listener.disturbed;
        putUnder(3, 1);
        CHECK(bench.listener.disturbed == disturbed + 1);
        CHECK(bench.Shown() == (Order{2, 1, 3}));
        bench.desk.KeepOrder();
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        // What the desk does itself disturbs nothing.
        CHECK(bench.listener.disturbed == disturbed + 1);

        // A photo is worked on. It is put back under the others, and the layer with it.
        bench.desk.SetAttended({1});
        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));
        CHECK(bench.listener.disturbed == disturbed + 1);
        putUnder(1, 2);
        putUnder(kWall, 1);
        CHECK(bench.Shown() == (Order{3, 2, 1, kWall}));
        bench.desk.KeepOrder();
        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));

        // Nobody works on it anymore, and it is put on top again.
        bench.desk.SetAttended({});
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        putUnder(3, 1);
        putUnder(2, 3);
        bench.desk.KeepOrder();
        CHECK(bench.Shown() == (Order{3, 2, 1}));
        // Putting things right is not a change of the photos.
        CHECK(bench.listener.changes == 0);
    });
    CHECK(ran);
}

// Every move of a window in the Z-order is a step that the screen can show. A photo that
// comes forward or goes back is one window out of place, and takes a move or two: not one
// for every photo that it passes, with the photo lying over the others meanwhile.
TEST(DeskMovesOnlyTheWindowsThatAreOutOfPlace) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        for (core::PhotoId id = 1; id <= 8; ++id) {
            bench.Add(id, 20 * id, 10 * id);
        }
        const test::OrderMoves moves;
        REQUIRE(moves.placed());

        // The bottom photo is worked on. It goes under the top one and that one under it, and
        // the layer, which is new and starts at the bottom, goes under the photo.
        bench.desk.SetAttended({1});
        CHECK(bench.Shown() == (Order{1, kWall, 8, 7, 6, 5, 4, 3, 2}));
        CHECK(moves.Take() <= 4);
        // Nobody works on it anymore: it goes back under the others, and that is all.
        bench.desk.SetAttended({});
        CHECK(bench.Shown() == (Order{8, 7, 6, 5, 4, 3, 2, 1}));
        CHECK(moves.Take() == 1);

        // A photo from the middle, and then another one in its place, as when the selection
        // of the Photo Manager goes from one photo to the next.
        bench.desk.SetAttended({4});
        CHECK(bench.Shown() == (Order{4, kWall, 8, 7, 6, 5, 3, 2, 1}));
        CHECK(moves.Take() <= 3);
        bench.desk.SetAttended({6});
        CHECK(bench.Shown() == (Order{6, kWall, 8, 7, 5, 4, 3, 2, 1}));
        CHECK(moves.Take() <= 3);
        bench.desk.SetAttended({});
        CHECK(bench.Shown() == (Order{8, 7, 6, 5, 4, 3, 2, 1}));
        CHECK(moves.Take() == 1);

        bench.desk.BringToFront(3);
        CHECK(bench.Shown() == (Order{3, 8, 7, 6, 5, 4, 2, 1}));
        CHECK(moves.Take() <= 2);
        bench.desk.SendToBack(8);
        CHECK(bench.Shown() == (Order{3, 7, 6, 5, 4, 2, 1, 8}));
        CHECK(moves.Take() == 1);
        // Nothing to do, nothing done.
        bench.desk.SetAttended({});
        bench.desk.EnsureAttached();
        bench.desk.Settle();
        CHECK(moves.Take() == 0);
    });
    CHECK(ran);
}

namespace {

// Watches the dimming layer as it is shown: whether a window lies over it at that moment.
struct WatchedLayer {
    static inline WNDPROC procedure = nullptr;
    static inline HWND above = nullptr;
    static inline int shownUnderIt = 0;
    static inline int shownElsewhere = 0;

    static LRESULT CALLBACK Watch(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == WM_SHOWWINDOW && wParam != 0) {
            bool under = false;
            for (HWND higher = GetWindow(window, GW_HWNDPREV); higher && !under;
                 higher = GetWindow(higher, GW_HWNDPREV)) {
                under = higher == above;
            }
            ++(under ? shownUnderIt : shownElsewhere);
        }
        return CallWindowProcW(procedure, window, message, wParam, lParam);
    }
};

}  // namespace

// The layer keeps its window while nothing is dimmed, hidden wherever it was left or Windows
// has put it since. Shown there, it would dim for a moment what lies under that place, also
// the photo that is to stay bright.
TEST(DeskShowsTheLayerOnlyUnderThePhotoThatStaysBright) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        bench.desk.SetAttended({2});
        bench.desk.SetAttended({});
        const HWND layer = FindWindowExW(nullptr, nullptr, kWallClass, nullptr);
        REQUIRE(layer != nullptr);
        CHECK(!IsWindowVisible(layer));
        // Over all the photos.
        SetWindowPos(layer, GetWindow(bench.WindowOf(3), GW_HWNDPREV), 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        CHECK(GetWindow(bench.WindowOf(3), GW_HWNDPREV) == layer);

        WatchedLayer::above = bench.WindowOf(1);
        WatchedLayer::shownUnderIt = 0;
        WatchedLayer::shownElsewhere = 0;
        WatchedLayer::procedure = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(
            layer, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WatchedLayer::Watch)));
        bench.desk.SetAttended({1});
        SetWindowLongPtrW(layer, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WatchedLayer::procedure));

        CHECK(bench.Shown() == (Order{1, kWall, 3, 2}));
        CHECK(WatchedLayer::shownUnderIt == 1);
        CHECK(WatchedLayer::shownElsewhere == 0);
    });
    CHECK(ran);
}

TEST(PhotoPulledOutFromUnderAnotherAndPushedBackLiesOnIt) {
    for (const bool naturalShuffling : {true, false}) {
        const std::wstring which = naturalShuffling ? L"natural shuffling" : L"plain";
        const bool ran = OnHiddenDesktop([&] {
            const test::StandInDesktop desktop;
            Bench bench;
            const test::PointerPlace pointer;
            REQUIRE(pointer.placed());
            bench.desk.SetSettings({naturalShuffling, false, true});
            bench.Add(1, -30, 0);
            bench.Add(2, 30, 0);
            CHECK_FOR(bench.Shown() == (Order{2, 1}), which);

            const core::PhotoPlacement start = bench.Record(1).placement;
            const RECT place = bench.Place(1);
            const LONG away = (place.bottom - place.top) * 3 / 2;
            const HWND lower = bench.WindowOf(1);
            Press(lower, pointer, {1000, 1000});
            MoveHeld(lower, pointer, {1000, 1000 - away});
            // The photo follows the pointer, and its window with it.
            CHECK_FOR(bench.Record(1).placement.centerY == start.centerY - away, which);
            RECT moved{};
            GetWindowRect(lower, &moved);
            const RECT expected = bench.Place(1);
            CHECK_FOR(EqualRect(&moved, &expected), which);
            CHECK_FOR(moved.top == place.top - away, which);
            CHECK_FOR(bench.Shown() == (Order{2, 1}), which);
            // Nothing is saved while the photo is in the hand.
            CHECK_FOR(bench.listener.changes == 0, which);

            MoveHeld(lower, pointer, {1000, 1000});
            Release(lower);
            CHECK_FOR(bench.Record(1).placement.centerY == start.centerY, which);
            CHECK_FOR(bench.listener.changes == 1, which);
            if (naturalShuffling) {
                CHECK_FOR(bench.Shown() == (Order{1, 2}), which);
                CHECK_FOR(bench.Saved() == (Order{2, 1}), which);
            } else {
                CHECK_FOR(bench.Shown() == (Order{2, 1}), which);
                CHECK_FOR(bench.Saved() == (Order{1, 2}), which);
            }
        });
        CHECK_FOR(ran, which);
    }
}

// The desk knows where a photo lies after a command has moved it, and not only after the mouse.
TEST(PhotoPutOverAnotherByACommandIsShuffledAsOneThatLiesThere) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        const test::PointerPlace pointer;
        REQUIRE(pointer.placed());
        // Apart from each other.
        bench.Add(1, -200, 0);
        bench.Add(2, 200, 0);
        const RECT first = bench.Place(1);
        const LONG shift = (first.right - first.left) / 3;
        bench.desk.CenterIn({2},
                            {first.left + shift, first.top, first.right + shift, first.bottom});
        CHECK(bench.Shown() == (Order{2, 1}));

        const LONG away = (first.bottom - first.top) * 3 / 2;
        const HWND lower = bench.WindowOf(1);
        Press(lower, pointer, {1000, 1000});
        MoveHeld(lower, pointer, {1000, 1000 - away});
        MoveHeld(lower, pointer, {1000, 1000});
        Release(lower);
        CHECK(bench.Shown() == (Order{1, 2}));

        // Shuffling ends with the drag. The photo that lies under the other now is pulled out
        // and let go, a command puts it back, and the wheel turns it there: it stays under it.
        const RECT second = bench.Place(2);
        const HWND under = bench.WindowOf(2);
        Press(under, pointer, {1000, 1000});
        MoveHeld(under, pointer, {1000, 1000 - away});
        Release(under);
        bench.desk.CenterIn({2}, {second.left, second.top, second.right, second.bottom});
        CHECK(bench.Shown() == (Order{1, 2}));
        const float angle = bench.Record(2).placement.angle;
        Wheel(under, MK_CONTROL);
        CHECK(bench.Record(2).placement.angle != angle);
        CHECK(bench.Shown() == (Order{1, 2}));
    });
    CHECK(ran);
}

TEST(LockedPhotosStayAsTheyAre) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        const test::PointerPlace pointer;
        REQUIRE(pointer.placed());
        bench.Add(1, -50, 0);
        bench.Add(2, 50, 0);
        const HWND first = bench.WindowOf(1);
        const core::PhotoPlacement start = bench.Record(1).placement;

        CHECK(!bench.desk.locked());
        bench.desk.SetLocked(true);
        CHECK(bench.desk.locked());
        CHECK(bench.listener.changes == 1);
        bench.desk.SetLocked(true);
        CHECK(bench.listener.changes == 1);  // nothing new to save

        Press(first, pointer, {1000, 1000});
        MoveHeld(first, pointer, {1040, 1000});
        Release(first);
        Wheel(first, MK_CONTROL);
        CHECK(bench.Record(1).placement.centerX == start.centerX);
        CHECK(bench.Record(1).placement.angle == start.angle);
        CHECK(bench.listener.changes == 1);

        // A photo that comes while they are locked is locked with them.
        bench.Add(3, 0, 120);
        const HWND third = bench.WindowOf(3);
        const core::PhotoPlacement added = bench.Record(3).placement;
        Press(third, pointer, {1000, 1000});
        MoveHeld(third, pointer, {1040, 1000});
        Release(third);
        CHECK(bench.Record(3).placement.centerX == added.centerX);
        CHECK(bench.listener.changes == 1);

        // Turning and resizing a photo is asked for on purpose, so it unlocks them all.
        bench.desk.SetResizeAndRotateEnabled(2, true);
        CHECK(!bench.desk.locked());
        CHECK(bench.listener.changes == 2);
        CHECK(bench.desk.IsResizeAndRotateEnabled(2) && !bench.desk.IsResizeAndRotateEnabled(1));
        CHECK(bench.desk.IsResizeAndRotateEnabled());
        Wheel(first, MK_CONTROL);
        CHECK(bench.Record(1).placement.angle != start.angle);

        // Locked again, no photo shows its grip.
        bench.desk.SetLocked(true);
        CHECK(!bench.desk.IsResizeAndRotateEnabled(2) && !bench.desk.IsResizeAndRotateEnabled());

        bench.desk.SetResizeAndRotateEnabled(true);
        CHECK(!bench.desk.locked());
        CHECK(bench.desk.IsResizeAndRotateEnabled(1) && bench.desk.IsResizeAndRotateEnabled(2));
        bench.desk.SetResizeAndRotateEnabled(false);
        CHECK(!bench.desk.IsResizeAndRotateEnabled());
        CHECK(!bench.desk.locked());

        // A double click shows the grip of that photo, and the next one hides it.
        SendMessageW(first, WM_LBUTTONDBLCLK, MK_LBUTTON, MiddleOf(first));
        CHECK(bench.desk.IsResizeAndRotateEnabled(1) && !bench.desk.IsResizeAndRotateEnabled(2));
        SendMessageW(first, WM_LBUTTONDBLCLK, MK_LBUTTON, MiddleOf(first));
        CHECK(!bench.desk.IsResizeAndRotateEnabled(1));
    });
    CHECK(ran);
}

TEST(DeskTellsWhichPhotoAsksForItsMenuOrIsGivenFiles) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.AddThree();
        const HWND second = bench.WindowOf(2);
        SendMessageW(second, WM_RBUTTONDOWN, MK_RBUTTON, MiddleOf(second));
        SendMessageW(second, WM_RBUTTONUP, 0, MiddleOf(second));
        CHECK(bench.listener.menus == (Order{2}));

        // Pictures that are dropped on a photo become photos like it: whose, the desk tells.
        const std::wstring picture = L"C:\\Pictures\\cat.jpg";
        DropFile(bench.WindowOf(3), picture);
        REQUIRE(bench.listener.dropped.size() == 1);
        CHECK(bench.listener.dropped[0].first == 3);
        CHECK(bench.listener.dropped[0].second == std::vector{picture});
        // A file that is no picture is not passed on.
        DropFile(bench.WindowOf(3), L"C:\\Pictures\\notes.txt");
        CHECK(bench.listener.dropped.size() == 1);
    });
    CHECK(ran);
}

TEST(DeskGivesPhotosTheAngleTheSizeAndTheLookOfOneOfThem) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        // The picture of the first is twice as wide as high, the others are square.
        bench.Add(1, -150, 0, 400, 200);
        bench.Add(2, 0, 0);
        bench.Add(3, 150, 0);
        bench.Add(4, 0, 150);
        const HWND first = bench.WindowOf(1);
        Wheel(first, MK_CONTROL);
        const float angle = bench.Record(1).placement.angle;
        CHECK(angle != 0);
        int changes = bench.listener.changes;

        bench.desk.MakeSameAngle({1, 2, 3}, 1);
        CHECK(bench.Record(2).placement.angle == angle && bench.Record(3).placement.angle == angle);
        CHECK(bench.Record(4).placement.angle == 0);  // was not chosen
        CHECK(bench.listener.changes == ++changes);

        // What "the same size" is for photos of different shapes, core decides. Here: that the
        // desk gives every chosen photo its part of the answer, and the window with it.
        const auto sizedAs = [&bench](const Order& ids) {
            std::vector<core::SizedPhoto> sized;
            for (const core::PhotoId id : ids) {
                const core::PhotoRecord record = bench.Record(id);
                core::SizedPhoto photo;
                photo.placement = record.placement;
                photo.placement.maxSideLength = core::MaxSideLengthFor(record.monitor);
                photo.style = record.style;
                photo.pictureAspect = id == 1 ? 2.0f : 1.0f;
                sized.push_back(photo);
            }
            return sized;
        };
        std::vector<core::SizedPhoto> expected = sizedAs({2, 1, 3});
        core::MakeSameWidth(expected, 1);
        bench.desk.MakeSameWidth({2, 1, 3}, 1);
        CHECK_NEAR(bench.Record(2).placement.sideLength, expected[0].placement.sideLength, 1e-3);
        CHECK_NEAR(bench.Record(1).placement.sideLength, expected[1].placement.sideLength, 1e-3);
        CHECK_NEAR(bench.Record(3).placement.sideLength, expected[2].placement.sideLength, 1e-3);
        CHECK(bench.Record(4).placement.sideLength == 120);
        CHECK(bench.listener.changes == ++changes);
        const float sameWidth = bench.Record(2).placement.sideLength;

        expected = sizedAs({2, 1, 3});
        core::MakeSameHeight(expected, 1);
        bench.desk.MakeSameHeight({2, 1, 3}, 1);
        CHECK_NEAR(bench.Record(2).placement.sideLength, expected[0].placement.sideLength, 1e-3);
        CHECK_NEAR(bench.Record(1).placement.sideLength, expected[1].placement.sideLength, 1e-3);
        CHECK_NEAR(bench.Record(3).placement.sideLength, expected[2].placement.sideLength, 1e-3);
        CHECK(bench.listener.changes == ++changes);
        // The wide photo is half as high as it is wide, so the square ones have shrunk.
        CHECK(bench.Record(2).placement.sideLength < sameWidth - 10);
        bench.DrawAll();
        RECT window{};
        GetWindowRect(bench.WindowOf(2), &window);
        const RECT place = bench.Place(2);
        CHECK(EqualRect(&window, &place));

        // A photo cannot be larger than its display allows. As high as a square photo of that
        // size, a wide one would be: so both become smaller, to the height that it can have.
        const float largest = core::MaxSideLengthFor(bench.monitor);
        core::PhotoRecord square = bench.RecordAt(5, -150, 150);
        square.placement.sideLength = largest;
        bench.desk.AddPhoto(square, test::SolidPicture(400, 400, test::kBlue), 400, 400);
        core::PhotoRecord wide = bench.RecordAt(6, 150, 150);
        bench.desk.AddPhoto(wide, test::SolidPicture(400, 200, test::kBlue), 400, 200);
        expected = sizedAs({5, 6});
        expected[1].pictureAspect = 2.0f;
        core::MakeSameHeight(expected, 0);
        bench.desk.MakeSameHeight({5, 6}, 5);
        CHECK(bench.listener.changes == ++changes);
        CHECK_NEAR(bench.Record(5).placement.sideLength, expected[0].placement.sideLength, 1e-3);
        CHECK_NEAR(bench.Record(6).placement.sideLength, expected[1].placement.sideLength, 1e-3);
        CHECK(bench.Record(6).placement.sideLength <= largest);
        CHECK(bench.Record(5).placement.sideLength < largest - 10);

        // The look of the lead photo, each with its own caption.
        core::PhotoStyle look = bench.Record(1).style;
        look.frameWidth = 11;
        look.background = core::Color{255, 10, 20, 30};
        look.text = L"lead";
        bench.desk.SetStyle(1, look);
        CHECK(bench.listener.changes == ++changes);
        core::PhotoStyle own = bench.Record(2).style;
        own.text = L"own";
        bench.desk.SetStyle(2, own);
        ++changes;
        bench.desk.MakeSameStyle({1, 2, 3}, 1);
        CHECK(bench.listener.changes == ++changes);
        CHECK(bench.Record(2).style.frameWidth == 11 && bench.Record(2).style.text == L"own");
        CHECK(bench.Record(3).style.background == look.background);
        CHECK(bench.Record(3).style.text.empty());
        CHECK(bench.Record(4).style.frameWidth != 11);
        CHECK(bench.photos.StyleOf(2) == bench.Record(2).style);
        CHECK(!bench.photos.StyleOf(9).has_value());

        // A lead photo that is not on the desk gives nothing, and nothing is saved. Neither
        // is there a size for photos none of which is there.
        bench.desk.MakeSameAngle({2, 3}, 9);
        bench.desk.MakeSameStyle({2, 3}, 9);
        bench.desk.SetStyle(9, look);
        bench.desk.MakeSameWidth({8, 9}, 9);
        bench.desk.MakeSameHeight({8, 9}, 8);
        CHECK(bench.listener.changes == changes);
    });
    CHECK(ran);
}

TEST(DeskTurnsResizesAndMovesEachPhotoALittleByChance) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.Add(1, -150, 0);
        bench.Add(2, 0, 0);
        bench.Add(3, 150, 0);
        std::mt19937 random(4);
        int changes = bench.listener.changes;

        // How much a photo changes, core decides. Here: that each chosen photo gets a change, and
        // its window with it, and that the others keep what they have.
        bench.desk.RandomizeAngle({1, 2}, random);
        CHECK(bench.listener.changes == ++changes);
        bench.DrawAll();
        for (const core::PhotoId id : {1, 2}) {
            const float angle = bench.Record(id).placement.angle;
            const float turn = std::min(angle, 360 - angle);
            CHECK_FOR(turn >= 2 - 1e-3f && turn <= 6 + 1e-3f, std::to_wstring(angle));
        }
        CHECK(bench.Record(3).placement.angle == 0);

        bench.desk.RandomizeSize({2, 3}, random);
        CHECK(bench.listener.changes == ++changes);
        bench.DrawAll();
        for (const core::PhotoId id : {2, 3}) {
            const float change = std::abs(bench.Record(id).placement.sideLength / 120 - 1);
            CHECK_FOR(change >= 0.04f - 1e-5f && change <= 0.10f + 1e-5f, std::to_wstring(change));
        }
        CHECK(bench.Record(1).placement.sideLength == 120);

        const std::vector<core::ScreenRect> areas = win::EnumerateWorkAreas();
        const core::PhotoRecord first = bench.Record(1);
        const core::PhotoRecord third = bench.Record(3);
        bench.desk.RandomizePosition({1, 3}, areas, random);
        CHECK(bench.listener.changes == ++changes);
        for (const core::PhotoRecord& before : {first, third}) {
            const core::PhotoRecord after = bench.Record(before.id);
            const double side = before.placement.sideLength * before.monitor.scale;
            const double distance = std::hypot(after.placement.centerX - before.placement.centerX,
                                               after.placement.centerY - before.placement.centerY);
            CHECK_FOR(distance >= 0.04 * side - 0.71 && distance <= 0.10 * side + 0.71,
                      std::to_wstring(distance));
            RECT window{};
            GetWindowRect(bench.WindowOf(before.id), &window);
            const RECT place = bench.Place(before.id);
            CHECK(EqualRect(&window, &place));
        }
        CHECK(bench.Record(2).placement.centerX == bench.RecordAt(2, 0, 0).placement.centerX);

        // A photo at the edge of its work area stays on it, however often it is moved.
        const core::ScreenRect area = core::WorkAreaOf(bench.monitor, areas);
        core::PhotoRecord atEdge = bench.RecordAt(4, 0, 0);
        atEdge.placement.centerX =
            area.left + atEdge.placement.sideLength * bench.monitor.scale / 2;
        bench.desk.AddPhoto(atEdge, test::SolidPicture(400, 400, test::kRed), 400, 400);
        const auto photoOf = [&bench](core::PhotoId id) {
            const core::PhotoRecord record = bench.Record(id);
            return core::BoundsOf(
                core::ComputePhotoLayout(record.placement, record.style, 1.0f, record.monitor.scale)
                    .outerPolygon);
        };
        REQUIRE(photoOf(4).left >= area.left);
        for (int i = 0; i < 30; ++i) {
            bench.desk.RandomizePosition({4}, areas, random);
            const core::ScreenRect photo = photoOf(4);
            CHECK_FOR(photo.left >= area.left && photo.right <= area.right &&
                          photo.top >= area.top && photo.bottom <= area.bottom,
                      std::to_wstring(i));
        }

        // None of them on the desk: nothing to save.
        changes = bench.listener.changes;
        bench.desk.RandomizeAngle({8, 9}, random);
        bench.desk.RandomizeSize({8, 9}, random);
        bench.desk.RandomizePosition({8, 9}, areas, random);
        CHECK(bench.listener.changes == changes);
    });
    CHECK(ran);
}

// Drawing a photo takes about 10 ms, so many photos at once kept the desktop waiting for
// seconds. A photo that only moves, or stays as it is, is not drawn again, and so needs no
// picture for it.
TEST(DeskDrawsNoPhotoThatOnlyMovesOrStaysAsItIs) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.Add(1, -150, 0, 400, 400, ui::PixelsAfterDrawing::Dropped);
        bench.Add(2, 150, 0, 400, 400, ui::PixelsAfterDrawing::Dropped);
        CHECK(bench.listener.asked.empty());
        std::mt19937 random(5);
        int changes = bench.listener.changes;

        RECT before{};
        GetWindowRect(bench.WindowOf(1), &before);
        const core::PhotoRecord was = bench.Record(1);
        bench.desk.RandomizePosition({1, 2}, win::EnumerateWorkAreas(), random);
        CHECK(bench.listener.changes == ++changes);
        CHECK(bench.listener.asked.empty());
        // The window has moved as far as the photo.
        const core::PhotoRecord now = bench.Record(1);
        RECT after{};
        GetWindowRect(bench.WindowOf(1), &after);
        CHECK(after.left - before.left ==
              std::lround(now.placement.centerX - was.placement.centerX));
        CHECK(after.top - before.top == std::lround(now.placement.centerY - was.placement.centerY));
        CHECK(after.right - after.left == before.right - before.left);
        CHECK(after.bottom - after.top == before.bottom - before.top);
        CHECK(now.placement.centerX != was.placement.centerX ||
              now.placement.centerY != was.placement.centerY);

        // Both are alike already.
        bench.desk.MakeSameAngle({1, 2}, 1);
        bench.desk.MakeSameWidth({1, 2}, 1);
        bench.desk.MakeSameHeight({1, 2}, 2);
        bench.desk.MakeSameStyle({1, 2}, 1);
        CHECK(bench.listener.asked.empty());

        CHECK(bench.listener.waits == 0);

        // A turn has to be drawn, with the picture.
        bench.desk.RandomizeAngle({2}, random);
        CHECK(bench.listener.waits == 1);
        bench.DrawAll();
        CHECK(bench.AskedFor() == (Order{2}));
    });
    CHECK(ran);
}

// Drawing a photo takes about 10 ms on the thread that the desktop shares its input with. So
// photos that change together are drawn later, a part at a time, the one on top first, and the
// program lets the input go first between the parts.
TEST(DeskDrawsPhotosThatChangeTogetherAPartAtATime) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        // Without their pixels, so that each asks for them when it is drawn.
        bench.Add(1, -150, 0, 400, 400, ui::PixelsAfterDrawing::Dropped);
        bench.Add(2, 0, 0, 400, 400, ui::PixelsAfterDrawing::Dropped);
        bench.Add(3, 150, 0, 400, 400, ui::PixelsAfterDrawing::Dropped);
        std::vector<HWND> windows;
        std::vector<RECT> before;
        for (const core::PhotoId id : {1, 2, 3}) {
            windows.push_back(bench.WindowOf(id));
            GetWindowRect(windows.back(), &before.emplace_back());
        }
        std::mt19937 random(6);

        bench.desk.RandomizeSize({1, 2, 3}, random);
        CHECK(bench.listener.waits == 1);
        CHECK(bench.listener.asked.empty());
        // The windows show the photos as they were until then.
        for (const core::PhotoId id : {1, 2, 3}) {
            const size_t i = static_cast<size_t>(id - 1);
            RECT window{};
            GetWindowRect(windows[i], &window);
            const RECT place = bench.Place(id);
            CHECK_FOR(EqualRect(&window, &before[i]) && !EqualRect(&window, &place),
                      std::to_wstring(id));
        }

        // At least one at a time, from the top one down.
        CHECK(bench.desk.DrawWaiting(std::chrono::milliseconds(0)));
        CHECK(bench.listener.asked.size() == 1 && bench.listener.asked.back().first == 3);
        CHECK(bench.desk.DrawWaiting(std::chrono::milliseconds(0)));
        CHECK(bench.listener.asked.size() == 2 && bench.listener.asked.back().first == 2);
        CHECK(!bench.desk.DrawWaiting(std::chrono::milliseconds(0)));
        CHECK(bench.AskedFor() == (Order{1, 2, 3}));
        CHECK(!bench.desk.DrawWaiting(std::chrono::milliseconds(0)));
        CHECK(bench.listener.asked.size() == 3);

        // A photo that is drawn for its pixels has its change drawn with them, and one that has
        // gone waits for nothing.
        for (const core::PhotoId id : {1, 2, 3}) {
            bench.desk.DeliverPixels(id, test::SolidPicture(400, 400, test::kRed));
        }
        bench.desk.RandomizeAngle({1, 2, 3}, random);
        CHECK(bench.listener.waits == 2);
        bench.desk.DeliverPixels(1, test::SolidPicture(400, 400, test::kRed));
        bench.desk.RemovePhoto(3);
        bench.listener.asked.clear();
        CHECK(!bench.desk.DrawWaiting(std::chrono::hours(1)));
        RECT window{};
        for (const core::PhotoId id : {1, 2}) {
            GetWindowRect(bench.WindowOf(id), &window);
            const RECT place = bench.Place(id);
            CHECK_FOR(EqualRect(&window, &place), std::to_wstring(id));
        }
        CHECK(bench.Shown() == (Order{2, 1}));
    });
    CHECK(ran);
}

// The properties change the look of their photos one after another, for every step of a slider:
// drawn at once, 150 photos kept the desktop waiting for 1.5 seconds a step. So they are drawn
// later, as "Make same" is, and a photo that keeps its look, as most do when Cancel brings back the
// look from before, is not drawn at all.
TEST(DeskDrawsANewLookLaterAndTheLookThatAPhotoHasNever) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.Add(1, -150, 0);
        bench.Add(2, 150, 0);
        const HWND window = bench.WindowOf(1);
        RECT before{};
        GetWindowRect(window, &before);
        int changes = bench.listener.changes;

        core::PhotoStyle style = bench.Record(1).style;
        style.shadowWidth += 4;
        bench.desk.SetStyle(1, style);
        CHECK(bench.Record(1).style == style);
        CHECK(bench.listener.changes == ++changes);
        CHECK(bench.listener.waits == 1);
        // The window shows the photo as it was until then.
        RECT now{};
        GetWindowRect(window, &now);
        RECT place = bench.Place(1);
        CHECK(EqualRect(&now, &before) && !EqualRect(&now, &place));
        bench.DrawAll();
        GetWindowRect(window, &now);
        CHECK(EqualRect(&now, &place));

        // The same look again, for both photos: nothing to draw, and nothing to save.
        bench.desk.SetStyle(1, style);
        bench.desk.SetStyle(2, bench.Record(2).style);
        CHECK(bench.listener.changes == changes);
        CHECK(bench.listener.waits == 1);
        CHECK(!bench.desk.DrawWaiting(std::chrono::hours(1)));

        // Two steps of a slider before the photo is drawn: it is drawn with the last.
        style.shadowWidth -= 4;
        bench.desk.SetStyle(1, style);
        style.shadowWidth += 2;
        bench.desk.SetStyle(1, style);
        CHECK(bench.listener.waits == 3);
        CHECK(bench.listener.changes == changes + 2);
        bench.DrawAll();
        GetWindowRect(window, &now);
        place = bench.Place(1);
        CHECK(EqualRect(&now, &place));
        CHECK(bench.Shown() == (Order{2, 1}));
    });
    CHECK(ran);
}

TEST(DeskBringsAPhotoThatNoScreenShowsBack) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.Add(1, 0, 0);
        // Far to the left of every screen.
        core::PhotoRecord lost = bench.RecordAt(2, 0, 0);
        lost.placement.centerX -= 100'000;
        bench.desk.AddPhoto(lost, test::SolidPicture(400, 400, test::kBlue), 400, 400);

        const std::vector<core::ScreenRect> areas = win::EnumerateWorkAreas();
        CHECK(!bench.desk.IsLost(1, areas));
        CHECK(bench.desk.IsLost(2, areas));
        CHECK(!bench.desk.IsLost(9, areas));  // no photo is not a lost one

        const core::ScreenRect area = core::WorkAreaOf(bench.monitor, areas);
        bench.desk.CenterIn({2, 9}, area);
        CHECK(!bench.desk.IsLost(2, areas));
        CHECK_NEAR(bench.Record(2).placement.centerX, area.left + area.width() / 2.0, 1e-6);
        CHECK_NEAR(bench.Record(2).placement.centerY, area.top + area.height() / 2.0, 1e-6);
        CHECK(bench.listener.changes == 1);
        RECT window{};
        GetWindowRect(bench.WindowOf(2), &window);
        const RECT place = bench.Place(2);
        CHECK(EqualRect(&window, &place));

        // Dropped from the Photo Manager, a photo hangs from the point by the middle of its
        // top edge.
        const POINT point{area.left + area.width() / 2, area.top + area.height() / 2};
        bench.desk.MoveTopCenterTo({1}, point, areas);
        CHECK(bench.listener.changes == 2);
        const RECT dropped = bench.Place(1);
        CHECK(std::abs((dropped.left + dropped.right) / 2 - point.x) <= 1);
        CHECK(bench.Record(1).placement.centerY > point.y);

        // The area that photos take together, for a window that opens beside them.
        const std::optional<core::ScreenRect> both = bench.desk.BoundsOf({1, 2, 9});
        REQUIRE(both.has_value());
        const RECT other = bench.Place(2);
        CHECK(both->left == std::min(dropped.left, other.left));
        CHECK(both->bottom == std::max(dropped.bottom, other.bottom));
        CHECK(!bench.desk.BoundsOf({9}).has_value());
    });
    CHECK(ran);
}

TEST(DeskAsksOnceForThePixelsThatAPhotoNeeds) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        // A small copy of a large picture: the photo is drawn with it and wants a better one.
        bench.desk.AddPhoto(bench.RecordAt(1, 0, 0), test::SolidPicture(20, 20, test::kRed), 1000,
                            1000);
        REQUIRE(bench.listener.asked.size() == 1);
        CHECK(bench.listener.asked[0].first == 1);
        const int side = bench.listener.asked[0].second;
        CHECK(side > 20 && side <= 1000);
        CHECK(bench.Shown() == (Order{1}));

        // It is drawn again while the picture is on its way, and does not ask again.
        core::PhotoStyle style = bench.Record(1).style;
        style.shadowWidth += 2;
        bench.desk.SetStyle(1, style);
        bench.DrawAll();
        CHECK(bench.listener.asked.size() == 1);

        // The picture could not be read. The photo stays as it is, and asks the next time.
        bench.desk.DeliverPixels(1, {});
        CHECK(Count(bench.Logged(), "Photo 1: cannot read the picture") == 1);
        CHECK(bench.Shown() == (Order{1}));
        style.shadowWidth += 2;
        bench.desk.SetStyle(1, style);
        bench.DrawAll();
        CHECK(bench.listener.asked.size() == 2);

        // With the whole picture it needs nothing more.
        bench.desk.DeliverPixels(1, test::SolidPicture(1000, 1000, test::kGreen));
        style.shadowWidth += 2;
        bench.desk.SetStyle(1, style);
        bench.DrawAll();
        CHECK(bench.listener.asked.size() == 2);
        // Pixels for a photo that has gone meanwhile are dropped.
        bench.desk.DeliverPixels(9, test::SolidPicture(10, 10, test::kGreen));
        CHECK(Count(bench.Logged(), "cannot read the picture") == 1);

        // A photo without any pixels is not shown before it has some.
        bench.desk.AddPhoto(bench.RecordAt(2, 60, 20), {}, 1000, 1000);
        CHECK(bench.listener.asked.size() == 3 && bench.listener.asked[2].first == 2);
        CHECK(bench.Shown() == (Order{1}));
        bench.desk.DeliverPixels(2, test::SolidPicture(1000, 1000, test::kBlue));
        CHECK(bench.Shown() == (Order{2, 1}));
    });
    CHECK(ran);
}

TEST(DeskGivesAPhotoAnotherPicture) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.Add(1, -50, 0);
        bench.Add(2, 50, 0);
        const RECT before = bench.Place(1);

        // Cropped to a part that is twice as wide as high.
        const core::CropRatio crop{0.1f, 0.2f, 0.8f, 0.4f};
        bench.desk.ChangePicture(1, L"1-cropped.jpg", crop,
                                 test::SolidPicture(400, 200, test::kGreen), 400, 200);
        CHECK(bench.Record(1).pictureFile == L"1-cropped.jpg");
        CHECK(bench.Record(1).crop == crop);
        CHECK(bench.listener.changes == 1);
        const RECT after = bench.Place(1);
        CHECK(after.bottom - after.top < before.bottom - before.top);
        RECT window{};
        GetWindowRect(bench.WindowOf(1), &window);
        CHECK(EqualRect(&window, &after));
        CHECK(bench.Shown() == (Order{2, 1}));

        bench.desk.ChangePicture(9, L"none.jpg", crop, test::SolidPicture(40, 20, test::kGreen), 40,
                                 20);
        CHECK(bench.listener.changes == 1);
    });
    CHECK(ran);
}

TEST(DeskGivesNewPhotosWhatTheOptionsSay) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        Bench bench;
        bench.desk.SetSettings({true, false, false});
        core::PhotoRecord record = bench.RecordAt(1, 0, 0);
        record.style.texturedBackground = true;
        bench.desk.AddPhoto(record, test::SolidPicture(400, 400, test::kRed), 400, 400);
        CHECK(!bench.Record(1).style.texturedBackground);

        bench.desk.SetSettings({true, false, true});
        record.id = 2;
        record.placement.centerX += 80;
        record.style.texturedBackground = false;
        bench.desk.AddPhoto(record, test::SolidPicture(400, 400, test::kRed), 400, 400);
        CHECK(bench.Record(2).style.texturedBackground);

        // The displays are as they were when the photos came: nothing moves, nothing is saved.
        const std::vector<core::PhotoRecord> records = bench.photos.ShownRecords();
        bench.desk.OnDisplayChanged();
        bench.desk.ReleaseIdleMemory();  // and they were drawn a moment ago
        CHECK(bench.photos.ShownRecords().size() == records.size());
        CHECK(bench.Record(1).placement.centerX == records[0].placement.centerX);
        CHECK(bench.listener.changes == 0);
        CHECK(bench.listener.asked.empty());
        CHECK(bench.Shown() == (Order{2, 1}));
    });
    CHECK(ran);
}

TEST(DeskFollowsTheDisplaysWhenTheyChange) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        const core::MonitorBounds display{0, 0, 1920, 1080, 1.0f, L"\\\\.\\DISPLAY1"};
        const test::StandInDisplays displays({display});
        REQUIRE(displays.placed());
        REQUIRE(win::EnumerateMonitors() == std::vector{display});
        Bench bench;
        bench.monitor = display;
        // Large enough to be half as large and still a photo of the least size.
        core::PhotoRecord large = bench.RecordAt(1, -300, -100);
        large.placement.sideLength = 200;
        bench.desk.AddPhoto(large, test::SolidPicture(400, 400, test::kRed), 400, 400);

        // A photo of a profile that was saved with another display, twice as fine: it takes
        // the one that is there, at the same place of the screen and as large for the eye.
        core::PhotoRecord record = bench.RecordAt(2, 0, 0);
        record.monitor = {0, 0, 3840, 2160, 2.0f, L"\\\\.\\DISPLAY7"};
        record.placement.centerX = 2880;
        record.placement.centerY = 540;
        bench.desk.AddPhoto(record, test::SolidPicture(400, 400, test::kRed), 400, 400);
        CHECK(bench.Record(2).monitor == display);
        CHECK_NEAR(bench.Record(2).placement.centerX, 1440, 1e-6);
        CHECK_NEAR(bench.Record(2).placement.centerY, 270, 1e-6);
        CHECK_NEAR(bench.Record(2).placement.sideLength, 120, 1e-3);
        CHECK(bench.Shown() == (Order{2, 1}));
        CHECK(bench.listener.changes == 0);

        // The display gets half the resolution. The photos keep their places on the screen
        // and their sizes for the eye, and that is saved once.
        const core::PhotoPlacement before = bench.Record(1).placement;
        const core::MonitorBounds coarse{0, 0, 960, 540, 1.0f, display.device};
        displays.Set({coarse});
        bench.desk.OnDisplayChanged();
        CHECK(bench.Record(1).monitor == coarse && bench.Record(2).monitor == coarse);
        CHECK_NEAR(bench.Record(1).placement.centerX, before.centerX / 2, 1e-6);
        CHECK_NEAR(bench.Record(1).placement.centerY, before.centerY / 2, 1e-6);
        CHECK_NEAR(bench.Record(1).placement.sideLength, before.sideLength / 2, 1e-3);
        CHECK(bench.listener.changes == 1);
        CHECK(bench.Shown() == (Order{2, 1}));
        RECT window{};
        GetWindowRect(bench.WindowOf(1), &window);
        const RECT place = bench.Place(1);
        CHECK(EqualRect(&window, &place));
        bench.desk.OnDisplayChanged();
        CHECK(bench.listener.changes == 1);

        // A window that Windows tells of another scale asks the desk to look at all of them.
        const core::MonitorBounds fine{0, 0, 1920, 1080, 2.0f, display.device};
        displays.Set({fine});
        SendMessageW(bench.WindowOf(1), WM_DPICHANGED, MAKEWPARAM(192, 192), 0);
        CHECK(bench.Record(1).monitor == fine && bench.Record(2).monitor == fine);
        // Twice the pixels for the same picture: the place counts in pixels, the size does not.
        CHECK_NEAR(bench.Record(1).placement.centerX, before.centerX, 1e-6);
        CHECK_NEAR(bench.Record(1).placement.sideLength, before.sideLength / 2, 1e-3);
        CHECK(bench.listener.changes == 2);
    });
    CHECK(ran);
}

TEST(PhotosKeepTheirSizeOnAnotherDisplayUnlessTheOptionsSayOtherwise) {
    const bool ran = OnHiddenDesktop([] {
        const test::StandInDesktop desktop;
        const core::MonitorBounds coarse{0, 0, 960, 540, 1.0f, L"\\\\.\\DISPLAY1"};
        const core::MonitorBounds display{0, 0, 1920, 1080, 1.0f, coarse.device};
        const test::StandInDisplays displays({coarse});
        REQUIRE(displays.placed());
        Bench bench;
        bench.monitor = coarse;
        const auto add = [&bench](core::PhotoId id, int right) {
            core::PhotoRecord record = bench.RecordAt(id, right, 0);
            record.placement.sideLength = 160;
            bench.desk.AddPhoto(record, test::SolidPicture(400, 400, test::kRed), 400, 400);
        };
        // One photo is there when the option is turned off, and one comes after that.
        add(1, -100);
        bench.desk.SetSettings({true, false, true});
        add(2, 100);

        // Not adapted to the resolution: as many logical pixels as before.
        displays.Set({display});
        bench.desk.OnDisplayChanged();
        CHECK(bench.Record(1).monitor == display && bench.Record(2).monitor == display);
        CHECK_NEAR(bench.Record(1).placement.sideLength, 160, 1e-3);
        CHECK_NEAR(bench.Record(2).placement.sideLength, 160, 1e-3);

        // Turned on again, it counts for both from then on.
        bench.desk.SetSettings({true, true, true});
        displays.Set({coarse});
        bench.desk.OnDisplayChanged();
        CHECK(bench.Record(1).monitor == coarse);
        CHECK_NEAR(bench.Record(1).placement.sideLength, 80, 1e-3);
        CHECK_NEAR(bench.Record(2).placement.sideLength, 80, 1e-3);
    });
    CHECK(ran);
}
