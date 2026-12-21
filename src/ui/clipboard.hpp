// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <shellapi.h>

#include <string>
#include <vector>

#include "core/pixel_buffer.hpp"

namespace polarpins::ui {

// Paths from a drop or the clipboard, keeping only supported picture formats.
std::vector<std::wstring> ReadPictureFiles(HDROP drop);

bool ClipboardHasPictures(HWND owner);
bool ClipboardHasBitmap();
std::vector<std::wstring> ReadClipboardFiles(HWND owner);

// The clipboard bitmap as opaque pixels. Returns an empty buffer on failure.
core::PixelBuffer ReadClipboardBitmap(HWND owner);

// The pixels of a bitmap, all opaque. Empty if it has none, or if there is no memory for them.
core::PixelBuffer BitmapPixels(HBITMAP bitmap) noexcept;

// Puts the pixels on the clipboard as an opaque bitmap.
bool WriteClipboardBitmap(HWND owner, const core::PixelBuffer& image);

}  // namespace polarpins::ui
