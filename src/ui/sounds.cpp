// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/sounds.hpp"

#include <atomic>

namespace polarpins::ui::sounds {
namespace {

std::atomic<bool>& Muted() {
    static std::atomic muted{false};
    return muted;
}

}  // namespace

void SetMuted(bool muted) {
    Muted() = muted;
}

bool AreMuted() {
    return Muted();
}

}  // namespace polarpins::ui::sounds
