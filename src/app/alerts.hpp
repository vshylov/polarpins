// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <functional>
#include <memory>
#include <string>
#include <string_view>

#include "ui/message_window.hpp"
#include "ui/strings.hpp"
#include "win/logger.hpp"

namespace polarpins::app {

// Why a file of the profile cannot be read or saved. The other reason is for
// the errors that say nothing to the user.
std::wstring FileErrorReason(DWORD error, ui::strings::Text otherReason);

// The windows in which the program tells the user what has happened: why the profile cannot be
// opened or made, what has failed, what cannot be saved, and what is not an error. Each kind has
// one window: what is to be said while that is open goes into it, and no second window comes.
// What a backup asks before it replaces the profile is a window of BackupCoordinator.
class Alerts {
public:
    // What is not an error. Each has its window and its title.
    enum class Notice {
        Backup,     // about saving or restoring a backup
        CropShape,  // from a Crop Board, about a picture too long and narrow
    };

    // onClosed runs when one of the windows has closed, inside the handler of that window:
    // PurgeClosed must be called later, and not from there.
    Alerts(win::Logger& log, std::function<void()> onClosed);

    // Why the profile cannot be opened, as a question or a message, in place of the one before
    // it. False if the window cannot be shown: it is then the caller that has to end the wait.
    bool ShowAboutProfile(ui::MessageIcon icon, ui::MessageButtons buttons,
                          const std::wstring& text, ui::MessageWindow::ResultHandler onResult);
    bool showsAboutProfile() const { return IsOpen(aboutProfile_.get()); }
    // Closes it without an answer: the profile could be opened after all.
    void DismissAboutProfile();

    // The text is added to the errors that are still shown.
    void ShowError(const std::wstring& text);
    // What cannot be saved, in place of what the window said before. It is not brought to the
    // front again: the trouble is tried again by itself, time after time.
    void ShowSaveTrouble(const std::wstring& text);
    // The trouble is over.
    void DismissSaveTrouble();
    // What could not be saved as the program closes, and whether to try again. It waits for the
    // answer, and no other window of the program can be used meanwhile. The window about what
    // cannot be saved goes: it says that the program keeps trying, which ends here. False as
    // well if the question cannot be shown.
    bool AskToSaveAgain(const std::wstring& text);
    // In place of what this notice said before.
    void ShowNotice(Notice notice, const std::wstring& text);

    // Destroys the windows that have closed.
    void PurgeClosed();

private:
    using Window = std::unique_ptr<ui::MessageWindow>;

    static bool IsOpen(const ui::MessageWindow* window) { return window && !window->closed(); }
    // A window with an OK button. The place stays empty if it cannot be shown.
    void OpenIn(Window& place, ui::MessageIcon icon, ui::strings::Text title,
                const std::wstring& text, std::string_view nameInLog);

    win::Logger& log_;
    std::function<void()> onClosed_;
    Window aboutProfile_;
    Window errors_;
    Window saveTrouble_;
    Window backupNotice_;
    Window cropNotice_;
};

}  // namespace polarpins::app
