// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/menus.hpp"

#include <initializer_list>

#include "ui/strings.hpp"
#include "win/handles.hpp"

namespace polarpins::ui {
namespace {

struct MenuItem {
    const wchar_t* text;  // nullptr makes a separator
    Command command = Command::None;
    bool checked = false;
};

constexpr MenuItem kSeparator{nullptr};

win::UniqueMenu BuildMenu(std::initializer_list<MenuItem> items) {
    win::UniqueMenu menu(CreatePopupMenu());
    if (!menu) {
        return menu;
    }
    for (const MenuItem& item : items) {
        if (!item.text) {
            AppendMenuW(menu.get(), MF_SEPARATOR, 0, nullptr);
            continue;
        }
        UINT flags = MF_STRING;
        if (item.command == Command::None) {
            flags |= MF_GRAYED;
        }
        if (item.checked) {
            flags |= MF_CHECKED;
        }
        AppendMenuW(menu.get(), flags, static_cast<UINT_PTR>(item.command), item.text);
    }
    return menu;
}

Command TrackMenu(HMENU menu, HWND owner, POINT point) {
    // A popup menu closes on an outside click only if its owner is in the foreground.
    SetForegroundWindow(owner);
    const BOOL command = TrackPopupMenu(
        menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
        point.x, point.y, 0, owner, nullptr);
    PostMessageW(owner, WM_NULL, 0, 0);
    return static_cast<Command>(command);
}

}  // namespace

win::UniqueMenu MakePhotoMenu(const MenuState& state) {
    win::UniqueMenu menu = BuildMenu({
        {strings::kPhotoAddPhotos, Command::AddPhotos},
        {strings::kPastePhotos, state.canPaste ? Command::PastePhotos : Command::None},
        kSeparator,
        {strings::kPhotoBringToFront, Command::BringToFront},
        {strings::kPhotoSendToBack, Command::SendToBack},
        kSeparator,
        {strings::kResizeAndRotate, Command::ResizeAndRotate, state.resizeAndRotate},
        {strings::kLockPhotos, Command::Lock, state.locked},
        kSeparator,
        {strings::kPhotoCrop, Command::Crop},
        {strings::kPhotoProperties, Command::Properties},
        kSeparator,
        {strings::kPhotoDelete, Command::Delete},
    });
    if (menu) {
        SetMenuDefaultItem(menu.get(), static_cast<UINT>(Command::ResizeAndRotate), FALSE);
    }
    return menu;
}

Command ShowPhotoMenu(HWND owner, POINT screenPoint, const MenuState& state) {
    const win::UniqueMenu menu = MakePhotoMenu(state);
    if (!menu) {
        return Command::None;
    }

    // Keep the keyboard where it was: photos are part of the desktop.
    const HWND previous = GetForegroundWindow();
    const Command command = TrackMenu(menu.get(), owner, screenPoint);
    if (previous && previous != owner) {
        SetForegroundWindow(previous);
    }
    return command;
}

win::UniqueMenu MakeTrayMenu(const MenuState& state) {
    win::UniqueMenu menu = BuildMenu({
        {strings::kTrayPhotoManager, Command::PhotoManager},
        kSeparator,
        {strings::kTrayAddPhotos, Command::AddPhotos},
        {strings::kPastePhotos, state.canPaste ? Command::PastePhotos : Command::None},
        kSeparator,
        {strings::kResizeAndRotate, Command::ResizeAndRotate, state.resizeAndRotate},
        {strings::kLockPhotos, Command::Lock, state.locked},
        kSeparator,
        {strings::kTrayDefaultStyle, Command::DefaultStyle},
        {strings::kTrayOptions, Command::Options},
        {strings::kTrayHelp, Command::Help},
        kSeparator,
        {strings::kTrayClose, Command::Close},
    });
    if (menu) {
        SetMenuDefaultItem(menu.get(), static_cast<UINT>(Command::PhotoManager), FALSE);
    }
    return menu;
}

Command ShowTrayMenu(HWND owner, POINT screenPoint, const MenuState& state) {
    const win::UniqueMenu menu = MakeTrayMenu(state);
    if (!menu) {
        return Command::None;
    }
    return TrackMenu(menu.get(), owner, screenPoint);
}

}  // namespace polarpins::ui
