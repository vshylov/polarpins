// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <memory>
#include <type_traits>

namespace polarpins::win {

struct HandleCloser {
    void operator()(HANDLE handle) const {
        if (handle) {
            CloseHandle(handle);
        }
    }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

struct MenuDestroyer {
    void operator()(HMENU menu) const {
        if (menu) {
            DestroyMenu(menu);
        }
    }
};
using UniqueMenu = std::unique_ptr<std::remove_pointer_t<HMENU>, MenuDestroyer>;

struct IconDestroyer {
    void operator()(HICON icon) const {
        if (icon) {
            DestroyIcon(icon);
        }
    }
};
using UniqueIcon = std::unique_ptr<std::remove_pointer_t<HICON>, IconDestroyer>;

struct GdiObjectDeleter {
    void operator()(HGDIOBJ object) const {
        if (object) {
            DeleteObject(object);
        }
    }
};
using UniqueFont = std::unique_ptr<std::remove_pointer_t<HFONT>, GdiObjectDeleter>;
using UniqueBrush = std::unique_ptr<std::remove_pointer_t<HBRUSH>, GdiObjectDeleter>;
using UniqueBitmap = std::unique_ptr<std::remove_pointer_t<HBITMAP>, GdiObjectDeleter>;

struct DcDeleter {
    void operator()(HDC dc) const {
        if (dc) {
            DeleteDC(dc);
        }
    }
};
using UniqueDc = std::unique_ptr<std::remove_pointer_t<HDC>, DcDeleter>;

struct AccelDestroyer {
    void operator()(HACCEL accel) const {
        if (accel) {
            DestroyAcceleratorTable(accel);
        }
    }
};
using UniqueAccel = std::unique_ptr<std::remove_pointer_t<HACCEL>, AccelDestroyer>;

struct ImageListDestroyer {
    void operator()(HIMAGELIST list) const {
        if (list) {
            ImageList_Destroy(list);
        }
    }
};
using UniqueImageList = std::unique_ptr<std::remove_pointer_t<HIMAGELIST>, ImageListDestroyer>;

struct CoTaskMemDeleter {
    void operator()(void* memory) const;
};
template <typename T = wchar_t>
using UniqueCoTaskMem = std::unique_ptr<T, CoTaskMemDeleter>;

// Selects a GDI object into a device context and restores the previous one on exit.
class ScopedSelectObject {
public:
    ScopedSelectObject(HDC dc, HGDIOBJ object)
        : dc_(dc), previous_(dc && object ? SelectObject(dc, object) : nullptr) {}
    ~ScopedSelectObject() {
        if (dc_ && previous_) {
            SelectObject(dc_, previous_);
        }
    }
    ScopedSelectObject(const ScopedSelectObject&) = delete;
    ScopedSelectObject& operator=(const ScopedSelectObject&) = delete;

private:
    HDC dc_;
    HGDIOBJ previous_;
};

}  // namespace polarpins::win
