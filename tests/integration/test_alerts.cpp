// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <chrono>
#include <set>
#include <string>
#include <vector>

#include "app/alerts.hpp"
#include "during_the_wait.hpp"
#include "import_table.hpp"
#include "muted_beeps.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/strings.hpp"
#include "win/logger.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

constexpr int kMessage = 100;  // the text of a message window

// The alerts of a program that only counts how often one of their windows has closed.
struct Bench {
    test::ScratchFolder folder;
    win::Logger log{folder / L"log.txt"};
    int closed = 0;
    app::Alerts alerts{log, [this] { ++closed; }};

    // What the log has in its file by now.
    std::string Logged() {
        log.Flush(std::chrono::seconds(10));
        return test::ReadBytes(folder / L"log.txt");
    }
};

// The message windows that the thread shows, in no order that a test may rely on.
std::vector<HWND> ShownAlerts() {
    std::vector<HWND> shown;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND hwnd, LPARAM found) -> BOOL {
            wchar_t className[64]{};
            if (IsWindowVisible(hwnd) && GetClassNameW(hwnd, className, 64) &&
                std::wstring(className) == L"PolarPins.Dialog") {
                reinterpret_cast<std::vector<HWND>*>(found)->push_back(hwnd);
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&shown));
    return shown;
}

std::wstring TextOf(HWND window) {
    std::wstring text(static_cast<size_t>(GetWindowTextLengthW(window)) + 1, L'\0');
    const int length = GetWindowTextW(window, text.data(), static_cast<int>(text.size()));
    text.resize(static_cast<size_t>(length));
    return text;
}

std::wstring MessageOf(HWND window) {
    return TextOf(GetDlgItem(window, kMessage));
}

// The one that is shown with this title, or nothing.
HWND AlertTitled(const std::wstring& title) {
    for (const HWND window : ShownAlerts()) {
        if (TextOf(window) == title) {
            return window;
        }
    }
    return nullptr;
}

void Click(HWND window, int button) {
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(button, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, button)));
}

HWND WINAPI NoWindow(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE,
                     LPVOID) {
    SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return nullptr;
}

// While this lives, Windows makes no window for the test program, as when it has no memory or
// no handles left for one.
class WindowsRefused {
public:
    WindowsRefused()
        : original_(test::ExchangeImport("CreateWindowExW", reinterpret_cast<void*>(&NoWindow))) {}
    ~WindowsRefused() {
        if (original_) {
            test::ExchangeImport("CreateWindowExW", original_);
        }
    }
    WindowsRefused(const WindowsRefused&) = delete;
    WindowsRefused& operator=(const WindowsRefused&) = delete;

    bool placed() const { return original_ != nullptr; }

private:
    void* original_;
};

}  // namespace

TEST(ErrorsShareOneWindowUntilItIsClosed) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        bench.alerts.ShowError(L"The first picture cannot be opened.");
        REQUIRE(ShownAlerts().size() == 1);
        const HWND window = ShownAlerts().front();
        CHECK(TextOf(window) == L"Error");
        CHECK(MessageOf(window) == L"The first picture cannot be opened.");

        // What fails while the window is open is added to it.
        bench.alerts.ShowError(L"Nor can the second.");
        CHECK(ShownAlerts().size() == 1);
        CHECK(MessageOf(window) ==
              L"The first picture cannot be opened.\r\n\r\nNor can the second.");
        if (beeps.placed()) {
            CHECK_EQ(beeps.count(), 1);  // for the window, and not for what is added to it
        }

        // A window that has closed lives until it is purged, which its own handler cannot do.
        Click(window, IDOK);
        CHECK_EQ(bench.closed, 1);
        CHECK(ShownAlerts().empty());
        CHECK(IsWindow(window));
        bench.alerts.PurgeClosed();
        CHECK(!IsWindow(window));

        // The next error has a window of its own again, without the texts of the closed one.
        bench.alerts.ShowError(L"The third.");
        REQUIRE(ShownAlerts().size() == 1);
        const HWND next = ShownAlerts().front();
        CHECK(MessageOf(next) == L"The third.");
        bench.alerts.PurgeClosed();  // nothing has closed
        CHECK(IsWindow(next) && IsWindowVisible(next));
        CHECK_EQ(bench.closed, 1);
    });
    CHECK(ran);
}

TEST(ErrorAfterAClosedWindowThatWasNotPurgedGetsANewWindow) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        bench.alerts.ShowError(L"Before.");
        REQUIRE(ShownAlerts().size() == 1);
        SendMessageW(ShownAlerts().front(), WM_CLOSE, 0, 0);
        CHECK_EQ(bench.closed, 1);

        bench.alerts.ShowError(L"After.");
        REQUIRE(ShownAlerts().size() == 1);
        CHECK(MessageOf(ShownAlerts().front()) == L"After.");
    });
    CHECK(ran);
}

TEST(SaveTroubleHasOneWindowThatGoesWhenTheTroubleIsOver) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        bench.alerts.DismissSaveTrouble();  // nothing to dismiss yet
        CHECK_EQ(bench.closed, 0);

        bench.alerts.ShowSaveTrouble(L"Cannot save. The disk is full.");
        REQUIRE(ShownAlerts().size() == 1);
        const HWND window = ShownAlerts().front();
        CHECK(TextOf(window) == L"Error");

        // The same trouble with another reason: the window says what holds now.
        bench.alerts.ShowSaveTrouble(L"Cannot save. Another program has the file.");
        CHECK(ShownAlerts().size() == 1);
        CHECK(MessageOf(window) == L"Cannot save. Another program has the file.");
        if (beeps.placed()) {
            CHECK_EQ(beeps.count(), 1);
        }

        // An error is another matter, and has another window.
        bench.alerts.ShowError(L"A picture cannot be opened.");
        CHECK(ShownAlerts().size() == 2);
        CHECK(MessageOf(window) == L"Cannot save. Another program has the file.");

        bench.alerts.DismissSaveTrouble();
        CHECK_EQ(bench.closed, 1);
        REQUIRE(ShownAlerts().size() == 1);
        CHECK(MessageOf(ShownAlerts().front()) == L"A picture cannot be opened.");
        bench.alerts.DismissSaveTrouble();  // it has gone already
        CHECK_EQ(bench.closed, 1);
        bench.alerts.PurgeClosed();
        CHECK(!IsWindow(window));
        bench.alerts.DismissSaveTrouble();
        CHECK_EQ(bench.closed, 1);

        // New trouble after that is said anew.
        bench.alerts.ShowSaveTrouble(L"Cannot save again.");
        CHECK(ShownAlerts().size() == 2);
    });
    CHECK(ran);
}

// What the program asks when it closes and cannot save. Windows had a message box for it, with
// buttons in its own language and light in the dark look.
TEST(QuestionAboutSavingWaitsForItsAnswerInPlaceOfTheSaveTrouble) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        bench.alerts.ShowSaveTrouble(L"Cannot save. Polar Pins will keep trying.");
        bench.alerts.ShowError(L"A picture cannot be opened.");
        REQUIRE(ShownAlerts().size() == 2);

        // Try again, Cancel and closing the window.
        for (const int action : {IDOK, IDCANCEL, 0}) {
            HWND error = nullptr;
            const test::DuringTheWait during([&] {
                // The window that said the program keeps trying has gone: it no longer does.
                // The other error stays, and cannot be used before the question is answered.
                HWND question = nullptr;
                for (const HWND window : ShownAlerts()) {
                    (GetDlgItem(window, IDCANCEL) ? question : error) = window;
                }
                CHECK(ShownAlerts().size() == 2);
                CHECK(question != nullptr && error != nullptr);
                if (!question) {
                    // Whatever waits has to end, or the test would never.
                    for (const HWND window : ShownAlerts()) {
                        SendMessageW(window, WM_CLOSE, 0, 0);
                    }
                    return;
                }
                CHECK(TextOf(question) == L"Error");
                CHECK(MessageOf(question) == L"The latest changes have not been saved.");
                CHECK(TextOf(GetDlgItem(question, IDOK)) == L"Try again");
                CHECK(TextOf(GetDlgItem(question, IDCANCEL)) == L"Cancel");
                CHECK(MessageOf(error) == L"A picture cannot be opened.");
                CHECK(IsWindowEnabled(question) && !IsWindowEnabled(error));
                if (action) {
                    Click(question, action);
                } else {
                    SendMessageW(question, WM_CLOSE, 0, 0);
                }
            });
            const bool again =
                bench.alerts.AskToSaveAgain(L"The latest changes have not been saved.");
            CHECK(during.ran());
            CHECK_FOR(again == (action == IDOK), std::to_wstring(action));
            // The question has gone with its answer, and the error can be used again.
            REQUIRE(ShownAlerts().size() == 1);
            CHECK(ShownAlerts().front() == error && IsWindowEnabled(error));
            CHECK_EQ(bench.closed, 1);  // the window of the save trouble, the first time
        }
        if (beeps.placed()) {
            CHECK_EQ(beeps.count(), 5);  // one for each window: the question came three times
        }
    });
    CHECK(ran);
}

// Nothing would ever end a program that waits for an answer to a question nobody sees.
TEST(QuestionAboutSavingThatCannotBeShownIsNotWaitedFor) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        {
            const WindowsRefused refused;
            REQUIRE(refused.placed());
            const test::DuringTheWait during([] {});
            CHECK(!bench.alerts.AskToSaveAgain(L"Unseen?"));
            CHECK(!during.ran());
            CHECK(ShownAlerts().empty());
        }
        CHECK(bench.Logged().find("Error window failed, error " +
                                  std::to_string(ERROR_NOT_ENOUGH_MEMORY)) != std::string::npos);
        if (beeps.placed()) {
            CHECK_EQ(beeps.count(), 0);
        }
    });
    CHECK(ran);
}

TEST(NoticesHaveAWindowAndATitleEach) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        bench.alerts.ShowNotice(app::Alerts::Notice::Backup, L"A backup is being saved.");
        bench.alerts.ShowNotice(app::Alerts::Notice::CropShape, L"Too long and narrow.");
        CHECK(ShownAlerts().size() == 2);
        const HWND ofBackup = AlertTitled(L"Back up profile");
        const HWND ofCrop = AlertTitled(L"Crop Board");
        REQUIRE(ofBackup && ofCrop);
        CHECK(MessageOf(ofBackup) == L"A backup is being saved.");
        CHECK(MessageOf(ofCrop) == L"Too long and narrow.");

        // A notice says what it has to say now, and not what it said before as well.
        bench.alerts.ShowNotice(app::Alerts::Notice::Backup, L"The backup is saved.");
        CHECK(ShownAlerts().size() == 2);
        CHECK(MessageOf(ofBackup) == L"The backup is saved.");
        CHECK(MessageOf(ofCrop) == L"Too long and narrow.");

        Click(ofCrop, IDOK);
        CHECK_EQ(bench.closed, 1);
        bench.alerts.PurgeClosed();
        CHECK(!IsWindow(ofCrop));
        CHECK(IsWindow(ofBackup) && IsWindowVisible(ofBackup));
        bench.alerts.ShowNotice(app::Alerts::Notice::CropShape, L"Too narrow again.");
        REQUIRE(AlertTitled(L"Crop Board") != nullptr);
        CHECK(MessageOf(AlertTitled(L"Crop Board")) == L"Too narrow again.");
    });
    CHECK(ran);
}

TEST(QuestionAboutTheProfileIsAnsweredAskedAgainOrDismissed) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        std::vector<bool> answers;
        const auto ask = [&] {
            return bench.alerts.ShowAboutProfile(
                ui::MessageIcon::Question, ui::MessageButtons::YesNo, L"Try again?",
                [&answers](bool tryAgain) { answers.push_back(tryAgain); });
        };
        bench.alerts.DismissAboutProfile();  // nothing was asked yet
        CHECK(!bench.alerts.showsAboutProfile());

        CHECK(ask());
        CHECK(bench.alerts.showsAboutProfile());
        const HWND first = AlertTitled(L"Polar Pins");
        REQUIRE(first != nullptr);
        CHECK(MessageOf(first) == L"Try again?");
        Click(first, IDCANCEL);
        CHECK(answers == std::vector<bool>{false});
        CHECK(!bench.alerts.showsAboutProfile());
        CHECK_EQ(bench.closed, 1);

        // Asked again before anything was purged: the new window takes the place of the old.
        CHECK(IsWindow(first));
        CHECK(ask());
        CHECK(!IsWindow(first));
        const HWND second = AlertTitled(L"Polar Pins");
        REQUIRE(second != nullptr);
        Click(second, IDOK);
        CHECK((answers == std::vector<bool>{false, true}));
        CHECK_EQ(bench.closed, 2);

        // The file can be read after all, so the question goes without an answer.
        CHECK(ask());
        bench.alerts.DismissAboutProfile();
        CHECK(!bench.alerts.showsAboutProfile());
        CHECK(ShownAlerts().empty());
        CHECK(answers.size() == 2);
        CHECK_EQ(bench.closed, 3);
        bench.alerts.PurgeClosed();
        bench.alerts.DismissAboutProfile();
        CHECK_EQ(bench.closed, 3);
    });
    CHECK(ran);
}

TEST(MessageAboutTheProfileHasOneButtonAndAnswersWhenItIsClosed) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        int answered = 0;
        CHECK(bench.alerts.ShowAboutProfile(ui::MessageIcon::Error, ui::MessageButtons::Ok,
                                            L"A newer version has saved this profile.",
                                            [&answered](bool) { ++answered; }));
        const HWND window = AlertTitled(L"Polar Pins");
        REQUIRE(window != nullptr);
        CHECK(GetDlgItem(window, IDCANCEL) == nullptr);
        SendMessageW(window, WM_CLOSE, 0, 0);
        CHECK_EQ(answered, 1);  // the program ends then, however the window was closed
        CHECK_EQ(bench.closed, 1);
    });
    CHECK(ran);
}

TEST(AlertThatCannotBeShownIsLoggedAndTheNextOneIsTriedAnew) {
    const bool ran = OnHiddenDesktop([] {
        const test::MutedBeeps beeps;
        Bench bench;
        {
            const WindowsRefused refused;
            REQUIRE(refused.placed());
            bench.alerts.ShowError(L"Unseen.");
            bench.alerts.ShowSaveTrouble(L"Unseen.");
            bench.alerts.ShowNotice(app::Alerts::Notice::Backup, L"Unseen.");
            // Nothing would ever end a program that waits for an answer to this one.
            CHECK(!bench.alerts.ShowAboutProfile(ui::MessageIcon::Question,
                                                 ui::MessageButtons::YesNo, L"Unseen?", nullptr));
            CHECK(ShownAlerts().empty());
        }
        const std::string logged = bench.Logged();
        const std::string error = std::to_string(ERROR_NOT_ENOUGH_MEMORY);
        CHECK(logged.find("Error window failed, error " + error) != std::string::npos);
        CHECK(logged.find("Notice window failed, error " + error) != std::string::npos);
        CHECK(logged.find("Profile window failed, error " + error) != std::string::npos);
        if (beeps.placed()) {
            CHECK_EQ(beeps.count(), 0);
        }

        // Each is shown the next time, with that text only.
        bench.alerts.ShowError(L"Seen.");
        REQUIRE(ShownAlerts().size() == 1);
        CHECK(MessageOf(ShownAlerts().front()) == L"Seen.");
        bench.alerts.ShowSaveTrouble(L"Seen as well.");
        bench.alerts.ShowNotice(app::Alerts::Notice::Backup, L"And this.");
        CHECK(ShownAlerts().size() == 3);
        CHECK_EQ(bench.closed, 0);
    });
    CHECK(ran);
}

TEST(FileErrorsAreExplainedByWhatTheUserCanDoAboutThem) {
    const ui::strings::Text other = ui::strings::kErrorCannotWrite;
    for (const DWORD error : {ERROR_DISK_FULL, ERROR_HANDLE_DISK_FULL}) {
        CHECK_FOR(
            app::FileErrorReason(error, other) == L"There is not enough free space on the disk.",
            std::to_wstring(error));
    }
    for (const DWORD error : {ERROR_ACCESS_DENIED, ERROR_SHARING_VIOLATION, ERROR_LOCK_VIOLATION,
                              ERROR_USER_MAPPED_FILE}) {
        CHECK_FOR(app::FileErrorReason(error, other) == ui::strings::kErrorFileInUse.str(),
                  std::to_wstring(error));
    }
    CHECK(app::FileErrorReason(ERROR_FILE_CORRUPT, other) == ui::strings::kErrorFileDamaged.str());
    // An error that would say nothing to the user is named as the caller says: a file that
    // cannot be read is not one that cannot be written.
    CHECK(app::FileErrorReason(ERROR_GEN_FAILURE, other) == L"Cannot write to the disk.");
    CHECK(app::FileErrorReason(ERROR_GEN_FAILURE, ui::strings::kErrorUnreadable) ==
          L"The file is unreadable.");

    const std::set<std::wstring> reasons{
        app::FileErrorReason(ERROR_DISK_FULL, other),
        app::FileErrorReason(ERROR_ACCESS_DENIED, other),
        app::FileErrorReason(ERROR_FILE_CORRUPT, other),
        app::FileErrorReason(ERROR_GEN_FAILURE, other),
    };
    CHECK_EQ(reasons.size(), size_t{4});
}
