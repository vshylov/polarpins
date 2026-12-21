// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "stage.hpp"

#include <commctrl.h>
#include <dwmapi.h>

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "canvas.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/layer_bitmap.hpp"

namespace polarpins::shots {
namespace {

constexpr int kPauseMs = 100;
constexpr int kMaxCaptures = 40;
constexpr float kWindowOutline = 0.6f;
constexpr int kAnySize = 30000;
constexpr UINT_PTR kAnySizeSubclass = 1;

// At times a capture comes out black. No window of the program is mostly black.
bool IsMostlyBlack(const core::PixelBuffer& image) {
    const auto black = std::ranges::count_if(
        image.pixels, [](std::uint32_t pixel) { return (pixel & 0xFFFFFF) == 0; });
    return static_cast<size_t>(black) * 2 > image.pixels.size();
}

// Makes the window look the same whatever the user has set in Windows and
// whatever the keyboard did last.
void Prepare(HWND window) {
    // Windows can give title bars its accent color.
    const COLORREF caption = ui::chrome::CurrentPalette().base;
    const COLORREF text = RGB(0, 0, 0);
    DwmSetWindowAttribute(window, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
    DwmSetWindowAttribute(window, DWMWA_TEXT_COLOR, &text, sizeof(text));
    SendMessageW(window, WM_NCACTIVATE, TRUE, -1);
    SendMessageW(window, WM_UPDATEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
    // The caret blinks, so it would be on some pictures and not on others.
    if (const HWND focus = GetFocus(); focus && IsChild(window, focus)) {
        HideCaret(focus);
    }
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

// Whether the frame of the window is drawn as that of the active window.
bool LooksActive(HWND window) {
    WINDOWINFO info{};
    info.cbSize = sizeof(info);
    return GetWindowInfo(window, &info) && (info.dwWindowStatus & WS_ACTIVECAPTION) != 0;
}

RECT WindowRectOf(HWND window) {
    RECT rect{};
    GetWindowRect(window, &rect);
    return rect;
}

// Repeats the pixels beside the edges on them. The rectangle has the
// thickness of every edge.
void ReplaceEdges(core::PixelBuffer& image, const RECT& edges) {
    const auto row = [&image](int y) {
        return image.pixels.begin() + static_cast<ptrdiff_t>(y) * image.width;
    };
    const int right = image.width - edges.right;
    const int bottom = image.height - edges.bottom;
    if (edges.left >= right || edges.top >= bottom) {
        throw std::runtime_error("A window is smaller than its edges");
    }
    for (int y = 0; y < image.height; ++y) {
        std::fill(row(y), row(y) + edges.left, row(y)[edges.left]);
        std::fill(row(y) + right, row(y) + image.width, row(y)[right - 1]);
    }
    for (int y = 0; y < edges.top; ++y) {
        std::copy_n(row(edges.top), image.width, row(y));
    }
    for (int y = bottom; y < image.height; ++y) {
        std::copy_n(row(bottom - 1), image.width, row(y));
    }
}

LRESULT CALLBACK AnySizeProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id,
                             DWORD_PTR) {
    const LRESULT result = DefSubclassProc(window, message, wParam, lParam);
    if (message == WM_GETMINMAXINFO) {
        reinterpret_cast<MINMAXINFO*>(lParam)->ptMaxTrackSize = {kAnySize, kAnySize};
    } else if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(window, AnySizeProc, id);
    }
    return result;
}

}  // namespace

Stage::Stage() {
    const HDESK desktop =
        CreateDesktopW(L"PolarPinsHelpShots", nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop || !SetThreadDesktop(desktop)) {
        throw std::runtime_error("Cannot create a hidden desktop");
    }
    // The handle of the desktop goes with the process: the thread still uses it.

    // On a desktop without input, a window activated while the thread has no
    // active one takes two seconds to show. This one is activated once and
    // stays. Like the windows of the program, it is on the main monitor: the
    // pointer of such a desktop rests at the origin.
    WNDCLASSW keeper{};
    keeper.lpfnWndProc = DefWindowProcW;
    keeper.hInstance = GetModuleHandleW(nullptr);
    keeper.lpszClassName = L"PolarPinsHelpShotsKeeper";
    RegisterClassW(&keeper);
    keeper_ = CreateWindowExW(WS_EX_TOOLWINDOW, keeper.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1,
                              nullptr, nullptr, keeper.hInstance, nullptr);
    if (!keeper_) {
        throw std::runtime_error("Cannot create a window on the hidden desktop");
    }
    ShowWindow(keeper_, SW_SHOWNORMAL);
    dpi_ = GetDpiForWindow(keeper_);
}

Stage::~Stage() {
    DestroyWindow(keeper_);
}

// Waits until the window has stopped changing, that is until it has drawn itself.
core::PixelBuffer Stage::CaptureAll(HWND window) const {
    Prepare(window);
    core::PixelBuffer previous;
    for (int i = 0; i < kMaxCaptures; ++i) {
        Settle(kPauseMs);
        // Something can take the activation away while the window draws itself: in a session
        // that had just begun in Windows Sandbox, the Photo Manager once came out with the gray
        // buttons of an inactive window.
        if (!LooksActive(window)) {
            Prepare(window);
            previous = {};
            continue;
        }
        core::PixelBuffer image = Print(window, PW_RENDERFULLCONTENT);
        if (GetDpiForWindow(window) != dpi_) {
            throw std::runtime_error("The display scale has changed while the pictures were made");
        }
        if (image.width == previous.width && image.pixels == previous.pixels &&
            !IsMostlyBlack(image)) {
            return Opaque(std::move(image));
        }
        previous = std::move(image);
    }
    throw std::runtime_error("A window has not drawn itself, keeps changing or loses activation");
}

core::PixelBuffer Stage::Capture(HWND window) const {
    const core::PixelBuffer all = CaptureAll(window);
    // Around the frame that is seen, a window has invisible borders to resize it by.
    const RECT outer = WindowRectOf(window);
    RECT frame{};
    if (FAILED(DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &frame, sizeof(frame)))) {
        throw std::runtime_error("Cannot find the frame of a window");
    }
    RECT client{};
    GetClientRect(window, &client);
    MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
    RECT part = frame;
    OffsetRect(&part, -outer.left, -outer.top);
    core::PixelBuffer image = CutOut(all, part);

    // DWM draws the line around a window itself, so there is nothing there in
    // the capture yet. Takes what is beside it, for the outline to lie on.
    const int line = LineAround(window);
    ReplaceEdges(image, {std::max<LONG>(client.left - frame.left, line), line,
                         std::max<LONG>(frame.right - client.right, line),
                         std::max<LONG>(frame.bottom - client.bottom, line)});
    return WithShadow(std::move(image), scale(), {line, kWindowOutline});
}

core::PixelBuffer Stage::CapturePart(HWND window, HWND child, RECT part) const {
    const core::PixelBuffer all = CaptureAll(window);
    const RECT outer = WindowRectOf(window);
    MapWindowPoints(child, nullptr, reinterpret_cast<POINT*>(&part), 2);
    OffsetRect(&part, -outer.left, -outer.top);
    return CutOut(all, part);
}

void Settle(int milliseconds) {
    const ULONGLONG end = GetTickCount64() + milliseconds;
    for (;;) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        const ULONGLONG now = GetTickCount64();
        if (now >= end) {
            return;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, static_cast<DWORD>(end - now), QS_ALLINPUT);
    }
}

core::PixelBuffer Print(HWND window, UINT flags) {
    const RECT rect = WindowRectOf(window);
    win::LayerBitmap layer;
    if (!layer.Resize(rect.right - rect.left, rect.bottom - rect.top)) {
        throw std::runtime_error("Cannot create a picture for a window");
    }
    layer.Clear();
    if (!PrintWindow(window, layer.dc(), flags)) {
        throw std::runtime_error("Cannot capture a window");
    }
    return CopyOf(layer);
}

int LineAround(HWND window) {
    UINT thickness = 0;
    DwmGetWindowAttribute(window, DWMWA_VISIBLE_FRAME_BORDER_THICKNESS, &thickness,
                          sizeof(thickness));
    return std::max(static_cast<int>(thickness), 1);
}

void AllowAnySize(HWND window) {
    SetWindowSubclass(window, AnySizeProc, kAnySizeSubclass, 0);
}

void GrowUntilNothingScrolls(HWND window) {
    AllowAnySize(window);
    for (HWND child = GetWindow(window, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE};
        if (!(GetWindowLongPtrW(child, GWL_STYLE) & WS_VSCROLL) ||
            !GetScrollInfo(child, SB_VERT, &info)) {
            continue;
        }
        const int hidden = info.nMax - info.nMin + 1 - static_cast<int>(info.nPage);
        const RECT rect = WindowRectOf(window);
        if (hidden > 0) {
            SetWindowPos(window, nullptr, 0, 0, rect.right - rect.left,
                         rect.bottom - rect.top + hidden,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
}

}  // namespace polarpins::shots
