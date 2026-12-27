// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/keyboard.hpp"

namespace polarpins::ui {
namespace {

// A property of the top-level window. Windows takes it away with the window.
constexpr wchar_t kNotedControl[] = L"PolarPins.KeyboardPlace";

}  // namespace

bool HasKeyboard(HWND control) {
    if (!control) {
        return false;
    }
    if (GetFocus() == control) {
        return true;
    }
    const HWND window = GetAncestor(control, GA_ROOT);
    return window && GetPropW(window, kNotedControl) == control;
}

void NoteKeyboard(HWND window, HWND control) {
    if (!window) {
        return;
    }
    if (control) {
        SetPropW(window, kNotedControl, control);
    } else {
        RemovePropW(window, kNotedControl);
    }
}

}  // namespace polarpins::ui
