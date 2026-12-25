// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/message_window.hpp"

#include <algorithm>
#include <vector>

#include "ui/sounds.hpp"
#include "ui/strings.hpp"
#include "win/handles.hpp"

namespace polarpins::ui {
namespace {

constexpr int kIdMessage = 100;
constexpr DWORD kStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU;

// Logical pixels. The strip with the buttons is the one of the other dialogs.
constexpr int kClientWidth = 400;
constexpr int kMargin = 16;   // around the icon and the text
constexpr int kIconGap = 12;  // between them
constexpr int kButtonWidth = 75;
constexpr int kButtonHeight = 25;
constexpr int kButtonGap = 8;
constexpr int kBarMargin = 12;  // around the buttons
constexpr int kBarHeight = kButtonHeight + kBarMargin * 2;

const wchar_t* SystemIcon(MessageIcon icon) {
    switch (icon) {
        case MessageIcon::Information:
            return IDI_INFORMATION;
        case MessageIcon::Error:
            return IDI_ERROR;
        default:
            return IDI_QUESTION;
    }
}

// The sound that Windows has for a message with the icon.
void MakeSoundOf(MessageIcon icon) {
    if (sounds::AreMuted()) {
        return;
    }
    if (icon == MessageIcon::Information) {
        MessageBeep(MB_ICONINFORMATION);
    } else if (icon == MessageIcon::Error) {
        MessageBeep(MB_ICONERROR);
    } else if (icon == MessageIcon::Question) {
        MessageBeep(MB_ICONQUESTION);
    }
}

strings::Text AcceptCaption(MessageButtons buttons) {
    switch (buttons) {
        case MessageButtons::YesNo:
            return strings::kYes;
        case MessageButtons::TryAgainCancel:
            return strings::kTryAgain;
        default:
            return strings::kOk;
    }
}

// Of the second button, for the kinds that have one.
strings::Text RefuseCaption(MessageButtons buttons) {
    return buttons == MessageButtons::YesNo ? strings::kNo : strings::kCancel;
}

// While this lives, the windows that the thread had when it was made cannot be used: the user
// has to answer the one that is opened after it. Windows does the same for a message box that
// has no owner.
class WindowsOfThreadDisabled {
public:
    WindowsOfThreadDisabled() {
        EnumThreadWindows(
            GetCurrentThreadId(),
            [](HWND window, LPARAM disabled) -> BOOL {
                // EnableWindow says whether the window was disabled before.
                if (!EnableWindow(window, FALSE)) {
                    reinterpret_cast<std::vector<HWND>*>(disabled)->push_back(window);
                }
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&disabled_));
    }
    ~WindowsOfThreadDisabled() {
        for (const HWND window : disabled_) {
            EnableWindow(window, TRUE);  // does nothing for one that is gone
        }
    }
    WindowsOfThreadDisabled(const WindowsOfThreadDisabled&) = delete;
    WindowsOfThreadDisabled& operator=(const WindowsOfThreadDisabled&) = delete;

private:
    std::vector<HWND> disabled_;
};

// The edit control expects Windows line ends.
std::wstring WithWindowsLineEnds(const std::wstring& text) {
    std::wstring result;
    result.reserve(text.size() + 8);
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == L'\n' && (i == 0 || text[i - 1] != L'\r')) {
            result += L'\r';
        }
        result += text[i];
    }
    return result;
}

}  // namespace

MessageWindow::MessageWindow(MessageIcon icon, MessageButtons buttons, ResultHandler onResult)
    : icon_(icon), buttons_(buttons), onResult_(std::move(onResult)), width_(kClientWidth) {}

void MessageWindow::SetIconSize(int width, int height) {
    iconWidth_ = width;
    iconHeight_ = height;
}

RECT MessageWindow::IconRect() const {
    return {Px(kMargin), Px(kMargin), Px(kMargin + iconWidth_), Px(kMargin + iconHeight_)};
}

void MessageWindow::InvalidateIcon() {
    const RECT rect = IconRect();
    InvalidateRect(hwnd(), &rect, FALSE);
}

bool MessageWindow::Open(const std::wstring& title, const std::wstring& text,
                         const core::ScreenRect* subject) {
    POINT anchor{};
    GetCursorPos(&anchor);
    if (subject) {
        anchor = {(subject->left + subject->right) / 2, (subject->top + subject->bottom) / 2};
    }
    if (!CreateFrame(title, kStyle, anchor)) {
        return false;
    }

    message_ = AddControl(WC_EDITW, L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                          kIdMessage, {0, 0, 10, 10}, textFont_);
    ShowScrollBar(message_, SB_VERT, FALSE);
    OnCreateControls();
    okButton_ = AddButton(IDOK, AcceptCaption(buttons_), {0, 0, kButtonWidth, kButtonHeight}, true);
    MarkOnBar(okButton_);
    if (buttons_ != MessageButtons::Ok) {
        noButton_ =
            AddButton(IDCANCEL, RefuseCaption(buttons_), {0, 0, kButtonWidth, kButtonHeight});
        MarkOnBar(noButton_);
    }
    SetInitialFocus(okButton_);

    text_ = WithWindowsLineEnds(text);
    SetWindowTextW(message_, text_.c_str());
    SetClientSize(width_, 150);
    UpdateLayout();

    MakeSoundOf(icon_);
    const core::ScreenRect area = WorkAreaAt(anchor);
    if (subject) {
        ShowBeside(area, *subject);
    } else {
        ShowCentered(area);
    }
    return true;
}

bool MessageWindow::OpenAndWait(const std::wstring& title, const std::wstring& text) {
    // Before the message shows: once it can be seen, nothing else can be used.
    const WindowsOfThreadDisabled others;
    if (!Open(title, text)) {
        return false;
    }
    MSG message{};
    while (!closed()) {
        if (GetMessageW(&message, nullptr, 0, 0) <= 0) {
            // The program is told to end, and its own loop has to hear that as well.
            PostQuitMessage(static_cast<int>(message.wParam));
            break;
        }
        if (!RouteMessage(message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return true;
}

// Both buttons are as wide as the longer caption needs, and as the buttons of the other
// dialogs at least.
int MessageWindow::WidthOfButtons() const {
    const wchar_t* const accept = AcceptCaption(buttons_);
    return noButton_ ? ButtonWidth({accept, RefuseCaption(buttons_)}, kButtonWidth)
                     : ButtonWidth({accept}, kButtonWidth);
}

int MessageWindow::MeasureTextHeight(int width) const {
    const HDC dc = GetDC(message_);
    const HGDIOBJ previous = SelectObject(dc, font(textFont_));
    RECT rect{0, 0, Px(width), 0};
    DrawTextW(dc, text_.c_str(), -1, &rect,
              DT_CALCRECT | DT_EDITCONTROL | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, previous);
    ReleaseDC(message_, dc);
    return ToLogical(rect.bottom - rect.top) + 2;
}

void MessageWindow::UpdateLayout() {
    const bool hasIcon = icon_ != MessageIcon::None;
    const int textX = hasIcon ? kMargin + iconWidth_ + kIconGap : kMargin;
    const int textWidth = width_ - textX - kMargin;
    const int iconHeight = hasIcon ? iconHeight_ : 0;
    // The text begins exactly at its left edge, where a subclass lines its own
    // controls up with it, whatever margins the font would give the control.
    SendMessageW(message_, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);

    RECT window{};
    GetWindowRect(hwnd(), &window);
    const core::ScreenRect area = WorkAreaAt({window.left, window.top});
    RECT client{};
    GetClientRect(hwnd(), &client);
    const int frame = (window.bottom - window.top) - (client.bottom - client.top);

    // The text with what a subclass puts under it is one block. A block lower
    // than the icon stands against the middle of it, as in a system message.
    const int below = HeightBelowText();
    const int textHeight = MeasureTextHeight(textWidth);
    const int block = textHeight + below;
    const int fixed = kMargin * 2 + kBarHeight;
    const int minimum = fixed + iconHeight;
    const int maximum = std::max(ToLogical(area.height() * 2 / 3 - frame), minimum);
    const int wanted = fixed + std::max(block, iconHeight);
    const int height = std::min(wanted, maximum);
    const bool overflow = wanted > maximum;

    SetClientSize(width_, height);

    const int content = height - fixed;
    const int textY = kMargin + std::max((content - block) / 2, 0);
    const int textRoom = overflow ? content - below : textHeight;
    const int buttonsTop = height - kBarMargin - kButtonHeight;
    const int buttonWidth = WidthOfButtons();
    int buttonX = width_ - kBarMargin - buttonWidth;
    if (noButton_) {
        MoveControl(noButton_, {buttonX, buttonsTop, buttonWidth, kButtonHeight});
        buttonX -= kButtonGap + buttonWidth;
    }
    MoveControl(okButton_, {buttonX, buttonsTop, buttonWidth, kButtonHeight});
    MoveControl(message_, {textX, textY, textWidth, textRoom});
    ShowScrollBar(message_, SB_VERT, overflow);
    OnLayoutBelowText({textX, textY + textRoom, textWidth, below});

    // A message that has grown must not run off the bottom of the screen.
    GetWindowRect(hwnd(), &window);
    if (window.bottom > area.bottom) {
        SetWindowPos(hwnd(), nullptr, window.left,
                     std::max<int>(area.top, area.bottom - (window.bottom - window.top)), 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    InvalidateRect(hwnd(), nullptr, TRUE);
}

void MessageWindow::AppendText(const std::wstring& text) {
    if (!text_.empty()) {
        text_ += L"\r\n\r\n";
    }
    text_ += WithWindowsLineEnds(text);
    SetWindowTextW(message_, text_.c_str());
    UpdateLayout();
    SendMessageW(message_, EM_LINESCROLL, 0, SendMessageW(message_, EM_GETLINECOUNT, 0, 0));
}

void MessageWindow::SetText(const std::wstring& text) {
    text_ = WithWindowsLineEnds(text);
    SetWindowTextW(message_, text_.c_str());
    UpdateLayout();
}

void MessageWindow::Dismiss() {
    finished_ = true;
    Close();
}

void MessageWindow::Finish(bool accepted) {
    if (finished_) {
        return;
    }
    finished_ = true;
    if (onResult_) {
        onResult_(accepted);
    }
    Close();
}

void MessageWindow::OnCommand(int id, int, HWND) {
    if (id == IDOK) {
        Finish(true);
    } else if (id == IDCANCEL) {
        Finish(buttons_ == MessageButtons::Ok);
    }
}

void MessageWindow::OnCloseRequested() {
    Finish(buttons_ == MessageButtons::Ok);
}

void MessageWindow::OnPaintBackground(HDC dc, const RECT& client) {
    DrawBottomBar(dc, client, client.bottom - Px(kBarHeight));
}

void MessageWindow::OnPaintContent(HDC dc) {
    if (icon_ != MessageIcon::None) {
        PaintIcon(dc, IconRect());
    }
}

void MessageWindow::OnCreateControls() {}

int MessageWindow::HeightBelowText() const {
    return 0;
}

void MessageWindow::OnLayoutBelowText(const LogicalRect&) {}

void MessageWindow::PaintIcon(HDC dc, const RECT& rect) {
    HICON handle = nullptr;
    if (SUCCEEDED(LoadIconWithScaleDown(nullptr, SystemIcon(icon_), rect.right - rect.left,
                                        rect.bottom - rect.top, &handle))) {
        const win::UniqueIcon icon(handle);
        DrawIconEx(dc, rect.left, rect.top, icon.get(), rect.right - rect.left,
                   rect.bottom - rect.top, 0, nullptr, DI_NORMAL);
    }
}

void MessageWindow::OnDpiApplied() {
    if (message_) {
        UpdateLayout();
    }
}

// Another language may come with another font, in which the text is as high
// as it is there.
void MessageWindow::OnLanguageChanged() {
    UpdateLayout();
}

}  // namespace polarpins::ui
