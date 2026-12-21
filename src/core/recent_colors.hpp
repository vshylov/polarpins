// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/color.hpp"

namespace polarpins::core {

// How many colors the color chooser offers for one click.
inline constexpr std::size_t kQuickColorCount = 8;

// Puts the color first among the recent ones. An earlier place of the same
// color goes, and so does whatever no longer fits. Opacity is not part of a
// choice, so the colors are kept opaque.
void RememberColor(std::vector<Color>& recent, Color color);

// The colors to offer: the recent ones, the latest first, then stock colors
// that are not among them, kQuickColorCount in all.
std::vector<Color> QuickColors(std::span<const Color> recent);

// The recent colors as one value of the options file, "RRGGBB RRGGBB", and
// back. Whatever cannot be read is left out, and so is what does not fit.
std::wstring FormatColorList(std::span<const Color> colors);
std::vector<Color> ParseColorList(std::wstring_view text);

}  // namespace polarpins::core
