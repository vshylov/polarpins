// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <functional>
#include <string>

#include "core/window_placement.hpp"
#include "ui/toolkit/dialog_window.hpp"

namespace polarpins::ui {

enum class MessageIcon { None, Information, Error, Question, Custom };
enum class MessageButtons { Ok, YesNo, TryAgainCancel };

// A modeless message: an icon, the text beside it and the buttons on a strip
// below. Further text can be added while it is open, which is how several
// errors end up in one window.
class MessageWindow : public DialogWindow {
public:
    // Receives true for OK, Yes or Try again, false for No, Cancel or closing a window that
    // has one of those two.
    using ResultHandler = std::function<void(bool accepted)>;

    MessageWindow(MessageIcon icon, MessageButtons buttons, ResultHandler onResult);

    // Opens beside the subject, or centered on the monitor under the cursor.
    bool Open(const std::wstring& title, const std::wstring& text,
              const core::ScreenRect* subject = nullptr);
    // Opens centered and returns when the window has closed, for an answer that the program
    // cannot go on without. Meanwhile none of the other windows of the thread can be used, as
    // with a message box of Windows, but they all get their messages. It also returns when the
    // program is told to end. False if the window cannot be shown.
    bool OpenAndWait(const std::wstring& title, const std::wstring& text);
    void AppendText(const std::wstring& text);
    void SetText(const std::wstring& text);
    // Closes the window without an answer, when its message no longer holds.
    void Dismiss();

protected:
    void OnCommand(int id, int code, HWND control) override;
    void OnPaintBackground(HDC dc, const RECT& client) override;
    void OnPaintContent(HDC dc) override;
    void OnDpiApplied() override;
    void OnLanguageChanged() override;
    void OnCloseRequested() override;

    // Called before the buttons are created, so the controls that a subclass
    // adds here come before them in the order of the Tab key.
    virtual void OnCreateControls();
    // The room that a subclass needs under the text, and where that room is
    // once the text has its place. It begins at the left edge of the text.
    virtual int HeightBelowText() const;
    virtual void OnLayoutBelowText(const LogicalRect& area);
    virtual void PaintIcon(HDC dc, const RECT& rect);

    // What a subclass sets before the window is opened.
    void SetIconSize(int width, int height);
    void SetTextFont(ControlFont font) { textFont_ = font; }
    void SetWidth(int clientWidth) { width_ = clientWidth; }

    RECT IconRect() const;
    void InvalidateIcon();
    void Finish(bool accepted);

private:
    void UpdateLayout();
    int MeasureTextHeight(int width) const;
    int WidthOfButtons() const;

    MessageIcon icon_;
    MessageButtons buttons_;
    ResultHandler onResult_;
    std::wstring text_;
    HWND message_ = nullptr;
    HWND okButton_ = nullptr;
    HWND noButton_ = nullptr;
    ControlFont textFont_ = ControlFont::Body;
    int width_;
    int iconWidth_ = 32;
    int iconHeight_ = 32;
    bool finished_ = false;
};

}  // namespace polarpins::ui
