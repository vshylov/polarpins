// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <dwmapi.h>

#include <algorithm>
#include <filesystem>
#include <format>
#include <functional>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "disk_calls.hpp"
#include "failing_program.hpp"
#include "frame_drawing.hpp"
#include "refused_memory.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/failure.hpp"
#include "win/file_io.hpp"
#include "win/handles.hpp"
#include "win/logger.hpp"
#include "win/window.hpp"

using namespace polarpins;

namespace {

constexpr wchar_t kClassName[] = L"PolarPinsTestWindow";
constexpr UINT kPing = WM_APP + 1;
constexpr COLORREF kGround = RGB(10, 60, 20);

// Records the messages that reach the object.
class TestWindow : public win::Window {
public:
    bool Create(HWND parent, DWORD style = 0) {
        return RegisterWindowClass(kClassName, 0, nullptr) &&
               CreateNative(kClassName, WS_EX_TOOLWINDOW, style, parent);
    }
    static bool RegisterAgain() { return RegisterWindowClass(kClassName, 0, nullptr); }
    using Window::ShowFramed;

    bool SawMessage(UINT message) const { return std::ranges::find(seen_, message) != seen_.end(); }

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override {
        seen_.push_back(message);
        if (message == kPing) {
            return static_cast<LRESULT>(wParam * 2);
        }
        return Window::OnMessage(message, wParam, lParam);
    }

private:
    std::vector<UINT> seen_;
};

constexpr UINT kThrow = WM_APP + 2;
constexpr UINT kThrowANumber = WM_APP + 3;

// Throws when it is told to.
class ThrowingWindow : public win::Window {
public:
    bool Create() {
        return RegisterWindowClass(kThrowingClassName, 0, nullptr) &&
               CreateNative(kThrowingClassName, WS_EX_TOOLWINDOW, 0, HWND_MESSAGE);
    }

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override {
        if (message == kThrow) {
            throw std::runtime_error("made up");
        }
        if (message == kThrowANumber) {
            throw 42;
        }
        if (message == kPing) {
            return static_cast<LRESULT>(wParam * 2);
        }
        return Window::OnMessage(message, wParam, lParam);
    }

private:
    static constexpr wchar_t kThrowingClassName[] = L"PolarPinsTestThrowingWindow";
};

constexpr UINT kNews = WM_APP + 4;

// Counts how often it is asked to paint. It answers as a window does that draws nothing, or it
// leaves itself to be painted again. With a task, it does that whenever news come, and then
// posts itself the next: as the main window does while the loader has results for it.
class PaintedWindow : public win::Window {
public:
    bool Create(HWND parent, DWORD style) {
        return RegisterWindowClass(kPaintedClassName, 0, nullptr) &&
               CreateNative(kPaintedClassName, WS_EX_TOOLWINDOW, style, parent);
    }

    int paints() const { return paints_; }
    void LeaveItselfUnpainted() { validates_ = false; }
    // False from the task ends the news.
    void OnNews(std::function<bool()> task) { task_ = std::move(task); }

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override {
        if (message == WM_PAINT) {
            ++paints_;
            if (!validates_) {
                return 0;
            }
        }
        if (message == kNews) {
            if (task_ && task_()) {
                PostMessageW(hwnd(), kNews, 0, 0);
            }
            return 0;
        }
        return Window::OnMessage(message, wParam, lParam);
    }

private:
    static constexpr wchar_t kPaintedClassName[] = L"PolarPinsTestPaintedWindow";
    int paints_ = 0;
    bool validates_ = true;
    std::function<bool()> task_;
};

// How much longer the slow disk of the failing program takes each time. Its two lines must be
// through well before the program gives up waiting for them, which is after two seconds.
constexpr unsigned kSlowDiskMs = 200;

// Starts the program of the tests as the one that ends, and gives what it ended with.
std::optional<DWORD> RunToItsEnd(const wchar_t* option, const std::filesystem::path& log) {
    std::wstring command =
        std::format(L"\"{}\" {} \"{}\"", win::ExecutablePath().wstring(), option, log.wstring());
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                        nullptr, &startup, &process)) {
        return std::nullopt;
    }
    std::optional<DWORD> code;
    if (WaitForSingleObject(process.hProcess, 30000) == WAIT_OBJECT_0) {
        DWORD ended = 0;
        if (GetExitCodeProcess(process.hProcess, &ended)) {
            code = ended;
        }
    } else {
        TerminateProcess(process.hProcess, 99);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return code;
}

}  // namespace

// The program of the tests as the one that ends: see integration_main.cpp.
int polarpins::test::FailInAWindow(const std::filesystem::path& logFile, DiskOfTheLog disk) {
    test::HeldWrites writes(logFile);
    if (disk == DiskOfTheLog::NeverAnswers) {
        writes.Hold();
    } else {
        writes.Delay(kSlowDiskMs);
    }
    win::Logger log(logFile);
    log.Write("Started");
    const win::FailureLog failureLog(log);
    ThrowingWindow window;
    if (!window.Create()) {
        return 2;
    }
    SendMessageW(window.hwnd(), kThrow, 0, 0);
    log.Write("Went on");
    return 0;
}

// Windows passes no exception on from a window procedure to the one that sent the message, and
// the program would end without a word. The program now says what was thrown, and then ends.
// Tests have another reaction, so that they can go on.
TEST(ExceptionAtTheEndOfAWindowProcedureGoesToTheReaction) {
    std::vector<std::string> thrown;
    const win::FailureReaction before =
        win::SetFailureReaction([&thrown](const std::string& what) { thrown.push_back(what); });
    {
        ThrowingWindow window;
        CHECK(window.Create());
        CHECK(SendMessageW(window.hwnd(), kThrow, 0, 0) == 0);
        CHECK(SendMessageW(window.hwnd(), kThrowANumber, 0, 0) == 0);
        // The reaction of a test returns, and the window is as it was.
        CHECK(SendMessageW(window.hwnd(), kPing, 21, 0) == 42);
    }
    // The tests had a reaction of their own, and have it again.
    CHECK(before != nullptr);
    CHECK(win::SetFailureReaction(before) != nullptr);
    REQUIRE(thrown.size() == 2);
    CHECK(thrown[0].starts_with("made up (") &&
          thrown[0].find("runtime_error") != std::string::npos);
    CHECK_EQ(thrown[1], std::string("unknown"));
}

// A thread that an exception comes to the end of ended the program without a word. Every thread
// of the program now starts with win::StartThread.
TEST(ExceptionAtTheEndOfAThreadGoesToTheReaction) {
    std::vector<std::string> thrown;
    const win::FailureReaction before =
        win::SetFailureReaction([&thrown](const std::string& what) { thrown.push_back(what); });
    bool worked = false;
    win::StartThread([&worked] { worked = true; }).join();
    win::StartThread([] { throw std::runtime_error("made up"); }).join();
    win::SetFailureReaction(before);
    CHECK(worked);
    REQUIRE(thrown.size() == 1);
    CHECK(thrown[0].starts_with("made up ("));
}

// The log says what went wrong without the names of files, as the site promises. The text of an
// error of the file system has them.
TEST(WhatWasThrownIsDescribedWithoutTheNameOfAFile) {
    std::string described;
    try {
        throw std::filesystem::filesystem_error(
            "made up", std::filesystem::path(L"C:\\Users\\Somebody\\Summer.jpg"),
            std::make_error_code(std::errc::no_such_file_or_directory));
    } catch (...) {
        described = win::DescribeException();
    }
    CHECK(described.starts_with("error 2 (") &&
          described.find("filesystem_error") != std::string::npos);
    CHECK(described.find("Summer") == std::string::npos &&
          described.find("Somebody") == std::string::npos);

    try {
        throw std::bad_alloc();
    } catch (...) {
        described = win::DescribeException();
    }
    CHECK(described.starts_with("bad allocation (") &&
          described.find("bad_alloc") != std::string::npos);

    // Asked outside the handler of an exception, it has none to describe.
    CHECK_EQ(win::DescribeException(), std::string("none"));
}

// The text is made when memory has just been refused, and may be refused memory itself.
TEST(WhatWasThrownIsDescribedWithoutMemoryForTheText) {
    std::string described;
    try {
        throw std::runtime_error("made up");
    } catch (...) {
        const test::RefusedMemory memory(32, test::RefusedMemory::kEvery);
        described = win::DescribeException();
        CHECK(memory.refused() > 0);
    }
    CHECK_EQ(described, std::string("no memory"));
}

// The log writes on a thread of its own, and the program ends without waiting for its threads.
// So it waits for the line: the disk of this program is slow, and the line is there all the same.
TEST(ExceptionAtTheEndOfAWindowProcedureEndsTheProgramWithALineInItsLog) {
    const test::ScratchFolder folder;
    const std::filesystem::path log = folder / L"failure.log";
    const std::optional<DWORD> code = RunToItsEnd(test::kFailInAWindowOption, log);
    REQUIRE(code.has_value());
    CHECK_EQ(*code, DWORD{win::kFailureExitCode});

    const std::string written = test::ReadBytes(log);
    CHECK(written.find(" Started") != std::string::npos);
    CHECK(written.find(" Exception, the program ends: made up (") != std::string::npos);
    CHECK(written.find("Went on") == std::string::npos);
}

// The disk may be the reason why the program ends. The line is waited for, but not forever.
TEST(ExceptionEndsTheProgramThoughTheDiskOfItsLogNeverAnswers) {
    const test::ScratchFolder folder;
    const std::filesystem::path log = folder / L"failure.log";
    const std::optional<DWORD> code = RunToItsEnd(test::kFailWithoutADiskOption, log);
    REQUIRE(code.has_value());
    CHECK_EQ(*code, DWORD{win::kFailureExitCode});
    CHECK_EQ(test::ReadBytes(log), std::string());
}

TEST(WindowMessagesReachTheObject) {
    TestWindow window;
    CHECK(window.Create(HWND_MESSAGE));
    CHECK(window.hwnd() != nullptr);
    CHECK(window.SawMessage(WM_NCCREATE) && window.SawMessage(WM_CREATE));
    CHECK(SendMessageW(window.hwnd(), kPing, 21, 0) == 42);
    CHECK(TestWindow::RegisterAgain());
}

TEST(DestroyedWindowSendsNothingMore) {
    TestWindow window;
    CHECK(window.Create(HWND_MESSAGE));
    const HWND hwnd = window.hwnd();
    window.Destroy();
    CHECK(window.hwnd() == nullptr);
    CHECK(!IsWindow(hwnd));
    CHECK(!window.SawMessage(WM_DESTROY));
    window.Destroy();  // a second time is harmless
}

TEST(WindowNoticesItsDestruction) {
    TestWindow window;
    CHECK(window.Create(HWND_MESSAGE));
    DestroyWindow(window.hwnd());
    CHECK(window.SawMessage(WM_DESTROY) && window.SawMessage(WM_NCDESTROY));
    CHECK(window.hwnd() == nullptr);
}

TEST(WindowIsPlacedUnderAnother) {
    // Hidden windows have a place in the Z-order too, so nothing appears on the screen.
    TestWindow top;
    TestWindow bottom;
    CHECK(top.Create(nullptr, WS_POPUP));
    CHECK(bottom.Create(nullptr, WS_POPUP));
    CHECK(bottom.PlaceUnder(top.hwnd()));
    CHECK(GetWindow(bottom.hwnd(), GW_HWNDPREV) == top.hwnd());
    CHECK(bottom.PlaceUnder(top.hwnd()));  // already there
    CHECK(top.PlaceUnder(bottom.hwnd()));
    CHECK(GetWindow(top.hwnd(), GW_HWNDPREV) == bottom.hwnd());
}

TEST(WindowWithoutHandleCannotBePlaced) {
    TestWindow window;
    CHECK(!window.PlaceUnder(HWND_TOP));
}

TEST(WindowIsShownWithoutItsFrame) {
    const bool ran = test::OnHiddenDesktop([] {
        const test::FrameDrawing drawing;
        TestWindow window;
        CHECK(window.Create(nullptr, WS_OVERLAPPEDWINDOW));
        window.ShowFramed(SW_SHOWNORMAL, kGround);
        test::CheckShownWithoutFrame(drawing, window.hwnd());
    });
    CHECK(ran);
}

TEST(WindowIsShownWithItsFrameBeforeWindows11) {
    const bool ran = test::OnHiddenDesktop([] {
        const test::FrameDrawing drawing(test::FrameDrawing::Windows::HasNone);
        REQUIRE(drawing.placed());
        TestWindow window;
        CHECK(window.Create(nullptr, WS_OVERLAPPEDWINDOW));
        window.ShowFramed(SW_SHOWNORMAL, kGround);
        CHECK(IsWindowVisible(window.hwnd()));
        CHECK(drawing.Of(window.hwnd()).empty());
    });
    CHECK(ran);
}

// Windows posts a message when it stops drawing the frame of a window, and another one when it
// goes on. The first comes when the window has its frame again, and a window that believed it
// would paint the frame of Windows Vista.
TEST(WindowLeavesOutOldNewsAboutItsFrame) {
    const bool ran = test::OnHiddenDesktop([] {
        const test::FrameDrawing drawing;
        REQUIRE(drawing.placed());
        TestWindow window;
        CHECK(window.Create(nullptr, WS_OVERLAPPEDWINDOW));
        window.ShowFramed(SW_SHOWNORMAL, kGround);
        SendMessageW(window.hwnd(), WM_DWMNCRENDERINGCHANGED, FALSE, 0);
        CHECK(!window.SawMessage(WM_DWMNCRENDERINGCHANGED));
        // What is true is heard.
        SendMessageW(window.hwnd(), WM_DWMNCRENDERINGCHANGED, TRUE, 0);
        CHECK(window.SawMessage(WM_DWMNCRENDERINGCHANGED));

        TestWindow frameless;
        CHECK(frameless.Create(nullptr, WS_OVERLAPPEDWINDOW));
        constexpr DWMNCRENDERINGPOLICY kOff = DWMNCRP_DISABLED;
        DwmSetWindowAttribute(frameless.hwnd(), DWMWA_NCRENDERING_POLICY, &kOff, sizeof(kOff));
        SendMessageW(frameless.hwnd(), WM_DWMNCRENDERINGCHANGED, FALSE, 0);
        CHECK(frameless.SawMessage(WM_DWMNCRENDERINGCHANGED));
    });
    CHECK(ran);
}

TEST(WindowsOfTheThreadArePaintedWithoutWaitingForWindows) {
    const bool ran = test::OnHiddenDesktop([] {
        test::PaintPending();  // what the tests before this one have left
        PaintedWindow window;
        PaintedWindow child;
        PaintedWindow hidden;
        // As the windows of the program, it keeps its children out of its own painting. Windows
        // says that it then has them painted with it only when it is told to. Build 26300 had
        // them painted either way, so there this test cannot tell whether it was told.
        CHECK(window.Create(nullptr, WS_POPUP | WS_CLIPCHILDREN));
        CHECK(child.Create(window.hwnd(), WS_CHILD | WS_VISIBLE));
        CHECK(hidden.Create(nullptr, WS_POPUP));
        CHECK(!win::PaintWindowsOfThread());  // none is shown

        // Showing a window paints nothing: that is left to the messages.
        ShowWindow(window.hwnd(), SW_SHOWNOACTIVATE);
        CHECK(GetUpdateRect(window.hwnd(), nullptr, FALSE));
        CHECK_EQ(window.paints(), 0);
        CHECK(win::PaintWindowsOfThread());
        CHECK_EQ(window.paints(), 1);
        CHECK_EQ(child.paints(), 1);
        CHECK_EQ(hidden.paints(), 0);
        CHECK(!GetUpdateRect(window.hwnd(), nullptr, FALSE));
        CHECK(!GetUpdateRect(child.hwnd(), nullptr, FALSE));

        // Nothing waits then, and nothing is painted a second time.
        CHECK(!win::PaintWindowsOfThread());
        CHECK_EQ(window.paints(), 1);
        CHECK_EQ(child.paints(), 1);

        // Only what waits is painted.
        InvalidateRect(child.hwnd(), nullptr, FALSE);
        CHECK(win::PaintWindowsOfThread());
        CHECK_EQ(window.paints(), 1);
        CHECK_EQ(child.paints(), 2);
    });
    CHECK(ran);
}

// Taking the paint messages from the queue until none is left would never end with such a
// window. It is asked once each time, and the thread goes on.
TEST(WindowThatLeavesItselfUnpaintedIsAskedOnceEachTime) {
    const bool ran = test::OnHiddenDesktop([] {
        test::PaintPending();
        PaintedWindow window;
        window.LeaveItselfUnpainted();
        CHECK(window.Create(nullptr, WS_POPUP));
        ShowWindow(window.hwnd(), SW_SHOWNOACTIVATE);
        CHECK(win::PaintWindowsOfThread());
        CHECK_EQ(window.paints(), 1);
        CHECK(win::PaintWindowsOfThread());
        CHECK_EQ(window.paints(), 2);
    });
    CHECK(ran);
}

// What the function is for. Windows asks a window to paint only when no message waits for its
// thread, and a menu that is opened while one always does is shown and stays empty: the menu of
// the icon in the notification area was a plain light rectangle while the photos came.
TEST(MenuIsPaintedWhileMessagesKeepComing) {
    const bool ran = test::OnHiddenDesktop([] {
        test::PaintPending();
        PaintedWindow owner;
        CHECK(owner.Create(nullptr, WS_POPUP));
        const win::UniqueMenu menu(CreatePopupMenu());
        AppendMenuW(menu.get(), MF_STRING, 1, L"One");
        AppendMenuW(menu.get(), MF_STRING, 2, L"Two");

        int round = 0;
        HWND shown = nullptr;
        bool owedAtFirst = false;
        bool owedAfterMessages = false;
        bool painted = false;
        bool owedAfterPainting = true;
        owner.OnNews([&] {
            switch (round++) {
                case 0:
                    shown = FindWindowW(L"#32768", nullptr);
                    owedAtFirst = shown && GetUpdateRect(shown, nullptr, FALSE);
                    return true;
                case 1:
                case 2:
                    return true;
                case 3:
                    // Three messages later, each one handled while the next one waited.
                    owedAfterMessages = shown && GetUpdateRect(shown, nullptr, FALSE);
                    painted = win::PaintWindowsOfThread();
                    owedAfterPainting = shown && GetUpdateRect(shown, nullptr, FALSE);
                    return true;
                default:
                    EndMenu();
                    return false;
            }
        });
        PostMessageW(owner.hwnd(), kNews, 0, 0);
        SetForegroundWindow(owner.hwnd());
        TrackPopupMenu(menu.get(), TPM_RETURNCMD | TPM_NONOTIFY | TPM_NOANIMATION, 100, 100, 0,
                       owner.hwnd(), nullptr);

        CHECK(shown != nullptr);
        CHECK(owedAtFirst);
        CHECK(owedAfterMessages);
        CHECK(painted);
        CHECK(!owedAfterPainting);
    });
    CHECK(ran);
}
