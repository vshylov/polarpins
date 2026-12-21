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

// Moving about a page of the help: where the reader is, the way back and forward, and the
// links in the order that the keyboard takes them. The window that shows the page asks here,
// and knows where the blocks lie.

// A block of a page as it is laid out: where it begins below the top of the page, and how
// high it is.
struct HelpSpan {
    float top = 0;
    float height = 0;
};

// Where the reader is on a page: the block that the top of the pane is in or under, and how
// far down, as a part of the height of that block. It is between two blocks with a part above
// one. Above the first block the part is below zero, down to -1 at the top of the page: of the
// room above that block, which a wide pane has more of than a narrow one. A place holds when
// the page is laid out again for another width or scale, and for the page of another language,
// which has the same blocks.
struct HelpPlace {
    size_t block = 0;
    float part = 0;

    bool operator==(const HelpPlace&) const = default;
};

// The place of a pane that begins `top` below the top of the page.
HelpPlace HelpPlaceAt(std::span<const HelpSpan> blocks, float top);
// Where a pane begins that is at the place. Zero for a page without blocks, and the last block
// for a place that the page does not have.
float HelpTopOf(std::span<const HelpSpan> blocks, HelpPlace place);

// A place, and the topic that the contents showed as chosen there. A reader who was where
// the topic opens comes back to where it opens, which is another part of its heading when the
// heading has got a line more.
struct HelpStop {
    HelpPlace place;
    std::wstring topic;
    bool atTopic = false;

    bool operator==(const HelpStop&) const = default;
};

// The places that the reader has left for a topic or through a link, as a browser keeps the
// pages that it has shown.
class HelpHistory {
public:
    // The reader goes from here to a topic: the way back leads here, and what lay ahead is
    // forgotten.
    void Leave(HelpStop from);

    bool CanGoBack() const { return !back_.empty(); }
    bool CanGoForward() const { return !forward_.empty(); }

    // The stop before this one, or the one after it. The reader comes from `from`, which
    // becomes the nearest stop of the other way. Nothing where the way ends.
    std::optional<HelpStop> Back(HelpStop from);
    std::optional<HelpStop> Forward(HelpStop from);

private:
    std::vector<HelpStop> back_;
    std::vector<HelpStop> forward_;
};

// A link of a page: its block, and which of the links of that block it is.
struct HelpLinkPlace {
    size_t block = 0;
    size_t link = 0;

    bool operator==(const HelpLinkPlace&) const = default;
};

// The link that the keyboard goes to: the one after `from` in the page, or the one before it,
// and from the last one to the first and back. From no link, or from one that the page does not
// have, it is the first link in the block `start` or after it, and backward the last one before
// that block. Nothing for a page without links.
std::optional<HelpLinkPlace> NextHelpLink(const HelpPage& page,
                                          const std::optional<HelpLinkPlace>& from, size_t start,
                                          bool backward);

}  // namespace polarpins::core
