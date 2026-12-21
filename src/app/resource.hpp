// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

// The resource scripts include this file, and rc.exe reads all of a file that does not end in .h
// or .c: put nothing here but #define lines and comments.

// The application icon comes first: Explorer shows the first icon of a program.
#define IDI_APP 101
// The notification area icon in white, for a dark taskbar, and in near black, for a light one.
#define IDI_TRAY_ON_DARK 102
#define IDI_TRAY_ON_LIGHT 103
