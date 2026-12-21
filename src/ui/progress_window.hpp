// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <functional>
#include <string>

#include "ui/strings.hpp"
#include "win/handles.hpp"
#include "win/window.hpp"

namespace polarpins::ui {

// A small modeless window shown while several photos are being worked on.
class ProgressWindow final : public win::Window {
public:
    // The caption has room for the number of the current photo and for the total.
    ProgressWindow(strings::Text caption, int total, std::function<void()> onCancel);
    ~ProgressWindow() override;

    bool Open();
    void BringToForeground();
    void SetProgress(int finished, const std::wstring& fileName);

    // Hides the window after a short pause, so the full bar can be seen.
    void Finish();
    bool closed() const { return closed_; }

    bool HandleDialogMessage(MSG& message);

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    void ApplyDpi();
    void Layout();
    void ApplyPalette();
    void UpdateCaption(int finished);

    strings::Text caption_;
    int total_;
    std::function<void()> onCancel_;
    HWND label_ = nullptr;
    HWND bar_ = nullptr;
    HWND button_ = nullptr;
    win::UniqueFont font_;
    win::UniqueBrush faceBrush_;
    int finished_ = 0;
    bool canceling_ = false;  // told to stop, and the button says so
    bool closed_ = false;
};

}  // namespace polarpins::ui
