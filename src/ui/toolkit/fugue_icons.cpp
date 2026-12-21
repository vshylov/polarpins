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
#include "render/image_codec.hpp"
#include "win/content.hpp"

namespace polarpins::ui {
namespace {

// The sizes of the built-in files.
constexpr int kSmallSize = 16;
constexpr int kLargeSize = 32;

// Resource names are FUGUE16_<stem> and FUGUE32_<stem>, see resources/content.rc.
const wchar_t* ResourceStem(FugueIcon icon) {
    // clang-format off: a table, with an icon in each line
    switch (icon) {
        case FugueIcon::FolderOpenSlide: return L"FOLDER_OPEN_SLIDE";
        case FugueIcon::ClipboardPasteImage: return L"CLIPBOARD_PASTE_IMAGE";
        case FugueIcon::Property: return L"PROPERTY";
        case FugueIcon::ImageCrop: return L"IMAGE_CROP";
        case FugueIcon::CrossScript: return L"CROSS_SCRIPT";
        case FugueIcon::DocumentCopy: return L"DOCUMENT_COPY";
        case FugueIcon::LayerRotateLeft: return L"LAYER_ROTATE_LEFT";
        case FugueIcon::LayerRotate: return L"LAYER_ROTATE";
        case FugueIcon::Tick: return L"TICK";
        case FugueIcon::Back: return L"ARROW_180";
        case FugueIcon::Forward: return L"ARROW";
        case FugueIcon::Home: return L"HOME";
        case FugueIcon::Binocular: return L"BINOCULAR";
        case FugueIcon::FindNext: return L"ARROW_315_MEDIUM";
        case FugueIcon::FindPrevious: return L"ARROW_135_MEDIUM";
        case FugueIcon::Book: return L"BOOK_BOOKMARK";
        case FugueIcon::Page: return L"BLUE_DOCUMENT_BOOKMARK";
        case FugueIcon::None: break;
    }
    // clang-format on
    return nullptr;
}

core::PixelBuffer DecodeFile(render::ImageCodec& codec, FugueIcon icon, int fileSize) {
    const wchar_t* stem = ResourceStem(icon);
    if (!stem) {
        return {};
    }
    const auto bytes = win::FindContent(std::format(L"FUGUE{}_{}", fileSize, stem));
    if (!bytes) {
        return {};
    }
    core::PixelBuffer image = codec.DecodeBytes(*bytes);
    return image.width == fileSize && image.height == fileSize ? image : core::PixelBuffer{};
}

// The 16 pixel file is shown only at its own size. Every other size is made
// from the 32 pixel file, which keeps the edges smooth on large scales.
core::PixelBuffer RenderIcon(render::ImageCodec& codec, FugueIcon icon, int size) {
    if (size == kSmallSize) {
        // Not named "small": rpcndr.h defines that as a macro.
        if (core::PixelBuffer exact = DecodeFile(codec, icon, kSmallSize); !exact.empty()) {
            return exact;
        }
    }
    core::PixelBuffer source = DecodeFile(codec, icon, kLargeSize);
    if (source.empty()) {
        source = DecodeFile(codec, icon, kSmallSize);
    }
    return core::ResampleIcon(source, size, size);
}

win::UniqueBitmap ToBitmap(core::PixelBuffer image, int size) {
    if (image.width != size || image.height != size) {
        // An image list draws a bitmap without any alpha as opaque black, so the
        // place of a missing icon gets one almost invisible pixel.
        image = {size, size, std::vector<std::uint32_t>(static_cast<size_t>(size) * size, 0)};
        image.pixels.front() = 0x01000000u;
    }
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

win::UniqueImageList BuildList(std::span<const FugueIcon> icons, int size,
                               const COLORREF* silhouette) {
    size = std::max(size, 1);
    win::UniqueImageList images(
        ImageList_Create(size, size, ILC_COLOR32, static_cast<int>(icons.size()), 1));
    if (!images) {
        return nullptr;
    }
    render::ImageCodec codec;
    for (const FugueIcon icon : icons) {
        core::PixelBuffer pixels = codec.ok() ? RenderIcon(codec, icon, size) : core::PixelBuffer{};
        if (silhouette) {
            pixels = core::MakeSilhouette(
                std::move(pixels),
                {255, GetRValue(*silhouette), GetGValue(*silhouette), GetBValue(*silhouette)});
        }
        if (const win::UniqueBitmap bitmap = ToBitmap(std::move(pixels), size)) {
            ImageList_Add(images.get(), bitmap.get(), nullptr);
        }
    }
    return images;
}

}  // namespace

win::UniqueImageList CreateFugueImageList(std::span<const FugueIcon> icons, int size) {
    return BuildList(icons, size, nullptr);
}

win::UniqueImageList CreateFugueSilhouetteList(std::span<const FugueIcon> icons, int size,
                                               COLORREF color) {
    return BuildList(icons, size, &color);
}

}  // namespace polarpins::ui
