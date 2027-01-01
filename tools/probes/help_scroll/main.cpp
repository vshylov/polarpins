// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A probe, not a part of the program: opens the help of the real program on a hidden desktop,
// turns the wheel over its page from the beginning to the end, back and down again, and
// prints how long the thread of the help did not answer meanwhile: the waits before a picture
// that the program draws. tools\probe_in_sandbox.ps1 runs it in Windows Sandbox, and it does
// nothing anywhere else: see probe_session.hpp.
//
//     polarpins_probe_help_scroll PolarPins.exe PROFILE REST_MS NOTCH_MS [WORDS...]
//
// REST_MS is how long the help rests after it has opened, and NOTCH_MS the time between two
// notches of the wheel. WORDS go on the command line of the program, as --theme=dark.
//
// A line of the output is one pass over the page: the notches, how long it took, how many
// answers took over 20 and over 40 ms, the longest, their sum, and where the page stood at
// each of those over 20 ms with how long it took.

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "app/main_window_messages.hpp"
#include "probe_session.hpp"
#include "ui/commands.hpp"

namespace {

// From the sources of the program, as the smoke tests take them: the probe posts to the
// program what a click there would.
constexpr UINT kDeferredCommandMessage = polarpins::app::kDeferredCommandMessage;
constexpr WPARAM kHelpCommand = polarpins::ui::CommandId(polarpins::ui::Command::Help);

struct Search {
    DWORD process;
    const wchar_t* className;
    bool withPane;
    HWND found;
};

HWND PaneIn(HWND help) {
    return FindWindowExW(help, nullptr, L"PolarPins.HelpPane", nullptr);
}

HWND WindowOf(DWORD process, const wchar_t* className, bool withPane) {
    Search search{process, className, withPane, nullptr};
    EnumWindows(
        [](HWND window, LPARAM parameter) -> BOOL {
            auto& state = *reinterpret_cast<Search*>(parameter);
            wchar_t name[64]{};
            DWORD owner = 0;
            GetWindowThreadProcessId(window, &owner);
            if (owner == state.process && GetClassNameW(window, name, 64) &&
                std::wstring(name) == state.className &&
                (!state.withPane || (IsWindowVisible(window) && PaneIn(window)))) {
                state.found = window;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&search));
    return search.found;
}

double Now() {
    LARGE_INTEGER count{};
    LARGE_INTEGER frequency{};
    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&frequency);
    return 1000.0 * static_cast<double>(count.QuadPart) / static_cast<double>(frequency.QuadPart);
}

bool WaitFor(auto done, DWORD ms) {
    const ULONGLONG until = GetTickCount64() + ms;
    while (!done()) {
        if (GetTickCount64() > until) {
            return false;
        }
        Sleep(2);
    }
    return true;
}

int PositionOf(HWND pane, int* last = nullptr) {
    SCROLLINFO info{sizeof(info), SIF_ALL};
    GetScrollInfo(pane, SB_VERT, &info);
    if (last) {
        *last = info.nMax - static_cast<int>(info.nPage) + 1;
    }
    return info.nPos;
}

struct Pass {
    double took = 0;
    double longest = 0;
    int over20 = 0;
    int over40 = 0;
    double waited = 0;  // the sum of what was over 20 ms
    int notches = 0;
    std::vector<std::pair<int, double>> waits;  // where the page was, and how long
};

// Turns the wheel a notch every `notchMs` until the page is at its end, or at its beginning
// for `up`, and asks the thread of the pane for an answer all the time. A thread that draws a
// picture answers when it is done.
Pass Turn(HWND pane, bool up, int notchMs) {
    Pass pass;
    int last = 0;
    PositionOf(pane, &last);
    const double began = Now();
    double nextNotch = began;
    int still = 0;
    int before = PositionOf(pane);
    while (Now() - began < 120000) {
        const double asked = Now();
        if (asked >= nextNotch) {
            const int position = PositionOf(pane);
            const bool there = up ? position <= 0 : position >= last;
            // The page goes on for a moment after the last notch.
            still = position == before ? still + 1 : 0;
            before = position;
            if (there && still > 3) {
                break;
            }
            if (!there) {
                PostMessageW(pane, WM_MOUSEWHEEL, MAKEWPARAM(0, up ? WHEEL_DELTA : -WHEEL_DELTA),
                             0);
                ++pass.notches;
            }
            nextNotch += notchMs;
        }
        DWORD_PTR answer = 0;
        SendMessageTimeoutW(pane, WM_NULL, 0, 0, SMTO_NORMAL, 5000, &answer);
        const double waited = Now() - asked;
        pass.longest = std::max(pass.longest, waited);
        if (waited > 20) {
            ++pass.over20;
            pass.waited += waited;
            pass.waits.emplace_back(PositionOf(pane), waited);
        }
        pass.over40 += waited > 40 ? 1 : 0;
        Sleep(2);
    }
    pass.took = Now() - began;
    return pass;
}

void Print(const wchar_t* name, const Pass& pass) {
    wprintf(L"%ls,%d,%.0f,%d,%d,%.0f,%.0f", name, pass.notches, pass.took, pass.over20, pass.over40,
            pass.longest, pass.waited);
    for (const auto& [position, waited] : pass.waits) {
        wprintf(L",%d:%.0f", position, waited);
    }
    wprintf(L"\n");
    fflush(stdout);
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    if (!probe::InProbeSession()) {
        fwprintf(stderr,
                 L"This is not the session of tools\\probe_in_sandbox.ps1 in Windows "
                 L"Sandbox: nothing done\n");
        return probe::kNotInProbeSession;
    }
    // An empty PROFILE would be the real profile of whoever runs this.
    if (argc < 5 || !*argv[1] || !*argv[2] || _wtoi(argv[3]) < 0 || _wtoi(argv[4]) < 1) {
        fwprintf(stderr,
                 L"polarpins_probe_help_scroll PolarPins.exe PROFILE REST_MS NOTCH_MS "
                 L"[WORDS...]\n");
        return 1;
    }
    const std::wstring exe = argv[1];
    const std::wstring profile = argv[2];
    const int rest = _wtoi(argv[3]);
    const int notchMs = _wtoi(argv[4]);
    // What comes after that goes on the command line of the program as it is: a word with a
    // blank in it is two words there.
    std::wstring words;
    for (int word = 5; word < argc; ++word) {
        words += L" ";
        words += argv[word];
    }
    CreateDirectoryW(profile.c_str(), nullptr);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    std::wstring desktopName = L"HelpScroll" + std::to_wstring(GetCurrentProcessId());
    const HDESK desktop =
        CreateDesktopW(desktopName.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop || !SetThreadDesktop(desktop)) {
        fwprintf(stderr, L"no hidden desktop: %lu\n", GetLastError());
        return 2;
    }
    std::wstring command =
        L"\"" + exe + L"\" --profile=\"" + profile + L"\" --no-welcome --no-sounds" + words;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.lpDesktop = desktopName.data();
    PROCESS_INFORMATION program{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                        &startup, &program)) {
        fwprintf(stderr, L"cannot start: %lu\n", GetLastError());
        return 2;
    }
    HWND main = nullptr;
    WaitFor(
        [&] { return (main = WindowOf(program.dwProcessId, L"PolarPins.Main", false)) != nullptr; },
        30000);
    if (!main) {
        fwprintf(stderr, L"no main window\n");
        TerminateProcess(program.hProcess, 1);
        return 3;
    }
    Sleep(3000);  // the program has started and is idle
    int result = 0;
    HWND help = nullptr;
    PostMessageW(main, kDeferredCommandMessage, kHelpCommand, 0);
    const bool opened = WaitFor(
        [&] {
            help = WindowOf(program.dwProcessId, L"PolarPins.Sdi", true);
            return help != nullptr;
        },
        30000);
    if (!opened) {
        fwprintf(stderr, L"the help did not open\n");
        result = 4;
    } else {
        const HWND pane = PaneIn(help);
        UpdateWindow(pane);
        // A window that cannot come to the foreground, as on a hidden desktop, flashes its
        // title once a second, and some of those turns take half a second there.
        FLASHWINFO still{sizeof(still), help, FLASHW_STOP, 0, 0};
        FlashWindowEx(&still);
        RECT client{};
        GetClientRect(pane, &client);
        int last = 0;
        PositionOf(pane, &last);
        wprintf(L"pane,%ld,%ld,page,%d,dpi,%u,rest,%d,notch,%d\n", client.right, client.bottom,
                last + client.bottom, GetDpiForWindow(pane), rest, notchMs);
        wprintf(L"pass,notches,took_ms,over_20,over_40,longest_ms,waited_ms,where:ms\n");
        Sleep(static_cast<DWORD>(rest));
        Print(L"down", Turn(pane, false, notchMs));
        Print(L"up", Turn(pane, true, notchMs));
        Print(L"down_again", Turn(pane, false, notchMs));
        PostMessageW(help, WM_CLOSE, 0, 0);
        WaitFor([&] { return !IsWindow(help); }, 30000);
    }
    // The program ends as its own command line asks it to.
    std::wstring quit = L"\"" + exe + L"\" --profile=\"" + profile + L"\" --quit";
    PROCESS_INFORMATION quitting{};
    if (CreateProcessW(exe.c_str(), quit.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                       &startup, &quitting)) {
        WaitForSingleObject(quitting.hProcess, 10000);
        CloseHandle(quitting.hProcess);
        CloseHandle(quitting.hThread);
    }
    if (WaitForSingleObject(program.hProcess, 10000) != WAIT_OBJECT_0) {
        TerminateProcess(program.hProcess, 1);
    }
    return result;
}
