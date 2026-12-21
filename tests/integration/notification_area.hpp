// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <shellapi.h>

#include <cstdint>
#include <vector>

namespace polarpins::test {

// A notification area that answers as Explorer's does: it adds an icon that it does not have,
// changes one that it has, and refuses the rest. One that refuses everything stands for a
// taskbar that is not there yet.
struct NotificationArea {
    bool refuses = false;
    bool hasIcon = false;
    HICON picture = nullptr;
    UINT version = 0;
    int calls = 0;
};

// The one that TakeNotifyIcon answers for. A test starts with a new one.
inline NotificationArea g_notificationArea;

// In place of Shell_NotifyIconW.
inline BOOL WINAPI TakeNotifyIcon(DWORD message, PNOTIFYICONDATAW data) {
    NotificationArea& area = g_notificationArea;
    ++area.calls;
    if (area.refuses) {
        return FALSE;
    }
    switch (message) {
        case NIM_ADD:
            if (area.hasIcon) {
                return FALSE;
            }
            area.hasIcon = true;
            area.picture = data->hIcon;
            return TRUE;
        case NIM_MODIFY:
            if (!area.hasIcon) {
                return FALSE;
            }
            if (data->uFlags & NIF_ICON) {
                area.picture = data->hIcon;
            }
            return TRUE;
        case NIM_SETVERSION:
            area.version = data->uVersion;
            return area.hasIcon ? TRUE : FALSE;
        case NIM_DELETE:
            if (!area.hasIcon) {
                return FALSE;
            }
            area = NotificationArea{};
            return TRUE;
        default:
            return FALSE;
    }
}

// The window that an icon reports to, which hears nothing in these tests.
class IconOwner {
public:
    IconOwner()
        : hwnd_(CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr,
                                nullptr)) {}
    ~IconOwner() { DestroyWindow(hwnd_); }
    IconOwner(const IconOwner&) = delete;
    IconOwner& operator=(const IconOwner&) = delete;

    HWND get() const { return hwnd_; }

private:
    HWND hwnd_;
};

// What the taskbar would get: the side of the picture, and the color of its first fully
// opaque pixel as 0xRRGGBB.
struct IconPicture {
    int side = 0;
    std::uint32_t ink = 0;
};

inline IconPicture Examine(HICON icon) {
    IconPicture picture;
    ICONINFO info{};
    if (!icon || !GetIconInfo(icon, &info)) {
        return picture;
    }
    BITMAP bitmap{};
    if (GetObjectW(info.hbmColor, sizeof(bitmap), &bitmap) && bitmap.bmWidth == bitmap.bmHeight) {
        picture.side = bitmap.bmWidth;
        BITMAPINFO format{};
        format.bmiHeader.biSize = sizeof(format.bmiHeader);
        format.bmiHeader.biWidth = bitmap.bmWidth;
        format.bmiHeader.biHeight = -bitmap.bmHeight;
        format.bmiHeader.biPlanes = 1;
        format.bmiHeader.biBitCount = 32;
        format.bmiHeader.biCompression = BI_RGB;
        std::vector<std::uint32_t> pixels(static_cast<size_t>(bitmap.bmWidth) * bitmap.bmHeight);
        const HDC dc = GetDC(nullptr);
        GetDIBits(dc, info.hbmColor, 0, static_cast<UINT>(bitmap.bmHeight), pixels.data(), &format,
                  DIB_RGB_COLORS);
        ReleaseDC(nullptr, dc);
        for (const std::uint32_t pixel : pixels) {
            if (pixel >> 24 == 0xFF) {
                picture.ink = pixel & 0xFFFFFF;
                break;
            }
        }
    }
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);
    return picture;
}

}  // namespace polarpins::test
