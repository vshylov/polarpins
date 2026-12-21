// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app/backup_archive.hpp"
#include "app/profile.hpp"
#include "core/profile_format.hpp"
#include "ui/message_window.hpp"
#include "ui/progress_window.hpp"
#include "ui/strings.hpp"
#include "win/background_task.hpp"
#include "win/logger.hpp"

namespace polarpins::app {

// A profile whose pictures are in place already, ready to replace the current one.
struct RestoredProfile {
    std::optional<core::AppOptions> options;
    std::vector<core::PhotoRecord> records;  // from the bottom photo to the top one
    std::vector<core::PhotoId> listOrder;
};

// Services that BackupCoordinator needs from the main application.
class BackupCoordinatorHost {
public:
    virtual HWND NotifyWindow() const = 0;
    virtual bool IsShuttingDown() const = 0;
    virtual bool HasPendingPictureChanges() const = 0;
    virtual ProfileSnapshot MakeBackupSnapshot() = 0;
    virtual size_t CurrentPhotoCount() const = 0;
    virtual core::PhotoId& PhotoIdCounter() = 0;
    virtual void OnBackupStateChanged() = 0;
    virtual void OnBackupProfileReady() = 0;
    virtual void OnBackupWindowNeedPurge() = 0;
    virtual void OnBackupProgressWindow(std::unique_ptr<ui::ProgressWindow> window) = 0;
    virtual void ShowBackupError(const std::wstring& text) = 0;
    virtual void ShowBackupNotice(const std::wstring& text) = 0;

protected:
    ~BackupCoordinatorHost() = default;
};

std::wstring BackupErrorReason(BackupError error);

// Drives saving and restoring profile backups in the background, managing
// confirmation, progress, deferred start while picture changes are in flight,
// and handoff of a newly installed profile back to Application.
class BackupCoordinator {
public:
    BackupCoordinator(Profile& profile, win::Logger& log, UINT taskMessage,
                      BackupCoordinatorHost& host);
    ~BackupCoordinator();
    BackupCoordinator(const BackupCoordinator&) = delete;
    BackupCoordinator& operator=(const BackupCoordinator&) = delete;

    // One backup is saved or restored at a time. Returns true if one is under
    // way, bringing its window (if any) to the foreground.
    bool ShowUnderWay();
    // True while picture edits must wait because a backup is queued or reading files.
    bool IsBusy() const;
    bool hasRestoredProfile() const { return restored_.has_value(); }

    void StartBackup(const std::filesystem::path& archive);
    void RestoreBackup(const std::filesystem::path& archive, bool askFirst);
    void OnPictureChangesIdle();
    void OnTaskMessage();
    void FinishTask();
    std::optional<RestoredProfile> TakeRestoredProfile();
    void PurgeClosed();
    void Shutdown();

private:
    void StartTask(ui::strings::Text caption, const std::filesystem::path& archive,
                   win::BackgroundTask::Work work, std::function<void()> onDone);
    void OnBackupSaved(const SavedBackup& backup, const std::filesystem::path& archive);
    void OnBackupUnpacked(const std::shared_ptr<UnpackedBackup>& backup,
                          const std::filesystem::path& archive, bool askFirst);
    void AskAboutBackup(const std::shared_ptr<UnpackedBackup>& backup,
                        const std::filesystem::path& archive);
    void InstallUnpackedBackup(const std::shared_ptr<UnpackedBackup>& backup);

    Profile& profile_;
    win::Logger& log_;
    UINT taskMessage_;
    BackupCoordinatorHost& host_;

    std::unique_ptr<win::BackgroundTask> task_;
    std::function<void()> onDone_;
    ui::strings::Text caption_;
    std::wstring name_;
    ui::ProgressWindow* progress_ = nullptr;
    // A backup that waits until the pictures being changed are in place.
    std::optional<std::filesystem::path> waitingBackup_;
    std::optional<RestoredProfile> restored_;
    std::unique_ptr<ui::MessageWindow> restoreWindow_;
};

}  // namespace polarpins::app
