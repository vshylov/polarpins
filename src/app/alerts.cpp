// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/alerts.hpp"

#include <format>
#include <utility>

namespace polarpins::app {

std::wstring FileErrorReason(DWORD error, ui::strings::Text otherReason) {
    switch (error) {
        case ERROR_DISK_FULL:
        case ERROR_HANDLE_DISK_FULL:
            return ui::strings::kErrorDiskFull;
        case ERROR_ACCESS_DENIED:  // also for a file that another program has open
        case ERROR_SHARING_VIOLATION:
        case ERROR_LOCK_VIOLATION:
        case ERROR_USER_MAPPED_FILE:
            return ui::strings::kErrorFileInUse;
        case ERROR_FILE_CORRUPT:
            return ui::strings::kErrorFileDamaged;
        default:
            return otherReason;
    }
}

Alerts::Alerts(win::Logger& log, std::function<void()> onClosed)
    : log_(log), onClosed_(std::move(onClosed)) {}

bool Alerts::ShowAboutProfile(ui::MessageIcon icon, ui::MessageButtons buttons,
                              const std::wstring& text, ui::MessageWindow::ResultHandler onResult) {
    aboutProfile_ = std::make_unique<ui::MessageWindow>(icon, buttons, std::move(onResult));
    aboutProfile_->SetClosedHandler(onClosed_);
    if (!aboutProfile_->Open(ui::strings::kAppName, text)) {
        log_.Write(std::format("Profile window failed, error {}", GetLastError()));
        return false;
    }
    return true;
}

void Alerts::DismissAboutProfile() {
    if (aboutProfile_) {
        aboutProfile_->Dismiss();
    }
}

void Alerts::ShowError(const std::wstring& text) {
    if (IsOpen(errors_.get())) {
        errors_->AppendText(text);
        errors_->BringToForeground();
        return;
    }
    OpenIn(errors_, ui::MessageIcon::Error, ui::strings::kError, text, "Error");
}

void Alerts::ShowSaveTrouble(const std::wstring& text) {
    if (IsOpen(saveTrouble_.get())) {
        saveTrouble_->SetText(text);
        return;
    }
    OpenIn(saveTrouble_, ui::MessageIcon::Error, ui::strings::kError, text, "Error");
}

void Alerts::DismissSaveTrouble() {
    if (saveTrouble_) {
        saveTrouble_->Dismiss();
    }
}

bool Alerts::AskToSaveAgain(const std::wstring& text) {
    DismissSaveTrouble();
    bool again = false;
    ui::MessageWindow question(ui::MessageIcon::Error, ui::MessageButtons::TryAgainCancel,
                               [&again](bool accepted) { again = accepted; });
    if (!question.OpenAndWait(ui::strings::kError, text)) {
        log_.Write(std::format("Error window failed, error {}", GetLastError()));
    }
    return again;
}

void Alerts::ShowNotice(Notice notice, const std::wstring& text) {
    const bool ofBackup = notice == Notice::Backup;
    Window& window = ofBackup ? backupNotice_ : cropNotice_;
    if (IsOpen(window.get())) {
        window->SetText(text);
        window->BringToForeground();
        return;
    }
    OpenIn(window, ui::MessageIcon::Information,
           ofBackup ? ui::strings::kBackupTitle : ui::strings::kCropTitle, text, "Notice");
}

void Alerts::PurgeClosed() {
    for (Window* const window :
         {&aboutProfile_, &errors_, &saveTrouble_, &backupNotice_, &cropNotice_}) {
        if (*window && (*window)->closed()) {
            window->reset();
        }
    }
}

void Alerts::OpenIn(Window& place, ui::MessageIcon icon, ui::strings::Text title,
                    const std::wstring& text, std::string_view nameInLog) {
    place = std::make_unique<ui::MessageWindow>(icon, ui::MessageButtons::Ok, nullptr);
    place->SetClosedHandler(onClosed_);
    if (!place->Open(title, text)) {
        log_.Write(std::format("{} window failed, error {}", nameInLog, GetLastError()));
        place.reset();
    }
}

}  // namespace polarpins::app
