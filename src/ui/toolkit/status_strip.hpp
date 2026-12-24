// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <functional>
#include <string>
#include <vector>

#include "core/status_slider.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/window.hpp"

namespace polarpins::ui {

// The bar at the bottom of a frame window: a few columns of text and, if asked
// for, a slider with a handful of positions at the right edge.
class StatusStrip final : public win::Window {
public:
    bool Create(HWND parent);

    // The look follows the frame: its DPI, font and colors.
    void SetLook(UINT dpi, HFONT font, const chrome::Palette& palette);
    // The right edges of the columns in logical pixels. The last column takes the rest.
    void SetColumns(std::vector<int> rightEdges);
    void SetText(int column, std::wstring text);
    int Height() const;

    // Positions run from 0 to count - 1. The handler hears only the user's changes.
    void ShowSlider(int count, int position, std::function<void(int)> onChange);
    void SetSliderPosition(int position);

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    int Px(int logical) const { return MulDiv(logical, static_cast<int>(dpi_), 96); }
    int HairlineWidth() const;
    core::StatusSliderLayout LayoutSlider(const RECT& client) const;
    void ChangeSlider(int position);
    void PaintTo(HDC dc) const;
    void PaintSlider(HDC dc, const RECT& client) const;
    void OnMouseDown(POINT point);
    void OnMouseMove(POINT point, bool finger);
    void Invalidate() const;

    chrome::Palette palette_;
    HFONT font_ = nullptr;
    UINT dpi_ = USER_DEFAULT_SCREEN_DPI;
    std::vector<int> columns_;
    std::vector<std::wstring> texts_;

    std::function<void(int)> onSliderChange_;
    int sliderCount_ = 0;
    int sliderPosition_ = 0;
    bool sliderHot_ = false;
    bool dragging_ = false;
    bool trackingLeave_ = false;
};

}  // namespace polarpins::ui
