// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <memory>

#include "core/profile_format.hpp"
#include "win/auto_start.hpp"

namespace polarpins::app {

// What the option "Start with Windows" does with the entry that makes Windows start the program.
class Startup {
public:
    // Without an entry, as in a portable copy, the option cannot be used and nothing is done.
    explicit Startup(std::unique_ptr<win::StartupEntry> entry);

    bool CanBeUsed() const { return entry_ != nullptr; }
    // The profile has been opened or restored. An entry that the user may have turned on in
    // Windows itself is not turned off for that. False if the entry could not be changed.
    bool OnProfileOpened(core::AutoStartMode saved) const;
    // The user has chosen it in the settings.
    bool OnChosen(core::AutoStartMode mode) const;
    // The user has closed the program: with smart autorun it does not come back by itself.
    bool OnClosedByUser(core::AutoStartMode saved) const;
    // What the settings show: the entry may have been changed outside the program.
    core::AutoStartMode Shown(core::AutoStartMode saved) const;

private:
    std::unique_ptr<win::StartupEntry> entry_;
};

}  // namespace polarpins::app
