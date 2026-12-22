// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "app/backup_coordinator.hpp"
#include "app/profile.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/strings.hpp"
#include "win/logger.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::ScratchFolder;

namespace {

constexpr UINT kTaskMessage = WM_APP + 21;

core::PhotoRecord MakeRecord(core::PhotoId id, const wchar_t* extension, int order) {
    core::PhotoRecord record;
    record.id = id;
    record.pictureFile = core::PhotoIdString(id) + extension;
    record.order = order;
    record.style.text = L"Photo " + std::to_wstring(id);
    return record;
}

class CoordinatorBench final : public app::BackupCoordinatorHost {
public:
    CoordinatorBench()
        : window_(CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr,
                                  nullptr)),
          profile_(folder_ / L"profile"),
          coordinator_(profile_, log_, kTaskMessage, *this) {
        CHECK(profile_.Open().status == app::ProfileStatus::Ready);
        snapshot_.options.photoIdCounter = 10;
        snapshot_.options.settings.language = L"russian";
        snapshot_.records = {MakeRecord(1, L".jpg", 0), MakeRecord(2, L".png", 1)};
        for (const core::PhotoRecord& record : snapshot_.records) {
            test::WriteBytes(profile_.PicturePath(record.pictureFile), "picture-bytes");
        }
    }

    ~CoordinatorBench() {
        coordinator_.Shutdown();
        DestroyWindow(window_);
    }

    CoordinatorBench(const CoordinatorBench&) = delete;
    CoordinatorBench& operator=(const CoordinatorBench&) = delete;

    // BackupCoordinatorHost
    HWND NotifyWindow() const override { return window_; }
    bool IsShuttingDown() const override { return shuttingDown; }
    bool HasPendingPictureChanges() const override { return pendingPictureChanges; }
    app::ProfileSnapshot MakeBackupSnapshot() override {
        ++snapshotsTaken;
        return snapshot_;
    }
    size_t CurrentPhotoCount() const override { return snapshot_.records.size(); }
    core::PhotoId& PhotoIdCounter() override { return snapshot_.options.photoIdCounter; }
    void OnBackupStateChanged() override { ++stateChanges; }
    void OnBackupProfileReady() override { ++profilesReady; }
    void OnBackupWindowNeedPurge() override { ++purgesRequested; }
    void OnBackupProgressWindow(std::unique_ptr<ui::ProgressWindow> window) override {
        progressWindows.push_back(std::move(window));
    }
    void ShowBackupError(const std::wstring& text) override { errors.push_back(text); }
    void ShowBackupNotice(const std::wstring& text) override { notices.push_back(text); }

    bool PumpUntil(const std::function<bool()>& done, ULONGLONG timeoutMs = 10000) {
        const ULONGLONG deadline = GetTickCount64() + timeoutMs;
        while (!done() && GetTickCount64() < deadline) {
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (message.hwnd == window_ && message.message == kTaskMessage) {
                    coordinator_.OnTaskMessage();
                } else {
                    TranslateMessage(&message);
                    DispatchMessageW(&message);
                }
            }
            if (!done()) {
                MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_ALLINPUT);
            }
        }
        return done();
    }

    const ScratchFolder& folder() const { return folder_; }
    app::Profile& profile() { return profile_; }
    app::BackupCoordinator& coordinator() { return coordinator_; }

    bool shuttingDown = false;
    bool pendingPictureChanges = false;
    int snapshotsTaken = 0;
    int stateChanges = 0;
    int profilesReady = 0;
    int purgesRequested = 0;
    std::vector<std::unique_ptr<ui::ProgressWindow>> progressWindows;
    std::vector<std::wstring> errors;
    std::vector<std::wstring> notices;

private:
    ScratchFolder folder_;
    HWND window_;
    win::Logger log_{folder_ / L"log.txt"};
    app::Profile profile_;
    app::ProfileSnapshot snapshot_;
    app::BackupCoordinator coordinator_;
};

HWND FindRestoreDialog() {
    struct Search {
        DWORD thread = GetCurrentThreadId();
        HWND found = nullptr;
    } search;
    EnumThreadWindows(
        search.thread,
        [](HWND hwnd, LPARAM lParam) -> BOOL {
            wchar_t className[64]{};
            if (IsWindowVisible(hwnd) && GetClassNameW(hwnd, className, 64) &&
                std::wstring(className) == L"PolarPins.Dialog") {
                reinterpret_cast<Search*>(lParam)->found = hwnd;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&search));
    return search.found;
}

std::wstring TextOf(HWND window) {
    std::wstring text(static_cast<size_t>(GetWindowTextLengthW(window)) + 1, L'\0');
    const int length = GetWindowTextW(window, text.data(), static_cast<int>(text.size()));
    text.resize(static_cast<size_t>(length));
    return text;
}

// The texts of the window and of the controls in it.
std::wstring TextsOf(HWND window) {
    std::wstring texts = TextOf(window);
    EnumChildWindows(
        window,
        [](HWND child, LPARAM texts) -> BOOL {
            *reinterpret_cast<std::wstring*>(texts) += L"\n" + TextOf(child);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&texts));
    return texts;
}

// Changes the first byte of the data that follows the name in the archive.
bool ChangeByteAfter(const std::filesystem::path& archive, std::string_view name) {
    std::string bytes = test::ReadBytes(archive);
    const size_t at = bytes.find(name);
    if (at == std::string::npos) {
        return false;
    }
    bytes[at + name.size()] ^= 1;
    test::WriteBytes(archive, bytes);
    return true;
}

}  // namespace

TEST(BackupCoordinatorSavesProfileAndReportsNotice) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto archive = bench.folder() / L"backup.zip";
        CHECK(!bench.coordinator().IsBusy());
        CHECK(!bench.coordinator().ShowUnderWay());

        bench.coordinator().StartBackup(archive);
        CHECK(bench.snapshotsTaken == 1);
        CHECK(bench.coordinator().IsBusy());
        CHECK(bench.coordinator().ShowUnderWay());
        CHECK(bench.PumpUntil([&] { return !bench.notices.empty() || !bench.errors.empty(); }));
        CHECK(bench.notices.size() == 1);
        CHECK(bench.errors.empty());
        CHECK(!bench.coordinator().IsBusy());
        CHECK(std::filesystem::exists(archive));
    });
    CHECK(ran);
}

TEST(BackupCoordinatorDefersBackupUntilPictureChangesFinish) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto archive = bench.folder() / L"deferred.zip";
        bench.pendingPictureChanges = true;

        bench.coordinator().StartBackup(archive);
        CHECK(bench.snapshotsTaken == 0);
        CHECK(bench.coordinator().IsBusy());
        CHECK(bench.coordinator().ShowUnderWay());
        CHECK(!std::filesystem::exists(archive));

        bench.pendingPictureChanges = false;
        bench.coordinator().OnPictureChangesIdle();
        CHECK(bench.snapshotsTaken == 1);
        CHECK(bench.PumpUntil([&] { return !bench.notices.empty(); }));
        CHECK(std::filesystem::exists(archive));
        CHECK(!bench.coordinator().IsBusy());
    });
    CHECK(ran);
}

TEST(BackupCoordinatorReportsLeftOutPhotosAndFailure) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        // Remove one picture so the backup succeeds with 1 left out.
        std::filesystem::remove(bench.profile().PicturePath(L"00002.png"));
        const auto partial = bench.folder() / L"partial.zip";
        bench.coordinator().StartBackup(partial);
        CHECK(bench.PumpUntil([&] { return !bench.errors.empty(); }));
        CHECK(bench.notices.empty());
        CHECK(bench.errors.size() == 1);

        // Saving into a missing directory fails and reports an error.
        bench.errors.clear();
        bench.coordinator().StartBackup(bench.folder() / L"no-such-dir" / L"fail.zip");
        CHECK(bench.PumpUntil([&] { return !bench.errors.empty(); }));
        CHECK(bench.errors.size() == 1);
    });
    CHECK(ran);

    CHECK(!app::BackupErrorReason(app::BackupError::NotABackup).empty());
    CHECK(!app::BackupErrorReason(app::BackupError::Unreadable).empty());
    CHECK(!app::BackupErrorReason(app::BackupError::DiskFull).empty());
    CHECK(!app::BackupErrorReason(app::BackupError::CannotWrite).empty());
}

TEST(BackupCoordinatorRestoresProfileDirectlyAndInstallsPictures) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto archive = bench.folder() / L"saved.zip";
        bench.coordinator().StartBackup(archive);
        CHECK(bench.PumpUntil([&] { return !bench.notices.empty(); }));

        bench.coordinator().RestoreBackup(archive, false);
        CHECK(bench.PumpUntil([&] { return bench.profilesReady == 1 || !bench.errors.empty(); }));
        REQUIRE(bench.errors.empty());
        CHECK(bench.profilesReady == 1);
        CHECK(bench.stateChanges == 1);
        CHECK(bench.coordinator().hasRestoredProfile());
        CHECK(bench.coordinator().ShowUnderWay());

        const auto restored = bench.coordinator().TakeRestoredProfile();
        REQUIRE(restored.has_value());
        CHECK(!bench.coordinator().hasRestoredProfile());
        CHECK(restored->records.size() == 2);
        CHECK(restored->records[0].id == 10);
        CHECK(restored->records[1].id == 11);
        CHECK(bench.PhotoIdCounter() == 12);
        CHECK(
            std::filesystem::exists(bench.profile().PicturePath(restored->records[0].pictureFile)));
        CHECK(
            std::filesystem::exists(bench.profile().PicturePath(restored->records[1].pictureFile)));
    });
    CHECK(ran);
}

TEST(BackupCoordinatorConfirmDialogAcceptsAndDeclines) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto archive = bench.folder() / L"ask.zip";
        bench.coordinator().StartBackup(archive);
        CHECK(bench.PumpUntil([&] { return !bench.notices.empty(); }));

        // Decline first: restore folder is discarded and no profile is installed.
        bench.coordinator().RestoreBackup(archive, true);
        HWND dialog = nullptr;
        CHECK(bench.PumpUntil([&] {
            dialog = FindRestoreDialog();
            return dialog != nullptr;
        }));
        REQUIRE(dialog != nullptr);
        CHECK(bench.coordinator().ShowUnderWay());
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(IDCANCEL, BN_CLICKED), 0);
        CHECK(bench.PumpUntil(
            [&] { return bench.purgesRequested > 0 && !bench.coordinator().ShowUnderWay(); }));
        bench.coordinator().PurgeClosed();
        CHECK(bench.profilesReady == 0);
        CHECK(!bench.coordinator().hasRestoredProfile());

        // Accept second: backup is installed and signaled ready.
        bench.coordinator().RestoreBackup(archive, true);
        dialog = nullptr;
        CHECK(bench.PumpUntil([&] {
            dialog = FindRestoreDialog();
            return dialog != nullptr;
        }));
        REQUIRE(dialog != nullptr);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(IDOK, BN_CLICKED), 0);
        CHECK(bench.PumpUntil([&] { return bench.profilesReady == 1; }));
        bench.coordinator().PurgeClosed();
        CHECK(bench.coordinator().hasRestoredProfile());
    });
    CHECK(ran);
}

TEST(BackupCoordinatorReportsDamagedArchive) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto broken = bench.folder() / L"broken.zip";
        test::WriteBytes(broken, "not a zip archive");
        bench.coordinator().RestoreBackup(broken, false);
        CHECK(bench.PumpUntil([&] { return !bench.errors.empty(); }));
        CHECK(bench.errors.size() == 1);
        CHECK(!bench.coordinator().hasRestoredProfile());
    });
    CHECK(ran);
}

// While the program closes, a finished backup is not worth a message.
TEST(BackupCoordinatorSaysNothingOfABackupWhileTheProgramCloses) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto archive = bench.folder() / L"closing.zip";
        bench.shuttingDown = true;
        bench.coordinator().StartBackup(archive);
        CHECK(bench.PumpUntil([&] { return !bench.coordinator().ShowUnderWay(); }));
        CHECK(std::filesystem::exists(archive));
        CHECK(bench.notices.empty() && bench.errors.empty());
        CHECK(!bench.coordinator().IsBusy());
    });
    CHECK(ran);
}

// The question before a restore says how many photos cannot come back.
TEST(BackupCoordinatorTellsOfPhotosThatCannotBeRestored) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto archive = bench.folder() / L"damaged.zip";
        bench.coordinator().StartBackup(archive);
        CHECK(bench.PumpUntil([&] { return !bench.notices.empty(); }));
        REQUIRE(ChangeByteAfter(archive, "images/00002.png"));

        bench.coordinator().RestoreBackup(archive, true);
        HWND dialog = nullptr;
        CHECK(bench.PumpUntil([&] {
            dialog = FindRestoreDialog();
            return dialog != nullptr;
        }));
        REQUIRE(dialog != nullptr);
        const std::wstring texts = TextsOf(dialog);
        CHECK(texts.find(ui::strings::Format(ui::strings::kRestoreLost, 1)) != std::wstring::npos);

        // The one photo that is whole comes back.
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(IDOK, BN_CLICKED), 0);
        CHECK(bench.PumpUntil([&] { return bench.profilesReady == 1; }));
        const auto restored = bench.coordinator().TakeRestoredProfile();
        REQUIRE(restored.has_value());
        CHECK(restored->records.size() == 1);
    });
    CHECK(ran);
}

// An answer that comes while the program closes changes nothing any more.
TEST(BackupCoordinatorIgnoresAnAnswerWhileTheProgramCloses) {
    const bool ran = OnHiddenDesktop([] {
        CoordinatorBench bench;
        const auto archive = bench.folder() / L"late.zip";
        bench.coordinator().StartBackup(archive);
        CHECK(bench.PumpUntil([&] { return !bench.notices.empty(); }));

        bench.coordinator().RestoreBackup(archive, true);
        HWND dialog = nullptr;
        CHECK(bench.PumpUntil([&] {
            dialog = FindRestoreDialog();
            return dialog != nullptr;
        }));
        REQUIRE(dialog != nullptr);
        bench.shuttingDown = true;
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(IDOK, BN_CLICKED), 0);
        bench.PumpUntil([] { return false; }, 300);
        CHECK(bench.profilesReady == 0);
        CHECK(bench.stateChanges == 0);
        CHECK(!bench.coordinator().hasRestoredProfile());
    });
    CHECK(ran);
}
