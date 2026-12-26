// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "app/alerts.hpp"
#include "app/backup_archive.hpp"
#include "app/backup_coordinator.hpp"
#include "app/command_line.hpp"
#include "app/language_catalog.hpp"
#include "app/loader_results.hpp"
#include "app/paint_pace.hpp"
#include "app/photo_intake.hpp"
#include "app/photo_loader.hpp"
#include "app/profile.hpp"
#include "app/profile_place.hpp"
#include "app/program_tray_icon.hpp"
#include "app/startup.hpp"
#include "core/photo_list.hpp"
#include "ui/help_host.hpp"
#include "ui/menus.hpp"
#include "ui/options_window.hpp"
#include "ui/photo_desk.hpp"
#include "ui/photo_editors.hpp"
#include "ui/photo_manager.hpp"
#include "win/desktop.hpp"
#include "win/failure.hpp"
#include "win/handles.hpp"
#include "win/logger.hpp"
#include "win/window.hpp"

namespace polarpins::app {

inline constexpr wchar_t kMainWindowClass[] = L"PolarPins.Main";

// The hidden main window: tray icon, timers, the profile and system notifications.
class Application final : public win::Window,
                          public ui::PhotoDeskListener,
                          public ui::PhotoEditorsListener,
                          public ui::PhotoManagerDelegate,
                          public BackupCoordinatorHost {
public:
    Application(CommandLine commandLine, ProfilePlace place);

    // Nothing leaves it: what is thrown ends the program, with a line in the log.
    int Run() noexcept;

    // PhotoDeskListener
    void OnPhotoMenuRequested(core::PhotoId id, POINT screenPoint) override;
    void OnPhotoFilesDropped(core::PhotoId id, std::vector<std::wstring> files) override;
    void OnPhotoPixelsNeeded(const core::PhotoRecord& record, int side) override;
    void OnDeskChanged() override;
    void OnPhotosWaitToBeDrawn() override;
    void OnDeskDisturbed() override;

    // PhotoEditorsListener
    void OnEditorsActivationChanged() override;
    void OnEditorsNeedPurge() override;
    void OnStylesCommitted() override;
    core::PhotoStyle DefaultStyle() const override;
    void OnDefaultStyleChosen(const core::PhotoStyle& style) override;
    void OnStyleSampleNeeded(int side) override;
    std::vector<core::Color> RecentColors() const override;
    void OnColorChosen(core::Color color) override;
    void OnPhotosDeleteConfirmed(std::vector<core::PhotoId> ids) override;
    void OnConfirmDeleteOptionChanged(bool confirm) override;
    void OnThumbnailNeeded(core::PhotoId id) override;
    void OnCropPictureNeeded(core::PhotoId id, const std::filesystem::path& path,
                             int token) override;
    bool OnCropApplied(core::PhotoId id, ui::PictureEdit edit) override;
    void OnCropOptionsChanged(const ui::CropBoardOptions& options) override;
    void OnCropLoadFailed(const std::wstring& fileName) override;
    void OnCropTooNarrow() override;
    void OnCropHelp(const wchar_t* topic) override;

    // PhotoManagerDelegate
    void OnManagerCommand(ui::Command command, std::vector<core::PhotoId> selected,
                          std::optional<core::PhotoId> lead) override;
    void OnManagerMoved(std::vector<core::PhotoId> moved, int position, bool after) override;
    void OnManagerDroppedOnDesktop(std::vector<core::PhotoId> photos, POINT screenPoint) override;
    void OnManagerFilesDropped(std::vector<std::wstring> files,
                               std::optional<core::PhotoId> target) override;
    void OnManagerOptionsChanged(const ui::ManagerOptions& options) override;
    void OnManagerSelectionChanged() override;
    void OnManagerThumbnailNeeded(core::PhotoId id, int side) override;
    bool IsDesktopWindow(HWND window) const override;
    bool CanPastePhotos() const override;
    void OnManagerHelp(const wchar_t* topic) override;

    // BackupCoordinatorHost
    HWND NotifyWindow() const override { return hwnd(); }
    bool IsShuttingDown() const override { return shutDown_; }
    bool HasPendingPictureChanges() const override { return pictureChanges_ > 0; }
    ProfileSnapshot MakeBackupSnapshot() override;
    size_t CurrentPhotoCount() const override;
    core::PhotoId& PhotoIdCounter() override { return options_.photoIdCounter; }
    void OnBackupStateChanged() override { OnDeskChanged(); }
    void OnBackupProfileReady() override { ReplaceProfile(); }
    void OnBackupWindowNeedPurge() override { OnEditorsNeedPurge(); }
    void OnBackupProgressWindow(std::unique_ptr<ui::ProgressWindow> window) override;
    void ShowBackupError(const std::wstring& text) override { alerts_.ShowError(text); }
    void ShowBackupNotice(const std::wstring& text) override;

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    void ShowHelp(const wchar_t* topic);
    ui::HelpSceneSetting HelpScenes() const;
    void StoreHelpGeometry();

    void ShowPhotoManager();
    // The size is in logical pixels. Without a place, the window opens in the
    // middle of the screen that has the mouse pointer.
    void OpenPhotoManager(int width, int height, bool maximized, const core::ScreenRect* place);
    void StoreManagerGeometry();
    void RequestManagerSync();
    // What the Photo Manager shows, in its order.
    std::vector<ui::ManagerItem> ManagerItems() const;
    void SyncManager();
    void HandlePictureChange(PictureChanged& result);

    // Reads the profile, and starts the work once that has worked. Until then
    // nothing is changed. A file that cannot be read is tried again by itself.
    void OpenProfile();
    void Start(const ProfileContents& profile);
    void AskAboutUnreadableProfile(const ProfileContents& profile);
    void ShowProfileIsNewer(const ProfileContents& profile);
    void ShowProfileHasNoFolder();
    void ShowProfileMessage(ui::MessageIcon icon, ui::MessageButtons buttons,
                            const std::wstring& text, ui::MessageWindow::ResultHandler onResult);
    // The language that a new profile starts in, as the options have it.
    std::wstring FirstLanguage();
    void ApplyOptions();
    void ApplyOptionsToDesk();
    // Photos of the profile, from the bottom one to the top one. Restored ones
    // have new pictures, which need thumbnails of their own.
    void LoadPhotos(const std::vector<core::PhotoRecord>& records, bool restored);
    void ShowWelcome();
    // Those that are still loading and those that cannot be read as well, in
    // the order of the list.
    std::vector<core::PhotoRecord> AllRecords() const;
    // The user may be asked about what cannot be saved, unless Windows is
    // shutting down.
    void Shutdown(bool mayAsk);
    // Gives the list and the options to the writer. Not after closing has done so.
    void SaveNow();
    // Something has not been saved for a while, or that is over.
    void OnSaveTroubleChanged();
    void LogSaveFailure(const win::WriteFailure& failure);

    void OnTrayEvent(UINT event, POINT anchor);
    // Shows the menu that a photo has asked for, once the handler of its window has returned.
    void ShowMenuOfPhoto(core::PhotoId id, POINT screenPoint);
    // Windows has changed its accent color, which the palette may take.
    void OnSystemColorsChanged();
    // Gives the palette the mode that Windows has now. Whether the palette has changed.
    bool TakeModeOfWindows();
    void RunDeferredCommand(ui::Command command, std::optional<core::PhotoId> photo);
    ui::MenuState MenuStateFor(bool resizeAndRotate) const;

    void ChooseAndAddPhotos(std::optional<core::PhotoId> inheritFrom);
    void PastePhotos(std::optional<core::PhotoId> inheritFrom);
    void AddFiles(const std::vector<std::wstring>& files, std::optional<core::PhotoId> inheritFrom);
    void DeletePhoto(core::PhotoId id);
    void RemovePhotos(const std::vector<core::PhotoId>& ids);

    void ChooseAndSaveBackup();
    void ChooseAndRestoreBackup();
    void ReplaceProfile();

    void ShowOptions();
    // The window that edits the look of new photos, in the middle of the
    // rectangle or, without one, of the monitor that the pointer is on.
    void ShowDefaultStyle(const core::ScreenRect* centerIn = nullptr);
    void ApplySettings(const core::Settings& settings);
    void OnOptionsSectionToggled(ui::OptionsSection section, bool collapsed);
    void UpdateShading();
    void PurgeClosedWindows();

    std::shared_ptr<LoadBatch> StartBatch(int total, std::optional<core::PhotoId> inheritFrom);
    core::PhotoId NextPhotoId();
    void OnLoaderResults();
    // Draws a slice of the photos that wait to be drawn, and comes back for the rest after the
    // input that waits, or else after the messages that wait.
    void DrawWaitingPhotos();
    void HandleLoaderResult(PhotoResult& result);
    void HandlePhotoLoaded(PhotoLoaded& result);
    // Puts the new photos that the loader has finished into the list, when the program closes.
    void KeepPhotosAddedWhileClosing();
    void HandlePictureDecoded(PictureDecoded& result);
    void PlaceNewPhoto(core::PhotoRecord& record, const LoadBatch* batch, int index);

    CommandLine commandLine_;
    ProfilePlace place_;
    win::Logger log_;
    // An exception that ends the program is written there, from any thread.
    win::FailureLog failureLog_{log_};
    Profile profile_;
    LanguageCatalog languages_;
    Startup startup_;
    core::AppOptions options_;
    // The photos of the profile. The desk gives those that have their pictures a window.
    core::PhotoList photos_;
    ui::PhotoDesk desk_;
    ui::PhotoEditors editors_;
    PhotoIntake intake_;
    BackupCoordinator backups_;
    std::unique_ptr<ui::PhotoManagerWindow> manager_;
    std::unique_ptr<ui::OptionsWindow> optionsWindow_;
    Alerts alerts_{log_, [this] { OnEditorsNeedPurge(); }};
    std::unique_ptr<ui::HelpHost> help_;
    std::unique_ptr<PhotoLoader> loader_;
    // Results taken from the loader and not handled yet. A part of them waits for a timer while
    // input waits, to let it go first, or else for a message behind the others.
    LoaderResults loaderResults_;
    bool loaderRestPosted_ = false;  // kRestOfLoaderResults is on its way
    int pictureChanges_ = 0;         // asked of the loader and not handled yet
    std::mt19937 random_{std::random_device{}()};
    ProgramTrayIcon trayIcon_{log_};
    win::DesktopWatch desktopWatch_;
    ULONGLONG openingSince_ = 0;
    std::string openingProblem_;  // the last one in the log
    bool started_ = false;        // the profile is open
    int exitCode_ = 0;
    bool dialogOpen_ = false;
    bool menuOpen_ = false;
    bool shadingUpdatePosted_ = false;
    bool drawingPosted_ = false;    // kDrawingMessage is on its way
    bool drawingDeferred_ = false;  // the photos that wait are left to kDrawingTimer
    // Has the windows painted while the results of the loader or the photos to draw keep coming.
    PaintPace paintPace_;
    bool managerSyncPosted_ = false;
    bool shutDown_ = false;
    // Closing has given the writer the list and the options for the last time.
    bool lastSaveDone_ = false;
};

}  // namespace polarpins::app
