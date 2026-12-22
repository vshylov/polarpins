// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <shellapi.h>

#include <functional>

#include "app/resource.hpp"
#include "win/handles.hpp"
#include "win/logger.hpp"
#include "win/taskbar_theme.hpp"
#include "win/tray_icon.hpp"

namespace polarpins::app {

// How the taskbar that has the notification area looks.
struct TaskbarLook {
    bool light = false;
    UINT dpi = USER_DEFAULT_SCREEN_DPI;
};

// As Windows has it now.
TaskbarLook CurrentTaskbarLook();

// The icon of the program in the notification area. Its picture is the glyph in the ink and
// the size for the taskbar as it is now, or the icon of the program if the glyph cannot be
// loaded. The log says what the picture was made for and what the notification area did.
class ProgramTrayIcon {
public:
    using Taskbar = std::function<TaskbarLook()>;
    // Whether the taskbar is there and answers at once.
    using Answers = std::function<bool()>;

    // The taskbar, the notification area and the glyph are those of Windows and of the program
    // file, or the ones that a test has in their place.
    explicit ProgramTrayIcon(win::Logger& log, Taskbar taskbar = &CurrentTaskbarLook,
                             win::TrayIcon::Notify notify = Shell_NotifyIconW,
                             win::TrayGlyph glyph = win::TrayGlyph(GetModuleHandleW(nullptr),
                                                                   IDI_TRAY_ON_DARK,
                                                                   IDI_TRAY_ON_LIGHT),
                             Answers answers = &win::TaskbarAnswers);

    // Shows the icon, which reports to the window with this message as win::TrayIcon says. If
    // the notification area is not there yet, the icon comes when the taskbar announces itself,
    // or with OfferAgain.
    void Show(HWND owner, UINT callbackMessage);
    // Offers the icon once more to a notification area that has refused it, if the taskbar
    // answers by now. Explorer can be too busy for the icon right after a sign-in, with its
    // taskbar there already: it announces nothing then, and the icon would stay away. Call
    // this now and then. It asks nothing of a taskbar that does not answer, which would keep
    // the thread waiting, and nothing once the icon is there.
    void OfferAgain();
    // Hands over a picture for the taskbar as it is now, if its color or its scale has changed.
    void Refresh();
    // The taskbar has announced itself with TaskbarCreated: it may have another scale, it takes
    // pictures again, and it may have lost the icon.
    void OnTaskbarCreated();
    void Hide();

private:
    win::Logger& log_;
    Taskbar taskbar_;
    win::UniqueIcon programIcon_;  // if the glyph cannot be loaded
    // The glyph beside the clock: one color, unlike the icon of the windows.
    win::UniqueIcon glyphIcon_;
    win::TrayGlyph glyph_;
    win::TrayIcon tray_;
    Answers answers_;
    bool awaited_ = false;  // shown, and the notification area has not taken it
};

}  // namespace polarpins::app
