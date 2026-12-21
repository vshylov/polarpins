// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_search.hpp"

namespace polarpins::core {

std::vector<HelpMark> FindHelpWords(std::span<const std::wstring> texts, std::wstring_view words) {
    std::vector<HelpMark> marks;
    if (words.find_first_not_of(L" \t\u00A0") == std::wstring_view::npos) {
        return marks;
    }
    for (size_t block = 0; block < texts.size(); ++block) {
        const std::wstring_view text = texts[block];
        size_t at = text.find(words);
        while (at != std::wstring_view::npos) {
            marks.push_back({block, {at, words.size()}});
            at = text.find(words, at + words.size());
        }
    }
    return marks;
}

std::optional<size_t> NextHelpMark(size_t count, std::optional<size_t> current, bool backward) {
    if (count == 0) {
        return std::nullopt;
    }
    if (!current.has_value() || *current >= count) {
        return backward ? count - 1 : 0;
    }
    if (backward) {
        return *current == 0 ? count - 1 : *current - 1;
    }
    return *current + 1 == count ? 0 : *current + 1;
}

}  // namespace polarpins::core
