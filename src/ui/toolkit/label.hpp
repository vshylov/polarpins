// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::ui {

// A static control embosses its text while it is disabled: it draws the text
// without smoothing, in the shadow color of the system with a light copy a
// pixel lower, whatever colors its parent sets. A label styled here draws a
// disabled text itself, smooth, where the control would put it, in
// chrome::DisabledText, and on the background that the parent gives it with
// WM_CTLCOLORSTATIC. While it is enabled the control draws it as before.
void StyleLabel(HWND label);

}  // namespace polarpins::ui
