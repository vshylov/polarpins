// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "import_table.hpp"

namespace polarpins::test {

// The light line that Windows draws under a menu bar with the frame of a window, in the row above
// the client area. While this lives, it is drawn in the given row, counted from the first one of
// the client area, and the usual one is black, as nothing is drawn there: that is what Windows 10
// does in a program that was started at another display scale than its window has now. The line
// lies on the menu bar then, or on the client area. No test can change the scale, so Windows also
// names another one for the program meanwhile.
class StrayFrameLine {
public:
    explicit StrayFrameLine(int row) {
        row_ = row;
        real_ = reinterpret_cast<Procedure>(
            ExchangeImport(kFunction, reinterpret_cast<void*>(&WithTheLine)));
        scale_ = ExchangeImport(kScale, reinterpret_cast<void*>(&AnotherScale));
        drawn_ = 0;
    }
    ~StrayFrameLine() {
        if (real_) {
            ExchangeImport(kFunction, reinterpret_cast<void*>(real_));
            real_ = nullptr;
        }
        if (scale_) {
            ExchangeImport(kScale, scale_);
        }
    }
    StrayFrameLine(const StrayFrameLine&) = delete;
    StrayFrameLine& operator=(const StrayFrameLine&) = delete;

    bool on() const { return real_ != nullptr && scale_ != nullptr; }
    // How often the line was drawn.
    int drawn() const { return drawn_; }

private:
    using Procedure = LRESULT(WINAPI*)(HWND, UINT, WPARAM, LPARAM);

    static UINT WINAPI AnotherScale() { return 7 * USER_DEFAULT_SCREEN_DPI; }

    static LRESULT WINAPI WithTheLine(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        const LRESULT result = real_(window, message, wParam, lParam);
        if ((GetWindowLongPtrW(window, GWL_STYLE) & (WS_CHILD | WS_CAPTION)) != WS_CAPTION) {
            return result;
        }
        // With -1 Windows leaves the frame as it is.
        if (message == WM_NCPAINT || (message == WM_NCACTIVATE && lParam != -1)) {
            const HDC dc = GetWindowDC(window);
            Draw(window, dc);
            ReleaseDC(window, dc);
        } else if (message == WM_PRINT && (lParam & PRF_NONCLIENT)) {
            Draw(window, reinterpret_cast<HDC>(wParam));
        }
        return result;
    }

    static void Draw(HWND window, HDC dc) {
        RECT frame{};
        RECT client{};
        GetWindowRect(window, &frame);
        GetClientRect(window, &client);
        MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
        OffsetRect(&client, -frame.left, -frame.top);
        const RECT usual{client.left, client.top - 1, client.right, client.top};
        FillRect(dc, &usual, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        // It is a pixel shorter at each end, too.
        const RECT line{client.left + 1, client.top + row_, client.right - 1,
                        client.top + row_ + 1};
        const HBRUSH brush = CreateSolidBrush(RGB(240, 240, 240));
        FillRect(dc, &line, brush);
        // The ground of the menu bar, which is as light, reaches farther to the right than the bar.
        if (MENUBARINFO bar{sizeof(bar)}; GetMenuBarInfo(window, OBJID_MENU, 0, &bar)) {
            const RECT end{client.right - 2, bar.rcBar.top - frame.top, client.right,
                           client.top - 1};
            FillRect(dc, &end, brush);
        }
        DeleteObject(brush);
        ++drawn_;
    }

    static constexpr char kFunction[] = "DefWindowProcW";
    static constexpr char kScale[] = "GetDpiForSystem";
    static inline Procedure real_ = nullptr;
    static inline int row_ = 0;
    static inline int drawn_ = 0;
    void* scale_ = nullptr;
};

}  // namespace polarpins::test
