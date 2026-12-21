// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_travel.hpp"

#include <algorithm>
#include <utility>

namespace polarpins::core {
namespace {

// A reader who follows links for an hour leaves some hundred stops. More than these are a
// loop of some kind, and the oldest go.
constexpr size_t kMostStops = 200;

// A block without a height has no parts.
constexpr float kLeastHeight = 1.0f;

void Put(std::vector<HelpStop>& stops, HelpStop stop) {
    if (stops.size() == kMostStops) {
        stops.erase(stops.begin());
    }
    stops.push_back(std::move(stop));
}

std::optional<HelpStop> Take(std::vector<HelpStop>& from, std::vector<HelpStop>& to,
                             HelpStop left) {
    if (from.empty()) {
        return std::nullopt;
    }
    HelpStop stop = std::move(from.back());
    from.pop_back();
    Put(to, std::move(left));
    return stop;
}

}  // namespace

HelpPlace HelpPlaceAt(std::span<const HelpSpan> blocks, float top) {
    HelpPlace place;
    if (blocks.empty()) {
        return place;
    }
    // The last block that begins at the top of the pane or above it.
    const auto below = std::ranges::upper_bound(blocks, top, {}, &HelpSpan::top);
    place.block = below == blocks.begin() ? 0 : static_cast<size_t>(below - blocks.begin()) - 1;
    const HelpSpan& block = blocks[place.block];
    if (top < block.top && block.top > 0) {
        // Above the first block: the room there is not as high in every pane.
        place.part = std::max(top, 0.0f) / block.top - 1;
    } else {
        place.part = (top - block.top) / std::max(block.height, kLeastHeight);
    }
    return place;
}

float HelpTopOf(std::span<const HelpSpan> blocks, HelpPlace place) {
    if (blocks.empty()) {
        return 0;
    }
    if (place.block >= blocks.size()) {
        return blocks.back().top;
    }
    const HelpSpan& block = blocks[place.block];
    if (place.block == 0 && place.part < 0) {
        return block.top * (1 + std::max(place.part, -1.0f));
    }
    return block.top + place.part * std::max(block.height, kLeastHeight);
}

void HelpHistory::Leave(HelpStop from) {
    Put(back_, std::move(from));
    forward_.clear();
}

std::optional<HelpStop> HelpHistory::Back(HelpStop from) {
    return Take(back_, forward_, std::move(from));
}

std::optional<HelpStop> HelpHistory::Forward(HelpStop from) {
    return Take(forward_, back_, std::move(from));
}

std::optional<HelpLinkPlace> NextHelpLink(const HelpPage& page,
                                          const std::optional<HelpLinkPlace>& from, size_t start,
                                          bool backward) {
    std::vector<HelpLinkPlace> links;
    for (size_t block = 0; block < page.blocks.size(); ++block) {
        for (size_t link = 0; link < page.blocks[block].links.size(); ++link) {
            links.push_back({block, link});
        }
    }
    if (links.empty()) {
        return std::nullopt;
    }
    if (const auto now = from ? std::ranges::find(links, *from) : links.end(); now != links.end()) {
        if (backward) {
            return now == links.begin() ? links.back() : *(now - 1);
        }
        return now + 1 == links.end() ? links.front() : *(now + 1);
    }
    // The first link that is not above the block.
    const auto after = std::ranges::lower_bound(links, start, {}, &HelpLinkPlace::block);
    if (backward) {
        return after == links.begin() ? links.back() : *(after - 1);
    }
    return after == links.end() ? links.front() : *after;
}

}  // namespace polarpins::core
