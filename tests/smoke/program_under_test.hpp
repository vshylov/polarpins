// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "core/profile_format.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "win/file_io.hpp"
#include "win/handles.hpp"

namespace polarpins::test {

// The PolarPins.exe given on the command line.
inline std::filesystem::path& ProgramUnderTest() {
    static std::filesystem::path path;
    return path;
}

// The version of the file as Windows shows it, with all four numbers.
inline std::string FileVersion() {
    const std::filesystem::path& program = ProgramUnderTest();
    const DWORD size = GetFileVersionInfoSizeW(program.c_str(), nullptr);
    std::vector<BYTE> info(size);
    void* value = nullptr;
    UINT length = 0;
    if (size == 0 || !GetFileVersionInfoW(program.c_str(), 0, size, info.data()) ||
        !VerQueryValueW(info.data(), L"\\", &value, &length) || length < sizeof(VS_FIXEDFILEINFO)) {
        return {};
    }
    const auto* fixed = static_cast<const VS_FIXEDFILEINFO*>(value);
    return std::to_string(HIWORD(fixed->dwFileVersionMS)) + "." +
           std::to_string(LOWORD(fixed->dwFileVersionMS)) + "." +
           std::to_string(HIWORD(fixed->dwFileVersionLS)) + "." +
           std::to_string(LOWORD(fixed->dwFileVersionLS));
}

// A window station of its own, for a test that copies something. All the desktops of a station
// share one clipboard, and the hidden desktops of the other tests share that of the person at
// the computer. While this is there, the desktops that the tests make, and the programs that
// they start there, belong to it. So make it before the hidden desktop. IsWindowVisible says no
// for every window there: ask IsShown in smoke_helpers.hpp.
class OwnWindowStation {
public:
    OwnWindowStation()
        : before_(GetProcessWindowStation()),
          own_(CreateWindowStationW(nullptr, 0, WINSTA_ALL_ACCESS, nullptr)) {
        if (!own_ || !SetProcessWindowStation(own_)) {
            ReportFailureDetail(__FILE__, __LINE__, "a window station",
                                "error " + std::to_string(GetLastError()));
            if (own_) {
                CloseWindowStation(own_);
            }
            throw AbortTest{};
        }
    }
    ~OwnWindowStation() {
        SetProcessWindowStation(before_);
        CloseWindowStation(own_);
    }
    OwnWindowStation(const OwnWindowStation&) = delete;
    OwnWindowStation& operator=(const OwnWindowStation&) = delete;

private:
    HWINSTA before_ = nullptr;
    HWINSTA own_ = nullptr;
};

// A desktop of its own for the program. Its windows never reach the screen,
// and since Explorer is not there, it shows no photos and no tray icon.
class HiddenDesktop {
public:
    HiddenDesktop() {
        static int counter = 0;
        const std::wstring name = L"PolarPinsSmoke" + std::to_wstring(GetCurrentProcessId()) +
                                  L"-" + std::to_wstring(++counter);
        desktop_ = CreateDesktopW(name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
        if (!desktop_) {
            ReportFailureDetail(__FILE__, __LINE__, "CreateDesktopW",
                                "error " + std::to_string(GetLastError()));
            throw AbortTest{};
        }
        // A program that is started with the name of the desktop alone looks for it in the
        // window station that this process began in.
        wchar_t station[256]{};
        GetUserObjectInformationW(GetProcessWindowStation(), UOI_NAME, station, sizeof(station),
                                  nullptr);
        name_ = std::wstring(station) + L"\\" + name;
    }
    ~HiddenDesktop() {
        if (desktop_) {
            CloseDesktop(desktop_);
        }
    }
    HiddenDesktop(const HiddenDesktop&) = delete;
    HiddenDesktop& operator=(const HiddenDesktop&) = delete;

    HDESK handle() const { return desktop_; }
    // With its window station, as a program is told where to start.
    const std::wstring& name() const { return name_; }

private:
    std::wstring name_;
    HDESK desktop_ = nullptr;
};

// Runs the body on a thread that lives on the desktop. Only from there can
// the windows of the program be found and get messages. The thread of the
// tests cannot move: it has a window already, which comes with COM.
inline void OnDesktop(const HiddenDesktop& desktop, const std::function<void()>& body) {
    if (!desktop.handle()) {
        ReportFailure(__FILE__, __LINE__, "no hidden desktop");
        return;
    }
    bool moved = false;
    std::thread([&] {
        moved = SetThreadDesktop(desktop.handle()) != FALSE;
        if (moved) {
            body();
        }
    }).join();
    if (!moved) {
        ReportFailure(__FILE__, __LINE__, "the thread cannot move to the hidden desktop");
    }
}

// A started copy of the program. One that is still running at the end of a
// test is stopped, so it cannot hold the single instance lock.
class Process {
public:
    Process(win::UniqueHandle handle, DWORD id) : handle_(std::move(handle)), id_(id) {}
    ~Process() {
        if (Running()) {
            TerminateProcess(handle_.get(), 99);
            WaitForSingleObject(handle_.get(), 5000);
        }
    }
    Process(Process&&) = default;
    // It would leave the program that this object had started running.
    Process& operator=(Process&&) = delete;

    DWORD id() const { return id_; }
    bool Running() const {
        return handle_ && WaitForSingleObject(handle_.get(), 0) == WAIT_TIMEOUT;
    }

    // The exit code, or nothing if the program is still running after the wait.
    std::optional<DWORD> WaitForExit(DWORD milliseconds) const {
        if (!handle_ || WaitForSingleObject(handle_.get(), milliseconds) != WAIT_OBJECT_0) {
            return std::nullopt;
        }
        DWORD code = 0;
        GetExitCodeProcess(handle_.get(), &code);
        return code;
    }

private:
    win::UniqueHandle handle_;
    DWORD id_ = 0;
};

// A copy of the program in a folder of its own.
// The home is another folder for the copy; the scratch folder stays the current
// one, which cannot be longer than MAX_PATH.
class ProgramCopy {
public:
    ProgramCopy(const ScratchFolder& folder, const HiddenDesktop& desktop,
                const std::filesystem::path& home = {})
        : exe_((home.empty() ? folder.path() : home) / L"PolarPins.exe"),
          workingFolder_(folder.path()),
          desktop_(desktop) {
        copied_ = CopyFileW(ProgramUnderTest().c_str(), exe_.c_str(), FALSE) != FALSE;
    }

    bool copied() const { return copied_; }

    // Without its sounds, which whoever sits at the computer would hear, though the windows are
    // on a hidden desktop. The flags are those of STARTUPINFOW that need nothing but themselves.
    Process Start(const std::wstring& arguments, DWORD startupFlags = 0) const {
        if (!desktop_.handle()) {
            ReportFailure(__FILE__, __LINE__, "no hidden desktop to start the program on");
            return Process(nullptr, 0);
        }
        constexpr std::wstring_view kProfile = L"--profile=\"";
        if (const size_t at = arguments.find(kProfile); at != std::wstring::npos) {
            const size_t begin = at + kProfile.size();
            HasProfileIn(workingFolder_ /
                         arguments.substr(begin, arguments.find(L'"', begin) - begin));
        }
        std::wstring command =
            L"\"" + exe_.wstring() + L"\" --no-sounds --theme=light " + arguments;
        std::wstring desktop = desktop_.name();
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.lpDesktop = desktop.data();
        startup.dwFlags = startupFlags;
        PROCESS_INFORMATION info{};
        if (!CreateProcessW(exe_.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                            workingFolder_.c_str(), &startup, &info)) {
            return Process(nullptr, 0);
        }
        CloseHandle(info.hThread);
        return Process(win::UniqueHandle(info.hProcess), info.dwProcessId);
    }

    // Runs the program with the arguments until it ends, and gives its exit code.
    std::optional<DWORD> Run(const std::wstring& arguments, DWORD milliseconds) const {
        return Start(arguments).WaitForExit(milliseconds);
    }

    // Where the log of the program is. Start() knows it from --profile, if that is there.
    void HasProfileIn(const std::filesystem::path& folder) const { profile_ = folder; }

    std::wstring Log() const { return win::ReadTextFile(profile_ / core::kLogFile).value_or(L""); }

    // Waits until the log has the text, while the program runs.
    bool WaitForLog(std::wstring_view text, const Process& process, DWORD milliseconds) const {
        const ULONGLONG deadline = GetTickCount64() + milliseconds;
        while (Log().find(text) == std::wstring::npos) {
            if (!process.Running() || GetTickCount64() > deadline) {
                return Log().find(text) != std::wstring::npos;
            }
            Sleep(50);
        }
        return true;
    }

    // Waits for the hidden main window of the process.
    bool WaitForMainWindow(const Process& process, DWORD milliseconds) const {
        if (!desktop_.handle()) {
            return false;
        }
        struct Search {
            DWORD process;
            bool found;
        };
        const ULONGLONG deadline = GetTickCount64() + milliseconds;
        while (process.Running() && GetTickCount64() <= deadline) {
            Search search{process.id(), false};
            EnumDesktopWindows(
                desktop_.handle(),
                [](HWND window, LPARAM parameter) -> BOOL {
                    auto& state = *reinterpret_cast<Search*>(parameter);
                    wchar_t className[64]{};
                    DWORD owner = 0;
                    GetWindowThreadProcessId(window, &owner);
                    if (owner == state.process && GetClassNameW(window, className, 64) &&
                        std::wstring_view(className) == L"PolarPins.Main") {
                        state.found = true;
                        return FALSE;
                    }
                    return TRUE;
                },
                reinterpret_cast<LPARAM>(&search));
            if (search.found) {
                return true;
            }
            Sleep(50);
        }
        return false;
    }

private:
    std::filesystem::path exe_;
    std::filesystem::path workingFolder_;
    mutable std::filesystem::path profile_;  // of the last start
    const HiddenDesktop& desktop_;
    bool copied_ = false;
};

}  // namespace polarpins::test
