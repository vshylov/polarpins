// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/top_level_window.hpp"

#include <utility>

#include "ui/strings.hpp"
#include "ui/toolkit/keyboard.hpp"
#include "win/dark_mode.hpp"
#include "win/taskbar_theme.hpp"

namespace polarpins::ui {

namespace {

// The windows number their own timers from 1.
constexpr UINT_PTR kForegroundTimer = 0x100;
// The desktop took over 3 to 42 ms after the window had come to the foreground, when it was the
// desktop that had been clicked.
constexpr UINT kForegroundDelayMs = 60;

}  // namespace

core::ScreenRect WorkAreaAt(POINT point) {
    MONITORINFO info{sizeof(info)};
    GetMonitorInfoW(MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST), &info);
    return {info.rcWork.left, info.rcWork.top, info.rcWork.right, info.rcWork.bottom};
}

void TopLevelWindow::BringToForeground() {
    if (!hwnd()) {
        return;
    }
    if (IsIconic(hwnd())) {
        ShowWindow(hwnd(), SW_RESTORE);
    }
    SetForegroundWindow(hwnd());
}

void TopLevelWindow::GiveKeyboardTo(HWND control) {
    if (keptHidden_) {
        NoteKeyboard(hwnd(), control);
    } else {
        SetFocus(control);
    }
}

void TopLevelWindow::SetActivationHandler(std::function<void()> handler) {
    onActivation_ = std::move(handler);
}

void TopLevelWindow::SetClosedHandler(std::function<void()> handler) {
    onClosed_ = std::move(handler);
}

void TopLevelWindow::InitTopLevel(POINT anchor) {
    // The window has the DPI of the monitor that most of it lies on, so it goes there first, and
    // to the corner, where it has room for the size that it is given next. At a point near the
    // edge of the monitor, that size would have most of it lie on the next one: with another
    // scale there, its size and its place would be reckoned with the wrong one.
    const core::ScreenRect area = WorkAreaAt(anchor);
    SetWindowPos(hwnd(), nullptr, area.left, area.top, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    dpi_ = GetDpiForWindow(hwnd());
    icons_.Give(hwnd(), dpi_);
}

void TopLevelWindow::UpdateDpi() {
    dpi_ = GetDpiForWindow(hwnd());
}

void TopLevelWindow::GiveIcons() {
    icons_.Give(hwnd(), dpi_);
}

void TopLevelWindow::RefreshPalette() {
    palette_ = chrome::CurrentPalette();
    if (hwnd()) {
        // The title bar is left to Windows, which has a dark one of the tone of the bars.
        win::UseDarkTitleBar(hwnd(), palette_.dark);
    }
}

void TopLevelWindow::ShowOpened(int command, HWND keyboard) {
    NoteKeyboard(hwnd(), keyboard);
    ShowFramed(command, palette_.base);
    NoteKeyboard(hwnd(), nullptr);
}

void TopLevelWindow::Close() {
    if (closed_) {
        return;
    }
    closed_ = true;
    if (hwnd()) {
        ShowWindow(hwnd(), SW_HIDE);
    }
    if (onClosed_) {
        onClosed_();
    }
}

void TopLevelWindow::OnActivated(bool) {}

void TopLevelWindow::OnCloseRequested() {
    Close();
}

void TopLevelWindow::ApplyLanguage() {}

LRESULT TopLevelWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == strings::LanguageChangedMessage()) {
        ApplyLanguage();
        return 0;
    }
    if (message == win::TaskbarCreatedMessage() && message != 0) {
        // The taskbar may have another scale now, and only stretch the picture of the button.
        icons_.Give(hwnd(), dpi_);
        return 0;
    }
    switch (message) {
        case WM_ACTIVATE: {
            const bool active = LOWORD(wParam) != WA_INACTIVE;
            active_ = active;
            if (!active) {
                if (const HWND focus = GetFocus(); focus && IsChild(hwnd(), focus)) {
                    lastFocus_ = focus;
                }
            } else if (!HIWORD(wParam) && lastFocus_ && IsWindow(lastFocus_)) {
                SetFocus(lastFocus_);
            }
            OnActivated(active);
            if (onActivation_) {
                onActivation_();
            }
            return 0;
        }
        case WM_NCACTIVATE:
            // A window that opened behind the one in the foreground, as Windows wants it when
            // the user is busy elsewhere, has been the active one of its thread since then.
            // When the user brings it forward, it is told no WM_ACTIVATE again, only this. But
            // it is told the same when the user clicks the desktop, which shares the input queue
            // of the program: the window has the foreground for a moment, and then the desktop.
            // So the news waits until that moment is over.
            if (wParam && active_) {
                SetTimer(hwnd(), kForegroundTimer, kForegroundDelayMs, nullptr);
            }
            break;  // Windows draws the title
        case WM_TIMER:
            if (wParam == kForegroundTimer) {
                KillTimer(hwnd(), kForegroundTimer);
                if (onActivation_) {
                    onActivation_();
                }
                return 0;
            }
            break;
        case WM_WINDOWPOSCHANGED:
            // The taskbar activates a minimized window first and restores it then, and
            // nothing says WM_ACTIVATE after that. Whoever goes by the activation would
            // still take the window for a minimized one.
            if (const bool minimized = IsIconic(hwnd()) != FALSE; minimized != minimized_) {
                minimized_ = minimized;
                if (onActivation_) {
                    onActivation_();
                }
            }
            break;  // Windows goes on from here, to WM_SIZE and WM_MOVE
        case WM_CLOSE:
            OnCloseRequested();
            return 0;
        default:
            break;
    }
    return Window::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
