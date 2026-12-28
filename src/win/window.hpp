// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::win {

class FirstPicture;

// Owns an HWND and routes its messages to a virtual handler.
class Window {
public:
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    virtual ~Window();

    HWND hwnd() const { return hwnd_; }

    // Destroys the window without delivering further messages to this object.
    void Destroy();

    // Puts the window directly below another one in the Z-order. Returns
    // false if the window could not be moved there.
    bool PlaceUnder(HWND above);

    // Gives the window another owner in place of the one that it has, and changes nothing else:
    // it stays as it is drawn and shown, and where it lies in the Z-order, which may be under its
    // new owner. False if it has no owner anymore, as when Explorer has ended, or keeps the old
    // one.
    bool ChangeOwner(HWND owner);

protected:
    Window() = default;

    static bool RegisterWindowClass(const wchar_t* className, UINT style, HCURSOR cursor,
                                    HBRUSH background = nullptr);
    bool CreateNative(const wchar_t* className, DWORD exStyle, DWORD style, HWND parent);

    // ShowWindow for a window with a frame, which already is in its place. Now and then Windows 11
    // draws the border and the shadow of a new window in the corner of the screen first, for one
    // picture, wherever the window is and in whatever order it was placed and shown. It does not if
    // it is told to draw no frame until the window is shown. See decision 0077.
    //
    // The window is seen with its controls from the first moment on: it draws itself while it
    // is hidden, so what is in it has to be laid out by then. What is maximized gets its size
    // only when it is shown, and has the ground until it has drawn itself. See FirstPicture.
    void ShowFramed(int command, COLORREF ground);

    virtual LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam);

private:
    // Nothing may leave it: Windows passes no exception on. See win/failure.hpp.
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam,
                                       LPARAM lParam) noexcept;

    HWND hwnd_ = nullptr;
    FirstPicture* firstPicture_ = nullptr;  // while the window is being shown
};

// Call it before the program shows its first window. Windows gives the pointer a ring while a
// program starts, and for one that Explorer has started it did so again each time a window was
// shown, until the next look at the messages: the pointer flickered with every photo, over the
// windows of all programs. It ends for good when a window is made that is visible from the start,
// which no other top-level window here is. So this makes one, with nothing in it, and destroys it.
void EndStartFeedback();

// Paints the windows of this thread that wait for it, at once, and says whether one did.
// Windows asks a window to paint only when no message waits for its thread, posted ones
// included. So a thread that goes on with long work by posting itself a message, or that gets
// news from other threads all the time, calls this in between. Otherwise a window that is shown
// meanwhile stays empty until the work is over, as a menu did while the photos of a profile came.
bool PaintWindowsOfThread();

}  // namespace polarpins::win
