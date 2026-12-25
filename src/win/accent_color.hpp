// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <optional>

namespace polarpins::win {

// The accent color that the user has chosen in Windows, under Personalization >
// Colors, or that Windows has taken from the wallpaper.
struct AccentColors {
    COLORREF accent = 0;
    // Its first darker shade: what Windows 11 fills its controls with on a
    // light background, as a checked box or the main button of a dialog.
    COLORREF darker = 0;
    // Its second lighter shade: what Windows 11 fills them with on a dark background.
    COLORREF lighter = 0;

    bool operator==(const AccentColors&) const = default;
};

// Asks Windows for them at this moment. Nothing when it cannot tell, as a
// Windows older than the color API cannot. The process must have joined a
// COM apartment, as the program does before anything else.
std::optional<AccentColors> ReadAccentColors();

}  // namespace polarpins::win
