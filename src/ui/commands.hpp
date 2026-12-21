// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::ui {

// What the program can be asked to do with its photos and windows: by the menu of a photo, by
// the menu of the tray icon and by the Photo Manager. Each of them names a command as this
// list does, and the main window is told the same name, whoever asks.
//
// The smoke tests post commands to the main window of a program that they have started. They
// take the numbers from this list, so a new command can stand anywhere in it.
enum class Command : UINT {
    None = 0,
    AddPhotos = 100,
    PastePhotos,
    BringToFront,
    SendToBack,
    // Turns the grips of a photo, or of all photos, on if they were off, and off if they were
    // on. The Photo Manager knows what its selection has, and names one of the two below.
    ResizeAndRotate,
    Lock,
    Delete,
    Properties,
    Crop,
    PhotoManager,
    BackUpProfile,
    RestoreProfile,
    Options,
    Help,
    Close,
    DefaultStyle,
    // Of the Photo Manager only, for the photos that are selected there.
    ReturnToScreen,
    MakeSameAngle,
    MakeSameWidth,
    MakeSameHeight,
    MakeSameStyle,
    RandomizeAngle,
    RandomizeSize,
    RandomizePosition,
    EnableResizeRotate,
    DisableResizeRotate,
};

// The number of a command where Windows wants a number: for the item of a menu, the button of a
// toolbar and the key of a window. WM_COMMAND has 16 bits for it.
constexpr WORD CommandId(Command command) {
    return static_cast<WORD>(command);
}

// The numbers of the commands are below this one. A window whose menus have commands beside
// items that are its own business, as closing it is, numbers its own items from here on.
inline constexpr int kFirstOwnCommand = 200;
static_assert(CommandId(Command::DisableResizeRotate) < kFirstOwnCommand,
              "the last command of the list has to be below the numbers of the windows");

}  // namespace polarpins::ui
