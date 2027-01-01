// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A probe, not a part of the program, for one question: whether the help leaves something
// behind. It opens and closes the help of the real program again and again on a hidden
// desktop, and prints what the process holds after a round: its private bytes, working set,
// handles, GDI and USER objects and threads. tools\probe_in_sandbox.ps1 runs it in Windows
// Sandbox, and it does nothing anywhere else: see probe_session.hpp.
//
//     polarpins_probe_help_leak PolarPins.exe PROFILE ROUNDS [EVERY]
//
// EVERY: print a line after every so many rounds (1 by default). Round 0 is before the first
// opening, and -1 five seconds after the last.

#include <windows.h>

#include <psapi.h>
#include <tlhelp32.h>

#include <cstdio>
#include <string>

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
    HWND found;
};

HWND WindowOf(DWORD process, const wchar_t* className) {
    Search search{process, className, nullptr};
    EnumWindows(
        [](HWND window, LPARAM parameter) -> BOOL {
            auto& state = *reinterpret_cast<Search*>(parameter);
            wchar_t name[64]{};
            DWORD owner = 0;
            GetWindowThreadProcessId(window, &owner);
            if (owner == state.process && GetClassNameW(window, name, 64) &&
                std::wstring(name) == state.className) {
                state.found = window;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&search));
    return search.found;
}

HWND PaneIn(HWND help) {
    return FindWindowExW(help, nullptr, L"PolarPins.HelpPane", nullptr);
}

int ThreadsOf(DWORD process) {
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    int count = 0;
    for (BOOL more = Thread32First(snapshot, &entry); more; more = Thread32Next(snapshot, &entry)) {
        count += entry.th32OwnerProcessID == process ? 1 : 0;
    }
    CloseHandle(snapshot);
    return count;
}

void PrintState(HANDLE process, DWORD id, int round, double seconds) {
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                         sizeof(counters));
    DWORD handles = 0;
    GetProcessHandleCount(process, &handles);
    wprintf(L"%d,%.1f,%llu,%llu,%lu,%lu,%lu,%d\n", round, seconds,
            static_cast<unsigned long long>(counters.PrivateUsage / 1024),
            static_cast<unsigned long long>(counters.WorkingSetSize / 1024), handles,
            GetGuiResources(process, GR_GDIOBJECTS), GetGuiResources(process, GR_USEROBJECTS),
            ThreadsOf(id));
    fflush(stdout);
}

bool WaitFor(auto done, DWORD ms) {
    const ULONGLONG until = GetTickCount64() + ms;
    while (!done()) {
        if (GetTickCount64() > until) {
            return false;
        }
        Sleep(10);
    }
    return true;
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
    if (argc < 4 || !*argv[1] || !*argv[2] || _wtoi(argv[3]) < 1 ||
        (argc > 4 && _wtoi(argv[4]) < 1)) {
        fwprintf(stderr, L"polarpins_probe_help_leak PolarPins.exe PROFILE ROUNDS [EVERY]\n");
        return 1;
    }
    const std::wstring exe = argv[1];
    const std::wstring profile = argv[2];
    const int rounds = _wtoi(argv[3]);
    const int every = argc > 4 ? _wtoi(argv[4]) : 1;
    CreateDirectoryW(profile.c_str(), nullptr);

    std::wstring desktopName = L"HelpLeak" + std::to_wstring(GetCurrentProcessId());
    const HDESK desktop =
        CreateDesktopW(desktopName.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop || !SetThreadDesktop(desktop)) {
        fwprintf(stderr, L"no hidden desktop: %lu\n", GetLastError());
        return 2;
    }
    std::wstring command =
        L"\"" + exe + L"\" --profile=\"" + profile + L"\" --no-welcome --no-sounds";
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
    WaitFor([&] { return (main = WindowOf(program.dwProcessId, L"PolarPins.Main")) != nullptr; },
            30000);
    if (!main) {
        fwprintf(stderr, L"no main window\n");
        TerminateProcess(program.hProcess, 1);
        return 3;
    }
    Sleep(3000);  // the program has started and is idle
    const ULONGLONG start = GetTickCount64();
    const auto seconds = [&] { return static_cast<double>(GetTickCount64() - start) / 1000.0; };
    wprintf(L"round,seconds,private_kb,working_set_kb,handles,gdi,user,threads\n");
    PrintState(program.hProcess, program.dwProcessId, 0, seconds());
    int result = 0;
    for (int round = 1; round <= rounds; ++round) {
        HWND help = nullptr;
        const bool opened = WaitFor(
            [&] {
                help = WindowOf(program.dwProcessId, L"PolarPins.Sdi");
                if (help && IsWindowVisible(help) && PaneIn(help)) {
                    return true;
                }
                if (!help) {
                    PostMessageW(main, kDeferredCommandMessage, kHelpCommand, 0);
                    Sleep(50);
                }
                return false;
            },
            30000);
        if (!opened) {
            fwprintf(stderr, L"round %d: the help did not open\n", round);
            result = 4;
            break;
        }
        Sleep(250);  // it paints, as a reader would see it
        PostMessageW(help, WM_CLOSE, 0, 0);
        if (!WaitFor([&] { return !IsWindow(help); }, 30000)) {
            fwprintf(stderr, L"round %d: the help did not close\n", round);
            result = 5;
            break;
        }
        Sleep(150);  // the thread of the help ends
        if (round % every == 0 || round == rounds) {
            PrintState(program.hProcess, program.dwProcessId, round, seconds());
        }
    }
    // Idle a while, and once more: whatever is freed late is freed by then.
    Sleep(5000);
    PrintState(program.hProcess, program.dwProcessId, -1, seconds());

    std::wstring quit = L"\"" + exe + L"\" --profile=\"" + profile + L"\" --quit";
    PROCESS_INFORMATION quitter{};
    if (CreateProcessW(exe.c_str(), quit.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                       &startup, &quitter)) {
        WaitForSingleObject(quitter.hProcess, 30000);
        CloseHandle(quitter.hProcess);
        CloseHandle(quitter.hThread);
    }
    if (WaitForSingleObject(program.hProcess, 30000) != WAIT_OBJECT_0) {
        fwprintf(stderr, L"the program did not quit\n");
        TerminateProcess(program.hProcess, 1);
    }
    CloseHandle(program.hProcess);
    CloseHandle(program.hThread);
    return result;
}
