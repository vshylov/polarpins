// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <objbase.h>

#include <utility>

#include "app/application.hpp"
#include "app/command_line.hpp"
#include "app/profile_place.hpp"
#include "render/gdiplus_session.hpp"
#include "ui/sounds.hpp"
#include "win/file_io.hpp"
#include "win/handles.hpp"
#include "win/package.hpp"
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
        return 1;
    }
    ui::sounds::SetMuted(commandLine.noSounds);
    app::Application application(std::move(commandLine), std::move(profile));
    return application.Run();
}
