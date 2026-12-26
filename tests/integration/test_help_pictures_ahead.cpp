// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "render/help_pictures_ahead.hpp"
#include "render/image_codec.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"

using namespace polarpins;
using render::HelpPicturesAhead;

namespace {

constexpr UINT kMadeMessage = WM_APP + 7;
constexpr DWORD kWaitMs = 20000;
constexpr std::uint32_t kFirstColor = 0xFF102030;
constexpr std::uint32_t kSecondColor = 0xFF405060;

// A hidden window that is told of the pictures.
class Told {
public:
    Told()
        : window_(CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr,
                                  nullptr)) {}
    ~Told() { DestroyWindow(window_); }
    Told(const Told&) = delete;
    Told& operator=(const Told&) = delete;

    HWND get() const { return window_; }

    bool TakeMessage() {
        MSG message;
        return PeekMessageW(&message, window_, kMadeMessage, kMadeMessage, PM_REMOVE) != FALSE;
    }
    // False if there is no message for a long time.
    bool WaitForMessage() {
        const ULONGLONG deadline = GetTickCount64() + kWaitMs;
        while (!TakeMessage()) {
            if (GetTickCount64() > deadline) {
                return false;
            }
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_POSTMESSAGE);
        }
        return true;
    }

private:
    HWND window_;
};

class Event {
public:
    Event() : event_(CreateEventW(nullptr, TRUE, FALSE, nullptr)) {}
    ~Event() { CloseHandle(event_); }
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;

    void Set() { SetEvent(event_); }
    bool Wait() { return WaitForSingleObject(event_, kWaitMs) == WAIT_OBJECT_0; }

private:
    HANDLE event_;
};

// Makes pictures of one color and writes down which it made, and on which thread. It can
// hold one back until the test lets it go.
class Studio {
public:
    // To call before anything is wanted.
    void Hold(std::wstring name) { held_ = std::move(name); }

    HelpPicturesAhead::Maker maker(std::uint32_t color = kFirstColor) {
        return [this, color](std::wstring_view name) {
            {
                const std::scoped_lock lock(lock_);
                made_.emplace_back(name);
                threads_.push_back(GetCurrentThreadId());
            }
            if (name == held_) {
                begun.Set();
                letGo.Wait();
            }
            return test::SolidPicture(2, 2, color);
        };
    }

    std::vector<std::wstring> made() {
        const std::scoped_lock lock(lock_);
        return made_;
    }
    // Whether every picture was made on one thread, which is not the one that asks.
    bool AllOnOneOtherThread() {
        const std::scoped_lock lock(lock_);
        return !threads_.empty() && threads_.front() != GetCurrentThreadId() &&
               std::ranges::all_of(threads_,
                                   [this](DWORD thread) { return thread == threads_.front(); });
    }

    Event begun;  // the picture that is held back
    Event letGo;

private:
    std::mutex lock_;
    std::vector<std::wstring> made_;
    std::vector<DWORD> threads_;
    std::wstring held_;
};

std::vector<std::wstring> Names(std::initializer_list<const wchar_t*> names) {
    return {names.begin(), names.end()};
}

std::wstring DesktopOfThisThread() {
    wchar_t name[128]{};
    GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, name, sizeof(name),
                              nullptr);
    return name;
}

}  // namespace

// A page that scrolls is drawn every ten milliseconds, and a picture that the program draws
// takes several times that. So the pictures that the page is near are made on another thread,
// in the order that the page names them, and the page takes them when it comes to them.
TEST(HelpPicturesAheadMakesWhatIsWantedOnItsOwnThreadAndGivesItOnce) {
    Told window;
    Studio studio;
    HelpPicturesAhead ahead(studio.maker(), window.get(), kMadeMessage);
    CHECK(!ahead.Has(L"one"));
    // Nothing is wanted, so nothing is made, and what is not made is for whoever asks.
    CHECK(!ahead.Take(L"one").has_value());
    CHECK(studio.made().empty());

    ahead.Want(Names({L"one", L"two", L"three"}));
    // The window is told of each.
    CHECK(window.WaitForMessage());
    CHECK(window.WaitForMessage());
    CHECK(window.WaitForMessage());
    CHECK(studio.made() == Names({L"one", L"two", L"three"}));
    CHECK(studio.AllOnOneOtherThread());
    CHECK(ahead.Has(L"one") && ahead.Has(L"two") && ahead.Has(L"three"));

    const std::optional<core::PixelBuffer> taken = ahead.Take(L"two");
    REQUIRE(taken.has_value());
    CHECK(taken->width == 2 && test::PixelAt(*taken, 1, 1) == kFirstColor);
    // It is given away, and not made a second time: whoever took it has it.
    CHECK(!ahead.Has(L"two"));
    CHECK(!ahead.Take(L"two").has_value());
    ahead.Want(Names({L"one", L"three"}));
    Sleep(50);
    CHECK(studio.made().size() == 3);
    CHECK(!window.TakeMessage());
}

// The page moves on while a picture is made. What it is near then comes next, and what it has
// left behind is neither made nor kept.
TEST(HelpPicturesAheadGoesOnWithWhatIsWantedNow) {
    Told window;
    Studio studio;
    studio.Hold(L"one");
    HelpPicturesAhead ahead(studio.maker(), window.get(), kMadeMessage);
    ahead.Want(Names({L"one", L"two", L"three"}));
    REQUIRE(studio.begun.Wait());
    ahead.Want(Names({L"four", L"three"}));
    studio.letGo.Set();
    CHECK(window.WaitForMessage());
    CHECK(window.WaitForMessage());
    CHECK(studio.made() == Names({L"one", L"four", L"three"}));
    CHECK(!ahead.Has(L"one"));
    CHECK(ahead.Has(L"four") && ahead.Has(L"three"));
    CHECK(!window.TakeMessage());

    // What was made and is wanted no longer is thrown away.
    ahead.Want(Names({L"three"}));
    CHECK(!ahead.Has(L"four") && ahead.Has(L"three"));
}

// The page comes to a picture that is being made: it waits for that one, which is sooner than
// making a second. A picture that has not been begun is left to the page, at once.
TEST(HelpPicturesAheadGivesThePictureThatIsBeingMadeAndLeavesTheOthersToWhoeverAsks) {
    Told window;
    Studio studio;
    studio.Hold(L"one");
    HelpPicturesAhead ahead(studio.maker(), window.get(), kMadeMessage);
    ahead.Want(Names({L"one", L"two"}));
    REQUIRE(studio.begun.Wait());

    // Not begun: nothing, without a wait for the one that is being made.
    CHECK(!ahead.Take(L"two").has_value());
    CHECK(!ahead.Has(L"one"));

    std::thread later([&studio] {
        Sleep(100);
        studio.letGo.Set();
    });
    const ULONGLONG asked = GetTickCount64();
    const std::optional<core::PixelBuffer> taken = ahead.Take(L"one");
    const ULONGLONG waited = GetTickCount64() - asked;
    later.join();
    CHECK(taken.has_value());
    CHECK(waited >= 50);
    // Made once, and the one that the page has made itself is not made here.
    Sleep(50);
    CHECK(studio.made() == Names({L"one"}));
}

// The program looks otherwise, or speaks another language: what was made shows it as it was.
TEST(HelpPicturesAheadForgetsItsPicturesAndMakesThemAgain) {
    Told window;
    Studio studio;
    studio.Hold(L"two");
    HelpPicturesAhead ahead(studio.maker(), window.get(), kMadeMessage);
    ahead.Want(Names({L"one"}));
    REQUIRE(window.WaitForMessage());
    ahead.Forget();
    CHECK(window.WaitForMessage());
    CHECK(studio.made() == Names({L"one", L"one"}));

    // Also the one that is being made: it is thrown away when it is done, and nobody waits
    // for it. The next is made by the maker of now.
    ahead.Want(Names({L"one", L"two"}));
    REQUIRE(studio.begun.Wait());
    ahead.Forget(studio.maker(kSecondColor));
    CHECK(!ahead.Take(L"three").has_value());
    studio.letGo.Set();
    CHECK(window.WaitForMessage());
    CHECK(window.WaitForMessage());
    CHECK(!window.TakeMessage());
    CHECK(studio.made() == Names({L"one", L"one", L"two", L"one", L"two"}));
    for (const wchar_t* name : {L"one", L"two"}) {
        const std::optional<core::PixelBuffer> taken = ahead.Take(name);
        REQUIRE(taken.has_value());
        CHECK_FOR(test::PixelAt(*taken, 0, 0) == kSecondColor, name);
    }
}

TEST(HelpPicturesAheadDoesNotWaitForAPictureThatIsForgotten) {
    Told window;
    Studio studio;
    studio.Hold(L"one");
    {
        HelpPicturesAhead ahead(studio.maker(), window.get(), kMadeMessage);
        ahead.Want(Names({L"one"}));
        REQUIRE(studio.begun.Wait());
        ahead.Forget();
        // It would never come: the picture is held back.
        CHECK(!ahead.Take(L"one").has_value());
        studio.letGo.Set();
    }
    CHECK(!window.TakeMessage());
}

TEST(HelpPicturesAheadWaitsForItsLastPictureWhenItGoes) {
    Told window;
    std::atomic<bool> ended = false;
    Event begun;
    {
        HelpPicturesAhead ahead(
            [&](std::wstring_view) {
                begun.Set();
                Sleep(50);
                ended = true;
                return core::PixelBuffer{};
            },
            window.get(), kMadeMessage);
        ahead.Want(Names({L"one", L"two"}));
        REQUIRE(begun.Wait());
    }
    CHECK(ended);
}

// A picture is decoded with WIC, which needs COM on its thread, and the windows that the
// program draws its pictures from belong on the desktop of the page: a thread begins on the
// desktop of the program, and the thread of a test is on another.
TEST(HelpPicturesAheadMakesItsPicturesWithComOnTheDesktopOfItsOwner) {
    std::wstring desktop;
    std::wstring ofMaker;
    bool decodes = false;
    const bool ran = test::OnHiddenDesktop([&] {
        Told window;
        desktop = DesktopOfThisThread();
        HelpPicturesAhead ahead(
            [&](std::wstring_view) {
                ofMaker = DesktopOfThisThread();
                decodes = render::ImageCodec().ok();
                return core::PixelBuffer{};
            },
            window.get(), kMadeMessage);
        ahead.Want(Names({L"one"}));
        CHECK(window.WaitForMessage());
    });
    CHECK(ran);
    CHECK(decodes);
    CHECK(!desktop.empty() && ofMaker == desktop);
}
