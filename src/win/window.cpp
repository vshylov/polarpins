// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/window.hpp"

#include <commctrl.h>
#include <dwmapi.h>

#include "win/failure.hpp"
#include "win/touch.hpp"

namespace polarpins::win {
namespace {

// Windows 11 and later, whose windows have this border. Windows 10 is left alone: nobody has seen
// there what the frame is taken away for.
bool HasThinBorder(HWND window) {
    UINT thickness = 0;
    return SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_VISIBLE_FRAME_BORDER_THICKNESS, &thickness,
                                           sizeof(thickness)));
}

bool FrameIsDrawn(HWND window) {
    BOOL drawn = FALSE;
    return SUCCEEDED(
               DwmGetWindowAttribute(window, DWMWA_NCRENDERING_ENABLED, &drawn, sizeof(drawn))) &&
           drawn;
}

void SetFrameDrawing(HWND window, DWMNCRENDERINGPOLICY policy) {
    DwmSetWindowAttribute(window, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
}

}  // namespace

Window::~Window() {
    Destroy();
}

void Window::Destroy() {
    if (!hwnd_) {
        return;
    }
    const HWND window = hwnd_;
    SetWindowLongPtrW(window, GWLP_USERDATA, 0);
    hwnd_ = nullptr;
    DestroyWindow(window);
}

bool Window::PlaceUnder(HWND above) {
    if (!hwnd_) {
        return false;
    }
    if (GetWindow(hwnd_, GW_HWNDPREV) == above) {
        return true;
    }
    return SetWindowPos(hwnd_, above, 0, 0, 0, 0,
                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER) != FALSE;
}

bool Window::ChangeOwner(HWND owner) {
    if (!hwnd_ || !GetWindow(hwnd_, GW_OWNER)) {
        return false;
    }
    // For a top-level window this is the owner, whatever its name says.
    SetWindowLongPtrW(hwnd_, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
    return GetWindow(hwnd_, GW_OWNER) == owner;
}

bool Window::RegisterWindowClass(const wchar_t* className, UINT style, HCURSOR cursor,
                                 HBRUSH background) {
    WNDCLASSEXW windowClass{sizeof(windowClass)};
    windowClass.style = style;
    windowClass.lpfnWndProc = &Window::WindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = cursor;
    windowClass.hbrBackground = background;
    windowClass.lpszClassName = className;
    return RegisterClassExW(&windowClass) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

bool Window::CreateNative(const wchar_t* className, DWORD exStyle, DWORD style, HWND parent) {
    return CreateWindowExW(exStyle, className, L"", style, 0, 0, 1, 1, parent, nullptr,
                           GetModuleHandleW(nullptr), this) != nullptr;
}

void Window::ShowFramed(int command) {
    if (!HasThinBorder(hwnd_)) {
        ShowWindow(hwnd_, command);
        return;
    }
    SetFrameDrawing(hwnd_, DWMNCRP_DISABLED);
    ShowWindow(hwnd_, command);
    SetFrameDrawing(hwnd_, DWMNCRP_USEWINDOWSTYLE);
}

LRESULT Window::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    return DefWindowProcW(hwnd_, message, wParam, lParam);
}

LRESULT CALLBACK Window::WindowProc(HWND window, UINT message, WPARAM wParam,
                                    LPARAM lParam) noexcept try {
    Window* self = nullptr;
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<Window*>(create->lpCreateParams);
        self->hwnd_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<Window*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    }
    if (!self) {
        return DefWindowProcW(window, message, wParam, lParam);
    }

    // The thread follows the trace of a finger by the messages of the mouse that it is asked
    // about, whatever the window does with them.
    MouseIsAFinger(window, message, lParam);

    // ShowFramed has Windows stop drawing the frame and go on, and this news of the first comes
    // after the second. DefWindowProc would believe it and paint a frame itself, a blue one as in
    // Windows Vista, which could be seen for one picture.
    if (message == WM_DWMNCRENDERINGCHANGED && !wParam && FrameIsDrawn(window)) {
        return 0;
    }

    const LRESULT result = self->OnMessage(message, wParam, lParam);
    if (message == WM_NCDESTROY) {
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        self->hwnd_ = nullptr;
    }
    return result;
} catch (...) {
    // Windows passes no exception on to whoever sent the message.
    return FailInWindowProcedure();
}

void EndStartFeedback() {
    // A layered window that has been given no pixels is not drawn, whatever its size.
    DestroyWindow(CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, WC_STATICW, L"",
        WS_POPUP | WS_VISIBLE, 0, 0, 0, 0, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr));
}

bool PaintWindowsOfThread() {
    // Nearly always none waits, and the thread may have a window for each of hundreds of photos.
    if ((HIWORD(GetQueueStatus(QS_PAINT)) & QS_PAINT) == 0) {
        return false;
    }
    // Each window is told once, with its children. Taking the paint messages from the queue
    // would do the same, and never end if a window left itself to be painted again.
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND window, LPARAM) -> BOOL {
            RedrawWindow(window, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
            return TRUE;
        },
        0);
    return true;
}

}  // namespace polarpins::win
