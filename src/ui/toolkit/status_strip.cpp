// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/status_strip.hpp"

#include <windowsx.h>

#include <algorithm>

#include "core/status_columns.hpp"
#include "win/handles.hpp"
#include "win/touch.hpp"

namespace polarpins::ui {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.StatusStrip";
constexpr int kHeight = 28;
constexpr int kTextInset = core::kStatusTextInset;

constexpr int kMarkRadius = 2;

RECT ToRect(const core::ScreenRect& rect) {
    return {rect.left, rect.top, rect.right, rect.bottom};
}

}  // namespace

bool StatusStrip::Create(HWND parent) {
    // The slider keeps to the right end, so a new size moves it. Without the
    // redraw styles the system keeps the old pixels and repaints only what the
    // bar gained, and copies of the old slider stay behind.
    return RegisterWindowClass(kClassName, CS_HREDRAW | CS_VREDRAW,
                               LoadCursorW(nullptr, IDC_ARROW)) &&
           CreateNative(kClassName, 0, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, parent);
}

void StatusStrip::SetLook(UINT dpi, HFONT font, const chrome::Palette& palette) {
    dpi_ = dpi;
    font_ = font;
    palette_ = palette;
    Invalidate();
}

void StatusStrip::SetColumns(std::vector<int> rightEdges) {
    columns_ = std::move(rightEdges);
    texts_.resize(columns_.size() + 1);
    Invalidate();
}

void StatusStrip::SetText(int column, std::wstring text) {
    if (column < 0 || static_cast<size_t>(column) >= texts_.size() ||
        texts_[static_cast<size_t>(column)] == text) {
        return;
    }
    texts_[static_cast<size_t>(column)] = std::move(text);
    Invalidate();
}

int StatusStrip::Height() const {
    return Px(kHeight);
}

void StatusStrip::ShowSlider(int count, int position, std::function<void(int)> onChange) {
    sliderCount_ = count;
    sliderPosition_ = std::clamp(position, 0, std::max(count - 1, 0));
    onSliderChange_ = std::move(onChange);
    Invalidate();
}

void StatusStrip::SetSliderPosition(int position) {
    position = std::clamp(position, 0, std::max(sliderCount_ - 1, 0));
    if (position != sliderPosition_) {
        sliderPosition_ = position;
        Invalidate();
    }
}

int StatusStrip::HairlineWidth() const {
    return std::max(1, static_cast<int>(dpi_) / 96);
}

void StatusStrip::Invalidate() const {
    if (hwnd()) {
        InvalidateRect(hwnd(), nullptr, FALSE);
    }
}

core::StatusSliderLayout StatusStrip::LayoutSlider(const RECT& client) const {
    return core::LayoutStatusSlider({client.left, client.top, client.right, client.bottom},
                                    HairlineWidth(), static_cast<int>(dpi_));
}

void StatusStrip::ChangeSlider(int position) {
    position = std::clamp(position, 0, std::max(sliderCount_ - 1, 0));
    if (position == sliderPosition_) {
        return;
    }
    sliderPosition_ = position;
    Invalidate();
    if (onSliderChange_) {
        onSliderChange_(position);
    }
}

void StatusStrip::PaintSlider(HDC dc, const RECT& client) const {
    const core::StatusSliderLayout layout = LayoutSlider(client);
    const int hairline = HairlineWidth();

    chrome::Paint mark;
    mark.border = palette_.mutedText;
    mark.borderAlpha = 255;
    mark.borderWidth = hairline;
    chrome::DrawRoundedRect(dc, ToRect(layout.smaller), Px(kMarkRadius), mark);
    chrome::DrawRoundedRect(dc, ToRect(layout.larger), Px(kMarkRadius), mark);

    chrome::DrawSliderTrack(dc, ToRect(layout.track),
                            core::SliderThumbCenter(layout, sliderCount_, sliderPosition_),
                            palette_.track, palette_.accent);
    const int dotSize = dragging_    ? chrome::kSliderDotPressed
                        : sliderHot_ ? chrome::kSliderDotHot
                                     : chrome::kSliderDot;
    chrome::DrawSliderThumb(
        dc, ToRect(core::SliderThumbRect(layout, sliderCount_, sliderPosition_, layout.thumbSize)),
        Px(dotSize), palette_.accent, palette_, hairline);
}

void StatusStrip::PaintTo(HDC dc) const {
    RECT client{};
    GetClientRect(hwnd(), &client);
    chrome::FillSolidRect(dc, client, palette_.base);
    const int hairline = HairlineWidth();
    const RECT edge{client.left, client.top, client.right, client.top + hairline};
    chrome::FillSolidRect(dc, edge, palette_.divider);

    int textLimit = client.right - Px(kTextInset);
    if (sliderCount_ > 1) {
        textLimit = LayoutSlider(client).all.left;
    }
    {
        const win::ScopedSelectObject selectedFont(dc, font_);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, palette_.mutedText);
        // The inset moves every column, so each keeps the width it was given. One
        // that is too narrow for its text in this language grows.
        std::vector<int> rightEdges;
        rightEdges.reserve(columns_.size());
        for (const int column : columns_) {
            rightEdges.push_back(Px(kTextInset) + Px(column));
        }
        std::vector<int> textWidths;
        textWidths.reserve(texts_.size());
        for (const std::wstring& text : texts_) {
            SIZE size{};
            GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &size);
            textWidths.push_back(size.cx);
        }
        const std::vector<core::StatusColumn> columns = core::LayoutStatusColumns(
            Px(kTextInset), rightEdges, textWidths, Px(kTextInset), textLimit);
        for (size_t i = 0; i < texts_.size(); ++i) {
            RECT area{columns[i].left, client.top + hairline, columns[i].right, client.bottom};
            if (area.right > area.left && !texts_[i].empty()) {
                DrawTextW(dc, texts_[i].c_str(), static_cast<int>(texts_[i].size()), &area,
                          DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
        }
    }
    if (sliderCount_ > 1) {
        PaintSlider(dc, client);
    }
}

void StatusStrip::OnMouseDown(POINT point) {
    if (sliderCount_ < 2) {
        return;
    }
    RECT client{};
    GetClientRect(hwnd(), &client);
    const core::StatusSliderLayout layout = LayoutSlider(client);
    switch (core::HitStatusSlider(layout, {point.x, point.y})) {
        case core::SliderPart::Smaller:
            ChangeSlider(sliderPosition_ - 1);
            break;
        case core::SliderPart::Larger:
            ChangeSlider(sliderPosition_ + 1);
            break;
        case core::SliderPart::Track:
            dragging_ = true;
            SetCapture(hwnd());
            Invalidate();
            ChangeSlider(core::SliderPositionAt(layout, sliderCount_, point.x));
            break;
        default:
            break;
    }
}

void StatusStrip::OnMouseMove(POINT point, bool finger) {
    if (sliderCount_ < 2) {
        return;
    }
    RECT client{};
    GetClientRect(hwnd(), &client);
    const core::StatusSliderLayout layout = LayoutSlider(client);
    if (dragging_) {
        ChangeSlider(core::SliderPositionAt(layout, sliderCount_, point.x));
        return;
    }
    // A finger is no pointer over the thumb: see core::FingerTrace.
    const bool hot = !finger && core::IsOverSliderThumb(layout, sliderCount_, sliderPosition_,
                                                        {point.x, point.y});
    if (hot != sliderHot_) {
        sliderHot_ = hot;
        Invalidate();
    }
    if (!trackingLeave_) {
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd(), 0};
        trackingLeave_ = TrackMouseEvent(&track) != FALSE;
    }
}

LRESULT StatusStrip::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(hwnd(), &paint);
            RECT client{};
            GetClientRect(hwnd(), &client);
            const win::UniqueDc memory(CreateCompatibleDC(dc));
            const win::UniqueBitmap bitmap(CreateCompatibleBitmap(
                dc, std::max<int>(client.right, 1), std::max<int>(client.bottom, 1)));
            {
                const win::ScopedSelectObject selected(memory.get(), bitmap.get());
                PaintTo(memory.get());
                BitBlt(dc, 0, 0, client.right, client.bottom, memory.get(), 0, 0, SRCCOPY);
            }
            EndPaint(hwnd(), &paint);
            return 0;
        }
        case WM_PRINTCLIENT:
            PaintTo(reinterpret_cast<HDC>(wParam));
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            OnMouseDown({GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
            return 0;
        case WM_MOUSEMOVE:
            OnMouseMove({GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)},
                        win::MouseIsAFinger(hwnd(), message, lParam));
            return 0;
        case WM_LBUTTONUP:
            if (dragging_) {
                ReleaseCapture();
            }
            return 0;
        case WM_CAPTURECHANGED:
            if (dragging_) {
                dragging_ = false;
                Invalidate();
            }
            return 0;
        case WM_MOUSELEAVE:
            trackingLeave_ = false;
            if (sliderHot_) {
                sliderHot_ = false;
                Invalidate();
            }
            return 0;
        case WM_MOUSEWHEEL: {
            // Reaches this window only when the system sends the wheel to the
            // window under the pointer.
            POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(hwnd(), &point);
            RECT client{};
            GetClientRect(hwnd(), &client);
            if (sliderCount_ > 1 && PtInRect(&client, point) &&
                point.x >= LayoutSlider(client).all.left) {
                ChangeSlider(sliderPosition_ + (GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? 1 : -1));
                return 0;
            }
            break;
        }
        default:
            break;
    }
    return Window::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
