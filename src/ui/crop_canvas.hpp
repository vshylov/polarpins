// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "win/window.hpp"

namespace polarpins::ui {

class CropCanvasHost {
public:
    virtual void OnCanvasPaint(HDC dc, const RECT& client) = 0;
    virtual void OnCanvasResized() = 0;
    // finger: it is a finger on a touch screen that comes down, and not a button of the mouse.
    virtual void OnCanvasMouseDown(POINT point, bool finger) = 0;
    virtual void OnCanvasMouseMove(POINT point) = 0;
    virtual void OnCanvasMouseLeave() = 0;
    virtual void OnCanvasMouseUp() = 0;
    virtual bool OnCanvasSetCursor() = 0;
    virtual void OnCanvasScroll(int bar, int code) = 0;
    virtual void OnCanvasWheel(int delta) = 0;
    // Two fingers on a touch screen: their middle was at `from` and is at `to`, and they are
    // `spread` times as far apart as before, 1 if they only move.
    virtual void OnCanvasTwoFingers(POINT from, POINT to, double spread) = 0;

protected:
    ~CropCanvasHost() = default;
};

// The dark scrollable canvas inside CropBoardWindow that forwards painting,
// pointer, cursor, scroll and wheel events to its host, and what two fingers do on a touch
// screen. One finger is a mouse there.
class CropCanvas final : public win::Window {
public:
    explicit CropCanvas(CropCanvasHost& host);

    bool Create(HWND parent);

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    void WatchForLeave();

    CropCanvasHost& host_;
    bool watchingLeave_ = false;
    // Two fingers, as the last WM_GESTURE told of them.
    POINT fingersAt_{};
    double fingersApart_ = 0;
};

}  // namespace polarpins::ui
