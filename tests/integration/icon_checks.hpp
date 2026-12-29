// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <cstdint>
#include <set>
#include <utility>
#include <vector>

namespace polarpins::test {

// The pixels of every image in the list, premultiplied BGRA.
inline std::vector<std::vector<std::uint32_t>> ImagesOf(HIMAGELIST list) {
    std::vector<std::vector<std::uint32_t>> images;
    const int count = ImageList_GetImageCount(list);
    for (int i = 0; i < count; ++i) {
        IMAGEINFO info{};
        BITMAP bitmap{};
        if (!ImageList_GetImageInfo(list, i, &info) ||
            !GetObjectW(info.hbmImage, sizeof(bitmap), &bitmap)) {
            images.emplace_back();
            continue;
        }
        BITMAPINFO format{};
        format.bmiHeader.biSize = sizeof(format.bmiHeader);
        format.bmiHeader.biWidth = bitmap.bmWidth;
        format.bmiHeader.biHeight = -bitmap.bmHeight;
        format.bmiHeader.biPlanes = 1;
        format.bmiHeader.biBitCount = 32;
        format.bmiHeader.biCompression = BI_RGB;
        std::vector<std::uint32_t> all(static_cast<size_t>(bitmap.bmWidth) * bitmap.bmHeight);
        const HDC dc = GetDC(nullptr);
        GetDIBits(dc, info.hbmImage, 0, static_cast<UINT>(bitmap.bmHeight), all.data(), &format,
                  DIB_RGB_COLORS);
        ReleaseDC(nullptr, dc);
        std::vector<std::uint32_t> image;
        for (LONG y = info.rcImage.top; y < info.rcImage.bottom; ++y) {
            for (LONG x = info.rcImage.left; x < info.rcImage.right; ++x) {
                image.push_back(all[static_cast<size_t>(y) * bitmap.bmWidth + x]);
            }
        }
        images.push_back(std::move(image));
    }
    return images;
}

// The icon that a window shows on its title bar (ICON_SMALL) or gives its taskbar
// button (ICON_BIG).
inline HICON WindowIcon(HWND window, WPARAM which) {
    return reinterpret_cast<HICON>(SendMessageW(window, WM_GETICON, which, 0));
}

// The icon that every window of the class of this one has if it does not name another (GCLP_HICON,
// GCLP_HICONSM). The taskbar takes it when a window does not answer in time.
inline HICON ClassIcon(HWND window, int which) {
    return reinterpret_cast<HICON>(GetClassLongPtrW(window, which));
}

// The width of the picture of an icon, or 0 without one.
inline int IconSide(HICON icon) {
    ICONINFO info{};
    if (!icon || !GetIconInfo(icon, &info)) {
        return 0;
    }
    BITMAP bitmap{};
    const int side = GetObjectW(info.hbmColor, sizeof(bitmap), &bitmap) ? bitmap.bmWidth : 0;
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);
    return side;
}

// Whether a window has the small and the big icon for its scale.
inline bool HasIconsForItsScale(HWND window) {
    const UINT dpi = GetDpiForWindow(window);
    return IconSide(WindowIcon(window, ICON_SMALL)) == GetSystemMetricsForDpi(SM_CXSMICON, dpi) &&
           IconSide(WindowIcon(window, ICON_BIG)) == GetSystemMetricsForDpi(SM_CXICON, dpi);
}

// The number of the icon that Explorer shows for a program file, which is the first one in it, or
// 0 if there is none or it has a name in place of a number.
inline int FirstIcon(HMODULE file) {
    int first = 0;
    EnumResourceNamesW(
        file, RT_GROUP_ICON,
        [](HMODULE, LPCWSTR, LPWSTR name, LONG_PTR result) -> BOOL {
            if (IS_INTRESOURCE(name)) {
                *reinterpret_cast<int*>(result) = LOWORD(reinterpret_cast<ULONG_PTR>(name));
            }
            return FALSE;
        },
        reinterpret_cast<LONG_PTR>(&first));
    return first;
}

// The sizes of the frames that an icon in a program file has.
inline std::set<int> FrameSizes(HMODULE file, int id) {
    std::set<int> sizes;
    const HRSRC found = FindResourceW(file, MAKEINTRESOURCEW(id), RT_GROUP_ICON);
    const HGLOBAL loaded = found ? LoadResource(file, found) : nullptr;
    const auto* bytes = loaded ? static_cast<const std::uint8_t*>(LockResource(loaded)) : nullptr;
    if (!bytes) {
        return sizes;
    }
    // Six bytes that end with the count, then fourteen for each frame, its width first.
    const DWORD length = SizeofResource(file, found);
    const DWORD count = bytes[4] | static_cast<DWORD>(bytes[5]) << 8;
    for (DWORD i = 0; i < count && 6 + 14 * (i + 1) <= length; ++i) {
        const int width = bytes[6 + 14 * i];
        sizes.insert(width == 0 ? 256 : width);
    }
    return sizes;
}

}  // namespace polarpins::test
