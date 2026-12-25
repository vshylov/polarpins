// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <objbase.h>

#include <utility>

#include "app/application.hpp"
#include "app/command_line.hpp"
#include "app/main_window_messages.hpp"
#include "app/profile_place.hpp"
#include "render/gdiplus_session.hpp"
#include "ui/sounds.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/file_io.hpp"
#include "win/handles.hpp"
#include "win/package.hpp"
#include "win/taskbar_theme.hpp"
#include "win/window.hpp"

namespace {

// The file dialogs need COM on the UI thread.
class ComApartment {
public:
    ComApartment() = default;
    ~ComApartment() {
        if (initialized_) {
            CoUninitialize();
        }
    }
    ComApartment(const ComApartment&) = delete;
    ComApartment& operator=(const ComApartment&) = delete;

private:
    bool initialized_ =
        SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));
};

// Asks the copy that runs for its Photo Manager, as a click on its icon does. Windows may hide
// that icon, and a start that showed nothing would look like one that has failed. Only a copy
// on the desktop of this one is asked: another is not what the person who started this one sees.
void ShowRunningCopy() {
    const HWND running = FindWindowW(polarpins::app::kMainWindowClass, nullptr);
    if (!running) {
        return;
    }
    // Whoever started this copy lets it come to the foreground, and it shows no window. So it
    // passes that on to the copy that will show one.
    DWORD process = 0;
    GetWindowThreadProcessId(running, &process);
    AllowSetForegroundWindow(process);
    PostMessageW(running, polarpins::app::SecondStartMessage(), 0, 0);
}

}  // namespace

int WINAPI wWinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int) {
    using namespace polarpins;

    app::CommandLine commandLine = app::ParseCommandLine();
    if (commandLine.quit) {
        const HWND running = FindWindowW(app::kMainWindowClass, nullptr);
        if (running) {
            PostMessageW(running, WM_CLOSE, 0, 0);
        }
        return running ? 0 : 3;
    }

    const win::UniqueHandle instance(CreateMutexW(nullptr, FALSE, L"Local\\PolarPins.Instance"));
    if (!instance || GetLastError() == ERROR_ALREADY_EXISTS) {
        ShowRunningCopy();
        return 0;
    }

    // Before GDI+, whose thread looks at its messages and so ends the ring that the pointer has
    // from the start: after that, this would put it there once more.
    win::EndStartFeedback();

    const ComApartment com;
    const render::GdiplusSession gdiplus;
    if (!gdiplus.ok()) {
        return 1;
    }
    app::ProfilePlace profile = app::FindProfile(commandLine.profileFolder, win::ExecutablePath(),
                                                 win::PackageDataDirectory());
    if (profile.folder.empty()) {
        // Windows names no folder for the profile, so there is no log to say so either.
        return 1;
    }
    ui::sounds::SetMuted(commandLine.noSounds);
    ui::chrome::UseDarkPalette(app::WantsDarkPalette(commandLine.theme, win::AppsAreDark()));
    app::Application application(std::move(commandLine), std::move(profile));
    return application.Run();
}
