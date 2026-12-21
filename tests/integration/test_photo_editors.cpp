// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "core/photo_list.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/photo_desk.hpp"
#include "ui/photo_editors.hpp"
#include "ui/strings.hpp"
#include "win/desktop.hpp"
#include "win/logger.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

using Ids = std::vector<core::PhotoId>;

struct DeskListener final : ui::PhotoDeskListener {
    void OnPhotoMenuRequested(core::PhotoId, POINT) override {}
    void OnPhotoFilesDropped(core::PhotoId, std::vector<std::wstring>) override {}
    void OnPhotoPixelsNeeded(const core::PhotoRecord&, int) override {}
    void OnDeskChanged() override {}
    void OnPhotosWaitToBeDrawn() override {}
    void OnDeskDisturbed() override {}
};

// Stands in for the program behind the editors, and does nothing of what they ask for. It
// only notes which picture a Crop Board has asked for.
struct EditorsListener final : ui::PhotoEditorsListener {
    void OnEditorsActivationChanged() override {}
    void OnEditorsNeedPurge() override {}
    void OnStylesCommitted() override {}
    core::PhotoStyle DefaultStyle() const override { return {}; }
    void OnDefaultStyleChosen(const core::PhotoStyle&) override {}
    void OnStyleSampleNeeded(int) override {}
    std::vector<core::Color> RecentColors() const override { return {}; }
    void OnColorChosen(core::Color) override {}
    void OnPhotosDeleteConfirmed(Ids) override {}
    void OnConfirmDeleteOptionChanged(bool) override {}
    void OnThumbnailNeeded(core::PhotoId) override {}
    void OnCropPictureNeeded(core::PhotoId, const std::filesystem::path&, int token) override {
        cropToken = token;
    }
    bool OnCropApplied(core::PhotoId, ui::PictureEdit) override { return false; }
    void OnCropOptionsChanged(const ui::CropBoardOptions&) override {}
    void OnCropLoadFailed(const std::wstring&) override {}
    void OnCropTooNarrow() override {}
    void OnCropHelp(const wchar_t*) override {}

    int cropToken = 0;
};

// The editors of a desk with the photos 1 and 2, on the hidden desktop of the tests. That
// desktop has no Explorer, so the photos have no windows there, and the editors need none.
struct Bench {
    test::ScratchFolder folder;
    win::Logger log{folder / L"log.txt"};
    DeskListener deskListener;
    core::PhotoList photos;
    ui::PhotoDesk desk{log, deskListener, photos};
    EditorsListener listener;
    ui::PhotoEditors editors{photos, desk, listener};

    Bench() {
        const core::MonitorBounds monitor = win::PrimaryMonitor();
        for (const core::PhotoId id : {1, 2}) {
            core::PhotoRecord record;
            record.id = id;
            record.pictureFile = std::to_wstring(id) + L".jpg";
            record.placement.centerX = monitor.x + monitor.width / 2.0 + 100 * id;
            record.placement.centerY = monitor.y + monitor.height / 2.0;
            record.placement.sideLength = 120;
            record.monitor = monitor;
            desk.AddPhoto(std::move(record), test::SolidPicture(400, 400, test::kRed), 400, 400);
        }
    }
};

// For a moment after Windows has told a window that it is no longer the active one, it can
// still name that window as the one in the foreground: when the desktop takes over, whose
// thread shares the input queue of the photos. A test cannot have that moment, and no
// foreground on a hidden desktop. So the editors are asked what the program asks them then:
// which photos the window attends that has just heard that another one is active.
void CheckAttendsOnlyWhileActive(const ui::PhotoEditors& editors, HWND editor, const Ids& ids) {
    REQUIRE(editor != nullptr);
    CHECK(GetActiveWindow() == editor);
    CHECK((editors.AttendedBy(editor) == std::optional(ids)));
    {
        const test::ActiveElsewhere elsewhere;
        CHECK(GetActiveWindow() == elsewhere.hwnd());
        CHECK(!editors.AttendedBy(editor).has_value());
    }
    SetActiveWindow(editor);
    CHECK(GetActiveWindow() == editor);
    CHECK((editors.AttendedBy(editor) == std::optional(ids)));
}

}  // namespace

TEST(PropertiesAttendTheirPhotosOnlyWhileTheirWindowIsActive) {
    const bool ran = OnHiddenDesktop([] {
        Bench bench;
        bench.editors.ShowProperties({2}, 2);
        const HWND properties = test::FindWindowOfThread(ui::strings::kPropertiesTitle.str());
        CheckAttendsOnlyWhileActive(bench.editors, properties, {2});
        CHECK(!bench.editors.AttendedBy(nullptr).has_value());

        // A color chooser of the window works on the photos of the window.
        const int color = ui::PropertiesWindow::kIdFrameColor;
        SendMessageW(properties, WM_COMMAND, MAKEWPARAM(color, BN_CLICKED),
                     reinterpret_cast<LPARAM>(GetDlgItem(properties, color)));
        const HWND chooser = test::FindWindowOfThread(ui::strings::kFrameColorTitle.str());
        CheckAttendsOnlyWhileActive(bench.editors, chooser, {2});
        bench.editors.CancelAll();
    });
    CHECK(ran);
}

TEST(ConfirmationOfADeletionAttendsItsPhotosOnlyWhileItsWindowIsActive) {
    const bool ran = OnHiddenDesktop([] {
        Bench bench;
        bench.editors.ShowConfirmDelete({1, 2}, true);
        const HWND confirmation = test::FindWindowOfThread(ui::strings::kConfirmDeleteTitle.str());
        CheckAttendsOnlyWhileActive(bench.editors, confirmation, {1, 2});
    });
    CHECK(ran);
}

TEST(CropBoardAttendsItsPhotoOnlyWhileItsWindowIsActive) {
    const bool ran = OnHiddenDesktop([] {
        Bench bench;
        bench.editors.ShowCropBoard(1, {});
        // The board shows itself when it has the picture of its photo.
        CHECK(bench.listener.cropToken != 0);
        bench.editors.DeliverCropPicture(1, bench.listener.cropToken,
                                         test::SolidPicture(300, 400, test::kGreen), 300, 400);
        const HWND board = test::FindWindowOfThread(ui::strings::kCropTitle.str());
        CheckAttendsOnlyWhileActive(bench.editors, board, {1});
    });
    CHECK(ran);
}
