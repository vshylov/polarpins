// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <objbase.h>

#include <algorithm>
#include <condition_variable>
#include <cstdlib>
#include <exception>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "win/touch.hpp"

namespace polarpins::test {

// A bitmap that a control paints itself into.
class Canvas {
public:
    Canvas(int width, int height) : width_(width), height_(height) {
        const HDC screen = GetDC(nullptr);
        dc_ = CreateCompatibleDC(screen);
        bitmap_ = CreateCompatibleBitmap(screen, width, height);
        ReleaseDC(nullptr, screen);
        previous_ = SelectObject(dc_, bitmap_);
    }
    ~Canvas() {
        SelectObject(dc_, previous_);
        DeleteObject(bitmap_);
        DeleteDC(dc_);
    }
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    HDC dc() const { return dc_; }
    RECT rect() const { return {0, 0, width_, height_}; }
    int width() const { return width_; }
    COLORREF At(int x, int y) const { return GetPixel(dc_, x, y); }

    // All the pixels at once, row after row from the top, for comparing whole
    // pictures: asking for them one by one takes seconds.
    std::vector<DWORD> Pixels() const {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = width_;
        info.bmiHeader.biHeight = -height_;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        std::vector<DWORD> pixels(static_cast<size_t>(width_) * height_);
        // The bitmap must not be selected into a DC while it is read.
        SelectObject(dc_, previous_);
        GetDIBits(dc_, bitmap_, 0, static_cast<UINT>(height_), pixels.data(), &info,
                  DIB_RGB_COLORS);
        SelectObject(dc_, bitmap_);
        for (DWORD& pixel : pixels) {
            pixel &= 0x00FFFFFF;  // the fourth byte means nothing here
        }
        return pixels;
    }

private:
    int width_;
    int height_;
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
};

// The largest difference between two colors in one channel.
inline int Apart(COLORREF one, COLORREF other) {
    return std::max({std::abs(GetRValue(one) - GetRValue(other)),
                     std::abs(GetGValue(one) - GetGValue(other)),
                     std::abs(GetBValue(one) - GetBValue(other))});
}

// A pixel of Canvas::Pixels as a color.
inline COLORREF ColorOfPixel(DWORD pixel) {
    return RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF);
}

// Whether the color is a blend of the two, channel by channel within a level,
// as smoothing makes the edges of a text of one color on a background of the other.
inline bool IsBlendOf(COLORREF color, COLORREF one, COLORREF other) {
    const auto between = [](int value, int first, int second) {
        return value >= std::min(first, second) - 1 && value <= std::max(first, second) + 1;
    };
    return between(GetRValue(color), GetRValue(one), GetRValue(other)) &&
           between(GetGValue(color), GetGValue(one), GetGValue(other)) &&
           between(GetBValue(color), GetBValue(one), GetBValue(other));
}

// A thread on a desktop of its own that runs what the tests hand it, one body
// at a time, until the program ends.
class HiddenDesktopThread {
public:
    HiddenDesktopThread() : thread_([this] { Serve(); }) {}
    ~HiddenDesktopThread() {
        {
            const std::lock_guard lock(mutex_);
            stopping_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }
    HiddenDesktopThread(const HiddenDesktopThread&) = delete;
    HiddenDesktopThread& operator=(const HiddenDesktopThread&) = delete;

    // False if the desktop could not be had, and then the body did not run.
    // What the body throws, such as a failed REQUIRE, is thrown again here,
    // where the test that called it is ended by it.
    bool Run(const std::function<void()>& body) {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [this] { return started_; });
        if (!attached_) {
            return false;
        }
        task_ = &body;
        changed_.notify_all();
        changed_.wait(lock, [this] { return task_ == nullptr; });
        if (thrown_) {
            std::rethrow_exception(std::exchange(thrown_, nullptr));
        }
        return true;
    }

private:
    void Serve() {
        // The help decodes its pictures with WIC, which needs COM on the thread, as the thread
        // of the help window has it.
        const HRESULT com =
            CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const HDESK desktop =
            CreateDesktopW(L"PolarPinsControlTests", nullptr, nullptr, 0, GENERIC_ALL, nullptr);
        const bool attached = desktop && SetThreadDesktop(desktop);
        // On a desktop that has no input, a window activated while the thread
        // has no active one takes two seconds to show. This one is activated
        // once and stays, so the windows of the tests show at once.
        HWND keeper = nullptr;
        if (attached) {
            WNDCLASSW keeperClass{};
            keeperClass.lpfnWndProc = DefWindowProcW;
            keeperClass.hInstance = GetModuleHandleW(nullptr);
            keeperClass.lpszClassName = L"PolarPinsTestDesktopKeeper";
            RegisterClassW(&keeperClass);
            // Off the screen, where it covers nothing of what the tests look at.
            keeper =
                CreateWindowExW(WS_EX_TOOLWINDOW, keeperClass.lpszClassName, L"", WS_POPUP, -100,
                                -100, 1, 1, nullptr, nullptr, keeperClass.hInstance, nullptr);
            ShowWindow(keeper, SW_SHOWNORMAL);
        }

        std::unique_lock lock(mutex_);
        attached_ = attached;
        started_ = true;
        changed_.notify_all();
        while (attached) {
            changed_.wait(lock, [this] { return stopping_ || task_ != nullptr; });
            if (task_ == nullptr) {
                break;
            }
            const std::function<void()>& body = *task_;
            lock.unlock();
            // Escaping this thread, it would end the whole program.
            std::exception_ptr thrown;
            try {
                body();
            } catch (...) {
                thrown = std::current_exception();
            }
            lock.lock();
            thrown_ = thrown;
            task_ = nullptr;
            changed_.notify_all();
        }
        lock.unlock();
        if (keeper) {
            DestroyWindow(keeper);
        }
        if (SUCCEEDED(com)) {
            CoUninitialize();
        }
        // The handle of the desktop goes with the process: the thread still uses it.
    }

    std::mutex mutex_;
    std::condition_variable changed_;
    const std::function<void()>* task_ = nullptr;
    std::exception_ptr thrown_;  // by the last body
    bool started_ = false;
    bool attached_ = false;
    bool stopping_ = false;
    std::thread thread_;  // the last member, so it starts when the others are ready
};

// Runs the body on a thread that lives on a desktop of its own. Windows shown
// there are painted like any others and yet never appear in front of the
// user, so a test can look at what a control really put on the screen. A
// hidden window on the user's desktop is never painted at all.
inline bool OnHiddenDesktop(const std::function<void()>& body) {
    static HiddenDesktopThread thread;
    return thread.Run(body);
}

// What the message loop does between two messages of the mouse or the
// keyboard: paints whatever is waiting for it.
inline void PaintPending() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

// Lets the messages and timers of this thread come until something has happened, and says whether
// it has: after three seconds it has not.
inline bool WaitUntil(const std::function<bool()>& done) {
    const ULONGLONG end = GetTickCount64() + 3000;
    while (!done() && GetTickCount64() < end) {
        PaintPending();
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
    }
    return done();
}

// A visible window of this thread with the given title.
inline HWND FindWindowOfThread(const std::wstring& title) {
    struct Search {
        const std::wstring& title;
        HWND found = nullptr;
    } search{title};
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND window, LPARAM data) -> BOOL {
            auto& wanted = *reinterpret_cast<Search*>(data);
            wchar_t text[128]{};
            GetWindowTextW(window, text, 128);
            if (!IsWindowVisible(window) || wanted.title != text) {
                return TRUE;
            }
            wanted.found = window;
            return FALSE;
        },
        reinterpret_cast<LPARAM>(&search));
    return search.found;
}

// A window of this thread that is the active one while it lives, as the desktop or the window
// of another program is after a click on it. The window that was the active one is told so,
// as it is then.
class ActiveElsewhere {
public:
    ActiveElsewhere()
        : window_(CreateWindowExW(WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP, -100, -100, 1, 1,
                                  nullptr, nullptr, GetModuleHandleW(nullptr), nullptr)) {
        ShowWindow(window_, SW_SHOWNOACTIVATE);
        SetActiveWindow(window_);
    }
    ~ActiveElsewhere() { DestroyWindow(window_); }
    ActiveElsewhere(const ActiveElsewhere&) = delete;
    ActiveElsewhere& operator=(const ActiveElsewhere&) = delete;

    HWND hwnd() const { return window_; }

private:
    HWND window_;
};

// While this lives, the messages of the mouse that the thread sends are marked as Windows marks
// those that it makes from a finger on a touch screen. A window reads the mark with
// GetMessageExtraInfo. A test that has sent such messages ends with one of a mouse at another
// place, as a mouse that moves: the thread remembers where a finger was (core::FingerTrace).
class AsAFinger {
public:
    AsAFinger() : before_(SetMessageExtraInfo(static_cast<LPARAM>(win::kFingerMark))) {}
    ~AsAFinger() { SetMessageExtraInfo(before_); }
    AsAFinger(const AsAFinger&) = delete;
    AsAFinger& operator=(const AsAFinger&) = delete;

private:
    LPARAM before_;
};

// A visible window that is none of the program's, as the window of another program on the
// desktop. It starts over all the others.
class Bystander {
public:
    Bystander()
        : window_(CreateWindowExW(WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP, 0, 0, 10, 10, nullptr,
                                  nullptr, GetModuleHandleW(nullptr), nullptr)) {
        ShowWindow(window_, SW_SHOWNOACTIVATE);
    }
    ~Bystander() { DestroyWindow(window_); }
    Bystander(const Bystander&) = delete;
    Bystander& operator=(const Bystander&) = delete;

    HWND hwnd() const { return window_; }

private:
    HWND window_;
};

// Whether the first window lies over the second one in the Z-order.
inline bool LiesOver(HWND upper, HWND lower) {
    for (HWND window = GetWindow(upper, GW_HWNDNEXT); window;
         window = GetWindow(window, GW_HWNDNEXT)) {
        if (window == lower) {
            return true;
        }
    }
    return false;
}

// What Windows asks for when it moves a window in the Z-order with the windows that it owns or
// that own it: the program's own moves leave the owner out (SWP_NOOWNERZORDER).
inline constexpr UINT kMoveAsWindows = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;

// Moves the windows as Windows moves those that the desktop owns when the desktop becomes the
// active window, or is raised by Win+D or lowered again: the first one under a window of
// another kind, or over all with HWND_TOP, and each of the others under the one before it.
// Windows takes the order from what it found when it began, which the program may have changed
// since. It asks every window before it moves any of them, as one request for all does here.
// False if Windows did not take the request.
inline bool MoveAsWindows(HWND under, const std::vector<HWND>& windows) {
    HDWP together = BeginDeferWindowPos(static_cast<int>(windows.size()));
    for (size_t i = 0; together && i < windows.size(); ++i) {
        together = DeferWindowPos(together, windows[i], i == 0 ? under : windows[i - 1], 0, 0, 0, 0,
                                  kMoveAsWindows);
    }
    return together && EndDeferWindowPos(together);
}

// Whether the whole window is on one screen. What lies beyond the screen cannot
// be read back, so it would look stale.
inline bool IsWhollyOnScreen(HWND window) {
    MONITORINFO monitor{sizeof(monitor)};
    RECT bounds{};
    RECT common{};
    return GetWindowRect(window, &bounds) &&
           GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor) &&
           IntersectRect(&common, &bounds, &monitor.rcMonitor) && EqualRect(&common, &bounds);
}

// How many pixels of the area, given in the window's own pixels, the window
// shows on the screen differently from what it would paint at this moment. For
// a window with controls of its own, the area must hold none of them.
inline int StalePixels(HWND window, const RECT& area) {
    RECT client{};
    GetClientRect(window, &client);
    Canvas shown(client.right, client.bottom);
    const HDC screen = GetDC(window);
    BitBlt(shown.dc(), 0, 0, client.right, client.bottom, screen, 0, 0, SRCCOPY);
    ReleaseDC(window, screen);
    Canvas fresh(client.right, client.bottom);
    SendMessageW(window, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(fresh.dc()), PRF_CLIENT);
    const std::vector<DWORD> before = shown.Pixels();
    const std::vector<DWORD> after = fresh.Pixels();
    RECT within{};
    IntersectRect(&within, &area, &client);
    int stale = 0;
    for (int y = within.top; y < within.bottom; ++y) {
        for (int x = within.left; x < within.right; ++x) {
            const size_t at = static_cast<size_t>(y) * client.right + x;
            stale += before[at] != after[at];
        }
    }
    return stale;
}

// The same for the whole of a control.
inline int StalePixels(HWND control) {
    RECT client{};
    GetClientRect(control, &client);
    return StalePixels(control, client);
}

}  // namespace polarpins::test
