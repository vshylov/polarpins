// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <span>

#include "win/handles.hpp"

namespace polarpins::ui {

// The icons of the toolbars and of the contents of the help: frames of the program's own
// drawings that are built into the executable, one for each size (see
// resources/icons/toolbar).
enum class ToolbarIcon {
    None,
    AddPhotos,
    Paste,
    Properties,
    Crop,
    Delete,
    Copy,
    RotateLeft,
    RotateRight,
    Apply,
    Back,
    Forward,
    Home,
    Search,
    FindNext,
    FindPrevious,
    Book,
    Page,
};

// An image list with the icons at size x size physical pixels, in the given
// order. An icon that cannot be read stays transparent, so the indexes still
// match. Needs COM on the calling thread.
win::UniqueImageList CreateToolbarImageList(std::span<const ToolbarIcon> icons, int size);

// The same list with every icon reduced to its shape in one color.
win::UniqueImageList CreateToolbarSilhouetteList(std::span<const ToolbarIcon> icons, int size,
                                                 COLORREF color);

// The same list with every icon in one color, the clearer the darker the icon is there, so
// that an icon that is filled all over still shows what is in it. For a dark ground.
win::UniqueImageList CreateToolbarShadeList(std::span<const ToolbarIcon> icons, int size,
                                            COLORREF color);

// What a disabled button shows: its icon as the toolbar grays it, or a picture in one color,
// which is the shape of the icon or its shade.
enum class DisabledIcons { GrayedByToolbar, Silhouettes, Shades };

// The two lists of a toolbar. The second one is null where the toolbar grays the icons.
struct ToolbarLists {
    win::UniqueImageList images;
    win::UniqueImageList disabled;
};

// Both lists at once, as the three functions above make them, with each frame decoded once.
ToolbarLists CreateToolbarLists(std::span<const ToolbarIcon> icons, int size,
                                DisabledIcons disabled, COLORREF color);

}  // namespace polarpins::ui
