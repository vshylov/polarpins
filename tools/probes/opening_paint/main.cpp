// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A probe, not a part of the program: does a window show white places while it opens, where
// its controls have not painted yet? It keeps the pictures of the screen that Windows puts
// together while a window opens, as Desktop Duplication hands them over, and counts in each the
// places that are lighter than they were before and than they are afterwards. It can slow the
// program down meanwhile, as a slow computer would. It sends a key and a click to the desktop that
// it runs on, and changes settings of the user. So it runs in Windows Sandbox, where
// tools\probe_in_sandbox.ps1 starts it, and does nothing anywhere else: see probe_session.hpp.
//
//     polarpins_probe_opening_paint FOLDER RESULTS LOG MODE [ROUNDS [SLOW [SCENE]]]
//
// FOLDER has PolarPins.exe as a portable copy, with a folder Data for its profile. RESULTS
// gets pictures of the screen, and LOG every line. MODE:
//
// program  windows of the program, each opened ROUNDS times (6 by default). SCENE is one of
//          manager, help, options, style, properties, crop and delete, or none for all seven
//          in that order. SLOW is 0 for the program at its own speed, a number above it for
//          the milliseconds that the thread of its windows stands still after every
//          millisecond that it runs (6 by default), and a number below it for the whole
//          program on one processor beside so many threads that never rest. The help has a
//          thread of its own, which only the second slows down. The log says at its end how
//          long the thread of the windows really stood still and ran.
// own      a window of the probe with five controls that take 30 ms each to paint, shown in
//          nine ways, each ROUNDS times (2 by default): what the screen has when. SLOW and
//          SCENE say nothing here.
//
// A light box is a place of 16 by 8 pixels that is lighter all over than in the first picture
// and than in the last, inside the window. A picture with more than 8 of them is a bright
// one: a button and a photo that move with the window give up to 21 of them in a window that
// has no white. The palette of the session has to be the dark one, as the tool has it for
// this probe: in a light window, white places are no lighter than what comes after them. For
// the first four openings of each window, the picture with the most light boxes and the last
// picture are kept.
//
// The animations of Windows are on, so a window of the program comes in a dozen pictures or
// more. An opening with fewer than ten, or one during which the access to the screen was lost,
// was not recorded: its line says so, and the line of its window counts it apart, with how
// many of those had bright pictures all the same, and how often no window came. Each line of
// an opening also has the pictures that Windows had put together and the probe did not see
// alone, and the log ends with how many pictures there were, and how far apart. The window of
// the probe is not weighed so: its lines have the moment of each picture in which a color
// changed.
//
// It ends with 0 if it could do its work, with 2 for a command line that it cannot read or a
// LOG that it cannot write, 4 if the program did not start, 5 if the five photos of a new
// profile did not come, 6 if no picture of the screen came, the pictures were not what the
// screen showed, were not those of Desktop Duplication or did not come every 15 ms, or no
// opening of a window was recorded, 7 if the Photo Manager or a window that was asked for
// never came, 8 if the program could not be slowed down, and 9 outside that session.

#include <windows.h>

#include <commctrl.h>
#include <dwmapi.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cwchar>
#include <filesystem>
#include <format>
#include <string>
#include <thread>
#include <vector>

#include "app/main_window_messages.hpp"
#include "opening.hpp"
#include "probe_session.hpp"
#include "ui/commands.hpp"

namespace {

using opening::Frame;
using opening::Log;
using opening::Now;

constexpr UINT kDeferredCommand = polarpins::app::kDeferredCommandMessage;

std::filesystem::path g_out;
opening::Recorder g_recorder;

double Luma(uint32_t p) {
    return 0.299 * ((p >> 16) & 255) + 0.587 * ((p >> 8) & 255) + 0.114 * (p & 255);
}

void Pump(double milliseconds) {
    const double until = Now() + milliseconds;
    while (Now() < until) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 2, QS_ALLINPUT);
    }
}

// ---------------------------------------------------------------------------------------------
// Windows of its own: when does the screen show what?

constexpr COLORREF kParent = RGB(20, 40, 20);
constexpr COLORREF kChild = RGB(20, 20, 90);
int g_way = 0;
double g_from = 0;
bool g_first = true;
std::string g_story;

void Say(const char* what) {
    g_story += std::format("      {:+7.1f} ms {}\n", Now() - g_from, what);
}

void Fill(HDC dc, const RECT& r, COLORREF c) {
    const HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

RECT ChildPlace(int i) {
    return {40, 40 + i * 80, 560, 90 + i * 80};
}

// The whole window with its children, over the children.
void DrawAll(HWND window) {
    const HDC dc = GetDCEx(window, nullptr, DCX_CACHE);
    RECT client;
    GetClientRect(window, &client);
    Fill(dc, client, kParent);
    for (int i = 0; i < 5; ++i) {
        Fill(dc, ChildPlace(i), kChild);
    }
    ReleaseDC(window, dc);
    GdiFlush();
}

LRESULT CALLBACK ChildProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_ERASEBKGND) {
        return 1;
    }
    if (message == WM_PAINT) {
        Sleep(30);
        PAINTSTRUCT paint;
        const HDC dc = BeginPaint(window, &paint);
        RECT client;
        GetClientRect(window, &client);
        Fill(dc, client, kChild);
        EndPaint(window, &paint);
        Say("child painted");
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT CALLBACK ParentProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_NCPAINT:
            if (g_from > 0 && g_first) {
                g_first = false;
                Say("WM_NCPAINT");
                if (g_way & 1) {
                    Sleep(70);
                    Say("WM_NCPAINT waited");
                }
            }
            break;
        case WM_ERASEBKGND:
            if (g_from > 0) {
                Say("WM_ERASEBKGND");
                if (g_way & 2) {
                    DrawAll(window);
                    Say("all drawn in WM_ERASEBKGND");
                }
            }
            return 1;
        case WM_WINDOWPOSCHANGED:
            if (g_from > 0) {
                Say("WM_WINDOWPOSCHANGED");
            }
            break;
        case WM_SIZE:
            if (g_from > 0) {
                Say(wParam == SIZE_MAXIMIZED ? "WM_SIZE maximized" : "WM_SIZE");
            }
            break;
        case WM_SHOWWINDOW:
            if (g_from > 0) {
                Say("WM_SHOWWINDOW");
            }
            break;
        case WM_ACTIVATE:
            if (g_from > 0) {
                Say("WM_ACTIVATE");
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT paint;
            const HDC dc = BeginPaint(window, &paint);
            RECT client;
            GetClientRect(window, &client);
            Fill(dc, client, kParent);
            EndPaint(window, &paint);
            Say("parent painted");
            return 0;
        }
        default:
            break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

// As win::Window::ShowFramed of the program shows a window.
void Show(HWND window, int command) {
    DWMNCRENDERINGPOLICY policy = DWMNCRP_DISABLED;
    DwmSetWindowAttribute(window, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
    ShowWindow(window, command);
    policy = DWMNCRP_USEWINDOWSTYLE;
    DwmSetWindowAttribute(window, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
}

std::string Hex(uint32_t p) {
    return std::format("{:06x}", p & 0xFFFFFF);
}

void Own(int rounds) {
    WNDCLASSEXW c{sizeof(c)};
    c.lpfnWndProc = ParentProc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    c.hbrBackground = reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_BTNFACE + 1));
    c.lpszClassName = L"PaintProbe";
    RegisterClassExW(&c);
    c.lpfnWndProc = ChildProc;
    c.hbrBackground = nullptr;
    c.lpszClassName = L"PaintProbeChild";
    RegisterClassExW(&c);
    // bit 0: waits in WM_NCPAINT; bit 1: draws all in WM_ERASEBKGND; bit 2: draws all after
    // ShowWindow; bit 3: maximized
    for (const int way : {0, 1, 2, 3, 4, 5, 6, 8, 10}) {
        for (int round = 0; round < rounds; ++round) {
            Pump(600);
            g_way = way;
            g_from = 0;
            g_story.clear();
            const HWND window = CreateWindowExW(
                WS_EX_APPWINDOW, L"PaintProbe", L"Probe", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                500, 250, 620, 500, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
            for (int i = 0; i < 5; ++i) {
                const RECT r = ChildPlace(i);
                CreateWindowExW(0, L"PaintProbeChild", L"", WS_CHILD | WS_VISIBLE, r.left, r.top,
                                r.right - r.left, r.bottom - r.top, window, nullptr,
                                GetModuleHandleW(nullptr), nullptr);
            }
            Pump(50);
            g_recorder.Start();
            g_first = true;
            g_from = Now();
            const double from = g_from;
            Show(window, (way & 8) ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL);
            Say("ShowWindow returned");
            if (way & 4) {
                DrawAll(window);
                Say("all drawn after ShowWindow");
            }
            SetForegroundWindow(window);
            Pump(600);
            const std::vector<Frame> frames = g_recorder.Stop();
            POINT origin{};
            ClientToScreen(window, &origin);
            std::string lines = std::format("way {} round {}\n", way, round) + g_story;
            std::string last;
            for (const Frame& frame : frames) {
                // Nothing for a place that a small screen does not have.
                const auto at = [&](int x, int y) -> uint32_t {
                    x += origin.x;
                    y += origin.y;
                    if (x < 0 || y < 0 || x >= g_recorder.width() || y >= g_recorder.height()) {
                        return 0;
                    }
                    return frame
                        .data()[static_cast<size_t>(y) * static_cast<size_t>(g_recorder.width()) +
                                static_cast<size_t>(x)];
                };
                std::string line = Hex(at(20, 250)) + " |";
                for (int i = 0; i < 5; ++i) {
                    line += " " + Hex(at(300, 65 + i * 80));
                }
                if (line != last) {
                    lines += std::format(
                        "    frame {:+7.1f} ms{}: {}\n", frame.at - from,
                        frame.missed > 0 ? std::format(" (missed {})", frame.missed) : "", line);
                    last = line;
                }
            }
            opening::LogLines(lines);
            DestroyWindow(window);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// The program: how much of a window that opens is lighter than it was before and than it will
// be?

struct Scene {
    const char* name;
    WORD command;
    bool fromManager;
};
constexpr Scene kScenes[] = {
    {"manager", polarpins::ui::CommandId(polarpins::ui::Command::PhotoManager), false},
    {"help", polarpins::ui::CommandId(polarpins::ui::Command::Help), false},
    {"options", polarpins::ui::CommandId(polarpins::ui::Command::Options), false},
    {"style", polarpins::ui::CommandId(polarpins::ui::Command::DefaultStyle), false},
    {"properties", polarpins::ui::CommandId(polarpins::ui::Command::Properties), true},
    {"crop", polarpins::ui::CommandId(polarpins::ui::Command::Crop), true},
    {"delete", polarpins::ui::CommandId(polarpins::ui::Command::Delete), true},
};

std::vector<HWND> WindowsOfProgram() {
    std::vector<HWND> all;
    for (const wchar_t* className :
         {L"PolarPins.Sdi", L"PolarPins.Dialog", L"PolarPins.Progress"}) {
        HWND window = nullptr;
        while ((window = FindWindowExW(nullptr, window, className, nullptr)) != nullptr) {
            if (IsWindowVisible(window)) {
                all.push_back(window);
            }
        }
    }
    return all;
}

void SaveFrame(const Frame& frame, const std::string& name) {
    opening::SavePng(frame, g_recorder.width(), g_recorder.height(), g_out / (name + ".png"));
}

double g_shownAt = 0;
HWND g_shown = nullptr;

void CALLBACK OnShowEvent(HWINEVENTHOOK, DWORD, HWND window, LONG object, LONG child, DWORD,
                          DWORD) {
    if (object != OBJID_WINDOW || child != 0 || GetAncestor(window, GA_ROOT) != window || g_shown) {
        return;
    }
    wchar_t name[64]{};
    GetClassNameW(window, name, 64);
    if (wcscmp(name, L"PolarPins.Sdi") == 0 || wcscmp(name, L"PolarPins.Dialog") == 0) {
        g_shown = window;
        g_shownAt = Now();
    }
}

std::atomic<bool> g_slowing = false;
std::thread g_slower;

// Waits so many milliseconds, with a timer that does not wait for the clock of Windows. Sleep
// does: that clock ticked only every 16 ms for this probe in 2027-01, whatever timeBeginPeriod
// had asked for, and the thread then stood still and ran for 16 ms at a time.
void Wait(HANDLE timer, int milliseconds) {
    LARGE_INTEGER due;
    due.QuadPart = -10000LL * milliseconds;
    if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
        WaitForSingleObject(timer, INFINITE);
    } else {
        Sleep(static_cast<DWORD>(milliseconds));
    }
}

void CloseAllBut(HWND but) {
    for (int i = 0; i < 100; ++i) {
        bool open = false;
        for (const HWND window : WindowsOfProgram()) {
            if (window != but) {
                open = true;
                if (i % 20 == 0) {
                    PostMessageW(window, WM_CLOSE, 0, 0);
                }
            }
        }
        if (!open) {
            return;
        }
        Pump(50);
    }
}

void OfProgram(int rounds, int slow, const std::string& only) {
    const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
    if (!main) {
        Log("the program has no main window");
        opening::Fail(opening::kNoProgram);
        return;
    }
    SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr, OnShowEvent, 0, 0,
                    WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    if (slow < 0) {
        // One processor for the whole program, with threads beside it that never rest.
        DWORD process = 0;
        GetWindowThreadProcessId(main, &process);
        const HANDLE handle = OpenProcess(PROCESS_SET_INFORMATION, FALSE, process);
        const bool pinned = handle && SetProcessAffinityMask(handle, 2);
        Log(std::format("pinned {}", pinned));
        if (handle) {
            CloseHandle(handle);
        }
        if (!pinned) {
            opening::Fail(opening::kNotSlowed);
        }
        for (int i = 0; i < -slow; ++i) {
            std::thread([] {
                SetThreadAffinityMask(GetCurrentThread(), 2);
                volatile unsigned n = 0;
                for (;;) {
                    n = n + 1;
                }
            }).detach();
        }
    }
    if (slow > 0) {
        // The thread of the windows runs one millisecond, and then stands still for so many.
        const DWORD id = GetWindowThreadProcessId(main, nullptr);
        g_slowing = true;
        g_slower = std::thread([id, slow] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
            const HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME, FALSE, id);
            const HANDLE timer = CreateWaitableTimerExW(
                nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
            int stops = 0;
            int refused = 0;
            double still = 0;
            const double begun = Now();
            while (thread && g_slowing) {
                const double from = Now();
                refused += SuspendThread(thread) == static_cast<DWORD>(-1);
                Wait(timer, slow);
                ResumeThread(thread);
                still += Now() - from;
                ++stops;
                Wait(timer, 1);
            }
            if (thread) {
                CloseHandle(thread);
            }
            if (timer) {
                CloseHandle(timer);
            }
            // What the thread really got, which is what the numbers of the log are worth.
            if (stops > 0) {
                Log(
                    std::format("the thread of the windows stood still {} times, for {:.1f} ms "
                                "each, and ran for {:.1f} ms between",
                                stops, still / stops, (Now() - begun - still) / stops));
            }
            if (!thread || refused > 0) {
                Log(std::format("the thread of the windows could not be stopped: {} of {} times",
                                thread ? refused : 1, thread ? stops : 1));
                opening::Fail(opening::kNotSlowed);
            }
        });
    }
    CloseAllBut(nullptr);
    Pump(1000);
    HWND manager = nullptr;
    for (const Scene& scene : kScenes) {
        if (!only.empty() && only != scene.name) {
            continue;
        }
        if (scene.fromManager && !manager) {
            PostMessageW(main, kDeferredCommand, kScenes[0].command, 0);
            for (int i = 0; i < 100 && !manager; ++i) {
                Pump(100);
                manager = opening::FindVisible(L"PolarPins.Sdi", L"Photo Manager");
            }
            if (!manager) {
                Log("no Photo Manager");
                opening::Fail(opening::kNoWindow);
                return;
            }
            Pump(3000);
            const HWND list = FindWindowExW(manager, nullptr, WC_LISTVIEWW, nullptr);
            RECT rect{};
            GetWindowRect(list, &rect);
            SetForegroundWindow(manager);
            Pump(500);
            opening::Click(rect.left + 110, rect.top + 110);
            Pump(1200);
            const LRESULT selected = SendMessageW(list, LVM_GETSELECTEDCOUNT, 0, 0);
            Log(std::format("selected: {}", selected));
            if (selected == 0) {
                Log("no photo is selected in the Photo Manager, so no window can be asked for");
                opening::Fail(opening::kNoWindow);
                return;
            }
        }
        std::vector<int> worsts;
        int notRecorded = 0;
        int notRecordedBright = 0;  // white that was seen all the same is told
        int missing = 0;
        std::vector<int> brightFrames;
        std::vector<double> askedFor;
        double lastAll = 0;
        for (int round = 0; round < rounds; ++round) {
            // A console that another program opened meanwhile would lie over the window.
            opening::MinimizeConsoles();
            Pump(slow != 0 ? 1100 : 600);
            g_shown = nullptr;
            g_shownAt = 0;
            g_recorder.Start();
            const double asked = Now();
            if (scene.fromManager) {
                PostMessageW(manager, WM_COMMAND, scene.command, 0);
            } else {
                PostMessageW(main, kDeferredCommand, scene.command, 0);
            }
            const double until = Now() + 8000;
            while (!g_shown && Now() < until) {
                Pump(1);
            }
            if (!g_shown) {
                g_recorder.Stop();
                Log(std::format("  {} {}: no window", scene.name, round));
                ++missing;
                CloseAllBut(manager);
                continue;
            }
            Pump(slow > 0 ? 1500 : 900);
            RECT rect{};
            GetWindowRect(g_shown, &rect);
            const std::vector<Frame> frames = g_recorder.Stop();
            InflateRect(&rect, -14, -14);
            rect.left = std::max<LONG>(rect.left, 0);
            rect.top = std::max<LONG>(rect.top, 0);
            rect.right = std::min<LONG>(rect.right, g_recorder.width());
            rect.bottom = std::min<LONG>(rect.bottom, g_recorder.height());
            // The animations are on, so a window that was recorded has a dozen pictures or more.
            const opening::Pictures pictures =
                opening::Weigh(frames, true, g_recorder.interrupted());
            int worst = 0;
            int bright = 0;
            size_t index = 0;
            size_t worstIndex = 0;
            double lastBright = 0;
            std::string line;
            for (const Frame& frame : frames) {
                // Boxes of 16 by 8 pixels that are brighter all over than before and than later:
                // letters that move with the window are not.
                int count = 0;
                const auto isBright = [&](LONG x, LONG y) {
                    const size_t at =
                        static_cast<size_t>(y) * static_cast<size_t>(g_recorder.width()) +
                        static_cast<size_t>(x);
                    const double now = Luma(frame.data()[at]);
                    return now > Luma(frames.front().data()[at]) + 12 &&
                           now > Luma(frames.back().data()[at]) + 12;
                };
                for (LONG top = rect.top; top + 8 <= rect.bottom; top += 8) {
                    for (LONG left = rect.left; left + 16 <= rect.right; left += 16) {
                        bool all = true;
                        for (LONG y = top; all && y < top + 8; ++y) {
                            for (LONG x = left; all && x < left + 16; ++x) {
                                all = isBright(x, y);
                            }
                        }
                        count += all;
                    }
                }
                if (count > 0) {
                    line += std::format(" {:+.0f}:{}", frame.at - g_shownAt, count);
                }
                if (count > 8) {
                    ++bright;
                    lastBright = frame.at - g_shownAt;
                }
                if (count > worst) {
                    worst = count;
                    worstIndex = index;
                }
                ++index;
            }
            Log(std::format(
                "  {} {}: asked {:.0f} ms before, {} frames and {} not seen alone, "
                "worst {} boxes, {} bright frames{}{}",
                scene.name, round, g_shownAt - asked, frames.size(), pictures.missed, worst, bright,
                line, pictures.recorded ? "" : "  NOT RECORDED, and not counted"));
            if (pictures.recorded) {
                worsts.push_back(worst);
                askedFor.push_back(g_shownAt - asked);
                brightFrames.push_back(bright);
                lastAll = std::max(lastAll, lastBright);
            } else {
                ++notRecorded;
                notRecordedBright += bright > 0;
            }
            if (round < 4) {
                SaveFrame(frames[worstIndex], std::format("{}-{}-worst", scene.name, round));
                SaveFrame(frames.back(), std::format("{}-{}-final", scene.name, round));
            }
            CloseAllBut(manager);
        }
        if (worsts.empty()) {
            Log(std::format(
                "== {:11} {}: not recorded {}, {} of them with bright frames; no "
                "window {}",
                scene.name, notRecorded > 0 ? "no opening was recorded" : "no window came",
                notRecorded, notRecordedBright, missing));
            opening::Fail(notRecorded > 0 ? opening::kNoPictures : opening::kNoWindow);
            continue;
        }
        std::ranges::sort(worsts);
        std::ranges::sort(askedFor);
        int with = 0;
        int sum = 0;
        for (const int b : brightFrames) {
            with += b > 0;
            sum += b;
        }
        Log(std::format(
            "== {:11} openings with bright frames {} of {}, bright frames {}, worst "
            "boxes median {} max {}, last at {:.0f} ms, shown after {:.0f} ms; not "
            "recorded {}, {} of them with bright frames; no window {}",
            scene.name, with, worsts.size(), sum, worsts[worsts.size() / 2], worsts.back(), lastAll,
            askedFor[askedFor.size() / 2], notRecorded, notRecordedBright, missing));
    }
}

// A whole number of a command line. The word that is not there, or is empty, is the number by
// default. False for a word that is no number.
bool Number(int argc, wchar_t** argv, int at, int byDefault, int& number) {
    number = byDefault;
    if (argc <= at || !*argv[at]) {
        return true;
    }
    wchar_t* end = nullptr;
    const long read = wcstol(argv[at], &end, 10);
    number = static_cast<int>(read);
    return *end == 0 && read >= -64 && read <= 100000;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    // The key and the click go to whatever is on the screen: never to the desktop of a person.
    // Before anything else, so that no file is written there either.
    if (!probe::InProbeSession()) {
        return probe::kNotInProbeSession;
    }
    const std::wstring mode = argc > 4 ? argv[4] : L"";
    int rounds = 0;
    int slow = 0;
    std::string only;
    if (argc > 7) {
        for (const wchar_t* c = argv[7]; *c; ++c) {
            only += static_cast<char>(*c);
        }
    }
    const bool known = only.empty() || std::ranges::any_of(kScenes, [&](const Scene& scene) {
                           return only == scene.name;
                       });
    if ((mode != L"program" && mode != L"own") ||
        !Number(argc, argv, 5, mode == L"program" ? 6 : 2, rounds) || rounds < 1 ||
        !Number(argc, argv, 6, mode == L"program" ? 6 : 0, slow) || slow > 1000 || !known) {
        return opening::kBadCommandLine;
    }
    const std::filesystem::path folder = argv[1];
    g_out = argv[2];
    std::error_code error;
    std::filesystem::create_directories(g_out, error);
    opening::g_log.open(argv[3]);
    if (!opening::g_log.is_open()) {
        return opening::kBadCommandLine;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartup(&token, &startup, nullptr);
    opening::MinimizeConsoles();
    // The animations of Windows, with which a window comes in steps, and the shadows, which a
    // session of Remote Desktop can have turned off.
    ANIMATIONINFO animation{sizeof(animation), 1};
    SystemParametersInfoW(SPI_SETANIMATION, sizeof(animation), &animation, SPIF_SENDCHANGE);
    SystemParametersInfoW(SPI_SETDROPSHADOW, 0, reinterpret_cast<void*>(static_cast<INT_PTR>(TRUE)),
                          SPIF_SENDCHANGE);
    Log(std::format("screen {}x{}, dpi {}, processors {}", GetSystemMetrics(SM_CXSCREEN),
                    GetSystemMetrics(SM_CYSCREEN), GetDpiForSystem(),
                    std::thread::hardware_concurrency()));
    opening::PressEscape();
    Pump(1500);
    g_recorder.Init();
    if (!g_recorder.Run() || !g_recorder.SeesTheScreen()) {
        opening::Fail(opening::kNoPictures);
    } else {
        if (mode == L"own") {
            Own(rounds);
        } else {
            opening::Program program(folder);
            if (program.Start(L"--language=english --no-sounds")) {
                OfProgram(rounds, slow, only);
            }
            // Not to leave the thread of the program standing still: it could not close.
            g_slowing = false;
            if (g_slower.joinable()) {
                g_slower.join();
            }
            program.Quit();
        }
        // Once more at the end: the pictures between the two are then worth their counts.
        Pump(1500);
        if (!g_recorder.SeesTheScreen()) {
            opening::Fail(opening::kNoPictures);
        }
    }
    opening::LogPictures();
    Log(std::format("the screen was lost {} times", g_recorder.lost()));
    Log(std::format("the probe has ended with {}", opening::g_result.load()));
    opening::CloseLog();
    // With the recorder still at work.
    ExitProcess(static_cast<UINT>(opening::g_result.load()));
}
