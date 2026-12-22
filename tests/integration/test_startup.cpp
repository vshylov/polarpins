// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "app/startup.hpp"
#include "stand_in_startup_task.hpp"
#include "test_framework.hpp"
#include "win/failure.hpp"
#include "win/package.hpp"
#include "win/startup_task.hpp"

using namespace polarpins;
using app::Startup;
using core::AutoStartMode;

namespace {

struct EntryState {
    bool on = false;
    int changes = 0;
};

class FakeEntry final : public win::StartupEntry {
public:
    FakeEntry(EntryState& state, bool ofWindows) : state_(state), ofWindows_(ofWindows) {}
    bool IsRegistered() const override { return state_.on; }
    bool Register() const override { return Set(true); }
    bool Unregister() const override { return Set(false); }
    bool CanBeTurnedOnInWindows() const override { return ofWindows_; }

private:
    bool Set(bool on) const {
        state_.on = on;
        ++state_.changes;
        return true;
    }
    EntryState& state_;
    bool ofWindows_;
};

Startup With(EntryState& state, bool ofWindows) {
    return Startup(std::make_unique<FakeEntry>(state, ofWindows));
}

using TaskState = test::StandInStartupTask::State;

// What a startup task reports while it is used so. It has ended before they are read.
std::vector<std::string> ReportsOf(const std::function<void(const win::StartupTask&)>& use) {
    std::vector<std::string> reports;
    {
        const win::StartupTask task(
            L"PolarPinsTest", [&reports](const std::string& line) { reports.push_back(line); });
        use(task);
    }
    return reports;
}

// The task waits only a quarter of a second for an answer, which a busy computer can take longer
// for: then it gives the last one, and the test asks again.
bool Becomes(const win::StartupTask& task, bool on) {
    for (int attempt = 0; attempt < 40; ++attempt) {
        if (task.IsRegistered() == on) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST(StartupFollowsWhatTheUserChooses) {
    for (const bool ofWindows : {false, true}) {
        EntryState state;
        const Startup startup = With(state, ofWindows);
        CHECK(startup.CanBeUsed());
        CHECK(startup.OnChosen(AutoStartMode::Always) && state.on);
        CHECK(startup.OnChosen(AutoStartMode::Off) && !state.on);
        CHECK(startup.OnProfileOpened(AutoStartMode::Smart) && state.on);
        CHECK(startup.Shown(AutoStartMode::Smart) == AutoStartMode::Smart);
        // Turned off outside the program.
        state.on = false;
        CHECK(startup.Shown(AutoStartMode::Always) == AutoStartMode::Off);
    }
}

TEST(StartupEndsWithASmartProgramThatTheUserCloses) {
    EntryState state{.on = true};
    const Startup startup = With(state, true);
    CHECK(startup.OnClosedByUser(AutoStartMode::Always) && state.on);
    CHECK(startup.OnClosedByUser(AutoStartMode::Off) && state.on);
    CHECK(startup.OnClosedByUser(AutoStartMode::Smart) && !state.on);
}

TEST(StartupThatWindowsTurnedOnStaysOnAndIsShown) {
    EntryState state{.on = true};
    const Startup ofWindows = With(state, true);
    CHECK(ofWindows.OnProfileOpened(AutoStartMode::Off));
    CHECK(state.on && state.changes == 0);
    CHECK(ofWindows.Shown(AutoStartMode::Off) == AutoStartMode::Always);
    // The entry in the registry is one that only the program makes.
    const Startup ofProgram = With(state, false);
    CHECK(ofProgram.OnProfileOpened(AutoStartMode::Off));
    CHECK(!state.on);
}

TEST(StartupWithoutAnEntryDoesNothing) {
    const Startup startup(nullptr);
    CHECK(!startup.CanBeUsed());
    CHECK(startup.OnProfileOpened(AutoStartMode::Always));
    CHECK(startup.OnChosen(AutoStartMode::Always));
    CHECK(startup.OnClosedByUser(AutoStartMode::Smart));
    CHECK(startup.Shown(AutoStartMode::Always) == AutoStartMode::Always);
}

TEST(StartupTaskIsTurnedOnAndOff) {
    const test::StandInStartupTask windows(TaskState::StartupTaskState_Disabled);
    CHECK(windows.placed());
    const std::vector<std::string> reports = ReportsOf([&windows](const win::StartupTask& task) {
        CHECK(task.CanBeTurnedOnInWindows());
        CHECK(!task.IsRegistered());
        CHECK(task.Register());
        CHECK(Becomes(task, true));
        CHECK(windows.state() == TaskState::StartupTaskState_Enabled);
        // It is on already, so there is nothing to ask of Windows.
        CHECK(task.Register());
        CHECK(Becomes(task, true));
        CHECK(windows.changes() == 1);
        CHECK(task.Unregister());
        CHECK(Becomes(task, false));
        CHECK(windows.state() == TaskState::StartupTaskState_Disabled);
        CHECK(windows.changes() == 2);
    });
    CHECK(reports.empty());
}

TEST(StartupTaskStaysAsTheUserOrAPolicyWantsIt) {
    {
        const test::StandInStartupTask windows(TaskState::StartupTaskState_DisabledByUser);
        const std::vector<std::string> reports = ReportsOf([](const win::StartupTask& task) {
            CHECK(task.Register());
            CHECK(!task.IsRegistered());
        });
        CHECK(windows.state() == TaskState::StartupTaskState_DisabledByUser);
        CHECK(reports == std::vector<std::string>{"Windows keeps the startup task off, state 1"});
    }
    const test::StandInStartupTask windows(TaskState::StartupTaskState_EnabledByPolicy);
    const std::vector<std::string> reports = ReportsOf([](const win::StartupTask& task) {
        CHECK(task.Unregister());
        CHECK(Becomes(task, true));
    });
    CHECK(reports == std::vector<std::string>{"Windows keeps the startup task on, state 4"});
}

TEST(StartupTaskGivesTheLastAnswerWhileWindowsIsSlow) {
    const test::StandInStartupTask windows(TaskState::StartupTaskState_Enabled);
    const std::vector<std::string> reports = ReportsOf([&windows](const win::StartupTask& task) {
        CHECK(Becomes(task, true));
        windows.KeepWaiting();
        windows.Set(TaskState::StartupTaskState_DisabledByUser);
        CHECK(task.IsRegistered());
        windows.AnswerAgain();
        CHECK(Becomes(task, false));
    });
    CHECK(reports.empty());
}

TEST(StartupTaskReportsWhatWindowsCannotDo) {
    const test::StandInStartupTask windows(TaskState::StartupTaskState_Enabled);
    const std::vector<std::string> failed = ReportsOf([&windows](const win::StartupTask& task) {
        CHECK(Becomes(task, true));
        windows.EndWith(AsyncStatus::Error, E_ACCESSDENIED);
        CHECK(task.Unregister());
        // Nothing is known of it now but the last answer.
        CHECK(task.IsRegistered());
    });
    CHECK(failed ==
          std::vector<std::string>(2, "The startup task does not answer, error 0x80070005"));
    // Windows need not name an error for what it has canceled.
    windows.EndWith(AsyncStatus::Canceled, S_OK);
    const std::vector<std::string> canceled =
        ReportsOf([](const win::StartupTask& task) { CHECK(task.Unregister()); });
    CHECK(canceled ==
          std::vector<std::string>{"The startup task does not answer, error 0x80004005"});
    CHECK(windows.state() == TaskState::StartupTaskState_Enabled);
    CHECK(windows.changes() == 0);
}

// Windows itself, which has a startup task only for a package, and refuses everything here. What
// it does in a package is tried by a person: see docs/tried.md.
TEST(StartupTaskOutsideAPackageStaysOffAndIsReported) {
    constexpr size_t kRounds = 20;
    const std::vector<std::string> reports = ReportsOf([](const win::StartupTask& task) {
        CHECK(!task.IsRegistered());
        for (size_t round = 0; round < kRounds; ++round) {
            CHECK(task.Register());
            CHECK(task.Unregister());
        }
    });
    // The end of the task has waited for its thread, which has done all that was still asked.
    CHECK(reports.size() == 1 + 2 * kRounds);
    for (const std::string& line : reports) {
        CHECK(line.starts_with("The startup task does not answer, error 0x8"));
    }
}

// The thread of the task was the only one of the program that did not start with
// win::StartThread, so whatever came to its end ended the program without a word.
TEST(StartupTaskSaysWhatItsThreadThrew) {
    const test::StandInStartupTask windows(TaskState::StartupTaskState_DisabledByUser);
    std::vector<std::string> thrown;
    const win::FailureReaction before =
        win::SetFailureReaction([&thrown](const std::string& what) { thrown.push_back(what); });
    {
        // Windows keeps the task off, which is reported, and the report fails, as one that
        // finds no memory for its line would.
        const win::StartupTask task(
            L"PolarPinsTest", [](const std::string&) { throw std::runtime_error("made up"); });
        CHECK(task.Register());
    }
    // The end of the task has waited for its thread.
    win::SetFailureReaction(before);
    REQUIRE(thrown.size() == 1);
    CHECK(thrown[0].starts_with("made up ("));
}

TEST(ProgramOutsideAPackageHasNoFolderOfOne) {
    CHECK(!win::IsPackaged());
    CHECK(!win::PackageDataDirectory().has_value());
}
