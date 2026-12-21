// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/program_tray_icon.hpp"

#include <commctrl.h>

#include <format>
#include <utility>

#include "ui/strings.hpp"
#include "win/taskbar_theme.hpp"

namespace polarpins::app {

TaskbarLook CurrentTaskbarLook() {
    return {win::TaskbarIsLight(), win::TaskbarDpi()};
}

ProgramTrayIcon::ProgramTrayIcon(win::Logger& log, Taskbar taskbar, win::TrayIcon::Notify notify,
                                 win::TrayGlyph glyph)
    : log_(log), taskbar_(std::move(taskbar)), glyph_(glyph), tray_(std::move(notify)) {
    HICON icon = nullptr;
    if (SUCCEEDED(LoadIconMetric(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP), LIM_SMALL,
                                 &icon))) {
        programIcon_.reset(icon);
    }
}

void ProgramTrayIcon::Show(HWND owner, UINT callbackMessage) {
    Refresh();
    if (!tray_.Show(owner, callbackMessage, glyphIcon_ ? glyphIcon_.get() : programIcon_.get(),
                    ui::strings::kAppName)) {
        log_.Write("Tray icon is not available yet");
    }
}

void ProgramTrayIcon::Refresh() {
    const TaskbarLook look = taskbar_();
    if (win::UniqueIcon icon = glyph_.Refit(look.light, look.dpi)) {
        tray_.SetIcon(icon.get());
        glyphIcon_ = std::move(icon);  // the old picture goes once the tray has the new one
        log_.Write(std::format("Tray icon for a {} taskbar at {} DPI",
                               look.light ? "light" : "dark", look.dpi));
    }
}

void ProgramTrayIcon::OnTaskbarCreated() {
    Refresh();  // the new taskbar may have another scale
    switch (tray_.Restore()) {
        case win::TrayIcon::Restored::Kept:
            log_.Write("Taskbar created, the tray still had the icon");
            break;
        case win::TrayIcon::Restored::Added:
            log_.Write("Taskbar created, the icon was added again");
            break;
        case win::TrayIcon::Restored::Refused:
            log_.Write("Taskbar created, the tray refused the icon");
            break;
    }
}

void ProgramTrayIcon::Hide() {
    tray_.Hide();
}

}  // namespace polarpins::app
