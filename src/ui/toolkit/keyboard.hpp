// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::ui {

// Whether a control is drawn as the one that has the keyboard. It is if it has it, and also if
// its window is kept hidden for a picture (TopLevelWindow::KeepHidden) and it is the control
// that would have it: such a window must not take the keyboard from the window that the user
// works in, and its picture shows it as the user sees it after opening it. The same holds for a
// window that draws itself just before it is shown (TopLevelWindow::ShowOpened).
bool HasKeyboard(HWND control);

// Notes the control of a top-level window that is drawn as if it had the keyboard, or none.
void NoteKeyboard(HWND window, HWND control);

}  // namespace polarpins::ui
