// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/window_icons.hpp"

#include <commctrl.h>

#include <utility>

namespace polarpins::win {
namespace {

// Where the icon comes from, which the program names once at the start.
struct Source {
    HMODULE program = nullptr;
    int id = 0;
};

Source& TheSource() {
    static Source source;
    return source;
}

UniqueIcon LoadSide(int side) {
    // A side between two frames, such as 28 at 175%, is made from the larger one, which
    // stays sharper than a smaller one stretched.
    const Source& source = TheSource();
    HICON icon = nullptr;
    if (FAILED(LoadIconWithScaleDown(source.program, MAKEINTRESOURCEW(source.id), side, side,
                                     &icon))) {
        return nullptr;
    }
    // At a system scale of 100%, the 32 pixels of SM_CXICON come as the icon that LoadIcon
    // shares: the same handle each time, which DestroyIcon leaves alone. A copy is a picture
    // of our own, and a new one each time.
    const UniqueIcon loaded(icon);
    return UniqueIcon(CopyIcon(loaded.get()));
}

}  // namespace

void WindowIcons::SetSource(HMODULE program, int id) {
    TheSource() = Source{program, id};
}

bool WindowIcons::Give(HWND window, UINT dpi) {
    if (TheSource().id == 0 || !window) {
        return false;
    }
    UniqueIcon smallIcon = LoadSide(GetSystemMetricsForDpi(SM_CXSMICON, dpi));
    UniqueIcon bigIcon = LoadSide(GetSystemMetricsForDpi(SM_CXICON, dpi));
    if (!smallIcon || !bigIcon) {
        return false;
    }
    SendMessageW(window, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(smallIcon.get()));
    SendMessageW(window, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(bigIcon.get()));
    // The old pictures go once the window has the new ones.
    small_ = std::move(smallIcon);
    big_ = std::move(bigIcon);
    return true;
}

}  // namespace polarpins::win
