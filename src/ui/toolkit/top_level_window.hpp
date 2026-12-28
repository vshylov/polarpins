// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <functional>

#include "core/window_placement.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/window.hpp"
#include "win/window_icons.hpp"

namespace polarpins::ui {

// The work area of the monitor with the point, or of the nearest one.
core::ScreenRect WorkAreaAt(POINT point);

// Shared lifecycle, DPI scaling, icon, focus-restoration and activation handling
// for top-level windows (SdiWindow and DialogWindow).
class TopLevelWindow : public win::Window {
public:
    void BringToForeground();
    bool closed() const { return closed_; }

    // For a picture of the window (ui/window_picture.hpp). Call it before the window opens: it
    // is made and laid out as ever, but it is never shown, brought to the foreground or given
    // the keyboard, so it takes nothing from the window that the user works in. The control
    // that would have the keyboard is drawn as if it had it (HasKeyboard).
    void KeepHidden() { keptHidden_ = true; }
    bool keptHidden() const { return keptHidden_; }
    // Whether Windows last told the window that it is the active one. For a moment after it
    // has told the window that it is not, GetForegroundWindow can still name the window: the
    // thread of the window that takes over notes it only when this one has answered, and
    // that is another thread when the desktop takes over, which shares the input queue of the
    // photos. A window that is asked about the foreground is asked this as well.
    bool active() const { return active_; }

    // Runs whenever this window is activated or deactivated, and when it is minimized or
    // comes back from that. Also a moment after it has come to the foreground though it was
    // the active one of its thread before.
    void SetActivationHandler(std::function<void()> handler);
    // Runs once when the window has closed. The object may be destroyed only later.
    void SetClosedHandler(std::function<void()> handler);

protected:
    TopLevelWindow() = default;

    // Places the new window in the corner of the work area at the anchor point, so it picks up
    // that monitor's DPI and keeps it as it grows, and assigns the program icons for that scale.
    void InitTopLevel(POINT anchor);
    void UpdateDpi();
    void GiveIcons();
    void RefreshPalette();

    // Shows the window for the first time, laid out and in its place. The control that gets the
    // keyboard next is drawn as the one that has it from the beginning.
    void ShowOpened(int command, HWND keyboard);

    // Hides the window and reports it as closed.
    void Close();

    // Gives a control of the window the keyboard. A window that is kept hidden only notes it.
    void GiveKeyboardTo(HWND control);

    // The control that gets the keyboard when the window is shown.
    void SetInitialFocus(HWND control) { lastFocus_ = control; }
    HWND lastFocus() const { return lastFocus_; }

    int Px(int logical) const { return MulDiv(logical, static_cast<int>(dpi_), 96); }
    int ToLogical(int physical) const { return MulDiv(physical, 96, static_cast<int>(dpi_)); }
    UINT dpi() const { return dpi_; }
    const chrome::Palette& palette() const { return palette_; }

    virtual void OnActivated(bool active);
    virtual void OnCloseRequested();
    virtual void ApplyLanguage();

    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    std::function<void()> onActivation_;
    std::function<void()> onClosed_;
    chrome::Palette palette_;
    HWND lastFocus_ = nullptr;
    UINT dpi_ = USER_DEFAULT_SCREEN_DPI;
    win::WindowIcons icons_;
    bool closed_ = false;
    bool keptHidden_ = false;
    bool active_ = false;
    bool minimized_ = false;
};

}  // namespace polarpins::ui
