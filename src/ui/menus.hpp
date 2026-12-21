// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "ui/commands.hpp"

namespace polarpins::ui {

struct MenuState {
    bool resizeAndRotate = false;
    bool locked = false;
    bool canPaste = false;
};

// Both menus are modal and return the chosen command, or Command::None.
Command ShowPhotoMenu(HWND owner, POINT screenPoint, const MenuState& state);
Command ShowTrayMenu(HWND owner, POINT screenPoint, const MenuState& state);

}  // namespace polarpins::ui
