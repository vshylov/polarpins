// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "app/startup.hpp"
#include "test_framework.hpp"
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

// Windows has a startup task only for a package, and refuses everything here. What it does in a
// package is tried by a person: see docs/tried.md.
TEST(StartupTaskThatWindowsRefusesStaysOffAndIsReported) {
    std::vector<std::string> reports;
    constexpr size_t kRounds = 20;
    {
        const win::StartupTask task(
            L"PolarPinsTest", [&reports](const std::string& line) { reports.push_back(line); });
        CHECK(task.CanBeTurnedOnInWindows());
        CHECK(!task.IsRegistered());
        CHECK(task.Register());
        CHECK(!task.IsRegistered());
        for (size_t round = 0; round < kRounds; ++round) {
            CHECK(task.Register());
            CHECK(task.Unregister());
        }
    }
    // The end of the task has waited for its thread, which has done all that was still asked.
    CHECK(reports.size() == 3 + 2 * kRounds);
    for (const std::string& line : reports) {
        CHECK(line.starts_with("The startup task does not answer, error 0x8"));
    }
}

TEST(ProgramOutsideAPackageHasNoFolderOfOne) {
    CHECK(!win::IsPackaged());
    CHECK(win::PackageDataDirectory().empty());
}
