// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/tray_icon.hpp"

#include <commctrl.h>
#include <shellapi.h>

#include <cwchar>
#include <utility>

namespace polarpins::win {
namespace {

constexpr UINT kIconId = 1;

}  // namespace

TrayGlyph::TrayGlyph(HMODULE program, int onDarkId, int onLightId)
    : program_(program), onDarkId_(onDarkId), onLightId_(onLightId) {}

UniqueIcon TrayGlyph::Refit(bool onLight, UINT dpi) {
    const int side = GetSystemMetricsForDpi(SM_CXSMICON, dpi);
    if (side_ != 0 && onLight == onLight_ && side == side_) {
        return nullptr;
    }
    // A side between two frames, such as 28 at 175%, is made from the larger one, which
    // stays sharper than a smaller one stretched.
    HICON icon = nullptr;
    if (FAILED(LoadIconWithScaleDown(program_, MAKEINTRESOURCEW(onLight ? onLightId_ : onDarkId_),
                                     side, side, &icon))) {
        return nullptr;
    }
    onLight_ = onLight;
    side_ = side;
    return UniqueIcon(icon);
}

TrayIcon::TrayIcon(Notify notify) : notify_(std::move(notify)) {}

TrayIcon::~TrayIcon() {
    Hide();
}

bool TrayIcon::Show(HWND owner, UINT callbackMessage, HICON icon, std::wstring_view tip) {
    owner_ = owner;
    callbackMessage_ = callbackMessage;
    icon_ = icon;
    tip_ = tip;
    return Add();
}

NOTIFYICONDATAW TrayIcon::Describe() const {
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = owner_;
    data.uID = kIconId;
    data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    data.uCallbackMessage = callbackMessage_;
    data.hIcon = icon_;
    wcsncpy_s(data.szTip, tip_.c_str(), _TRUNCATE);
    return data;
}

bool TrayIcon::Add() {
    if (!owner_) {
        return false;
    }
    NOTIFYICONDATAW data = Describe();
    visible_ = notify_(NIM_ADD, &data) != FALSE;
    if (visible_) {
        SetVersion(data);
    }
    return visible_;
}

void TrayIcon::SetVersion(NOTIFYICONDATAW& data) const {
    data.uVersion = NOTIFYICON_VERSION_4;
    notify_(NIM_SETVERSION, &data);
}

TrayIcon::Restored TrayIcon::Restore() {
    if (!owner_) {
        return Restored::Refused;
    }
    NOTIFYICONDATAW data = Describe();
    if (notify_(NIM_MODIFY, &data)) {
        if (!visible_) {
            // It was added when Explorer seemed to refuse it, by an answer that came too late.
            // So it has not been told how to report, and would report in the old way.
            SetVersion(data);
        }
        visible_ = true;
        return Restored::Kept;
    }
    return Add() ? Restored::Added : Restored::Refused;
}

void TrayIcon::SetIcon(HICON icon) {
    icon_ = icon;
    if (visible_) {
        NOTIFYICONDATAW data = Describe();
        notify_(NIM_MODIFY, &data);
    }
}

void TrayIcon::Hide() {
    if (!visible_) {
        return;
    }
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = owner_;
    data.uID = kIconId;
    notify_(NIM_DELETE, &data);
    visible_ = false;
}

}  // namespace polarpins::win
