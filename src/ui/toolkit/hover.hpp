// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::ui {

// Lets a control that its owner draws show the pointer over it, which the
// system tells such a control nothing about: the control is redrawn when the
// pointer comes and when it goes, and IsHovered tells the painter which it is.
void TrackHover(HWND control);
bool IsHovered(HWND control);

}  // namespace polarpins::ui
