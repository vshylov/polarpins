// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "ui/toolkit/chrome.hpp"

namespace polarpins::ui {

// Paints a window's menu bar in the colors of the frame.
//
// The system has no documented way to recolor a themed menu bar: the brush
// of MENUINFO is ignored there. So this answers the messages with which the
// theme engine itself asks a window to draw its menu bar. They are not
// documented, but have kept their form since Windows Vista. If a later
// system stops sending them, the menu bar merely keeps its standard look.
//
// Give it every message of the frame. It returns true once it has handled one.
bool PaintMenuBar(HWND window, UINT message, LPARAM lParam, const chrome::Palette& palette,
                  UINT dpi, LRESULT& result);

}  // namespace polarpins::ui
