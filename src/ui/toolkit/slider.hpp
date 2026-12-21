// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::ui {

// Gives a horizontal trackbar the look of the program's sliders: a thin track,
// filled up to a round thumb. The control keeps its messages, its keyboard and
// what it reports to screen readers. The painting and the mouse are replaced:
// a press anywhere moves the thumb there, and it then follows the pointer.
// The background comes from the parent's answer to WM_CTLCOLORSTATIC.
void StyleSlider(HWND trackbar);

}  // namespace polarpins::ui
