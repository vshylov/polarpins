// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "win/window.hpp"

namespace polarpins::win {

// Keeps the mouse wheel with one window while a key is held. The system gives
// the wheel to the window under the pointer, and a window that the wheel turns
// or shrinks may slip away from there. The rest would go to what it uncovers:
// the desktop, for one, resizes its icons when the wheel is rolled with Ctrl.
// So a small window that cannot be seen lies under the pointer meanwhile and
// passes the wheel on. The mouse cannot be captured over the windows of other
// programs without a button pressed, and a low-level hook missed some rolls.
class WheelGrab final : public Window {
public:
    // The keyboard and the mouse. Tests have their own.
    struct Input {
        bool (*isKeyHeld)(int key);
        POINT (*pointer)();
    };

    WheelGrab();
    explicit WheelGrab(const Input& input) : input_(input) {}

    // From now on the window gets every WM_MOUSEWHEEL that is rolled with the
    // pointer no farther than `reach` from this point of the screen, until the
    // key is released or the pointer goes farther away. To follow a hand that
    // is not quite still, take the wheel again on each message. Without the
    // key held this lets the wheel go.
    void Take(HWND window, int key, POINT center, int reach);
    void Release() { Destroy(); }
    bool active() const { return hwnd() != nullptr; }

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    bool Create();
    bool IsNeeded() const;
    void PassPress(UINT message, WPARAM wParam, LPARAM lParam);

    Input input_;
    HWND window_ = nullptr;
    int key_ = 0;
};

}  // namespace polarpins::win
