// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "app/photo_intake.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "win/logger.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

core::PhotoRecord MakeRecord(core::PhotoId id) {
    core::PhotoRecord record;
    record.id = id;
    record.pictureFile = core::PhotoIdString(id) + L".jpg";
    return record;
}

}  // namespace

TEST(PhotoIntakeTracksAbandonedRecords) {
    app::PhotoIntake intake;
    CHECK(!intake.FindAbandoned(5).has_value());
    intake.Abandon(MakeRecord(5));
    const auto found = intake.FindAbandoned(5);
    REQUIRE(found.has_value());
    CHECK(found->pictureFile == L"00005.jpg");
    CHECK_EQ(intake.abandoned().size(), size_t{1});
}

TEST(PhotoIntakeCollectsBatchFailuresAndFormatsPendingErrors) {
    app::PhotoIntake intake;
    const test::ScratchFolder folder;
    win::Logger log{folder / L"log.txt"};
    const auto batch = intake.StartBatch(1, MakeRecord(9));
    REQUIRE(batch != nullptr);
    CHECK(batch->total == 1);
    CHECK(batch->inherited.has_value() && batch->inherited->id == 9);
    CHECK(batch->progress == nullptr);  // single photo opens no progress window

    // Each error has words of its own.
    std::set<std::wstring> reasons;
    for (const render::ImageError err :
         {render::ImageError::NotFound, render::ImageError::Unreadable,
          render::ImageError::TooNarrow, render::ImageError::Unsupported,
          render::ImageError::TooLarge}) {
        CHECK(!app::ImageErrorReason(err).empty());
        reasons.insert(app::ImageErrorReason(err));
    }
    CHECK_EQ(reasons.size(), size_t{5});

    app::PhotoLoaded failed;
    failed.id = 10;
    failed.sourceName = L"bad.png";
    failed.error = render::ImageError::TooNarrow;
    failed.batch = batch;
    app::PhotoIntake::RecordBatchFailure(failed);
    intake.AdvanceBatch(failed, log);

    const auto text = intake.TakePendingErrorText(5);
    REQUIRE(text.has_value());
    CHECK(text->find(L"bad.png") != std::wstring::npos);
    // Taking pending errors clears them.
    CHECK(!intake.TakePendingErrorText(5).has_value());
}

// A picture that was refused the memory for its pixels was said to be a file that cannot be
// read. Its file is in order, and the user is told what the matter is.
TEST(PictureTooLargeForTheMemoryIsNamedWithThatReason) {
    app::PhotoIntake intake;
    const test::ScratchFolder folder;
    win::Logger log{folder / L"log.txt"};
    const auto batch = intake.StartBatch(1, std::nullopt);
    REQUIRE(batch != nullptr);
    app::PhotoLoaded failed;
    failed.id = 3;
    failed.sourceName = L"Panorama.png";
    failed.error = render::ImageError::TooLarge;
    failed.batch = batch;
    app::PhotoIntake::RecordBatchFailure(failed);
    intake.AdvanceBatch(failed, log);

    const auto text = intake.TakePendingErrorText(5);
    REQUIRE(text.has_value());
    CHECK(text->starts_with(L"Sorry, cannot open "));
    CHECK(text->find(L"Panorama.png") != std::wstring::npos);
    CHECK(text->find(L". There is not enough memory for a picture this large.") !=
          std::wstring::npos);
    CHECK(text->find(L"unreadable") == std::wstring::npos);
}

TEST(PhotoIntakeOpensAndPurgesProgressWindowForMultiPhotoBatch) {
    const bool ran = OnHiddenDesktop([] {
        app::PhotoIntake intake;
        const test::ScratchFolder folder;
        win::Logger log{folder / L"log.txt"};
        const auto batch = intake.StartBatch(2, std::nullopt);
        REQUIRE(batch != nullptr);
        REQUIRE(batch->progress != nullptr);

        app::PhotoLoaded first;
        first.id = 1;
        first.sourceName = L"one.jpg";
        first.batch = batch;
        intake.AdvanceBatch(first, log);
        CHECK(batch->progress != nullptr);

        app::PhotoLoaded second;
        second.id = 2;
        second.sourceName = L"two.jpg";
        second.error = render::ImageError::NotFound;
        second.batch = batch;
        app::PhotoIntake::RecordBatchFailure(second);
        intake.AdvanceBatch(second, log);
        CHECK(batch->progress == nullptr);

        // Pump until the brief completion pause closes the progress window.
        const ULONGLONG deadline = GetTickCount64() + 5000;
        MSG message{};
        while (GetTickCount64() < deadline) {
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (!intake.HandleProgressDialogMessage(message)) {
                    TranslateMessage(&message);
                    DispatchMessageW(&message);
                }
            }
            intake.PurgeClosedProgressWindows();
            if (const auto errors = intake.TakePendingErrorText(5)) {
                CHECK(errors->find(L"two.jpg") != std::wstring::npos);
                break;
            }
            Sleep(20);
        }
    });
    CHECK(ran);
}
