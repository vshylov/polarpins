// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/startup.hpp"

#include <utility>

namespace polarpins::app {

using core::AutoStartMode;

Startup::Startup(std::unique_ptr<win::StartupEntry> entry) : entry_(std::move(entry)) {}

bool Startup::OnProfileOpened(AutoStartMode saved) const {
    if (saved == AutoStartMode::Off && entry_ && entry_->CanBeTurnedOnInWindows()) {
        return true;
    }
    return OnChosen(saved);
}

bool Startup::OnChosen(AutoStartMode mode) const {
    if (!entry_) {
        return true;
    }
    return mode == AutoStartMode::Off ? entry_->Unregister() : entry_->Register();
}

bool Startup::OnClosedByUser(AutoStartMode saved) const {
    return saved != AutoStartMode::Smart || !entry_ || entry_->Unregister();
}

AutoStartMode Startup::Shown(AutoStartMode saved) const {
    if (!entry_ || (saved == AutoStartMode::Off && !entry_->CanBeTurnedOnInWindows())) {
        return saved;
    }
    if (!entry_->IsRegistered()) {
        return AutoStartMode::Off;
    }
    return saved == AutoStartMode::Off ? AutoStartMode::Always : saved;
}

}  // namespace polarpins::app
