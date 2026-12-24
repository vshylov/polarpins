// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "core/geometry.hpp"
#include "core/placement.hpp"
#include "render/picture.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/photo_window.hpp"
#include "win/desktop.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

struct Delegate final : ui::PhotoWindowDelegate {
    void OnPhotoTouched(ui::PhotoWindow&) override { ++touched; }
    void OnPhotoDragBegan(ui::PhotoWindow&) override { ++dragsBegun; }
    void OnPhotoGeometryChanged(ui::PhotoWindow&) override { ++changed; }
    void OnPhotoDragEnded(ui::PhotoWindow&) override { ++dragsEnded; }
    void OnPhotoCommitted(ui::PhotoWindow&) override { ++committed; }
    void OnPhotoGripToggleRequested(ui::PhotoWindow&) override {}
    void OnPhotoMenuRequested(ui::PhotoWindow&, POINT) override { ++menus; }
    void OnPhotoFilesDropped(ui::PhotoWindow&, std::vector<std::wstring>) override {}
    // The picture of the test is smaller than the photo shows it, so the photo
    // asks for a larger one every time it draws itself.
    void OnPhotoPixelsNeeded(ui::PhotoWindow&, int side) override {
        ++drawn;
        asked = side;
    }
    void OnPhotoDpiChanged(ui::PhotoWindow&) override {}
    void OnPhotoOrderChanging(ui::PhotoWindow&, WINDOWPOS& position) override {
        ++orderAsked;
        if (refuseOrder) {
            position.flags |= SWP_NOZORDER;
        }
    }
    void OnPhotoOrderChanged(ui::PhotoWindow&) override { ++reordered; }

    int touched = 0;
    int changed = 0;
    int menus = 0;
    int dragsBegun = 0;
    int dragsEnded = 0;
    int committed = 0;
    int drawn = 0;
    int asked = 0;  // the side of the picture that it asked for last
    int reordered = 0;
    int orderAsked = 0;        // how often somebody else was about to move it in the Z-order
    bool refuseOrder = false;  // such a move is refused
};

struct Shown {
    ui::PhotoWindow& photo;
    Delegate& delegate;

    // Where the grip's disc and the middle of the photo are in the window.
    POINT Knob() const {
        const core::PhotoLayout& layout = photo.layout();
        const core::PointF knob =
            core::RotatePoint(photo.record().placement.angle, layout.gripPoint, layout.center);
        return {static_cast<LONG>(knob.x), static_cast<LONG>(knob.y)};
    }
    POINT Middle() const {
        const core::PointF center = photo.layout().center;
        return {static_cast<LONG>(center.x), static_cast<LONG>(center.y)};
    }
    void Mouse(UINT message, POINT at, WPARAM keys = 0) const {
        SendMessageW(photo.hwnd(), message, keys, MAKELPARAM(at.x, at.y));
    }
    // Rolls the wheel over the middle of the photo.
    void Wheel(WPARAM keys, int delta = WHEEL_DELTA) const {
        POINT at = Middle();
        ClientToScreen(photo.hwnd(), &at);
        SendMessageW(photo.hwnd(), WM_MOUSEWHEEL, MAKEWPARAM(keys, delta), MAKELPARAM(at.x, at.y));
    }
    // How the grip is shown, or -1 if it is not.
    int Grip() const {
        const auto grip = photo.grip();
        return grip ? static_cast<int>(grip->state) : -1;
    }
};

constexpr int kNoGrip = -1;
constexpr int kIdle = static_cast<int>(render::HandleState::Idle);
constexpr int kHot = static_cast<int>(render::HandleState::Hot);
constexpr int kDragged = static_cast<int>(render::HandleState::Dragged);

// A turned photo on the hidden desktop, owned by a window of the test as the
// photos of the program are owned by the desktop's.
bool WithPhoto(const std::function<void(const Shown&)>& body) {
    return OnHiddenDesktop([&] {
        const HWND owner = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 10, 10,
                                           nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        CHECK(owner != nullptr);
        core::PhotoRecord record;
        record.id = 1;
        record.placement.centerX = 400;
        record.placement.centerY = 300;
        record.placement.sideLength = 200;
        record.placement.angle = 30;
        record.monitor = {0, 0, 1920, 1080, 1.0f};
        Delegate delegate;
        {
            // A small copy of a large picture.
            const auto red = test::SolidPicture(100, 100, test::kRed);
            ui::PhotoWindow photo(record, std::make_unique<render::Picture>(red, 1000, 1000),
                                  delegate);
            CHECK(photo.AttachTo(owner));
            photo.Reveal();
            body({photo, delegate});
        }
        DestroyWindow(owner);
    });
}

}  // namespace

TEST(PhotoShowsItsGripOnlyWhileItIsTurnedAndResized) {
    const bool ran = WithPhoto([](const Shown& shown) {
        CHECK(shown.Grip() == kNoGrip);
        // Nothing there to point at yet.
        shown.Mouse(WM_MOUSEMOVE, shown.Knob());
        CHECK(shown.Grip() == kNoGrip);

        shown.photo.SetResizeAndRotate(true);
        CHECK(shown.Grip() == kIdle);
        shown.photo.SetResizeAndRotate(false);
        CHECK(shown.Grip() == kNoGrip);
    });
    CHECK(ran);
}

// Windows moves the windows that the desktop owns when the desktop becomes the active window.
// The desk hears of it from the photo, and of nothing that leaves the order alone.
TEST(PhotoSaysWhenItHasAnotherPlaceInTheOrder) {
    const bool ran = WithPhoto([](const Shown& shown) {
        const HWND photo = shown.photo.hwnd();
        const HWND other = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 10, 10,
                                           nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        REQUIRE(other != nullptr);
        ShowWindow(other, SW_SHOWNOACTIVATE);
        constexpr UINT kOrderOnly = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER;
        // The other window over the photo, whichever way they lay.
        SetWindowPos(other, GetWindow(photo, GW_HWNDPREV), 0, 0, 0, 0, kOrderOnly);

        int reordered = shown.delegate.reordered;
        SetWindowPos(photo, HWND_TOP, 0, 0, 0, 0, kOrderOnly);
        CHECK(shown.delegate.reordered == reordered + 1);
        SetWindowPos(photo, other, 0, 0, 0, 0, kOrderOnly);
        CHECK(shown.delegate.reordered == reordered + 2);

        // Another place on the screen is not another place in the order.
        reordered = shown.delegate.reordered;
        RECT place{};
        GetWindowRect(photo, &place);
        SetWindowPos(photo, nullptr, place.left + 5, place.top, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        CHECK(shown.delegate.reordered == reordered);
        DestroyWindow(other);
    });
    CHECK(ran);
}

// Windows moves the photos with the desktop that owns them, every one of them, also when
// nothing is lifted by it. The photo asks the desk before somebody else moves it in the
// Z-order, and stays where it is if the desk says so. The program's own moves leave the owner
// out, and are not asked about.
TEST(PhotoAsksBeforeSomebodyElseGivesItAnotherPlaceInTheOrder) {
    const bool ran = WithPhoto([](const Shown& shown) {
        const HWND photo = shown.photo.hwnd();
        const test::Bystander other;
        constexpr UINT kOwn = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER;
        REQUIRE(test::LiesOver(other.hwnd(), photo));

        const int asked = shown.delegate.orderAsked;
        SetWindowPos(photo, HWND_TOP, 0, 0, 0, 0, kOwn);
        CHECK(test::LiesOver(photo, other.hwnd()));
        SetWindowPos(photo, other.hwnd(), 0, 0, 0, 0, kOwn);
        CHECK(test::LiesOver(other.hwnd(), photo));
        CHECK(shown.delegate.orderAsked == asked);

        // Somebody else's move, which nobody minds.
        SetWindowPos(photo, HWND_TOP, 0, 0, 0, 0, test::kMoveAsWindows);
        CHECK(shown.delegate.orderAsked > asked);
        CHECK(test::LiesOver(photo, other.hwnd()));

        // And one that is refused: the photo stays, and has no other place to tell of.
        shown.delegate.refuseOrder = true;
        const int reordered = shown.delegate.reordered;
        SetWindowPos(photo, other.hwnd(), 0, 0, 0, 0, test::kMoveAsWindows);
        CHECK(test::LiesOver(photo, other.hwnd()));
        CHECK(shown.delegate.reordered == reordered);

        // Another place on the screen is not asked about.
        const int before = shown.delegate.orderAsked;
        RECT place{};
        GetWindowRect(photo, &place);
        SetWindowPos(photo, nullptr, place.left + 5, place.top, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        CHECK(shown.delegate.orderAsked == before);
    });
    CHECK(ran);
}

TEST(PhotoGripTakesTheNewColorsWhenTheyChange) {
    const bool ran = WithPhoto([](const Shown& shown) {
        // Without the grip the photo has only colors of its own.
        int drawn = shown.delegate.drawn;
        SendMessageW(shown.photo.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        CHECK(shown.delegate.drawn == drawn);

        shown.photo.SetResizeAndRotate(true);
        drawn = shown.delegate.drawn;
        SendMessageW(shown.photo.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        CHECK(shown.delegate.drawn == drawn + 1);
    });
    CHECK(ran);
}

TEST(PhotoGripShowsThePointerOverIt) {
    const bool ran = WithPhoto([](const Shown& shown) {
        shown.photo.SetResizeAndRotate(true);
        // The photo is drawn again when the look of the grip changes, and
        // only then: drawing it takes time.
        const int drawn = shown.delegate.drawn;
        shown.Mouse(WM_MOUSEMOVE, shown.Middle());
        CHECK(shown.Grip() == kIdle);
        CHECK(shown.delegate.drawn == drawn);
        shown.Mouse(WM_MOUSEMOVE, shown.Knob());
        CHECK(shown.Grip() == kHot);
        CHECK(shown.delegate.drawn == drawn + 1);
        shown.Mouse(WM_MOUSEMOVE, shown.Knob());
        CHECK(shown.delegate.drawn == drawn + 1);
        // On the photo beside the grip.
        shown.Mouse(WM_MOUSEMOVE, shown.Middle());
        CHECK(shown.Grip() == kIdle);
        CHECK(shown.delegate.drawn == drawn + 2);

        // From the grip straight out of the window, of which no move of the
        // mouse tells.
        shown.Mouse(WM_MOUSEMOVE, shown.Knob());
        CHECK(shown.Grip() == kHot);
        SendMessageW(shown.photo.hwnd(), WM_MOUSELEAVE, 0, 0);
        CHECK(shown.Grip() == kIdle);
        CHECK(shown.delegate.drawn == drawn + 4);

        // Leaving the mode forgets the pointer: it is told anew by the next move.
        shown.Mouse(WM_MOUSEMOVE, shown.Knob());
        shown.photo.SetResizeAndRotate(false);
        shown.photo.SetResizeAndRotate(true);
        CHECK(shown.Grip() == kIdle);
    });
    CHECK(ran);
}

// Windows moves its pointer to where a finger touches the screen and leaves it there, with
// moves of its own for it. The grip would look as under a pointer until a mouse moves.
TEST(PhotoGripShowsNoPointerWhereAFingerLeftIt) {
    const bool ran = WithPhoto([](const Shown& shown) {
        shown.photo.SetResizeAndRotate(true);
        {
            // A tap on the grip: Windows moves the pointer there, presses and lets go.
            const test::AsAFinger finger;
            shown.Mouse(WM_MOUSEMOVE, shown.Knob());
            CHECK(shown.Grip() == kIdle);
            shown.Mouse(WM_LBUTTONDOWN, shown.Knob(), MK_LBUTTON);
            CHECK(shown.Grip() == kDragged);
            shown.Mouse(WM_MOUSEMOVE, shown.Knob(), MK_LBUTTON);
            CHECK(shown.Grip() == kDragged);
            shown.Mouse(WM_LBUTTONUP, shown.Knob());
            CHECK(shown.Grip() == kIdle);
        }
        // The pointer rests there, and the moves that Windows sends for it are not marked.
        shown.Mouse(WM_MOUSEMOVE, shown.Knob());
        CHECK(shown.Grip() == kIdle);
        // A mouse that moves is a pointer again, also on the grip.
        POINT beside = shown.Knob();
        ++beside.x;
        shown.Mouse(WM_MOUSEMOVE, beside);
        CHECK(shown.Grip() == kHot);
        // And a finger takes the mark of the mouse away.
        {
            const test::AsAFinger finger;
            shown.Mouse(WM_MOUSEMOVE, shown.Knob());
            CHECK(shown.Grip() == kIdle);
        }
        shown.Mouse(WM_MOUSEMOVE, shown.Middle());
    });
    CHECK(ran);
}

TEST(PhotoGripShowsThatItIsHeld) {
    const bool ran = WithPhoto([](const Shown& shown) {
        shown.photo.SetResizeAndRotate(true);
        shown.Mouse(WM_MOUSEMOVE, shown.Knob());
        int drawn = shown.delegate.drawn;
        shown.Mouse(WM_LBUTTONDOWN, shown.Knob(), MK_LBUTTON);
        CHECK(shown.Grip() == kDragged);
        CHECK(shown.delegate.drawn == drawn + 1);  // held, before it is moved
        CHECK(GetCapture() == shown.photo.hwnd());
        CHECK(shown.delegate.touched == 1 && shown.delegate.dragsBegun == 0);
        // The pointer cannot leave a grip that it holds.
        SendMessageW(shown.photo.hwnd(), WM_MOUSELEAVE, 0, 0);
        CHECK(shown.Grip() == kDragged);

        drawn = shown.delegate.drawn;
        shown.Mouse(WM_LBUTTONUP, shown.Knob());
        CHECK(shown.Grip() != kDragged);
        CHECK(shown.delegate.drawn == drawn + 1);  // let go
        CHECK(GetCapture() != shown.photo.hwnd());
        CHECK(shown.delegate.dragsEnded == 1 && shown.delegate.committed == 1);

        // A press on the photo itself moves it and leaves the grip alone.
        shown.Mouse(WM_MOUSEMOVE, shown.Middle());
        shown.Mouse(WM_LBUTTONDOWN, shown.Middle(), MK_LBUTTON);
        CHECK(shown.Grip() == kIdle);
        CHECK(shown.delegate.dragsBegun == 1);
        shown.Mouse(WM_LBUTTONUP, shown.Middle());
        CHECK(shown.Grip() == kIdle);
    });
    CHECK(ran);
}

TEST(PhotoTurnsWithCtrlAndTheWheel) {
    const bool ran = WithPhoto([](const Shown& shown) {
        const core::PhotoPlacement start = shown.photo.record().placement;
        shown.Wheel(MK_CONTROL);
        CHECK_NEAR(shown.photo.record().placement.angle, start.angle - 10, 1e-3);
        shown.Wheel(MK_CONTROL, -WHEEL_DELTA);
        shown.Wheel(MK_CONTROL, -WHEEL_DELTA);
        CHECK_NEAR(shown.photo.record().placement.angle, start.angle + 10, 1e-3);
        // It turns in its place. Every step is saved, as nothing tells the last one.
        CHECK(shown.photo.record().placement.sideLength == start.sideLength);
        CHECK(shown.photo.record().placement.centerX == start.centerX);
        CHECK(shown.photo.record().placement.centerY == start.centerY);
        CHECK(shown.delegate.changed == 3 && shown.delegate.committed == 3);

        // With both keys it turns as well.
        shown.Wheel(MK_CONTROL | MK_SHIFT);
        CHECK_NEAR(shown.photo.record().placement.angle, start.angle, 1e-3);
        CHECK(shown.photo.record().placement.sideLength == start.sideLength);
        CHECK(shown.delegate.touched == 0 && shown.delegate.dragsBegun == 0);
    });
    CHECK(ran);
}

TEST(PhotoIsResizedWithShiftAndTheWheel) {
    const bool ran = WithPhoto([](const Shown& shown) {
        const core::PhotoPlacement start = shown.photo.record().placement;
        shown.Wheel(MK_SHIFT);
        CHECK_NEAR(shown.photo.record().placement.sideLength, start.sideLength + 20, 1e-3);
        shown.Wheel(MK_SHIFT, -WHEEL_DELTA);
        shown.Wheel(MK_SHIFT, -WHEEL_DELTA);
        CHECK_NEAR(shown.photo.record().placement.sideLength, start.sideLength - 20, 1e-3);
        CHECK(shown.photo.record().placement.angle == start.angle);
        CHECK(shown.photo.record().placement.centerX == start.centerX);
        CHECK(shown.photo.record().placement.centerY == start.centerY);
        CHECK(shown.delegate.changed == 3 && shown.delegate.committed == 3);
        CHECK(shown.delegate.touched == 0 && shown.delegate.dragsBegun == 0);
    });
    CHECK(ran);
}

TEST(PhotoLeavesTheWheelAloneWithoutItsKeys) {
    const bool ran = WithPhoto([](const Shown& shown) {
        const core::PhotoPlacement start = shown.photo.record().placement;
        const auto unchanged = [&] {
            const core::PhotoPlacement& now = shown.photo.record().placement;
            return now.angle == start.angle && now.sideLength == start.sideLength &&
                   shown.delegate.changed == 0 && shown.delegate.committed == 0;
        };
        // Neither by itself nor with the buttons, which worked here before.
        for (const WPARAM keys : {0, MK_LBUTTON, MK_RBUTTON, MK_LBUTTON | MK_RBUTTON}) {
            shown.Wheel(keys);
            CHECK(unchanged());
        }
        shown.Wheel(MK_CONTROL, 0);
        CHECK(unchanged());

        // A locked photo stays as it is.
        shown.photo.SetDraggingEnabled(false);
        shown.Wheel(MK_CONTROL);
        shown.Wheel(MK_SHIFT);
        CHECK(unchanged());
        shown.photo.SetDraggingEnabled(true);
        shown.Wheel(MK_CONTROL);
        CHECK(!unchanged());
    });
    CHECK(ran);
}

TEST(PhotoOpensItsMenuWhateverTheWheelDoes) {
    const bool ran = WithPhoto([](const Shown& shown) {
        shown.Mouse(WM_RBUTTONDOWN, shown.Middle(), MK_RBUTTON);
        CHECK(GetCapture() == shown.photo.hwnd());
        shown.Wheel(MK_RBUTTON);
        shown.Mouse(WM_RBUTTONUP, shown.Middle());
        CHECK(GetCapture() != shown.photo.hwnd());
        CHECK(shown.delegate.menus == 1);

        shown.Wheel(MK_SHIFT);
        shown.Mouse(WM_RBUTTONDOWN, shown.Middle(), MK_RBUTTON);
        shown.Mouse(WM_RBUTTONUP, shown.Middle());
        CHECK(shown.delegate.menus == 2);

        // Not when the button is released off the photo.
        shown.Mouse(WM_RBUTTONDOWN, shown.Middle(), MK_RBUTTON);
        shown.Mouse(WM_RBUTTONUP, {-50, -50});
        CHECK(shown.delegate.menus == 2);
        CHECK(GetCapture() != shown.photo.hwnd());
    });
    CHECK(ran);
}

TEST(PhotoDroppedAtTheTopOfTheScreenLiesOnIt) {
    const bool ran = WithPhoto([](const Shown& shown) {
        // Turned by more than 90 degrees, the photo hangs up from the point.
        shown.photo.SetAngle(160);
        const std::vector<core::ScreenRect> areas = win::EnumerateWorkAreas();
        const core::MonitorBounds primary = win::MonitorBoundsAt(0, 0);
        const core::ScreenRect area = core::WorkAreaOf(primary, areas);
        const POINT point{area.left + area.width() / 2, area.top + 5};
        shown.photo.MoveTopCenterTo(point, areas);

        CHECK(shown.photo.record().monitor == primary);
        const core::PhotoLayout& layout = shown.photo.layout();
        constexpr float kSlack = 0.01f;
        for (const core::PointF& corner : layout.outerPolygon) {
            CHECK(corner.x >= area.left - kSlack && corner.x <= area.right + kSlack);
            CHECK(corner.y >= area.top - kSlack && corner.y <= area.bottom + kSlack);
        }
        // Straight down from the point, and no further than it takes.
        const core::PointF top = layout.outerPolygon[1];
        CHECK(std::abs(top.x - static_cast<float>(point.x)) < kSlack);
        CHECK(top.y > static_cast<float>(point.y));
        CHECK(core::BoundsOf(layout.outerPolygon).top == area.top);

        RECT window{};
        CHECK(GetWindowRect(shown.photo.hwnd(), &window));
        CHECK(window.left == layout.originX && window.top == layout.originY);
    });
    CHECK(ran);
}

TEST(PhotoStaysAsItIsWhileNobodyIsConnectedToTheSession) {
    const bool ran = WithPhoto([](const Shown& shown) {
        const auto placeOf = [&shown] {
            RECT window{};
            CHECK(GetWindowRect(shown.photo.hwnd(), &window));
            return window;
        };
        const core::PhotoRecord before = shown.photo.record();
        const RECT place = placeOf();
        const int drawn = shown.delegate.drawn;

        // What Windows has for the monitors after a Remote Desktop connection was closed. The
        // photo once took that for its monitor, with a place and a size for it.
        const std::vector<core::MonitorBounds> disconnected{
            {0, 0, 1024, 768, 1.5f, std::wstring(core::kDisconnectedMonitor)}};
        CHECK(!shown.photo.AdaptToMonitors(disconnected));
        CHECK(shown.photo.record().monitor == before.monitor);
        CHECK(shown.photo.record().placement.centerX == before.placement.centerX);
        CHECK(shown.photo.record().placement.sideLength == before.placement.sideLength);
        RECT now = placeOf();
        CHECK(EqualRect(&now, &place));
        CHECK(shown.delegate.drawn == drawn);

        // Its monitor comes back under another name, as with a new connection: the photo
        // takes the name, which is then saved, and nothing else.
        const std::vector<core::MonitorBounds> back{{0, 0, 1920, 1080, 1.0f, L"\\\\.\\DISPLAY17"}};
        CHECK(shown.photo.AdaptToMonitors(back));
        CHECK(shown.photo.record().monitor == back.front());
        CHECK(shown.photo.record().placement.centerX == before.placement.centerX);
        CHECK(shown.photo.record().placement.sideLength == before.placement.sideLength);
        now = placeOf();
        CHECK(EqualRect(&now, &place));
        CHECK(!shown.photo.AdaptToMonitors(back));

        // A real monitor of another size is followed as ever.
        const std::vector<core::MonitorBounds> smaller{{0, 0, 960, 540, 1.0f, L"\\\\.\\DISPLAY17"}};
        CHECK(shown.photo.AdaptToMonitors(smaller));
        CHECK_NEAR(shown.photo.record().placement.centerX, before.placement.centerX / 2, 1e-6);
        CHECK_NEAR(shown.photo.record().placement.sideLength, before.placement.sideLength / 2,
                   1e-3);
        now = placeOf();
        CHECK(!EqualRect(&now, &place));
    });
    CHECK(ran);
}

// While nobody is connected to the session, a photo keeps the monitor that its list names, and
// a list that the program has not written can name one that no screen is. Nothing shows the
// photo at the size for such a monitor, and nobody is there to see it. It takes a real monitor
// as soon as there is one.
TEST(PhotoOnAMonitorThatIsNoneTakesARealOneWhenThereIsOne) {
    const std::vector<core::MonitorBounds> none{
        {0, 0, 1, 1, 1e9f},
        {0, 0, 1'000'000'000, 1'000'000'000, 1.0f},
        {0, 0, 2560, 1440, 1e-40f},
        {-1'000'000'000, 1'000'000'000, 1'000'000'000, 1'000'000'000, 1e9f},
        {0, 0, 100'000, 100'000, 40.0f},
        {0, 0, 2560, 1440, 500.0f}};
    for (size_t i = 0; i < none.size(); ++i) {
        const std::wstring which = std::to_wstring(i);
        const bool ran = OnHiddenDesktop([&] {
            const HWND owner =
                CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 10, 10, nullptr,
                                nullptr, GetModuleHandleW(nullptr), nullptr);
            CHECK(owner != nullptr);
            // As the desk adds a photo of a profile while the session has no monitor of its own.
            core::PhotoRecord record;
            record.id = 1;
            record.placement.centerX = 400;
            record.placement.centerY = 300;
            record.placement.sideLength = 200;
            record.placement.angle = 30;
            record.placement = core::AdaptPlacement(record.placement, none[i], none[i], true);
            record.monitor = none[i];
            Delegate delegate;
            {
                const auto red = test::SolidPicture(100, 100, test::kRed);
                ui::PhotoWindow photo(record, std::make_unique<render::Picture>(red, 1000, 1000),
                                      delegate);
                CHECK_FOR(photo.AttachTo(owner), which);
                photo.Reveal();
                const std::vector<core::MonitorBounds> disconnected{
                    {0, 0, 1024, 768, 1.5f, std::wstring(core::kDisconnectedMonitor)}};
                CHECK_FOR(!photo.AdaptToMonitors(disconnected), which);
                CHECK_FOR(photo.record().monitor == none[i], which);
                photo.SetAngle(75);
                photo.SetSideLength(100);
                SendMessageW(photo.hwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(5, 5));
                photo.ReleaseIdleMemory();

                const std::vector<core::MonitorBounds> real{
                    {0, 0, 1920, 1080, 1.0f, L"\\\\.\\DISPLAY1"}};
                delegate.asked = 0;
                CHECK_FOR(photo.AdaptToMonitors(real), which);
                CHECK_FOR(photo.record().monitor == real.front(), which);
                // As small and as large as this monitor allows, and so is the picture that the
                // photo asks for, if it needs another one.
                const float side = photo.record().placement.sideLength;
                CHECK_FOR(side >= core::kMinSideLength && side <= 360, which);
                CHECK_FOR(delegate.asked <= 360, which);
                RECT window{};
                CHECK_FOR(GetWindowRect(photo.hwnd(), &window), which);
                CHECK_FOR(window.right - window.left == photo.layout().width, which);
                CHECK_FOR(photo.layout().width > 72 && photo.layout().width < 1080, which);
                CHECK_FOR(IsWindowVisible(photo.hwnd()), which);
            }
            DestroyWindow(owner);
        });
        CHECK_FOR(ran, which);
    }
}

// As a photo of a profile that is opened: it keeps no pixels once it has been drawn, but only
// once it has been drawn as sharp as it needs to be.
TEST(PhotoKeepsNoPixelsOnceDrawnAsSharpAsItNeeds) {
    const bool ran = WithPhoto([](const Shown& shown) {
        ui::PhotoWindow& photo = shown.photo;
        photo.KeepNoPixelsOnceDrawn();
        // The picture is smaller than the photo shows it, and is kept until a sharper one comes.
        CHECK(photo.Refresh());
        CHECK(photo.Refresh());
        photo.SetPixels(test::SolidPicture(1000, 1000, test::kRed));
        const int asked = shown.delegate.drawn;
        CHECK(!photo.Refresh());
        CHECK(shown.delegate.drawn == asked + 1);
        CHECK(IsWindowVisible(photo.hwnd()));

        // Only once: drawn again, the photo keeps its picture for a while.
        photo.SetPixels(test::SolidPicture(1000, 1000, test::kRed));
        CHECK(photo.Refresh());
        CHECK(shown.delegate.drawn == asked + 1);
    });
    CHECK(ran);
}
