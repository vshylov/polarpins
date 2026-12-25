// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "ui/toolkit/chrome.hpp"

namespace polarpins::test {

// While it lives, the palette is the dark one, and it is as the other tests expect it afterwards.
// A window that is open already takes the change when it gets WM_SYSCOLORCHANGE.
class DarkPalette {
public:
    DarkPalette() { ui::chrome::UseDarkPalette(true); }
    ~DarkPalette() { ui::chrome::UseDarkPalette(false); }
    DarkPalette(const DarkPalette&) = delete;
    DarkPalette& operator=(const DarkPalette&) = delete;
};

}  // namespace polarpins::test
