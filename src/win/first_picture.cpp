// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/first_picture.hpp"

#include "win/handles.hpp"

namespace polarpins::win {
namespace {

SIZE ClientSizeOf(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    return {client.right, client.bottom};
}

// Draws a control, with those in it, at its place in the picture of its window.
void Print(HWND control, HWND window, HDC picture) {
    RECT place{};
    GetWindowRect(control, &place);
    MapWindowPoints(nullptr, window, reinterpret_cast<POINT*>(&place), 2);
    const int saved = SaveDC(picture);
    IntersectClipRect(picture, place.left, place.top, place.right, place.bottom);
    SetViewportOrgEx(picture, place.left, place.top, nullptr);
    SendMessageW(control, WM_PRINT, reinterpret_cast<WPARAM>(picture),
                 PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND | PRF_CHILDREN);
    RestoreDC(picture, saved);
}

}  // namespace

void FirstPicture::Take() {
    const SIZE size = ClientSizeOf(window_);
    if (!picture_.Resize(size.cx, size.cy)) {
        picture_.Release();
        return;
    }
    SendMessageW(window_, WM_PRINT, reinterpret_cast<WPARAM>(picture_.dc()),
                 PRF_CLIENT | PRF_ERASEBKGND);
    // From the lowest control to the highest, one of which may lie on another, as the field of
    // the help lies on a toolbar. Windows would print them from the highest one on (PRF_CHILDREN).
    const HWND first = GetWindow(window_, GW_CHILD);
    for (HWND control = first ? GetWindow(first, GW_HWNDLAST) : nullptr; control;
         control = GetWindow(control, GW_HWNDPREV)) {
        // By its style: no control of a hidden window is visible.
        if (GetWindowLongPtrW(control, GWL_STYLE) & WS_VISIBLE) {
            Print(control, window_, picture_.dc());
        }
    }
}

bool FirstPicture::Fits() const {
    const SIZE now = ClientSizeOf(window_);
    return picture_.bits() && now.cx == picture_.width() && now.cy == picture_.height();
}

void FirstPicture::Show() const {
    // Asked for in this way, the DC does not leave the children out, whatever the style of the
    // window says.
    const HDC dc = GetDCEx(window_, nullptr, DCX_CACHE);
    if (!dc) {
        return;
    }
    if (Fits()) {
        BitBlt(dc, 0, 0, picture_.width(), picture_.height(), picture_.dc(), 0, 0, SRCCOPY);
    } else {
        const SIZE now = ClientSizeOf(window_);
        const RECT all{0, 0, now.cx, now.cy};
        const UniqueBrush ground(CreateSolidBrush(ground_));
        FillRect(dc, &all, ground.get());
    }
    ReleaseDC(window_, dc);
    // Before anything else is done: GDI would keep it back for a while.
    GdiFlush();
}

void FirstPicture::ShowOnce() {
    if (!shown_ && IsWindowVisible(window_)) {
        shown_ = true;
        FillFrame();
        Show();
    }
}

// The menu bar, and the borders by which the window is resized. Nobody sees those while Windows
// draws the frame, which it does not yet (Window::ShowFramed), and they would be white as well.
void FirstPicture::FillFrame() const {
    RECT frame{};
    RECT client{};
    if (!GetWindowRect(window_, &frame) || !GetClientRect(window_, &client)) {
        return;
    }
    MapWindowPoints(window_, nullptr, reinterpret_cast<POINT*>(&client), 2);
    OffsetRect(&client, -frame.left, -frame.top);
    OffsetRect(&frame, -frame.left, -frame.top);
    if (const HDC dc = GetWindowDC(window_)) {
        ExcludeClipRect(dc, client.left, client.top, client.right, client.bottom);
        const UniqueBrush ground(CreateSolidBrush(ground_));
        FillRect(dc, &frame, ground.get());
        ReleaseDC(window_, dc);
    }
}

}  // namespace polarpins::win
