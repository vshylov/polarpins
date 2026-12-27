// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/application.hpp"

#include <shellapi.h>
#include <windowsx.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <format>
#include <ranges>
#include <span>
#include <utility>

#include "app/main_window_messages.hpp"
#include "app/photo_tasks.hpp"
#include "app/resource.hpp"
#include "core/help_contents.hpp"
#include "core/photo_list.hpp"
#include "core/photo_style.hpp"
#include "core/placement.hpp"
#include "core/profile_backup.hpp"
#include "core/recent_colors.hpp"
#include "core/welcome.hpp"
#include "ui/clipboard.hpp"
#include "ui/dialogs.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/desktop.hpp"
#include "win/file_io.hpp"
#include "win/package.hpp"
#include "win/startup_task.hpp"
#include "win/taskbar_theme.hpp"
#include "win/ui_languages.hpp"
#include "win/window_icons.hpp"

namespace polarpins::app {
namespace {

constexpr UINT_PTR kDesktopWatchTimer = 1;
constexpr UINT kDesktopWatchIntervalMs = 2000;
constexpr UINT_PTR kMemoryTimer = 2;
constexpr UINT kMemoryIntervalMs = 2500;
constexpr UINT_PTR kSaveTimer = 3;
constexpr UINT kSaveDelayMs = 400;
constexpr UINT_PTR kLoaderTimer = 4;
constexpr UINT_PTR kAccentTimer = 5;
// Windows announces a new accent color several times over. The color is
// read once the announcements have stopped and every part of Windows knows it.
constexpr UINT kAccentSettleMs = 250;
constexpr UINT_PTR kRestoreTimer = 6;
constexpr UINT kRestoreRetryMs = 100;
constexpr UINT_PTR kOpenProfileTimer = 7;
constexpr UINT kOpenProfileRetryMs = 500;
constexpr UINT_PTR kOrderTimer = 8;
// How long after Windows has told a photo of another place in the Z-order the desk puts its
// order right. Windows tells all the photos that it moves in one go, one after another and
// from another thread when Explorer does it: a tenth of a millisecond apart for 153 photos.
// A message that the program posted to itself was handled between every two of them.
constexpr UINT kOrderDelayMs = 30;
constexpr UINT_PTR kSettleTimer = 9;
// How long after Windows has moved the photos, or wanted to, the desk looks whether they still
// lie right over the desktop. Windows asks the windows of a move one after another, and has
// moved nothing yet when the first of them hears of it: the desktop not either.
constexpr UINT kSettleDelayMs = 150;
constexpr UINT_PTR kDrawingTimer = 10;
// How long photos that have changed together are drawn before something else gets its turn, as
// for the results of the loader.
constexpr std::chrono::milliseconds kDrawingSlice{30};
// How long a profile that cannot be read is tried again before the user is
// asked: at logon, another program may have a file open for a while.
constexpr ULONGLONG kOpenProfileQuietMs = 10000;
// How long the last lines of the log are waited for when Windows shuts down. As long as a
// file of the profile that keeps failing gets then.
constexpr std::chrono::milliseconds kLogPatienceAtShutdown{2000};

// As packaging/windows/AppxManifest.xml has it.
constexpr wchar_t kStartupTaskId[] = L"PolarPinsStartup";

constexpr size_t kMaxErrorsShown = 5;
constexpr int kConfirmThumbnailSide = 128;

// For the log, which has plain letters only. The names that Windows gives its
// languages have no others, and the name of a language file seldom has.
std::string PlainLetters(std::wstring_view text) {
    std::string plain;
    for (const wchar_t c : text) {
        plain += c >= L' ' && c <= L'~' ? static_cast<char>(c) : '?';
    }
    return plain;
}

std::unique_ptr<win::StartupEntry> StartupEntryFor(const ProfilePlace& place, win::Logger& log) {
    if (!place.ManagesAutoStart()) {
        return nullptr;
    }
    if (place.kind == ProfileKind::Package) {
        return std::make_unique<win::StartupTask>(
            kStartupTaskId, [&log](const std::string& line) { log.Write(line); });
    }
    return std::make_unique<win::AutoStart>(ui::strings::kAppName, win::ExecutablePath());
}

}  // namespace

Application::Application(CommandLine commandLine, ProfilePlace place)
    : commandLine_(std::move(commandLine)),
      place_(std::move(place)),
      log_(place_.folder / core::kLogFile),
      profile_(place_.folder),
      languages_(profile_.LanguagesFolder()),
      startup_(StartupEntryFor(place_, log_)),
      desk_(log_, static_cast<ui::PhotoDeskListener&>(*this), photos_),
      editors_(photos_, desk_, static_cast<ui::PhotoEditorsListener&>(*this)),
      backups_(profile_, log_, kBackupMessage, static_cast<BackupCoordinatorHost&>(*this)) {}

int Application::Run() noexcept try {
    if (!RegisterWindowClass(kMainWindowClass, 0, nullptr) ||
        !CreateNative(kMainWindowClass, WS_EX_TOOLWINDOW, WS_POPUP, nullptr)) {
        log_.Write(std::format("Main window creation failed, error {}", GetLastError()));
        return 1;
    }
    win::WindowIcons::SetSource(GetModuleHandleW(nullptr), IDI_APP);
    if (place_.kind == ProfileKind::Portable) {
        log_.Write("Portable copy: the profile is in the folder Data beside the program");
    } else if (place_.passedOverData) {
        log_.Write("The folder Data beside the program has other files in it and is left alone");
    }
    if (place_.kind == ProfileKind::Package) {
        log_.Write("The profile is in the folder of the package");
        if (!win::RestartAfterUpdates()) {
            log_.Write("Windows will not start the program again after an update");
        }
    }
    openingSince_ = GetTickCount64();
    OpenProfile();

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!intake_.HandleProgressDialogMessage(message) &&
            !ui::SdiWindow::RouteMessage(message) && !ui::DialogWindow::RouteMessage(message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    log_.Write("Exit");
    return static_cast<int>(message.wParam);
} catch (...) {
    // Thrown outside every window procedure, as while the profile is opened.
    win::FailWithException();
    return static_cast<int>(win::kFailureExitCode);
}

void Application::OpenProfile() {
    if (started_ || shutDown_) {
        return;
    }
    const ProfileContents profile = profile_.Open();
    switch (profile.status) {
        case ProfileStatus::Ready:
            KillTimer(hwnd(), kOpenProfileTimer);
            alerts_.DismissAboutProfile();
            Start(profile);
            break;
        case ProfileStatus::Unreadable: {
            SetTimer(hwnd(), kOpenProfileTimer, kOpenProfileRetryMs, nullptr);
            std::string problem = std::format("Cannot read {}, error {}",
                                              profile.file.filename().string(), profile.error);
            if (problem != openingProblem_) {
                log_.Write(problem);
                openingProblem_ = std::move(problem);
            }
            if (!alerts_.showsAboutProfile() &&
                GetTickCount64() - openingSince_ >= kOpenProfileQuietMs) {
                AskAboutUnreadableProfile(profile);
            }
            break;
        }
        case ProfileStatus::Newer:
            KillTimer(hwnd(), kOpenProfileTimer);
            log_.Write("A newer version has saved the profile");
            ShowProfileIsNewer(profile);
            break;
        case ProfileStatus::NoFolder:
            KillTimer(hwnd(), kOpenProfileTimer);
            ShowProfileHasNoFolder();
            break;
    }
}

// While the question is there, the file is still tried again. Once it can be
// read, the question goes and the work starts.
void Application::AskAboutUnreadableProfile(const ProfileContents& profile) {
    languages_.Activate(profile.options.settings.language);
    ShowProfileMessage(
        ui::MessageIcon::Question, ui::MessageButtons::YesNo,
        ui::strings::Format(ui::strings::kProfileUnreadable, profile.file.wstring(),
                            FileErrorReason(profile.error, ui::strings::kErrorUnreadable)),
        [this](bool tryAgain) {
            // Not from here: the question may have to be asked again, and
            // this window has to live until its handler returns.
            PostMessageW(hwnd(), tryAgain ? kOpenProfileMessage : WM_CLOSE, 0, 0);
        });
}

void Application::ShowProfileIsNewer(const ProfileContents& profile) {
    languages_.Activate(profile.options.settings.language);
    ShowProfileMessage(
        ui::MessageIcon::Error, ui::MessageButtons::Ok,
        ui::strings::Format(ui::strings::kProfileNewer, profile_.directory().wstring()),
        [this](bool) { PostMessageW(hwnd(), WM_CLOSE, 0, 0); });
}

// Nothing of a profile is there, also no language: the message is in English.
void Application::ShowProfileHasNoFolder() {
    exitCode_ = 1;
    ShowProfileMessage(
        ui::MessageIcon::Error, ui::MessageButtons::Ok,
        ui::strings::Format(ui::strings::kErrorProfile, profile_.directory().wstring()),
        [this](bool) { PostMessageW(hwnd(), WM_CLOSE, 0, 0); });
}

void Application::ShowProfileMessage(ui::MessageIcon icon, ui::MessageButtons buttons,
                                     const std::wstring& text,
                                     ui::MessageWindow::ResultHandler onResult) {
    if (!alerts_.ShowAboutProfile(icon, buttons, text, std::move(onResult))) {
        // Without the window, nothing would ever end the program.
        exitCode_ = 1;
        PostMessageW(hwnd(), WM_CLOSE, 0, 0);
    }
}

void Application::Start(const ProfileContents& profile) {
    started_ = true;
    trayIcon_.Show(hwnd(), kTrayMessage);
    profile_.NotifyOfSaveTrouble(hwnd(), kSaveTroubleMessage);
    loader_ = std::make_unique<PhotoLoader>(hwnd(), kLoaderMessage);

    options_ = profile.options;
    if (profile.isNew) {
        options_.settings.language = FirstLanguage();
    }
    ApplyOptions();
    photos_.Reset(profile.photos, core::ListOrderOf(profile.photos));
    LoadPhotos(profile.photos, false);
    log_.Write(std::format("Profile has {} photo(s)", profile.photos.size()));

    if (!commandLine_.restoreFile.empty()) {
        backups_.RestoreBackup(commandLine_.restoreFile, false);
    } else if (!commandLine_.backupFile.empty()) {
        backups_.StartBackup(commandLine_.backupFile);
    } else if (profile.isNew && !commandLine_.noWelcome) {
        ShowWelcome();
    }
    if (!desktopWatch_.Start(hwnd(), kDesktopMovedMessage)) {
        log_.Write("Windows will not tell when the desktop has another window");  // the timer does
    }
    SetTimer(hwnd(), kDesktopWatchTimer, kDesktopWatchIntervalMs, nullptr);
    SetTimer(hwnd(), kMemoryTimer, kMemoryIntervalMs, nullptr);
}

// Nobody has chosen a language for a new profile yet, so it takes the one that Windows shows
// its own texts in, if the program has it. From then on the language is a setting like any
// other: it is saved with the profile, and Windows is not asked again. The command line can
// name the language instead, for someone who starts the program for others, and for the tests,
// which must not depend on the Windows that they run on.
std::wstring Application::FirstLanguage() {
    std::wstring language;
    std::string reason;
    if (commandLine_.language.empty()) {
        const std::vector<std::wstring> preferred = win::PreferredUiLanguages();
        language = languages_.ForLocales(preferred);
        for (const std::wstring& name : preferred) {
            reason += (reason.empty() ? "Windows has " : ", ") + PlainLetters(name);
        }
        if (reason.empty()) {
            reason = "Windows names none";
        }
    } else {
        language = languages_.IdOf(commandLine_.language);
        reason = "asked for at start";
    }
    log_.Write(std::format("Language of a new profile: {} ({})",
                           language.empty() ? "English" : PlainLetters(language), reason));
    return language;
}

void Application::ApplyOptions() {
    languages_.Activate(options_.settings.language);
    ui::chrome::UseSystemAccent(options_.settings.systemAccentColor);
    if (!startup_.OnProfileOpened(options_.settings.autoStart)) {
        log_.Write("Cannot update the startup entry");
    }
    ApplyOptionsToDesk();
}

void Application::LoadPhotos(const std::vector<core::PhotoRecord>& records, bool restored) {
    // The pictures are decoded for the monitors that there are, where the desk will put the
    // photos, and not for those of the list, which may be other ones or none at all.
    const std::vector<core::MonitorBounds> monitors = win::EnumerateMonitors();
    for (const core::PhotoRecord& record : records) {
        // From the bottom photo to the top one, so each new window lands on top.
        loader_->Enqueue(ListedPhotoTask(profile_, record, monitors,
                                         options_.settings.adaptToResolution, restored));
    }
}

// At its first start, the program would show nothing but an icon among those of the taskbar,
// which Windows may hide. So a new profile starts with five photos in the middle of the main
// display, and with the Photo Manager below them. The program draws their pictures itself.
// From then on they are photos like any other: they are in the profile with their pictures,
// and they do not come back once they have been deleted.
void Application::ShowWelcome() {
    const core::MonitorBounds monitor = win::PrimaryMonitor();
    const std::vector<core::ScreenRect> workAreas = win::EnumerateWorkAreas();
    const core::WelcomeLayout layout = core::MakeWelcomeLayout(
        monitor, core::WorkAreaOf(monitor, workAreas), options_.defaultStyle,
        options_.photoManager.width, options_.photoManager.height);

    // One batch, as photos that the user adds are, but too quick for a window that shows
    // how far it is. If a picture cannot be stored, the user is told as for any new photo.
    const auto batch = std::make_shared<LoadBatch>();
    batch->total = core::kWelcomePictureCount;

    // The photos are numbered from left to right, which is their order in the Photo Manager.
    std::array<PhotoTask, core::kWelcomePictureCount> tasks;
    std::vector<core::PhotoId> listOrder;
    for (size_t i = 0; i < tasks.size(); ++i) {
        PhotoTask& task = tasks[i];
        task = WelcomePhotoTask(profile_, NextPhotoId(), static_cast<core::WelcomePicture>(i),
                                layout.photos[i], options_.defaultStyle, monitor);
        task.batchIndex = static_cast<int>(i);
        task.batch = batch;
        listOrder.push_back(task.record.id);
    }
    photos_.SetOrder(std::move(listOrder));
    // They are put on the desktop from the bottom one to the top one, as each new photo
    // lies on top.
    for (const core::WelcomePicture picture : core::kWelcomeStack) {
        loader_->Enqueue(std::move(tasks[static_cast<size_t>(picture)]));
    }
    log_.Write(std::format("New profile: {} photos to start with, {} logical pixels each",
                           tasks.size(), layout.photos[0].sideLength));
    OpenPhotoManager(layout.managerWidth, layout.managerHeight, false, &layout.manager);
}

void Application::ApplyOptionsToDesk() {
    desk_.SetSettings({options_.settings.naturalShuffling, options_.settings.adaptToResolution,
                       options_.texturedBackground});
    desk_.SetLocked(options_.photosLocked);
}

// What the pictures of the help show of this run: the languages of the Settings window, and
// the icons of the notification area.
ui::HelpSceneSetting Application::HelpScenes() const {
    return {languages_.List(), options_.settings.language, IDI_TRAY_ON_LIGHT, IDI_TRAY_ON_DARK};
}

void Application::ShowHelp(const wchar_t* topic) {
    if (!help_) {
        help_ = std::make_unique<ui::HelpHost>(hwnd(), kHelpClosedMessage);
        help_->SetScenes(HelpScenes());
    }
    help_->Show(topic, options_.help);
}

void Application::StoreHelpGeometry() {
    if (!help_) {
        return;
    }
    if (const auto geometry = help_->TakeGeometry()) {
        options_.help = *geometry;
        OnDeskChanged();
    }
}

void Application::OnCropHelp(const wchar_t* topic) {
    ShowHelp(topic);
}

void Application::OnManagerHelp(const wchar_t* topic) {
    ShowHelp(topic);
}

std::vector<core::PhotoRecord> Application::AllRecords() const {
    return photos_.All();
}

void Application::SaveNow() {
    // Closing takes the photos off the desk after its last save: a list made from then on
    // would have none of them. The program may run on for a while, as it does when Windows
    // shuts down, with windows that still save, such as that of the options.
    if (lastSaveDone_) {
        return;
    }
    KillTimer(hwnd(), kSaveTimer);
    options_.photosLocked = desk_.locked();
    profile_.SavePhotos(AllRecords());
    profile_.SaveOptions(options_);
}

void Application::OnSaveTroubleChanged() {
    if (shutDown_) {
        return;
    }
    const std::optional<win::WriteFailure> trouble = profile_.saveTrouble();
    if (!trouble) {
        log_.Write("The profile is being saved again");
        alerts_.DismissSaveTrouble();
        return;
    }
    LogSaveFailure(*trouble);
    alerts_.ShowSaveTrouble(ui::strings::Format(
        ui::strings::kErrorSave, FileErrorReason(trouble->error, ui::strings::kErrorCannotWrite)));
}

void Application::LogSaveFailure(const win::WriteFailure& failure) {
    log_.Write(
        std::format("Cannot save {}, error {}", failure.path.filename().string(), failure.error));
}

void Application::Shutdown(bool mayAsk) {
    if (shutDown_) {
        return;
    }
    shutDown_ = true;
    KillTimer(hwnd(), kOpenProfileTimer);
    if (menuOpen_) {
        // This runs inside a menu of the program, whose commands are for what is going away.
        // Windows closes the menu when the main window goes, but not when it shuts down.
        EndMenu();
    }
    if (!started_) {
        return;  // nothing has changed, and nothing of the profile is known to save
    }
    desktopWatch_.Stop();
    KillTimer(hwnd(), kDesktopWatchTimer);
    KillTimer(hwnd(), kOrderTimer);
    KillTimer(hwnd(), kSettleTimer);
    KillTimer(hwnd(), kMemoryTimer);
    KillTimer(hwnd(), kLoaderTimer);
    KillTimer(hwnd(), kDrawingTimer);
    KillTimer(hwnd(), kAccentTimer);
    // A backup that is not complete is given up. A restored profile whose
    // pictures are in place still replaces the current one.
    backups_.Shutdown();
    ReplaceProfile();
    DiscardBackup(profile_);
    if (loader_) {
        loader_->Stop();  // waits for the files being processed
        loaderResults_.Add(loader_->TakeResults());
        for (PhotoResult& result : loaderResults_.waiting()) {
            if (auto* changed = std::get_if<PictureChanged>(&result)) {
                HandlePictureChange(*changed);  // already written to disk
            }
        }
        KeepPhotosAddedWhileClosing();
        loaderResults_.waiting().clear();
        loader_.reset();
    }
    for (const core::PhotoRecord& record : intake_.abandoned() | std::views::values) {
        profile_.DeletePhotoFiles(record);
    }
    editors_.CancelAll();  // an unconfirmed preview must not reach the profile
    if (help_) {
        help_->Shutdown();
        StoreHelpGeometry();
    }
    StoreManagerGeometry();
    desk_.SetAttended({});
    SaveNow();
    lastSaveDone_ = true;
    trayIcon_.Hide();
    // Without photos, the desktop does not wait for this thread anymore. What
    // follows may take a while.
    desk_.RemoveAll();
    while (!profile_.Flush()) {
        const win::WriteFailure failure = profile_.saveFailure().value_or(win::WriteFailure{});
        LogSaveFailure(failure);
        if (!mayAsk || !alerts_.AskToSaveAgain(ui::strings::Format(
                           ui::strings::kErrorSaveAtExit,
                           FileErrorReason(failure.error, ui::strings::kErrorCannotWrite)))) {
            break;
        }
    }
}

LRESULT Application::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == win::TaskbarCreatedMessage() && message != 0) {
        if (!started_ || shutDown_) {
            return 0;
        }
        trayIcon_.OnTaskbarCreated();
        desk_.EnsureAttached();
        return 0;
    }
    if (message == SecondStartMessage() && message != 0) {
        // The program was started once more, and that copy has ended: see main.cpp. Whoever
        // started it gets what a click on the icon gives, and nothing while that gives nothing.
        log_.Write("Started again: the Photo Manager is asked for");
        RunDeferredCommand(ui::Command::PhotoManager, std::nullopt);
        return 0;
    }
    switch (message) {
        case kTrayMessage:
            OnTrayEvent(LOWORD(lParam), POINT{GET_X_LPARAM(wParam), GET_Y_LPARAM(wParam)});
            return 0;
        case kDeferredCommandMessage: {
            const auto photo =
                lParam != 0 ? std::optional<core::PhotoId>(static_cast<core::PhotoId>(lParam))
                            : std::nullopt;
            RunDeferredCommand(static_cast<ui::Command>(wParam), photo);
            return 0;
        }
        case kLoaderMessage:
            if (wParam == kRestOfLoaderResults) {
                loaderRestPosted_ = false;
            }
            // Results put off until the input is handled wait for their timer.
            if (!loaderResults_.deferred()) {
                OnLoaderResults();
            }
            return 0;
        case kShadingMessage:
            shadingUpdatePosted_ = false;
            UpdateShading();
            return 0;
        case kDrawingMessage:
            drawingPosted_ = false;
            // Photos put off until the input is handled wait for their timer.
            if (!drawingDeferred_) {
                DrawWaitingPhotos();
            }
            return 0;
        case kPurgeMessage:
            PurgeClosedWindows();
            return 0;
        case kManagerSyncMessage:
            managerSyncPosted_ = false;
            SyncManager();
            return 0;
        case kHelpClosedMessage:
            StoreHelpGeometry();
            return 0;
        case kBackupMessage:
            backups_.OnTaskMessage();
            return 0;
        case kSaveTroubleMessage:
            OnSaveTroubleChanged();
            return 0;
        case kOpenProfileMessage:
            OpenProfile();
            return 0;
        case kDesktopMovedMessage:
            if (!shutDown_) {
                desk_.EnsureAttached();
            }
            return 0;
        case kPhotoMenuMessage:
            ShowMenuOfPhoto(static_cast<core::PhotoId>(wParam),
                            POINT{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
            return 0;
        case WM_TIMER:
            if (wParam == kDesktopWatchTimer) {
                // Windows does not report the owner's death to an owned window,
                // and TaskbarCreated can arrive many seconds late.
                desk_.EnsureAttached();
                // Nor does anything say when a taskbar that was too busy for the icon can
                // take it.
                trayIcon_.OfferAgain();
            } else if (wParam == kOrderTimer) {
                KillTimer(hwnd(), kOrderTimer);
                desk_.KeepOrder();
            } else if (wParam == kSettleTimer) {
                KillTimer(hwnd(), kSettleTimer);
                desk_.Settle();
            } else if (wParam == kMemoryTimer) {
                desk_.ReleaseIdleMemory();
                intake_.PurgeClosedProgressWindows();
            } else if (wParam == kSaveTimer) {
                SaveNow();
            } else if (wParam == kLoaderTimer) {
                OnLoaderResults();
            } else if (wParam == kDrawingTimer) {
                DrawWaitingPhotos();
            } else if (wParam == kRestoreTimer) {
                ReplaceProfile();
            } else if (wParam == kOpenProfileTimer) {
                OpenProfile();
            } else if (wParam == kAccentTimer) {
                KillTimer(hwnd(), kAccentTimer);
                const bool accentChanged = ui::chrome::RefreshSystemAccent();
                if (const bool modeChanged = TakeModeOfWindows(); accentChanged || modeChanged) {
                    ui::chrome::NotifyPaletteChanged();
                }
            }
            return 0;
        case WM_DISPLAYCHANGE:
            desk_.OnDisplayChanged();
            trayIcon_.Refresh();
            break;
        case WM_DPICHANGED:
            // The taskbar does not ask for a new picture when its scale changes: it stretches
            // the one it has. This window lies on the primary monitor. A taskbar elsewhere
            // that changes its size changes the work area, which WM_SETTINGCHANGE reports.
            trayIcon_.Refresh();
            return 0;
        case WM_DWMCOLORIZATIONCOLORCHANGED:
            OnSystemColorsChanged();
            break;
        case WM_SETTINGCHANGE:
            // The name that Windows gives a change of its accent color, and of its mode.
            if (lParam && CompareStringOrdinal(reinterpret_cast<const wchar_t*>(lParam), -1,
                                               L"ImmersiveColorSet", -1, FALSE) == CSTR_EQUAL) {
                OnSystemColorsChanged();
            }
            [[fallthrough]];
        case WM_SYSCOLORCHANGE:
            // The mode of Windows or a contrast theme may have recolored the taskbar, or the
            // taskbar may have another scale.
            trayIcon_.Refresh();
            break;
        case WM_QUERYENDSESSION:
            return TRUE;
        case WM_ENDSESSION:
            if (wParam) {
                Shutdown(false);
                // Windows may end the program as soon as this returns, and nothing would then
                // wait for the thread of the log. The photos are gone, so the desktop does not
                // wait for this.
                log_.Flush(kLogPatienceAtShutdown);
                if (lParam & ENDSESSION_CLOSEAPP) {
                    // Windows goes on and only wants the files of the program, as to update
                    // its package. It waits half a minute for the program to end by itself.
                    DestroyWindow(hwnd());
                }
            }
            return 0;
        case WM_CLOSE:
            if (shutDown_) {
                return 0;  // it is closing already, and may be asking a question
            }
            // Smart autorun: a program the user has closed does not come back at the next
            // logon. When Windows shuts down, this message does not arrive.
            if (started_ && !startup_.OnClosedByUser(options_.settings.autoStart)) {
                log_.Write("Cannot remove the startup entry");
            }
            Shutdown(true);
            DestroyWindow(hwnd());
            return 0;
        case WM_DESTROY:
            Shutdown(false);
            PostQuitMessage(exitCode_);
            return 0;
        default:
            break;
    }
    return Window::OnMessage(message, wParam, lParam);
}

void Application::OnDeskChanged() {
    if (!shutDown_ && hwnd()) {
        SetTimer(hwnd(), kSaveTimer, kSaveDelayMs, nullptr);
        RequestManagerSync();
    }
}

void Application::OnPhotosWaitToBeDrawn() {
    if (!drawingPosted_ && !drawingDeferred_ && !shutDown_ && hwnd()) {
        drawingPosted_ = PostMessageW(hwnd(), kDrawingMessage, 0, 0) != FALSE;
    }
}

void Application::DrawWaitingPhotos() {
    KillTimer(hwnd(), kDrawingTimer);
    drawingDeferred_ = false;
    if (shutDown_) {
        return;
    }
    // The next part comes with a posted message, which Windows lets go before any painting.
    paintPace_.Paint();
    if (!desk_.DrawWaiting(kDrawingSlice)) {
        return;
    }
    // A timer comes after the input, and a posted message would not.
    if (InputWaits()) {
        drawingDeferred_ = SetTimer(hwnd(), kDrawingTimer, USER_TIMER_MINIMUM, nullptr) != 0;
    }
    OnPhotosWaitToBeDrawn();
}

void Application::OnDeskDisturbed() {
    if (shutDown_ || !hwnd()) {
        return;
    }
    // Soon, for an order that Windows has changed: but once for all the photos that tell of
    // it. And later, when Windows has finished, for the place of all of them. Each news starts
    // both timers again.
    SetTimer(hwnd(), kOrderTimer, kOrderDelayMs, nullptr);
    SetTimer(hwnd(), kSettleTimer, kSettleDelayMs, nullptr);
}

ui::MenuState Application::MenuStateFor(bool resizeAndRotate) const {
    return {resizeAndRotate, desk_.locked(), ui::ClipboardHasPictures(hwnd())};
}

void Application::OnEditorsActivationChanged() {
    // Windows names the new foreground window only after the activation messages, and not
    // always then: UpdateShading does not take its word alone. Nothing asks again later, so
    // every way in which a window comes to the foreground or leaves it has to lead here.
    if (!shadingUpdatePosted_ && hwnd()) {
        shadingUpdatePosted_ = true;
        PostMessageW(hwnd(), kShadingMessage, 0, 0);
    }
}

void Application::UpdateShading() {
    // A menu takes the foreground for a moment, which should not flash the shading.
    if (menuOpen_ || shutDown_) {
        return;
    }
    // After a click on the desktop, Windows can still name here the window that it has just
    // told that it is no longer the active one, and nothing asks again later. So a window
    // counts only if it has not heard that (TopLevelWindow::active): the Photo Manager here,
    // and the editors in AttendedBy.
    std::optional<std::vector<core::PhotoId>> attended;
    const HWND foreground = GetForegroundWindow();
    if (manager_ && !manager_->closed() && foreground == manager_->hwnd() && manager_->active()) {
        if (options_.settings.photoManager.bringForward && !IsIconic(foreground)) {
            attended = manager_->SelectedIds();
        }
    } else if (options_.settings.bringForward) {
        attended = editors_.AttendedBy(foreground);
    }
    desk_.SetAttended(std::move(attended).value_or(std::vector<core::PhotoId>{}));
}

void Application::OnEditorsNeedPurge() {
    OnEditorsActivationChanged();
    if (hwnd()) {
        PostMessageW(hwnd(), kPurgeMessage, 0, 0);
    }
}

void Application::PurgeClosedWindows() {
    editors_.PurgeClosed();
    if (manager_ && manager_->closed()) {
        manager_.reset();
    }
    if (optionsWindow_ && optionsWindow_->closed()) {
        optionsWindow_.reset();
    }
    alerts_.PurgeClosed();
    backups_.PurgeClosed();
}

void Application::OnStylesCommitted() {
    SaveNow();
}

core::PhotoStyle Application::DefaultStyle() const {
    return options_.defaultStyle;
}

// Photos that are there keep their look: the style is for those to come.
void Application::OnDefaultStyleChosen(const core::PhotoStyle& style) {
    options_.defaultStyle = style;
    SaveNow();
}

// The sample shows the top photo, which is the one that the user sees whole.
// Without photos, it keeps the picture that the window has drawn.
void Application::OnStyleSampleNeeded(int side) {
    const std::vector<core::PhotoRecord> records = photos_.ShownRecords();
    const auto top = std::ranges::max_element(records, {}, &core::PhotoRecord::order);
    if (loader_ && top != records.end()) {
        loader_->Enqueue(ThumbnailTask(profile_, *top, DecodePurpose::StyleSample, side));
    }
}

void Application::ShowDefaultStyle(const core::ScreenRect* centerIn) {
    // The texture of the frame is a setting of the program, and the sample has it.
    core::PhotoStyle style = options_.defaultStyle;
    style.texturedBackground = options_.texturedBackground;
    editors_.ShowDefaultStyle(style, centerIn);
}

std::vector<core::Color> Application::RecentColors() const {
    return options_.recentColors;
}

// Kept also when the properties window is canceled afterward: the color was
// tried, and may be wanted again.
void Application::OnColorChosen(core::Color color) {
    core::RememberColor(options_.recentColors, color);
    if (!shutDown_ && hwnd()) {
        SetTimer(hwnd(), kSaveTimer, kSaveDelayMs, nullptr);
    }
}

void Application::OnPhotosDeleteConfirmed(std::vector<core::PhotoId> ids) {
    RemovePhotos(ids);
}

void Application::OnConfirmDeleteOptionChanged(bool confirm) {
    options_.settings.confirmDelete = confirm;
    OnDeskChanged();
}

void Application::OnThumbnailNeeded(core::PhotoId id) {
    const std::optional<core::PhotoRecord> record = photos_.ShownRecord(id);
    if (loader_ && record) {
        loader_->Enqueue(ThumbnailTask(profile_, *record, DecodePurpose::ConfirmThumbnail,
                                       kConfirmThumbnailSide));
    }
}

void Application::ShowOptions() {
    if (optionsWindow_ && !optionsWindow_->closed()) {
        optionsWindow_->BringToForeground();
        return;
    }
    core::Settings shown = options_.settings;
    shown.autoStart = startup_.Shown(shown.autoStart);
    optionsWindow_ = std::make_unique<ui::OptionsWindow>(
        shown, options_.optionsCollapsed, languages_.List(), startup_.CanBeUsed(),
        [this](const core::Settings& settings) { ApplySettings(settings); },
        [this](ui::OptionsSection section, bool collapsed) {
            OnOptionsSectionToggled(section, collapsed);
        });
    optionsWindow_->SetClosedHandler([this] { OnEditorsNeedPurge(); });
    optionsWindow_->SetActivationHandler([this] { OnEditorsActivationChanged(); });
    if (!optionsWindow_->Open()) {
        log_.Write(std::format("Options window failed, error {}", GetLastError()));
        optionsWindow_.reset();
    }
}

// The OK button of the Settings window. The settings are taken over as a whole, so one that is
// only kept and asked for later needs no line here.
void Application::ApplySettings(const core::Settings& settings) {
    const core::Settings before = std::exchange(options_.settings, settings);
    if (!startup_.OnChosen(settings.autoStart)) {
        log_.Write("Cannot update the startup entry");
    }
    if (settings.language != before.language) {
        languages_.Activate(settings.language);
        ui::strings::NotifyLanguageChanged();
        if (help_) {
            help_->SetScenes(HelpScenes());
        }
    }
    if (settings.systemAccentColor != before.systemAccentColor) {
        ui::chrome::UseSystemAccent(settings.systemAccentColor);
        ui::chrome::NotifyPaletteChanged();
    }
    desk_.SetSettings(
        {settings.naturalShuffling, settings.adaptToResolution, options_.texturedBackground});
    if (manager_ && !manager_->closed()) {
        manager_->SetOptions(settings.photoManager);
    }
    editors_.SetCropOptions(settings.cropBoard);
    OnEditorsActivationChanged();
    SaveNow();
}

void Application::OnOptionsSectionToggled(ui::OptionsSection section, bool collapsed) {
    switch (section) {
        case ui::OptionsSection::Program:
            options_.optionsCollapsed.program = collapsed;
            break;
        case ui::OptionsSection::Photos:
            options_.optionsCollapsed.photos = collapsed;
            break;
        case ui::OptionsSection::PhotoManager:
            options_.optionsCollapsed.photoManager = collapsed;
            break;
        case ui::OptionsSection::CropBoard:
            options_.optionsCollapsed.cropBoard = collapsed;
            break;
    }
    OnDeskChanged();
}

// The photo asks from the message handler of its window. A menu shown from there would run
// inside that handler, and whatever removes the photos meanwhile, as closing the program does,
// would destroy the window under it. So the menu waits until the handler has returned.
void Application::OnPhotoMenuRequested(core::PhotoId id, POINT screenPoint) {
    PostMessageW(hwnd(), kPhotoMenuMessage, static_cast<WPARAM>(id),
                 MAKELPARAM(screenPoint.x, screenPoint.y));
}

void Application::ShowMenuOfPhoto(core::PhotoId id, POINT screenPoint) {
    // The photo may be gone by now, and one menu is open at a time.
    if (shutDown_ || menuOpen_ || !photos_.IsShown(id)) {
        return;
    }
    const bool resizeAndRotate = desk_.IsResizeAndRotateEnabled(id);
    menuOpen_ = true;
    const ui::Command command =
        ui::ShowPhotoMenu(hwnd(), screenPoint, MenuStateFor(resizeAndRotate));
    menuOpen_ = false;
    if (shutDown_) {
        return;  // the program has closed meanwhile, and the photos are gone
    }
    OnEditorsActivationChanged();
    switch (command) {
        case ui::Command::BringToFront:
            desk_.BringToFront(id);
            break;
        case ui::Command::SendToBack:
            desk_.SendToBack(id);
            break;
        case ui::Command::ResizeAndRotate:
            desk_.SetResizeAndRotateEnabled(id, !resizeAndRotate);
            break;
        case ui::Command::Lock:
            desk_.SetLocked(!desk_.locked());
            break;
        case ui::Command::AddPhotos:
        case ui::Command::PastePhotos:
        case ui::Command::Properties:
        case ui::Command::Crop:
        case ui::Command::Delete:
            // The menu was opened from the photo's own message handler. These
            // show dialogs or destroy the window, so they wait until it returns.
            PostMessageW(hwnd(), kDeferredCommandMessage, static_cast<WPARAM>(command),
                         static_cast<LPARAM>(id));
            break;
        default:
            break;
    }
}

void Application::OnSystemColorsChanged() {
    // The accent color, if the palette takes it, and the mode of Windows, which the palette
    // follows unless the command line has named one.
    SetTimer(hwnd(), kAccentTimer, kAccentSettleMs, nullptr);
}

bool Application::TakeModeOfWindows() {
    const bool dark = WantsDarkPalette(commandLine_.theme, win::AppsAreDark());
    if (dark == ui::chrome::UsesDarkPalette()) {
        return false;
    }
    ui::chrome::UseDarkPalette(dark);
    return true;
}

void Application::OnTrayEvent(UINT event, POINT anchor) {
    if (event == NIN_SELECT || event == NIN_KEYSELECT) {
        PostMessageW(hwnd(), kDeferredCommandMessage,
                     static_cast<WPARAM>(ui::Command::PhotoManager), 0);
        return;
    }
    if (event != WM_CONTEXTMENU) {
        return;
    }
    const bool resizeAndRotate = desk_.IsResizeAndRotateEnabled();
    menuOpen_ = true;
    const ui::Command command = ui::ShowTrayMenu(hwnd(), anchor, MenuStateFor(resizeAndRotate));
    menuOpen_ = false;
    if (shutDown_) {
        return;  // the program has closed meanwhile
    }
    OnEditorsActivationChanged();
    switch (command) {
        case ui::Command::ResizeAndRotate:
            desk_.SetResizeAndRotateEnabled(!resizeAndRotate);
            break;
        case ui::Command::Lock:
            desk_.SetLocked(!desk_.locked());
            break;
        case ui::Command::AddPhotos:
        case ui::Command::PastePhotos:
        case ui::Command::DefaultStyle:
        case ui::Command::Options:
        case ui::Command::Help:
        case ui::Command::PhotoManager:
            PostMessageW(hwnd(), kDeferredCommandMessage, static_cast<WPARAM>(command), 0);
            break;
        case ui::Command::Close:
            PostMessageW(hwnd(), WM_CLOSE, 0, 0);
            break;
        default:
            break;
    }
}

void Application::RunDeferredCommand(ui::Command command, std::optional<core::PhotoId> photo) {
    if (dialogOpen_ || !started_ || shutDown_) {
        return;
    }
    dialogOpen_ = true;
    switch (command) {
        case ui::Command::AddPhotos:
            ChooseAndAddPhotos(photo);
            break;
        case ui::Command::PastePhotos:
            PastePhotos(photo);
            break;
        case ui::Command::Delete:
            if (photo.has_value()) {
                DeletePhoto(*photo);
            }
            break;
        case ui::Command::Properties:
            if (photo.has_value()) {
                editors_.ShowProperties({*photo}, *photo);
            }
            break;
        case ui::Command::Crop:
            if (photo.has_value()) {
                editors_.ShowCropBoard(*photo, options_.settings.cropBoard);
            }
            break;
        case ui::Command::PhotoManager:
            ShowPhotoManager();
            break;
        case ui::Command::BackUpProfile:
            ChooseAndSaveBackup();
            break;
        case ui::Command::RestoreProfile:
            ChooseAndRestoreBackup();
            break;
        case ui::Command::DefaultStyle:
            ShowDefaultStyle();
            break;
        case ui::Command::Options:
            ShowOptions();
            break;
        case ui::Command::Help:
            ShowHelp(core::kHelpHome);
            break;
        default:
            break;
    }
    dialogOpen_ = false;
}

void Application::OnPhotoFilesDropped(core::PhotoId id, std::vector<std::wstring> files) {
    AddFiles(files, id);
}

void Application::OnPhotoPixelsNeeded(const core::PhotoRecord& record, int side) {
    if (loader_) {
        loader_->Enqueue(DisplayTask(profile_, record, side));
    }
}

void Application::ChooseAndAddPhotos(std::optional<core::PhotoId> inheritFrom) {
    const std::vector<std::wstring> files = ui::ShowOpenPicturesDialog(hwnd());
    if (!files.empty()) {
        AddFiles(files, inheritFrom);
    }
}

void Application::PastePhotos(std::optional<core::PhotoId> inheritFrom) {
    if (ui::ClipboardHasBitmap()) {
        core::PixelBuffer pixels = ui::ReadClipboardBitmap(hwnd());
        if (pixels.empty()) {
            alerts_.ShowError(ui::strings::kErrorPastePicture);
            return;
        }
        // The loader would refuse it too, but the message would name a file of the profile.
        if (!core::IsAcceptableShape(pixels.width, pixels.height)) {
            alerts_.ShowError(ui::strings::kErrorAddPasted.str() + L" " +
                              ImageErrorReason(render::ImageError::TooNarrow));
            return;
        }
        PhotoTask task = AddedPhotoTask(profile_, NextPhotoId(), std::move(pixels));
        task.batch = StartBatch(1, inheritFrom);
        loader_->Enqueue(std::move(task));
        return;
    }
    const std::vector<std::wstring> files = ui::ReadClipboardFiles(hwnd());
    if (!files.empty()) {
        AddFiles(files, inheritFrom);
    }
}

void Application::AddFiles(const std::vector<std::wstring>& files,
                           std::optional<core::PhotoId> inheritFrom) {
    const std::shared_ptr<LoadBatch> batch =
        StartBatch(static_cast<int>(files.size()), inheritFrom);
    for (size_t i = 0; i < files.size(); ++i) {
        PhotoTask task = AddedPhotoTask(profile_, NextPhotoId(), std::filesystem::path(files[i]));
        task.batchIndex = static_cast<int>(i);
        task.batch = batch;
        loader_->Enqueue(std::move(task));
    }
}

void Application::DeletePhoto(core::PhotoId id) {
    if (options_.settings.confirmDelete) {
        editors_.ShowConfirmDelete({id}, options_.settings.confirmDelete);
    } else {
        RemovePhotos({id});
    }
}

void Application::RemovePhotos(const std::vector<core::PhotoId>& ids) {
    std::vector<core::PhotoRecord> removed;
    for (const core::PhotoId id : ids) {
        if (std::optional<core::PhotoRecord> record = desk_.RemovePhoto(id)) {
            removed.push_back(std::move(*record));
            editors_.OnPhotoRemoved(id);
        }
    }
    if (!removed.empty()) {
        RequestManagerSync();
        SaveNow();  // the list first: a crash must not leave a record without a picture
        for (const core::PhotoRecord& record : removed) {
            profile_.DeletePhotoFiles(record);
        }
    }
}

ProfileSnapshot Application::MakeBackupSnapshot() {
    SaveNow();
    return {options_, AllRecords()};
}

size_t Application::CurrentPhotoCount() const {
    return photos_.shownCount() + photos_.waitingCount();
}

void Application::OnBackupProgressWindow(std::unique_ptr<ui::ProgressWindow> window) {
    intake_.AddProgressWindow(std::move(window));
}

void Application::ChooseAndSaveBackup() {
    if (backups_.ShowUnderWay()) {
        return;
    }
    SYSTEMTIME today{};
    GetLocalTime(&today);
    const auto archive = ui::ShowSaveBackupDialog(
        hwnd(), core::BackupFileName(today.wYear, today.wMonth, today.wDay));
    if (archive) {
        backups_.StartBackup(*archive);
    }
}

void Application::ChooseAndRestoreBackup() {
    if (backups_.ShowUnderWay()) {
        return;
    }
    if (const auto archive = ui::ShowOpenBackupDialog(hwnd())) {
        backups_.RestoreBackup(*archive, true);
    }
}

// Photos that are just being added join the restored ones.
void Application::ReplaceProfile() {
    if (!backups_.hasRestoredProfile()) {
        return;
    }
    if (menuOpen_ && !shutDown_) {
        // The menu may be that of a photo, and what is chosen there is done to
        // that photo: the photos stay until the menu has closed.
        SetTimer(hwnd(), kRestoreTimer, kRestoreRetryMs, nullptr);
        return;
    }
    KillTimer(hwnd(), kRestoreTimer);
    const std::optional<RestoredProfile> taken = backups_.TakeRestoredProfile();
    if (!taken) {
        return;
    }
    const RestoredProfile& restored = *taken;

    editors_.CancelAll();
    if (optionsWindow_ && !optionsWindow_->closed()) {
        optionsWindow_->Dismiss();  // it shows the old options and would apply them
    }
    const std::vector<core::PhotoRecord> replaced = AllRecords();
    desk_.SetAttended({});
    desk_.RemoveAll();

    if (restored.options) {
        const core::PhotoId idCounter = options_.photoIdCounter;
        options_ = *restored.options;
        options_.photoIdCounter = idCounter;
        ApplyOptions();
        ui::strings::NotifyLanguageChanged();
        ui::chrome::NotifyPaletteChanged();
        if (manager_ && !manager_->closed()) {
            manager_->SetOptions(options_.settings.photoManager);
        }
    }
    photos_.Reset(restored.records, restored.listOrder);
    LoadPhotos(restored.records, true);
    SaveNow();  // the list first: a crash must not leave a record without a picture
    for (const core::PhotoRecord& record : replaced) {
        profile_.DeletePhotoFiles(record);
        intake_.Abandon(record);
    }
    SyncManager();
    OnEditorsActivationChanged();
    log_.Write(std::format("Restored {} photo(s) in place of {}", restored.records.size(),
                           replaced.size()));
}

void Application::ShowBackupNotice(const std::wstring& text) {
    alerts_.ShowNotice(Alerts::Notice::Backup, text);
}

core::PhotoId Application::NextPhotoId() {
    OnDeskChanged();
    return options_.photoIdCounter++;
}

std::shared_ptr<LoadBatch> Application::StartBatch(int total,
                                                   std::optional<core::PhotoId> inheritFrom) {
    const std::optional<core::PhotoRecord> inherited =
        inheritFrom.has_value() ? photos_.ShownRecord(*inheritFrom) : std::nullopt;
    return intake_.StartBatch(total, inherited);
}

void Application::OnLoaderResults() {
    if (!loader_) {
        return;
    }
    KillTimer(hwnd(), kLoaderTimer);
    // The results come with posted messages, the loader's and the program's own, and Windows
    // lets those go before any painting.
    paintPace_.Paint();
    loaderResults_.Add(loader_->TakeResults());
    const auto handle = [this](PhotoResult& result) {
        HandleLoaderResult(result);
        if (loader_) {
            loader_->Handled(result);  // its pixels are drawn and gone, and another one may come
        }
    };
    switch (loaderResults_.HandleSlice(handle)) {
        case LoaderResults::Rest::AfterInput:
            SetTimer(hwnd(), kLoaderTimer, USER_TIMER_MINIMUM, nullptr);
            break;
        case LoaderResults::Rest::AfterMessages:
            // One at a time: the loader posts this message as well when it has new results.
            if (!loaderRestPosted_) {
                loaderRestPosted_ =
                    PostMessageW(hwnd(), kLoaderMessage, kRestOfLoaderResults, 0) != FALSE;
            }
            break;
        case LoaderResults::Rest::None:
            break;
    }
    if (const auto errors = intake_.TakePendingErrorText(kMaxErrorsShown)) {
        alerts_.ShowError(*errors);
    }
}

void Application::HandleLoaderResult(PhotoResult& result) {
    const core::PhotoId id = std::visit([](const auto& item) { return item.id; }, result);
    const std::string& thrown =
        std::visit([](const auto& item) -> const std::string& { return item.thrown; }, result);
    if (!thrown.empty()) {
        // The task has failed like one whose picture cannot be read. This says why.
        log_.Write(std::format("Photo {}: the task threw: {}", id, thrown));
    }
    if (const auto abandoned = intake_.FindAbandoned(id)) {
        profile_.DeletePhotoFiles(*abandoned);
        if (!std::holds_alternative<PictureChanged>(result)) {
            return;
        }
    }
    std::visit(
        [this]<class T>(T& item) {
            if constexpr (std::is_same_v<T, PictureChanged>) {
                HandlePictureChange(item);
                if (--pictureChanges_ == 0) {
                    backups_.OnPictureChangesIdle();
                }
            } else if constexpr (std::is_same_v<T, PictureDecoded>) {
                HandlePictureDecoded(item);
            } else {
                HandlePhotoLoaded(item);
            }
        },
        result);
}

void Application::HandlePictureDecoded(PictureDecoded& result) {
    switch (result.purpose) {
        case DecodePurpose::ConfirmThumbnail:
            editors_.DeliverThumbnail(result.id, std::move(result.pixels));
            break;
        case DecodePurpose::ManagerThumbnail:
            if (manager_ && !manager_->closed()) {
                manager_->SetThumbnail(result.id, std::move(result.pixels));
            }
            break;
        case DecodePurpose::StyleSample:
            editors_.DeliverStyleSample(std::move(result.pixels));
            break;
        case DecodePurpose::CropBoard:
            editors_.DeliverCropPicture(result.id, result.token, std::move(result.pixels),
                                        result.fullWidth, result.fullHeight);
            break;
        default:
            desk_.DeliverPixels(result.id, std::move(result.pixels));
            break;
    }
}

void Application::HandlePhotoLoaded(PhotoLoaded& result) {
    if (result.canceled) {
        // Nothing was stored for this file.
    } else if (result.error != render::ImageError::None) {
        log_.Write(std::format("Photo {}: cannot load the picture", result.id));
        PhotoIntake::RecordBatchFailure(result);
        // A photo from the profile stays in photos_ and in photos.ini.
        if (!result.batch) {
            photos_.GiveUpLoading(result.id);
            RequestManagerSync();
        }
    } else {
        core::PhotoRecord record = std::move(result.record);
        if (result.needsPlacement) {
            PlaceNewPhoto(record, result.batch.get(), result.batchIndex);
        }
        // A photo that the user has added, or one of a profile that is opened, at the start or
        // from a backup.
        const bool isNew = result.batch != nullptr;
        desk_.AddPhoto(
            std::move(record), std::move(result.pixels), result.fullWidth, result.fullHeight,
            isNew ? ui::PixelsAfterDrawing::KeptForAWhile : ui::PixelsAfterDrawing::Dropped);
        if (isNew) {
            OnDeskChanged();
        } else {
            RequestManagerSync();
        }
    }
    intake_.AdvanceBatch(result, log_);
}

// A photo that the loader has finished when the program closes gets no window anymore. A new
// one has its picture and its thumbnail in the profile by then, so it is put into the list as
// it would have been a moment later, and the next start shows it. Otherwise its picture would
// lie in the folder for good without a photo, and one that was pasted would be nowhere else.
// The files that the loader has not come to are not added: closing does not wait for them.
void Application::KeepPhotosAddedWhileClosing() {
    // Each lies on top of all before it, as their windows would have come. The records are
    // looked through only if there is such a photo: most of the time there is none.
    std::optional<int> order;
    for (PhotoResult& result : loaderResults_.waiting()) {
        auto* loaded = std::get_if<PhotoLoaded>(&result);
        // A photo of the profile is in the list whether it has been loaded or not. Of a new
        // one that was canceled or could not be read, nothing is stored.
        if (!loaded || !loaded->batch || loaded->canceled ||
            loaded->error != render::ImageError::None) {
            continue;
        }
        core::PhotoRecord record = std::move(loaded->record);
        if (loaded->needsPlacement) {
            PlaceNewPhoto(record, loaded->batch.get(), loaded->batchIndex);
        }
        record.order = order ? *order : core::OrderOnTopOf(AllRecords());
        order = core::OrderOnTopOf(std::span(&record, 1));
        log_.Write(std::format("Photo {}: added while the program was closing", record.id));
        photos_.KeepWaiting(record);
    }
}

void Application::PlaceNewPhoto(core::PhotoRecord& record, const LoadBatch* batch, int index) {
    // The files of a batch come one after another, also after the connection to the session has
    // been closed meanwhile. The photos that are there know the monitors then, and Windows does
    // not.
    const std::vector<core::MonitorBounds> ofPhotos = batch && batch->inherited
                                                          ? std::vector{batch->inherited->monitor}
                                                          : photos_.ShownMonitors();
    const auto monitorAt = [&ofPhotos](double x, double y) {
        return core::MonitorForNewPhoto(win::MonitorBoundsAt(x, y), x, y, ofPhotos);
    };
    if (batch && batch->inherited) {
        const core::PhotoPlacement& below = batch->inherited->placement;
        const core::MonitorBounds monitor = monitorAt(below.centerX, below.centerY);
        record.placement = core::MakeInheritedPlacement(
            below, index, core::WorkAreaOf(monitor, win::EnumerateWorkAreas()), monitor.scale);
        record.style = core::WithoutCaption(batch->inherited->style);
    } else {
        record.style = core::WithoutCaption(options_.defaultStyle);
        POINT cursor{};
        GetCursorPos(&cursor);
        const std::vector<core::PhotoPlacement> existing = photos_.ShownPlacements();
        record.placement = core::MakeNewPlacement(existing, monitorAt(cursor.x, cursor.y), random_);
    }
    record.monitor = monitorAt(record.placement.centerX, record.placement.centerY);
}

void Application::ShowPhotoManager() {
    if (manager_ && !manager_->closed()) {
        manager_->BringToForeground();
        return;
    }
    OpenPhotoManager(options_.photoManager.width, options_.photoManager.height,
                     options_.photoManager.maximized, nullptr);
}

void Application::OpenPhotoManager(int width, int height, bool maximized,
                                   const core::ScreenRect* place) {
    manager_ = std::make_unique<ui::PhotoManagerWindow>(
        options_.settings.photoManager, static_cast<ui::PhotoManagerDelegate&>(*this));
    manager_->SetClosedHandler([this] {
        StoreManagerGeometry();
        OnEditorsNeedPurge();
    });
    manager_->SetActivationHandler([this] { OnEditorsActivationChanged(); });
    if (!manager_->Open(width, height, maximized, ManagerItems(), place)) {
        log_.Write(std::format("Photo Manager failed, error {}", GetLastError()));
        manager_.reset();
        return;
    }
    OnEditorsActivationChanged();
}

void Application::StoreManagerGeometry() {
    if (!manager_ || !manager_->hwnd()) {
        return;
    }
    const SIZE size = manager_->NormalSize();
    if (size.cx > 0 && size.cy > 0) {
        options_.photoManager.width = size.cx;
        options_.photoManager.height = size.cy;
    }
    options_.photoManager.maximized = manager_->maximized();
    OnDeskChanged();
}

void Application::RequestManagerSync() {
    if (manager_ && !manager_->closed() && !managerSyncPosted_ && hwnd()) {
        managerSyncPosted_ = true;
        PostMessageW(hwnd(), kManagerSyncMessage, 0, 0);
    }
}

std::vector<ui::ManagerItem> Application::ManagerItems() const {
    const std::vector<core::ScreenRect> workAreas = win::EnumerateWorkAreas();
    std::vector<ui::ManagerItem> items;
    std::vector<core::PhotoTile> tiles = photos_.Tiles();
    items.reserve(tiles.size());
    for (core::PhotoTile& tile : tiles) {
        items.emplace_back(tile.id, std::move(tile.caption), desk_.IsLost(tile.id, workAreas),
                           desk_.IsResizeAndRotateEnabled(tile.id), tile.loading);
    }
    return items;
}

void Application::SyncManager() {
    if (manager_ && !manager_->closed()) {
        manager_->Sync(ManagerItems());
    }
}

void Application::OnManagerCommand(ui::Command command, std::vector<core::PhotoId> selected,
                                   std::optional<core::PhotoId> lead) {
    using ui::Command;
    // These go the way that they go from a menu: posted, so that one of them runs at a time.
    if (command == Command::BackUpProfile || command == Command::RestoreProfile ||
        command == Command::AddPhotos || command == Command::PastePhotos) {
        PostMessageW(hwnd(), kDeferredCommandMessage, static_cast<WPARAM>(command),
                     lead ? static_cast<LPARAM>(*lead) : 0);
        return;
    }
    if (command == Command::DefaultStyle) {
        RECT bounds{};
        GetWindowRect(manager_->hwnd(), &bounds);
        const core::ScreenRect area{bounds.left, bounds.top, bounds.right, bounds.bottom};
        ShowDefaultStyle(&area);
        return;
    }
    if (selected.empty()) {
        return;
    }
    const core::PhotoId leadId = lead ? *lead : selected.front();
    RECT managerBounds{};
    GetWindowRect(manager_->hwnd(), &managerBounds);
    switch (command) {
        case Command::ReturnToScreen: {
            const std::vector<core::ScreenRect> workAreas = win::EnumerateWorkAreas();
            std::vector<core::PhotoId> lost;
            for (const core::PhotoId id : selected) {
                if (desk_.IsLost(id, workAreas)) {
                    lost.push_back(id);
                }
            }
            desk_.CenterIn(lost, ui::WorkAreaAt({(managerBounds.left + managerBounds.right) / 2,
                                                 (managerBounds.top + managerBounds.bottom) / 2}));
            break;
        }
        case Command::BringToFront:
            for (const core::PhotoId id : selected) {
                desk_.BringToFront(id);
            }
            OnEditorsActivationChanged();
            break;
        case Command::SendToBack:
            for (const core::PhotoId id : selected) {
                desk_.SendToBack(id);
            }
            OnEditorsActivationChanged();
            break;
        case Command::MakeSameAngle:
            desk_.MakeSameAngle(selected, leadId);
            break;
        case Command::MakeSameWidth:
            desk_.MakeSameWidth(selected, leadId);
            break;
        case Command::MakeSameHeight:
            desk_.MakeSameHeight(selected, leadId);
            break;
        case Command::MakeSameStyle:
            desk_.MakeSameStyle(selected, leadId);
            break;
        case Command::RandomizeAngle:
            desk_.RandomizeAngle(selected, random_);
            break;
        case Command::RandomizeSize:
            desk_.RandomizeSize(selected, random_);
            break;
        case Command::RandomizePosition:
            desk_.RandomizePosition(selected, win::EnumerateWorkAreas(), random_);
            break;
        case Command::EnableResizeRotate:
        case Command::DisableResizeRotate:
            for (const core::PhotoId id : selected) {
                desk_.SetResizeAndRotateEnabled(id, command == Command::EnableResizeRotate);
            }
            RequestManagerSync();
            break;
        case Command::Crop:
            editors_.ShowCropBoard(leadId, options_.settings.cropBoard, true);
            break;
        case Command::Properties: {
            const core::ScreenRect area{managerBounds.left, managerBounds.top, managerBounds.right,
                                        managerBounds.bottom};
            editors_.ShowProperties(std::move(selected), leadId, &area);
            break;
        }
        case Command::Delete:
            if (options_.settings.confirmDelete) {
                editors_.ShowConfirmDelete(std::move(selected), true, true);
            } else {
                RemovePhotos(selected);
            }
            break;
        default:
            break;
    }
}

void Application::OnManagerMoved(std::vector<core::PhotoId> moved, int position, bool after) {
    if (photos_.MoveNextToTile(moved, position, after)) {
        OnDeskChanged();
    }
    SyncManager();
}

void Application::OnManagerDroppedOnDesktop(std::vector<core::PhotoId> photos, POINT screenPoint) {
    desk_.MoveTopCenterTo(photos, screenPoint, win::EnumerateWorkAreas());
}

void Application::OnManagerFilesDropped(std::vector<std::wstring> files,
                                        std::optional<core::PhotoId> target) {
    AddFiles(files, target);
}

void Application::OnManagerOptionsChanged(const ui::ManagerOptions& options) {
    options_.settings.photoManager = options;
    OnEditorsActivationChanged();
    OnDeskChanged();
}

void Application::OnManagerSelectionChanged() {
    OnEditorsActivationChanged();
}

void Application::OnManagerThumbnailNeeded(core::PhotoId id, int side) {
    const std::optional<core::PhotoRecord> record = photos_.ShownRecord(id);
    if (loader_ && record) {
        loader_->Enqueue(ThumbnailTask(profile_, *record, DecodePurpose::ManagerThumbnail, side));
    }
}

bool Application::IsDesktopWindow(HWND window) const {
    const HWND root = GetAncestor(window, GA_ROOT);
    return root && (root == win::FindDesktopRoot() || desk_.IsPhotoWindow(root));
}

bool Application::CanPastePhotos() const {
    return ui::ClipboardHasPictures(hwnd());
}

void Application::OnCropPictureNeeded(core::PhotoId id, const std::filesystem::path& path,
                                      int token) {
    const std::optional<core::PhotoRecord> record = photos_.ShownRecord(id);
    if (loader_ && record) {
        loader_->Enqueue(CropBoardTask(profile_, *record, path, token));
    }
}

bool Application::OnCropApplied(core::PhotoId id, ui::PictureEdit edit) {
    if (backups_.IsBusy()) {
        ShowBackupNotice(ui::strings::kBackupBusy);
        return false;
    }
    const std::optional<core::PhotoRecord> record = photos_.ShownRecord(id);
    if (!loader_ || !record) {
        return true;
    }
    ++pictureChanges_;
    loader_->Enqueue(ChangedPictureTask(profile_, *record, std::move(edit)));
    return true;
}

void Application::OnCropOptionsChanged(const ui::CropBoardOptions& options) {
    options_.settings.cropBoard = options;
    OnDeskChanged();
}

void Application::OnCropLoadFailed(const std::wstring& fileName) {
    if (fileName.empty()) {
        alerts_.ShowError(ui::strings::kErrorUnreadable);
        return;
    }
    alerts_.ShowError(ui::strings::Format(ui::strings::kErrorOpenPhoto, fileName) + L" " +
                      ImageErrorReason(render::ImageError::Unsupported));
}

void Application::OnCropTooNarrow() {
    alerts_.ShowNotice(Alerts::Notice::CropShape,
                       ui::strings::Format(ui::strings::kCropTooNarrow, core::kMaxSideRatio));
}

void Application::HandlePictureChange(PictureChanged& result) {
    if (result.error != render::ImageError::None) {
        log_.Write(std::format("Photo {}: cannot change the picture", result.id));
        if (!shutDown_) {
            alerts_.ShowError(ui::strings::Format(ui::strings::kErrorApplyPicture,
                                                  ImageErrorReason(result.error)));
        }
        return;
    }
    if (!photos_.IsShown(result.id)) {
        // The photo was deleted while its new picture was being written.
        profile_.RemoveFile(profile_.PicturePath(result.pictureFile));
        profile_.RemoveFile(profile_.ThumbPath(result.id));
        if (!result.replacedFile.empty()) {
            profile_.RemoveFile(result.replacedFile);  // left by the change before this one
        }
        return;
    }
    desk_.ChangePicture(result.id, std::move(result.pictureFile), result.crop,
                        std::move(result.pixels), result.fullWidth, result.fullHeight);
    SaveNow();  // the list first: a crash must not leave a record without a picture
    if (!result.replacedFile.empty()) {
        profile_.RemoveFile(result.replacedFile);
    }
    if (manager_ && !manager_->closed()) {
        manager_->ReloadThumbnail(result.id);
    }
}

}  // namespace polarpins::app
