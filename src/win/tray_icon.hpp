// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <shellapi.h>

#include <functional>
#include <string>
#include <string_view>

#include "win/handles.hpp"

namespace polarpins::win {

// The picture of the notification area icon: the glyph in the ink for the color of the
// taskbar, as large as a small icon at the scale of the taskbar. When that scale changes,
// the taskbar only stretches the picture it was given, which blurs it, so a new one has to
// be loaded. The system scale of a program, which LoadIconMetric follows, keeps the value
// it had when the program started.
class TrayGlyph {
public:
    TrayGlyph(HMODULE program, int onDarkId, int onLightId);

    // The glyph for a taskbar of this color and scale, or nothing if the last one returned
    // already fits or the glyph cannot be loaded. The caller keeps the picture alive.
    UniqueIcon Refit(bool onLight, UINT dpi);

private:
    HMODULE program_;
    int onDarkId_;
    int onLightId_;
    bool onLight_ = false;
    int side_ = 0;  // nothing returned yet
};

// A notification area icon using the version 4 callback protocol: the low word
// of lParam is the event, and wParam holds the anchor point in screen coordinates.
class TrayIcon {
public:
    // Shell_NotifyIconW, or a notification area of a test.
    using Notify = std::function<BOOL(DWORD message, PNOTIFYICONDATAW data)>;

    // What the notification area did when the icon was shown again.
    enum class Restored {
        Kept,     // it still had the icon, as after a change of the display scale
        Added,    // it had lost the icon, as after Explorer restarted
        Refused,  // it took the icon neither way
    };

    explicit TrayIcon(Notify notify = Shell_NotifyIconW);
    ~TrayIcon();
    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    bool Show(HWND owner, UINT callbackMessage, HICON icon, std::wstring_view tip);
    // Shows the icon again after the taskbar has announced itself with TaskbarCreated, or after
    // the notification area has refused it. If the notification area still has it, adding it
    // would fail, and then nothing more would reach it: it only gets its picture again, which
    // the taskbar may have stretched.
    Restored Restore();
    // Another picture for the icon, which the caller keeps alive like the first one.
    void SetIcon(HICON icon);
    void Hide();

private:
    NOTIFYICONDATAW Describe() const;
    bool Add();
    // Has the icon report as this class says, which a new icon does not do by itself.
    void SetVersion(NOTIFYICONDATAW& data) const;

    Notify notify_;
    HWND owner_ = nullptr;
    UINT callbackMessage_ = 0;
    HICON icon_ = nullptr;
    std::wstring tip_;
    bool visible_ = false;
};

}  // namespace polarpins::win
