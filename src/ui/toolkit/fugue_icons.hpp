// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <span>

#include "win/handles.hpp"

namespace polarpins::ui {

// Icons from the Fugue set, built into the executable as 16 and 32 pixel files
// (see resources/icons/fugue).
enum class FugueIcon {
    None,
    FolderOpenSlide,
    ClipboardPasteImage,
    Property,
    ImageCrop,
    CrossScript,
    DocumentCopy,
    LayerRotateLeft,
    LayerRotate,
    Tick,
    Back,
    Forward,
    Home,
    Binocular,
    FindNext,
    FindPrevious,
    Book,
    Page,
};

// An image list with the icons at size x size physical pixels, in the given
// order. An icon that cannot be read stays transparent, so the indexes still
// match. Needs COM on the calling thread.
win::UniqueImageList CreateFugueImageList(std::span<const FugueIcon> icons, int size);

// The same list with every icon reduced to its shape in one color.
win::UniqueImageList CreateFugueSilhouetteList(std::span<const FugueIcon> icons, int size,
                                               COLORREF color);

}  // namespace polarpins::ui
