// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <mutex>
#include <thread>
#include <vector>

#include "core/help_contents.hpp"
#include "help_checks.hpp"
#include "hidden_program.hpp"
#include "import_table.hpp"
#include "test_framework.hpp"
#include "ui/help_host.hpp"

using namespace polarpins;
using test::ChosenHelpTopic;
using test::PlaceOfHelpTopic;
using test::RunsOnHiddenDesktop;

namespace {

constexpr UINT kHelpClosed = WM_APP + 77;
constexpr DWORD kWaitMs = 20000;
// A window that the code is about to make is made at once, so the wait for one that must not
// come can be short.
constexpr DWORD kNoWindowMs = 500;

using CreateFunction = HWND(WINAPI*)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND,
                                     HMENU, HINSTANCE, LPVOID);
using TakeFunction = BOOL(WINAPI*)(MSG*, HWND, UINT, UINT);

std::mutex g_mutex;
std::vector<HWND> g_frames;  // guarded by the mutex
bool g_holding = false;      // guarded by the mutex
CreateFunction g_create = nullptr;
TakeFunction g_take = nullptr;
DWORD g_testThread = 0;
std::atomic<DWORD> g_frameThread{0};  // the one that made the latest frame
HANDLE g_made = nullptr;              // set when another thread has made a frame
HANDLE g_goOn = nullptr;              // set to let that thread go on
HANDLE g_taking = nullptr;            // set while that thread takes its messages

HWND WINAPI MakeAndHold(DWORD exStyle, LPCWSTR className, LPCWSTR title, DWORD style, int x, int y,
                        int width, int height, HWND parent, HMENU menu, HINSTANCE instance,
                        LPVOID parameter) {
    const HWND window = g_create(exStyle, className, title, style, x, y, width, height, parent,
                                 menu, instance, parameter);
    const DWORD error = GetLastError();
    // A frame: a window of its own, not a part of another one, and no tooltip or list.
    if (window && !parent && !(style & (WS_CHILD | WS_POPUP)) &&
        GetCurrentThreadId() != g_testThread) {
        bool holding = false;
        bool opens = false;
        {
            const std::lock_guard lock(g_mutex);
            // While the help has its window, its thread makes more frames, which never open:
            // it draws the pictures of its page from them (ui/help_scenes.hpp). They are none
            // of the business of these tests.
            opens = std::ranges::none_of(g_frames, [](HWND frame) {
                return IsWindow(frame) &&
                       GetWindowThreadProcessId(frame, nullptr) == GetCurrentThreadId();
            });
            if (opens) {
                g_frames.push_back(window);
                holding = g_holding;
            }
        }
        if (opens) {
            g_frameThread = GetCurrentThreadId();
            ResetEvent(g_taking);
            SetEvent(g_made);
        }
        if (holding) {
            WaitForSingleObject(g_goOn, kWaitMs);
        }
    }
    SetLastError(error);
    return window;
}

BOOL WINAPI TakeAndTell(MSG* message, HWND window, UINT first, UINT last) {
    if (GetCurrentThreadId() == g_frameThread) {
        SetEvent(g_taking);
    }
    return g_take(message, window, first, last);
}

// While one of these lives, a thread other than that of the test stops as soon as it has made
// a frame, until the test lets it go on. The window is there at that moment, and the code that
// asked for it has not come back yet: what the program may do at any time while a window
// opens, the test does just then. It puts functions of its own into the import table of the
// test program, as DiskCalls does, so a test has one of these at a time.
class OpeningFrames {
public:
    OpeningFrames() {
        g_testThread = GetCurrentThreadId();
        if (!g_made) {
            // They are never closed: a thread may still wait for one when the test ends.
            g_made = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            g_goOn = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            g_taking = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        }
        REQUIRE(g_made && g_goOn && g_taking);
        ResetEvent(g_made);
        ResetEvent(g_goOn);
        ResetEvent(g_taking);
        g_frameThread = 0;
        {
            const std::lock_guard lock(g_mutex);
            g_frames.clear();
            g_holding = true;
        }
        const HMODULE user = GetModuleHandleW(L"user32.dll");
        g_create = reinterpret_cast<CreateFunction>(GetProcAddress(user, "CreateWindowExW"));
        g_take = reinterpret_cast<TakeFunction>(GetProcAddress(user, "GetMessageW"));
        const bool placed =
            g_create && g_take &&
            test::ExchangeImport("CreateWindowExW", reinterpret_cast<void*>(&MakeAndHold)) &&
            test::ExchangeImport("GetMessageW", reinterpret_cast<void*>(&TakeAndTell));
        if (!placed) {
            PutBack();
        }
        REQUIRE(placed);
    }

    ~OpeningFrames() {
        PutBack();
        {
            const std::lock_guard lock(g_mutex);
            g_holding = false;
        }
        SetEvent(g_goOn);  // whoever is held
    }
    OpeningFrames(const OpeningFrames&) = delete;
    OpeningFrames& operator=(const OpeningFrames&) = delete;

    // The frame that another thread has made since the last call, with that thread held
    // there. Nothing if none has come in the time.
    HWND WaitForOne(DWORD milliseconds = kWaitMs) const {
        if (WaitForSingleObject(g_made, milliseconds) != WAIT_OBJECT_0) {
            return nullptr;
        }
        const std::lock_guard lock(g_mutex);
        return g_frames.back();
    }

    void LetGoOn() const { SetEvent(g_goOn); }

    // Whether the thread of the latest frame has begun to take its messages: the window has
    // opened then, and the code that asked for it knows it.
    bool WaitUntilItTakesMessages() const {
        return WaitForSingleObject(g_taking, kWaitMs) == WAIT_OBJECT_0;
    }

    size_t count() const {
        const std::lock_guard lock(g_mutex);
        return g_frames.size();
    }

private:
    static void PutBack() {
        if (g_create) {
            test::ExchangeImport("CreateWindowExW", reinterpret_cast<void*>(g_create));
        }
        if (g_take) {
            test::ExchangeImport("GetMessageW", reinterpret_cast<void*>(g_take));
        }
    }
};

template <class Condition>
bool WaitUntil(Condition condition, DWORD milliseconds = kWaitMs) {
    const ULONGLONG deadline = GetTickCount64() + milliseconds;
    while (!condition()) {
        if (GetTickCount64() > deadline) {
            return false;
        }
        Sleep(5);
    }
    return true;
}

// A window of the test in place of the program's main one, which the host tells when the
// help has closed.
struct ToldWindow {
    ToldWindow() { CHECK(hwnd != nullptr); }
    ~ToldWindow() { DestroyWindow(hwnd); }
    ToldWindow(const ToldWindow&) = delete;
    ToldWindow& operator=(const ToldWindow&) = delete;

    HWND hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                GetModuleHandleW(nullptr), nullptr);
};

// The help as the program has it.
struct HostedHelp {
    // Whether the host has said that the help has closed, once for each time.
    bool IsTold() const {
        MSG message{};
        return WaitUntil([&] {
            return PeekMessageW(&message, told.hwnd, kHelpClosed, kHelpClosed, PM_REMOVE) != FALSE;
        });
    }

    bool Shows(HWND window, const wchar_t* topic) const {
        const LPARAM place = PlaceOfHelpTopic(topic);
        return WaitUntil([&] { return ChosenHelpTopic(window) == place; });
    }

    ToldWindow told;
    ui::HelpHost help{told.hwnd, kHelpClosed};
    // The last member, so the first to go: it lets a thread that it holds go on before the
    // host, as it goes, waits for that thread.
    OpeningFrames frames;
};

}  // namespace

// Asked for twice, the help opens once. What was asked for while the window was opening used
// to wait until that window had closed, and opened the help again then.
TEST(HelpAskedForAgainWhileItOpensComesOnceWithTheLatestTopic) {
    if (!RunsOnHiddenDesktop("HelpAskedForAgainWhileItOpensComesOnceWithTheLatestTopic")) {
        return;
    }
    HostedHelp hosted;
    hosted.help.Show(core::kHelpCropBoard, {});
    const HWND window = hosted.frames.WaitForOne();
    REQUIRE(window != nullptr);
    // The window is there, and the host has not heard of it yet.
    hosted.help.Show(core::kHelpPhotoManager, {});
    hosted.frames.LetGoOn();
    CHECK(hosted.Shows(window, core::kHelpPhotoManager));

    PostMessageW(window, WM_CLOSE, 0, 0);
    CHECK(hosted.IsTold());
    CHECK(hosted.frames.WaitForOne(kNoWindowMs) == nullptr);
    CHECK_EQ(hosted.frames.count(), size_t{1});
}

TEST(OpenHelpGoesToTheTopicAskedForAndOpensAgainOnceItHasClosed) {
    if (!RunsOnHiddenDesktop("OpenHelpGoesToTheTopicAskedForAndOpensAgainOnceItHasClosed")) {
        return;
    }
    HostedHelp hosted;
    hosted.help.Show(core::kHelpCropBoard, {});
    const HWND window = hosted.frames.WaitForOne();
    REQUIRE(window != nullptr);
    hosted.frames.LetGoOn();
    CHECK(hosted.frames.WaitUntilItTakesMessages());
    CHECK(hosted.Shows(window, core::kHelpCropBoard));
    CHECK(!hosted.help.TakeGeometry());  // none has closed
    // The window has its page, in a pane of the program's own.
    CHECK(FindWindowExW(window, nullptr, L"PolarPins.HelpPane", nullptr) != nullptr);

    hosted.help.Show(core::kHelpAbout, {});
    CHECK(hosted.Shows(window, core::kHelpAbout));
    CHECK_EQ(hosted.frames.count(), size_t{1});

    PostMessageW(window, WM_CLOSE, 0, 0);
    CHECK(hosted.IsTold());
    CHECK(WaitUntil([&] { return !IsWindow(window); }));
    // The program takes the size of the window that closed, once.
    CHECK(hosted.help.TakeGeometry().has_value());
    CHECK(!hosted.help.TakeGeometry());

    hosted.help.Show(core::kHelpHome, {});
    const HWND again = hosted.frames.WaitForOne();
    REQUIRE(again != nullptr);
    hosted.frames.LetGoOn();
    CHECK(hosted.frames.WaitUntilItTakesMessages());
    CHECK(hosted.Shows(again, core::kHelpHome));
    CHECK_EQ(hosted.frames.count(), size_t{2});

    // The program closes: so does the help, and it does not open any more.
    hosted.help.Shutdown();
    CHECK(WaitUntil([&] { return !IsWindow(again); }));
    CHECK(hosted.IsTold());
    hosted.help.Show(core::kHelpHome, {});
    CHECK(hosted.frames.WaitForOne(kNoWindowMs) == nullptr);
}

TEST(HelpThatIsOpeningWhenTheProgramClosesIsClosed) {
    if (!RunsOnHiddenDesktop("HelpThatIsOpeningWhenTheProgramClosesIsClosed")) {
        return;
    }
    HostedHelp hosted;
    hosted.help.Show(core::kHelpHome, {});
    const HWND window = hosted.frames.WaitForOne();
    REQUIRE(window != nullptr);
    // The host waits a moment for the thread of the window, which is held here, and may give
    // up before the window has closed.
    std::thread later([&] {
        Sleep(200);
        hosted.frames.LetGoOn();
    });
    hosted.help.Shutdown();
    later.join();
    CHECK(WaitUntil([&] { return !IsWindow(window); }));
    CHECK(hosted.IsTold());
}
