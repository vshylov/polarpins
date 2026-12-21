// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <shellscalingapi.h>

#include <cmath>
#include <utility>
#include <vector>

#include "core/placement.hpp"
#include "import_table.hpp"

namespace polarpins::test {

// The displays that Windows lists, as win::EnumerateMonitors and win::EnumerateWorkAreas ask
// for them. A test cannot give the computer another display or another scale. While this
// lives, the code of the program that is linked into the test program is told of the displays
// that the test has named last, the first of them as the primary one, each with a work area
// that is the whole of it.
//
// Only the list is another one. Which display a point or a window is on, the code still asks
// Windows, which knows the real ones alone. Only one at a time, and on one thread.
class StandInDisplays {
public:
    explicit StandInDisplays(std::vector<core::MonitorBounds> displays) {
        displays_ = std::move(displays);
        list_ = ExchangeImport("EnumDisplayMonitors", reinterpret_cast<void*>(&List));
        info_ = ExchangeImport("GetMonitorInfoW", reinterpret_cast<void*>(&Info));
        dpi_ = ExchangeImport("GetDpiForMonitor", reinterpret_cast<void*>(&Dpi));
    }
    ~StandInDisplays() {
        PutBack("EnumDisplayMonitors", list_);
        PutBack("GetMonitorInfoW", info_);
        PutBack("GetDpiForMonitor", dpi_);
        displays_.clear();
    }
    StandInDisplays(const StandInDisplays&) = delete;
    StandInDisplays& operator=(const StandInDisplays&) = delete;

    // False if the test program has no place for one of the functions. Then the code is told
    // of the real displays, or of a mix.
    bool placed() const { return list_ && info_ && dpi_; }
    // The displays have changed.
    void Set(std::vector<core::MonitorBounds> displays) const { displays_ = std::move(displays); }

private:
    // Handles that Windows gives to no display.
    static constexpr INT_PTR kFirstHandle = 0x5D150000;

    static void PutBack(const char* function, void*& original) {
        if (original) {
            ExchangeImport(function, original);
            original = nullptr;
        }
    }
    static const core::MonitorBounds* Named(HMONITOR monitor) {
        const INT_PTR index = reinterpret_cast<INT_PTR>(monitor) - kFirstHandle;
        return index >= 0 && index < static_cast<INT_PTR>(displays_.size())
                   ? &displays_[static_cast<size_t>(index)]
                   : nullptr;
    }
    static RECT RectOf(const core::MonitorBounds& display) {
        return {display.x, display.y, display.x + display.width, display.y + display.height};
    }

    static BOOL WINAPI List(HDC, LPCRECT, MONITORENUMPROC each, LPARAM data) {
        for (size_t i = 0; i < displays_.size(); ++i) {
            RECT bounds = RectOf(displays_[i]);
            const auto handle = reinterpret_cast<HMONITOR>(kFirstHandle + static_cast<INT_PTR>(i));
            if (!each(handle, nullptr, &bounds, data)) {
                break;
            }
        }
        return TRUE;
    }
    static BOOL WINAPI Info(HMONITOR monitor, LPMONITORINFO info) {
        const core::MonitorBounds* const display = Named(monitor);
        if (!display) {
            using Real = BOOL(WINAPI*)(HMONITOR, LPMONITORINFO);
            return reinterpret_cast<Real>(info_)(monitor, info);
        }
        info->rcMonitor = RectOf(*display);
        info->rcWork = info->rcMonitor;
        info->dwFlags = display == displays_.data() ? MONITORINFOF_PRIMARY : 0;
        if (info->cbSize >= sizeof(MONITORINFOEXW)) {
            lstrcpynW(reinterpret_cast<MONITORINFOEXW*>(info)->szDevice, display->device.c_str(),
                      CCHDEVICENAME);
        }
        return TRUE;
    }
    static HRESULT WINAPI Dpi(HMONITOR monitor, MONITOR_DPI_TYPE type, UINT* x, UINT* y) {
        const core::MonitorBounds* const display = Named(monitor);
        if (!display) {
            using Real = HRESULT(WINAPI*)(HMONITOR, MONITOR_DPI_TYPE, UINT*, UINT*);
            return reinterpret_cast<Real>(dpi_)(monitor, type, x, y);
        }
        *x = *y = static_cast<UINT>(std::lround(display->scale * USER_DEFAULT_SCREEN_DPI));
        return S_OK;
    }

    static inline std::vector<core::MonitorBounds> displays_;
    static inline void* list_ = nullptr;
    static inline void* info_ = nullptr;
    static inline void* dpi_ = nullptr;
};

}  // namespace polarpins::test
