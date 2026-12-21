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
    virtual void OnCanvasMouseDown(POINT point) = 0;
    virtual void OnCanvasMouseMove(POINT point) = 0;
    virtual void OnCanvasMouseLeave() = 0;
    virtual void OnCanvasMouseUp() = 0;
    virtual bool OnCanvasSetCursor() = 0;
    virtual void OnCanvasScroll(int bar, int code) = 0;
    virtual void OnCanvasWheel(int delta) = 0;

protected:
    ~CropCanvasHost() = default;
};

// The dark scrollable canvas inside CropBoardWindow that forwards painting,
// pointer, cursor, scroll and wheel events to its host.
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
};

}  // namespace polarpins::ui
