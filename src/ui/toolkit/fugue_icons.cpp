// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/fugue_icons.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <format>
#include <string>
#include <vector>

#include "core/icon_scaling.hpp"
#include "core/pixel_buffer.hpp"
#include "render/svg_painter.hpp"
#include "win/content.hpp"

namespace polarpins::ui {
namespace {

// The drawings are TOOL<grid>_<stem>, see resources/content.rc. A stem names the button that
// the icon is for.
const wchar_t* ResourceStem(FugueIcon icon) {
    // clang-format off: a table, with an icon in each line
    switch (icon) {
        case FugueIcon::FolderOpenSlide: return L"ADD_PHOTOS";
        case FugueIcon::ClipboardPasteImage: return L"PASTE";
        case FugueIcon::Property: return L"PROPERTIES";
        case FugueIcon::ImageCrop: return L"CROP";
        case FugueIcon::CrossScript: return L"DELETE";
        case FugueIcon::DocumentCopy: return L"COPY";
        case FugueIcon::LayerRotateLeft: return L"ROTATE_LEFT";
        case FugueIcon::LayerRotate: return L"ROTATE_RIGHT";
        case FugueIcon::Tick: return L"APPLY";
        case FugueIcon::Back: return L"BACK";
        case FugueIcon::Forward: return L"FORWARD";
        case FugueIcon::Home: return L"HOME";
        case FugueIcon::Binocular: return L"SEARCH";
        case FugueIcon::FindNext: return L"FIND_NEXT";
        case FugueIcon::FindPrevious: return L"FIND_PREVIOUS";
        case FugueIcon::Book: return L"BOOK";
        case FugueIcon::Page: return L"PAGE";
        case FugueIcon::None: break;
    }
    // clang-format on
    return nullptr;
}

// An icon is drawn at its size from the drawing whose grid fits that size, so that its edges
// lie on whole pixels wherever a grid goes into the size.
core::PixelBuffer RenderIcon(const render::SvgPainter& painter, FugueIcon icon, int size) {
    const wchar_t* stem = ResourceStem(icon);
    if (!stem) {
        return {};
    }
    const auto drawing = win::FindContent(std::format(L"TOOL{}_{}", core::IconGridFor(size), stem));
    return drawing ? painter.Draw(*drawing, size, size) : core::PixelBuffer{};
}

win::UniqueBitmap ToBitmap(core::PixelBuffer image, int size) {
    if (image.width != size || image.height != size) {
        // An image list draws a bitmap without any alpha as opaque black, so the
        // place of a missing icon gets one almost invisible pixel.
        image = {size, size, std::vector<std::uint32_t>(static_cast<size_t>(size) * size, 0)};
        image.pixels.front() = 0x01000000u;
    }
    // An image list multiplies the colors of what it is given by their opacity. Pixels that
    // are premultiplied already would get darker edges from that.
    image = core::StraightAlpha(std::move(image));
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = size;
    info.bmiHeader.biHeight = -size;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    win::UniqueBitmap bitmap(CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0));
    if (bitmap) {
        std::memcpy(bits, image.pixels.data(), image.pixels.size() * sizeof(std::uint32_t));
    }
    return bitmap;
}

win::UniqueImageList EmptyList(int size, size_t count) {
    return win::UniqueImageList(
        ImageList_Create(size, size, ILC_COLOR32, static_cast<int>(count), 1));
}

void Add(const win::UniqueImageList& list, core::PixelBuffer pixels, int size) {
    if (const win::UniqueBitmap bitmap = ToBitmap(std::move(pixels), size)) {
        ImageList_Add(list.get(), bitmap.get(), nullptr);
    }
}

// The lists of the icons in their colors, if they are wanted, and in one color as `disabled`
// says. Drawing takes most of the time, so each icon is drawn once for both.
FugueLists BuildLists(std::span<const FugueIcon> icons, int size, bool colors,
                      DisabledIcons disabled, COLORREF color) {
    size = std::max(size, 1);
    FugueLists lists;
    if (colors) {
        lists.images = EmptyList(size, icons.size());
    }
    if (disabled != DisabledIcons::GrayedByToolbar) {
        lists.disabled = EmptyList(size, icons.size());
    }
    const core::Color ink{255, GetRValue(color), GetGValue(color), GetBValue(color)};
    const render::SvgPainter painter;
    for (const FugueIcon icon : icons) {
        core::PixelBuffer pixels = RenderIcon(painter, icon, size);
        if (lists.disabled) {
            Add(lists.disabled,
                disabled == DisabledIcons::Shades ? core::MakeShade(pixels, ink)
                                                  : core::MakeSilhouette(pixels, ink),
                size);
        }
        if (lists.images) {
            Add(lists.images, std::move(pixels), size);
        }
    }
    return lists;
}

}  // namespace

FugueLists CreateFugueLists(std::span<const FugueIcon> icons, int size, DisabledIcons disabled,
                            COLORREF color) {
    return BuildLists(icons, size, true, disabled, color);
}

win::UniqueImageList CreateFugueImageList(std::span<const FugueIcon> icons, int size) {
    return BuildLists(icons, size, true, DisabledIcons::GrayedByToolbar, 0).images;
}

win::UniqueImageList CreateFugueSilhouetteList(std::span<const FugueIcon> icons, int size,
                                               COLORREF color) {
    return BuildLists(icons, size, false, DisabledIcons::Silhouettes, color).disabled;
}

win::UniqueImageList CreateFugueShadeList(std::span<const FugueIcon> icons, int size,
                                          COLORREF color) {
    return BuildLists(icons, size, false, DisabledIcons::Shades, color).disabled;
}

}  // namespace polarpins::ui
