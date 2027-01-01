// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A probe, not a part of the program: opens and closes the help of the real program on a
// hidden desktop, opens every topic twice each time, and prints how long that took and what
// the process holds with every topic shown and after the help has closed.
// tools\probe_in_sandbox.ps1 runs it in Windows Sandbox, and it does nothing anywhere else: see
// probe_session.hpp.
//
//     polarpins_probe_help_speed PolarPins.exe PROFILE ROUNDS [FOLDER [WORDS...]]
//
// With FOLDER, a picture of the help window at every topic of the first round, as BMP files:
// an empty FOLDER is none. WORDS go on the command line of the program, as --theme=dark.
//
// A line of the output has the round, and the round with a minus after the help has closed:
// 0 is before the first opening, -1000 the end.

#include <windows.h>

#include <commctrl.h>
#include <psapi.h>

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

// The topics of the contents, in the order of the tree.
void Collect(HWND tree, HTREEITEM item, std::vector<HTREEITEM>& all) {
    for (; item; item = reinterpret_cast<HTREEITEM>(SendMessageW(tree, TVM_GETNEXTITEM, TVGN_NEXT,
                                                                 reinterpret_cast<LPARAM>(item)))) {
        all.push_back(item);
        Collect(tree,
                reinterpret_cast<HTREEITEM>(SendMessageW(tree, TVM_GETNEXTITEM, TVGN_CHILD,
                                                         reinterpret_cast<LPARAM>(item))),
                all);
    }
}

// The window as DWM has it, into a BMP file.
void Capture(HWND window, const std::wstring& path) {
    RECT bounds{};
    GetWindowRect(window, &bounds);
    const int width = bounds.right - bounds.left;
    const int height = bounds.bottom - bounds.top;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    const HDC screen = GetDC(nullptr);
    const HDC memory = CreateCompatibleDC(screen);
    const HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    const HGDIOBJ before = SelectObject(memory, bitmap);
    PrintWindow(window, memory, 2);  // PW_RENDERFULLCONTENT
    GdiFlush();
    BITMAPFILEHEADER file{};
    file.bfType = 0x4D42;
    file.bfOffBits = sizeof(file) + sizeof(info.bmiHeader);
    file.bfSize = file.bfOffBits + static_cast<DWORD>(width) * static_cast<DWORD>(height) * 4;
    FILE* out = nullptr;
    if (_wfopen_s(&out, path.c_str(), L"wb") == 0 && out) {
        fwrite(&file, sizeof(file), 1, out);
        fwrite(&info.bmiHeader, sizeof(info.bmiHeader), 1, out);
        fwrite(bits, 4, static_cast<size_t>(width) * static_cast<size_t>(height), out);
        fclose(out);
    }
    SelectObject(memory, before);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
}

struct Walk {
    double total = 0;
    double longest = 0;
    int topics = 0;
};

// Opens every topic, one after another, and waits each time until the pane has painted it.
Walk WalkTopics(HWND help, HWND pane, const std::wstring& pictures = {}) {
    Walk walk;
    const HWND tree = FindWindowExW(help, nullptr, WC_TREEVIEWW, nullptr);
    if (!tree) {
        return walk;
    }
    std::vector<HTREEITEM> topics;
    Collect(tree, reinterpret_cast<HTREEITEM>(SendMessageW(tree, TVM_GETNEXTITEM, TVGN_ROOT, 0)),
            topics);
    for (const HTREEITEM topic : topics) {
        const double start = Now();
        SendMessageW(tree, TVM_SELECTITEM, TVGN_CARET, reinterpret_cast<LPARAM>(topic));
        UpdateWindow(pane);
        const double took = Now() - start;
        walk.total += took;
        walk.longest = took > walk.longest ? took : walk.longest;
        ++walk.topics;
        if (!pictures.empty()) {
            Sleep(300);
            Capture(help, pictures + L"\\topic" + std::to_wstring(walk.topics) + L".bmp");
        }
        Sleep(30);
    }
    return walk;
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
    if (argc < 4 || !*argv[1] || !*argv[2] || _wtoi(argv[3]) < 1) {
        fwprintf(stderr,
                 L"polarpins_probe_help_speed PolarPins.exe PROFILE ROUNDS "
                 L"[FOLDER [WORDS...]]\n");
        return 1;
    }
    const std::wstring exe = argv[1];
    const std::wstring profile = argv[2];
    const int rounds = _wtoi(argv[3]);
    const std::wstring pictures = argc > 4 ? argv[4] : L"";
    // What comes after that goes on the command line of the program as it is: a word with a
    // blank in it is two words there.
    std::wstring words;
    for (int word = 5; word < argc; ++word) {
        words += L" ";
        words += argv[word];
    }
    CreateDirectoryW(profile.c_str(), nullptr);
    // The sizes of the window in the pixels of the screen: without this, a picture of the window
    // at 175% is only its upper left part.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    std::wstring desktopName = L"HelpSpeed" + std::to_wstring(GetCurrentProcessId());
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
    wprintf(
        L"round,open_ms,topics,walk_ms,longest_ms,walk_again_ms,longest_again_ms,private_kb,"
        L"working_set_kb,handles,gdi,user\n");
    const auto state = [&](int round, double open, const Walk& first, const Walk& again) {
        PROCESS_MEMORY_COUNTERS_EX counters{};
        counters.cb = sizeof(counters);
        GetProcessMemoryInfo(program.hProcess,
                             reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                             sizeof(counters));
        DWORD handles = 0;
        GetProcessHandleCount(program.hProcess, &handles);
        wprintf(L"%d,%.0f,%d,%.0f,%.0f,%.0f,%.0f,%llu,%llu,%lu,%lu,%lu\n", round, open,
                first.topics, first.total, first.longest, again.total, again.longest,
                static_cast<unsigned long long>(counters.PrivateUsage / 1024),
                static_cast<unsigned long long>(counters.WorkingSetSize / 1024), handles,
                GetGuiResources(program.hProcess, GR_GDIOBJECTS),
                GetGuiResources(program.hProcess, GR_USEROBJECTS));
        fflush(stdout);
    };
    state(0, 0, {}, {});
    int result = 0;
    for (int round = 1; round <= rounds; ++round) {
        HWND help = nullptr;
        const double asked = Now();
        PostMessageW(main, kDeferredCommandMessage, kHelpCommand, 0);
        const bool opened = WaitFor(
            [&] {
                help = WindowOf(program.dwProcessId, L"PolarPins.Sdi", true);
                return help != nullptr;
            },
            30000);
        if (!opened) {
            fwprintf(stderr, L"round %d: the help did not open\n", round);
            result = 4;
            break;
        }
        const HWND pane = PaneIn(help);
        UpdateWindow(pane);
        const double open = Now() - asked;
        const Walk first = WalkTopics(help, pane);
        const Walk again = WalkTopics(help, pane);
        if (round == 1 && !pictures.empty()) {
            WalkTopics(help, pane, pictures);
        }
        // With every topic shown: the most that the help holds.
        state(round, open, first, again);
        PostMessageW(help, WM_CLOSE, 0, 0);
        if (!WaitFor([&] { return !IsWindow(help); }, 30000)) {
            fwprintf(stderr, L"round %d: the help did not close\n", round);
            result = 5;
            break;
        }
        Sleep(2500);
        state(-round, 0, {}, {});
    }
    Sleep(5000);
    state(-1000, 0, {}, {});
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
