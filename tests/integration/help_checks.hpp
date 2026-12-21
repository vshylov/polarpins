// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <string_view>
#include <vector>

#include "built_in_files.hpp"
#include "core/help_contents.hpp"
#include "test_framework.hpp"

namespace polarpins::test {

// Where a topic is in the contents of the help. Every page has the same topics in the same
// order, so the English one tells.
inline LPARAM PlaceOfHelpTopic(std::wstring_view anchor) {
    const std::vector<core::HelpTopic> topics =
        core::ParseHelpContents(BuiltInText(core::kHelpPageName));
    const auto isIt = [anchor](const core::HelpTopic& topic) { return topic.anchor == anchor; };
    const auto found = std::ranges::find_if(topics, isIt);
    CHECK(found != topics.end());
    return found - topics.begin();
}

// The place in the contents of the topic that the tree of a help window shows as chosen, or
// -1. It can be asked from another thread, once the thread of the window runs its messages.
inline LPARAM ChosenHelpTopic(HWND window) {
    const HWND tree = FindWindowExW(window, nullptr, WC_TREEVIEWW, nullptr);
    TVITEMW item{};
    item.mask = TVIF_PARAM;
    item.hItem = tree ? TreeView_GetSelection(tree) : nullptr;
    return item.hItem && TreeView_GetItem(tree, &item) ? item.lParam : -1;
}

}  // namespace polarpins::test
