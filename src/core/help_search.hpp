// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/help_page.hpp"

namespace polarpins::core {

// A part of the text of a block that a search has found.
struct HelpMark {
    size_t block = 0;
    HelpRange range;

    bool operator==(const HelpMark&) const = default;
};

// Every place where the texts have the words, in the order of the page: `texts` has the text
// of each block. A place begins after the one before it has ended. Letters are compared as
// they are, so give the texts and the words in small letters to find them in either case.
// Nothing for words that are empty or all spaces.
std::vector<HelpMark> FindHelpWords(std::span<const std::wstring> texts, std::wstring_view words);

// The mark that a search goes to from `current`: the next of `count` marks, or the one before,
// and from the last to the first and back. From none it is the first, and backward the last.
// Nothing if there are no marks.
std::optional<size_t> NextHelpMark(size_t count, std::optional<size_t> current, bool backward);

}  // namespace polarpins::core
