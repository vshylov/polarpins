// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/help_page.hpp"

namespace polarpins::core {

// What a screen reader is told that a part of a page of the help is.
enum class HelpAccessKind {
    Document,  // the page itself
    Heading,
    Text,  // a paragraph, a note, and the small line above the name of the program
    List,
    ListItem,
    Picture,
    Link,
};

// A part of a page as a screen reader gets it: the page, a block, a list of blocks, or a link
// in a block.
struct HelpAccessNode {
    HelpAccessKind kind = HelpAccessKind::Text;
    int level = 0;                // of a heading, from 1 for the name of the program
    std::optional<size_t> block;  // none for the page and for a list
    std::optional<size_t> link;   // of that block, for a link
    std::wstring name;            // what is read: the text, or what a picture shows
    std::wstring anchor;          // of a heading that a topic opens at
    size_t parent = 0;            // the page is its own
    std::vector<size_t> children;
    int position = 0;  // of an item in its list, from 1
    int count = 0;     // of the items of that list
};

// The parts of a page for a screen reader: the page first, and each part before those that it
// holds, in the order of the page. A list holds its items, and a block holds its links. The page
// is named as the program, by the block that has that name.
std::vector<HelpAccessNode> HelpAccessTree(const HelpPage& page);

// The part of a block, or of one of its links. Nothing for what the tree does not have.
std::optional<size_t> FindHelpAccessNode(std::span<const HelpAccessNode> nodes, size_t block,
                                         std::optional<size_t> link = std::nullopt);

}  // namespace polarpins::core
