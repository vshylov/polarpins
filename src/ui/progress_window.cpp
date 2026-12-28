// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/progress_window.hpp"

#include <commctrl.h>

#include <algorithm>
#include <format>

#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/push_button.hpp"
#include "win/dark_mode.hpp"
#include "win/desktop.hpp"

namespace polarpins::ui {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.Progress";
constexpr UINT_PTR kCloseTimer = 1;
constexpr UINT kClosePauseMs = 800;

// Logical pixels.
constexpr int kClientWidth = 450;
constexpr int kMargin = 9;
constexpr int kLabelHeight = 20;
constexpr int kButtonWidth = 120;
constexpr int kButtonHeight = 25;

constexpr DWORD kStyle = WS_POPUP | WS_CAPTION;
constexpr DWORD kExStyle = WS_EX_TOOLWINDOW | WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT;

// The green that the bar of Windows has in its light theme.
constexpr COLORREF kDone = RGB(6, 176, 37);
constexpr UINT_PTR kBarSubclass = 1;

// The bar as the dark palette has it: a field with an edge, green as far as the work has come.
void DrawDarkBar(HWND bar, HDC dc, const chrome::Palette& palette) {
    RECT client{};
    GetClientRect(bar, &client);
    PBRANGE range{};
    SendMessageW(bar, PBM_GETRANGE, TRUE, reinterpret_cast<LPARAM>(&range));
    const int position = static_cast<int>(SendMessageW(bar, PBM_GETPOS, 0, 0));
    const int edge = std::max(1, static_cast<int>(GetDpiForWindow(bar)) / 96);

    chrome::FillSolidRect(dc, client, palette.cardEdge);
    RECT inside = client;
    InflateRect(&inside, -edge, -edge);
    chrome::FillSolidRect(dc, inside, palette.field);
    const int whole = range.iHigh - range.iLow;
    const int done = std::clamp(position, range.iLow, range.iHigh) - range.iLow;
    if (whole > 0 && done > 0) {
        inside.right = inside.left + MulDiv(inside.right - inside.left, done, whole);
        chrome::FillSolidRect(dc, inside, kDone);
    }
}

// Windows has no dark bar on every build that has dark windows: with the theme of a dark
// window of Explorer the bar is white. So in the dark palette the program draws the bar, and
// Windows keeps counting and tells screen readers how far the work is. In the light palette
// and with a contrast theme Windows draws it, as before.
LRESULT CALLBACK BarProc(HWND bar, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                         DWORD_PTR) {
    if (message == WM_ERASEBKGND || message == WM_PAINT || message == WM_PRINTCLIENT) {
        const chrome::Palette palette = chrome::CurrentPalette();
        if (palette.dark) {
            if (message == WM_PAINT) {
                PAINTSTRUCT paint{};
                DrawDarkBar(bar, BeginPaint(bar, &paint), palette);
                EndPaint(bar, &paint);
            } else if (message == WM_PRINTCLIENT) {
                DrawDarkBar(bar, reinterpret_cast<HDC>(wParam), palette);
            }
            return message == WM_ERASEBKGND ? 1 : 0;
        }
    } else if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(bar, BarProc, kBarSubclass);
    }
    return DefSubclassProc(bar, message, wParam, lParam);
}

}  // namespace

ProgressWindow::ProgressWindow(strings::Text caption, int total, std::function<void()> onCancel)
    : caption_(caption), total_(total), onCancel_(std::move(onCancel)) {}

ProgressWindow::~ProgressWindow() {
    Destroy();
}

// The colors of the dialogs, see DialogWindow.
void ProgressWindow::ApplyPalette() {
    faceBrush_.reset(CreateSolidBrush(chrome::CurrentPalette().base));
    if (hwnd()) {
        win::UseDarkTitleBar(hwnd(), chrome::CurrentPalette().dark);
        RedrawWindow(hwnd(), nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
}

bool ProgressWindow::Open() {
    if (!RegisterWindowClass(kClassName, 0, LoadCursorW(nullptr, IDC_ARROW),
                             reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_BTNFACE + 1))) ||
        !CreateNative(kClassName, kExStyle, kStyle | WS_CLIPCHILDREN, nullptr)) {
        return false;
    }
    ApplyPalette();
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    label_ =
        CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_PATHELLIPSIS | SS_NOPREFIX,
                        0, 0, 1, 1, hwnd(), nullptr, instance, nullptr);
    bar_ = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE, 0, 0, 1, 1, hwnd(),
                           nullptr, instance, nullptr);
    SetWindowSubclass(bar_, BarProc, kBarSubclass, 0);
    button_ =
        CreateWindowExW(0, WC_BUTTONW, strings::kCancel,
                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 0, 1, 1, hwnd(),
                        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDCANCEL)), instance, nullptr);
    KeepFingersFromHover(button_);
    SendMessageW(bar_, PBM_SETRANGE32, 0, total_);
    UpdateCaption(0);

    // Center on the monitor under the cursor before the size is applied, so
    // that the window is created with that monitor's DPI.
    POINT cursor{};
    GetCursorPos(&cursor);
    const core::MonitorBounds monitor = win::MonitorBoundsAt(cursor.x, cursor.y);
    SetWindowPos(hwnd(), nullptr, monitor.x + monitor.width / 2, monitor.y + monitor.height / 2, 0,
                 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    ApplyDpi();

    RECT rect{};
    GetWindowRect(hwnd(), &rect);
    const int width = rect.right - rect.left;
    const int height = rect.bottom - rect.top;
    SetWindowPos(hwnd(), nullptr, monitor.x + (monitor.width - width) / 2,
                 monitor.y + (monitor.height - height) / 2, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    ShowFramed(SW_SHOWNORMAL, chrome::CurrentPalette().base);
    SetForegroundWindow(hwnd());
    SetFocus(button_);
    return true;
}

void ProgressWindow::ApplyDpi() {
    const UINT dpi = GetDpiForWindow(hwnd());
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    if (SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi)) {
        const LOGFONTW text = chrome::InterfaceFont(metrics.lfMessageFont);
        if (win::UniqueFont font(CreateFontIndirectW(&text)); font) {
            for (HWND child : {label_, button_}) {
                SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font.get()), TRUE);
            }
            font_ = std::move(font);
        }
    }

    Layout();
}

// The button says Cancel and then Canceling, and both are as long as their
// translations. It is as wide as the longer of them needs, so that it does not
// change when it is pressed, and the bar has the rest.
void ProgressWindow::Layout() {
    const UINT dpi = GetDpiForWindow(hwnd());
    const auto scaled = [dpi](int value) { return MulDiv(value, static_cast<int>(dpi), 96); };

    int captionWidth = 0;
    const HDC dc = GetDC(hwnd());
    {
        // In a block of its own: the font has to be out before the context goes back.
        const win::ScopedSelectObject previous(dc, font_.get());
        for (const wchar_t* caption : {strings::kCancel.c_str(), strings::kCanceling.c_str()}) {
            RECT measured{};
            DrawTextW(dc, caption, -1, &measured, DT_CALCRECT | DT_SINGLELINE);
            captionWidth = std::max(captionWidth, static_cast<int>(measured.right - measured.left));
        }
    }
    ReleaseDC(hwnd(), dc);

    const int margin = scaled(kMargin);
    const int clientWidth = scaled(kClientWidth);
    const int labelHeight = scaled(kLabelHeight);
    const int buttonWidth =
        std::max(scaled(kButtonWidth), captionWidth + scaled(kButtonTextMargin) * 2);
    const int buttonHeight = scaled(kButtonHeight);
    const int row = margin + labelHeight;
    const int barWidth = clientWidth - buttonWidth - margin * 3;

    MoveWindow(label_, margin, margin, barWidth, labelHeight, TRUE);
    MoveWindow(bar_, margin, row, barWidth, buttonHeight, TRUE);
    MoveWindow(button_, clientWidth - buttonWidth - margin, row, buttonWidth, buttonHeight, TRUE);

    RECT frame{0, 0, clientWidth, row + buttonHeight + margin};
    AdjustWindowRectExForDpi(&frame, kStyle, FALSE, kExStyle, dpi);
    SetWindowPos(hwnd(), nullptr, 0, 0, frame.right - frame.left, frame.bottom - frame.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void ProgressWindow::UpdateCaption(int finished) {
    const std::wstring caption = strings::Format(caption_, std::min(finished + 1, total_), total_);
    SetWindowTextW(hwnd(), caption.c_str());
}

void ProgressWindow::BringToForeground() {
    if (hwnd()) {
        SetForegroundWindow(hwnd());
    }
}

void ProgressWindow::SetProgress(int finished, const std::wstring& fileName) {
    if (!hwnd()) {
        return;
    }
    finished_ = finished;
    SendMessageW(bar_, PBM_SETPOS, static_cast<WPARAM>(finished), 0);
    SetWindowTextW(label_, fileName.c_str());
    UpdateCaption(finished);
}

void ProgressWindow::Finish() {
    if (!hwnd()) {
        closed_ = true;
        return;
    }
    EnableWindow(button_, FALSE);
    SetTimer(hwnd(), kCloseTimer, kClosePauseMs, nullptr);
}

bool ProgressWindow::HandleDialogMessage(MSG& message) {
    return hwnd() && IsDialogMessageW(hwnd(), &message);
}

LRESULT ProgressWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == strings::LanguageChangedMessage()) {
        SetWindowTextW(button_, canceling_ ? strings::kCanceling : strings::kCancel);
        UpdateCaption(finished_);
        ApplyDpi();  // another language may ask for another font
        return 0;
    }
    switch (message) {
        case WM_ERASEBKGND: {
            RECT client{};
            GetClientRect(hwnd(), &client);
            FillRect(reinterpret_cast<HDC>(wParam), &client, faceBrush_.get());
            return 1;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            const chrome::Palette palette = chrome::CurrentPalette();
            SetTextColor(reinterpret_cast<HDC>(wParam), palette.text);
            SetBkColor(reinterpret_cast<HDC>(wParam), palette.base);
            return reinterpret_cast<LRESULT>(faceBrush_.get());
        }
        case WM_NOTIFY: {
            const auto* header = reinterpret_cast<const NMHDR*>(lParam);
            if (header->code == NM_CUSTOMDRAW && header->hwndFrom == button_) {
                return DrawPushButton(*reinterpret_cast<const NMCUSTOMDRAW*>(lParam),
                                      chrome::CurrentPalette(), false);
            }
            break;
        }
        case WM_SYSCOLORCHANGE:
            ApplyPalette();
            return 0;
        case WM_SETTINGCHANGE:
            if (wParam == SPI_SETHIGHCONTRAST) {
                ApplyPalette();
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDCANCEL && IsWindowEnabled(button_)) {
                canceling_ = true;
                SetWindowTextW(button_, strings::kCanceling);
                EnableWindow(button_, FALSE);
                if (onCancel_) {
                    onCancel_();
                }
            }
            return 0;
        case WM_TIMER:
            if (wParam == kCloseTimer) {
                KillTimer(hwnd(), kCloseTimer);
                ShowWindow(hwnd(), SW_HIDE);
                closed_ = true;
            }
            return 0;
        case WM_DPICHANGED: {
            ApplyDpi();
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(hwnd(), nullptr, suggested->left, suggested->top, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_CLOSE:
            return 0;  // only the Cancel button stops the operation
        default:
            break;
    }
    return Window::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
