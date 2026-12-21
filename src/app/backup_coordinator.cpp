// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/backup_coordinator.hpp"

#include <format>
#include <utility>

#include "core/profile_backup.hpp"

namespace polarpins::app {
namespace {

BackupMonitor MonitorOf(win::BackgroundTask& task) {
    return {[&task](int done, int total) { task.Report(done, total); },
            [&task] { return task.canceled(); }};
}

}  // namespace

std::wstring BackupErrorReason(BackupError error) {
    switch (error) {
        case BackupError::NotABackup:
            return ui::strings::kRestoreNotBackup;
        case BackupError::Unreadable:
            return ui::strings::kRestoreUnreadable;
        case BackupError::DiskFull:
            return ui::strings::kErrorDiskFull;
        default:
            return ui::strings::kErrorCannotWrite;
    }
}

BackupCoordinator::BackupCoordinator(Profile& profile, win::Logger& log, UINT taskMessage,
                                     BackupCoordinatorHost& host)
    : profile_(profile), log_(log), taskMessage_(taskMessage), host_(host) {}

BackupCoordinator::~BackupCoordinator() {
    task_.reset();
}

bool BackupCoordinator::ShowUnderWay() {
    if (restoreWindow_ && !restoreWindow_->closed()) {
        restoreWindow_->BringToForeground();
        return true;
    }
    if (progress_) {
        progress_->BringToForeground();
    }
    return task_ || waitingBackup_ || restored_;
}

bool BackupCoordinator::IsBusy() const {
    return waitingBackup_.has_value() || profile_.filesKept();
}

void BackupCoordinator::StartBackup(const std::filesystem::path& archive) {
    if (host_.HasPendingPictureChanges()) {
        waitingBackup_ = archive;
        return;
    }
    waitingBackup_.reset();
    // Until the backup is complete, the picture files stay as the records
    // describe them: deleted ones are kept, and no picture can be changed.
    auto snapshot = std::make_shared<const ProfileSnapshot>(host_.MakeBackupSnapshot());
    profile_.KeepFiles();
    auto saved = std::make_shared<SavedBackup>();
    saved->error = BackupError::CannotWrite;  // until the work says what came of it
    StartTask(
        ui::strings::kBackupProgress, archive,
        [this, snapshot, archive, saved](win::BackgroundTask& task) {
            *saved = SaveBackup(profile_, *snapshot, archive, MonitorOf(task));
        },
        [this, archive, saved] {
            profile_.ReleaseFiles();
            OnBackupSaved(*saved, archive);
        });
}

void BackupCoordinator::OnPictureChangesIdle() {
    if (waitingBackup_) {
        StartBackup(std::filesystem::path(*waitingBackup_));
    }
}

void BackupCoordinator::OnBackupSaved(const SavedBackup& backup,
                                      const std::filesystem::path& archive) {
    if (backup.error == BackupError::Canceled) {
        log_.Write("Backup canceled");
        return;
    }
    if (backup.error != BackupError::None) {
        log_.Write("Backup failed");
        if (!host_.IsShuttingDown()) {
            host_.ShowBackupError(
                ui::strings::Format(ui::strings::kBackupFailed, BackupErrorReason(backup.error)));
        }
        return;
    }
    log_.Write(std::format("Backup has {} photo(s), {} left out", backup.photos, backup.leftOut));
    if (host_.IsShuttingDown()) {
        return;
    }
    const std::wstring text =
        ui::strings::Format(ui::strings::kBackupSaved, backup.photos, archive.wstring());
    if (backup.leftOut == 0) {
        host_.ShowBackupNotice(text);
    } else {
        host_.ShowBackupError(text + L"\n\n" +
                              ui::strings::Format(ui::strings::kBackupLeftOut, backup.leftOut));
    }
}

// The whole backup is unpacked and checked before the user is asked, so a
// damaged one does no harm, and after the answer the profile changes at once.
void BackupCoordinator::RestoreBackup(const std::filesystem::path& archive, bool askFirst) {
    auto backup = std::make_shared<UnpackedBackup>();
    backup->error = BackupError::Unreadable;  // until the work says what came of it
    StartTask(
        ui::strings::kRestoreProgress, archive,
        [this, archive, backup](win::BackgroundTask& task) {
            *backup = UnpackBackup(profile_, archive, MonitorOf(task));
        },
        [this, archive, askFirst, backup] { OnBackupUnpacked(backup, archive, askFirst); });
}

void BackupCoordinator::OnBackupUnpacked(const std::shared_ptr<UnpackedBackup>& backup,
                                         const std::filesystem::path& archive, bool askFirst) {
    if (backup->error == BackupError::Canceled) {
        log_.Write("Restoring canceled");
    } else if (backup->error != BackupError::None) {
        log_.Write("Cannot read the backup");
        if (!host_.IsShuttingDown()) {
            host_.ShowBackupError(
                ui::strings::Format(ui::strings::kRestoreFailed, BackupErrorReason(backup->error)));
        }
    } else if (!host_.IsShuttingDown()) {
        if (askFirst) {
            AskAboutBackup(backup, archive);
        } else {
            InstallUnpackedBackup(backup);
        }
    }
}

void BackupCoordinator::AskAboutBackup(const std::shared_ptr<UnpackedBackup>& backup,
                                       const std::filesystem::path& archive) {
    std::wstring text =
        ui::strings::Format(ui::strings::kRestoreConfirm, archive.filename().wstring(),
                            backup->records.size(), host_.CurrentPhotoCount());
    if (backup->lost > 0) {
        text += L"\n\n" + ui::strings::Format(ui::strings::kRestoreLost, backup->lost);
    }
    const auto discard = [this] {
        StartTask({}, {}, [this](win::BackgroundTask&) { DiscardBackup(profile_); }, [] {});
    };
    restoreWindow_ =
        std::make_unique<ui::MessageWindow>(ui::MessageIcon::Question, ui::MessageButtons::YesNo,
                                            [this, backup, discard](bool accepted) {
                                                if (host_.IsShuttingDown()) {
                                                    return;
                                                }
                                                if (accepted) {
                                                    InstallUnpackedBackup(backup);
                                                } else {
                                                    discard();
                                                }
                                            });
    restoreWindow_->SetClosedHandler([this] { host_.OnBackupWindowNeedPurge(); });
    if (!restoreWindow_->Open(ui::strings::kRestoreTitle, text)) {
        log_.Write(std::format("Restore window failed, error {}", GetLastError()));
        restoreWindow_.reset();
        discard();
    }
}

// The photos of the backup get new ids, so their pictures can be put beside
// those of the current profile, which keeps working until it is replaced.
void BackupCoordinator::InstallUnpackedBackup(const std::shared_ptr<UnpackedBackup>& backup) {
    core::RestorePlan plan = core::PlanRestore(backup->records, host_.PhotoIdCounter());
    host_.OnBackupStateChanged();  // the id counter has moved on
    auto restored = std::make_shared<RestoredProfile>();
    restored->options = backup->options;
    restored->listOrder = std::move(plan.listOrder);
    restored->records = std::move(plan.records);
    std::vector<std::filesystem::path> pictures;
    pictures.reserve(restored->records.size());
    for (const core::PhotoRecord& record : restored->records) {
        pictures.push_back(profile_.PicturePath(record.pictureFile));
    }
    auto installed = std::make_shared<bool>(false);
    StartTask(
        {}, {},
        [this, backup, pictures, installed](win::BackgroundTask&) {
            *installed = InstallBackup(profile_, *backup, pictures);
        },
        [this, restored, installed] {
            if (*installed) {
                restored_ = std::move(*restored);
                host_.OnBackupProfileReady();
                return;
            }
            log_.Write("Cannot put the restored pictures in place");
            if (!host_.IsShuttingDown()) {
                host_.ShowBackupError(ui::strings::Format(
                    ui::strings::kRestoreFailed, BackupErrorReason(BackupError::CannotWrite)));
            }
        });
}

void BackupCoordinator::StartTask(ui::strings::Text caption, const std::filesystem::path& archive,
                                  win::BackgroundTask::Work work, std::function<void()> onDone) {
    caption_ = caption;
    name_ = archive.filename().wstring();
    onDone_ = std::move(onDone);
    task_ =
        std::make_unique<win::BackgroundTask>(host_.NotifyWindow(), taskMessage_, std::move(work));
}

void BackupCoordinator::OnTaskMessage() {
    if (!task_) {
        return;  // a message that was late
    }
    const bool finished = task_->finished();
    const win::BackgroundTask::Progress progress = task_->TakeProgress();
    if (!progress_ && !finished && progress.total > 1) {
        auto window = std::make_unique<ui::ProgressWindow>(caption_, progress.total, [this] {
            if (task_) {
                task_->Cancel();
            }
        });
        if (window->Open()) {
            progress_ = window.get();
            host_.OnBackupProgressWindow(std::move(window));
        }
    }
    if (progress_) {
        progress_->SetProgress(progress.done, name_);
    }
    if (finished) {
        FinishTask();
    }
}

void BackupCoordinator::FinishTask() {
    if (!task_) {
        return;
    }
    task_->Stop();  // unless the work is done, it is canceled and waited for
    if (!task_->failure().empty()) {
        // Its result is what it was before the work, which is an error.
        log_.Write("The backup task threw: " + task_->failure());
    }
    task_.reset();
    if (progress_) {
        progress_->Finish();
        progress_ = nullptr;
    }
    const std::function<void()> onDone = std::exchange(onDone_, nullptr);
    onDone();  // may start another task
}

std::optional<RestoredProfile> BackupCoordinator::TakeRestoredProfile() {
    std::optional<RestoredProfile> profile = std::move(restored_);
    restored_.reset();
    return profile;
}

void BackupCoordinator::PurgeClosed() {
    if (restoreWindow_ && restoreWindow_->closed()) {
        restoreWindow_.reset();
    }
}

void BackupCoordinator::Shutdown() {
    waitingBackup_.reset();
    FinishTask();
}

}  // namespace polarpins::app
