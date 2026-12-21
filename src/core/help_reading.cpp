// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_reading.hpp"

#include <algorithm>

namespace polarpins::core {
namespace {

constexpr wchar_t kNoBreakSpace = 0x00A0;

bool IsSpace(wchar_t letter) {
    return letter == L' ' || letter == L'\n' || letter == L'\t' || letter == kNoBreakSpace;
}

// The second half of a letter that UTF-16 writes in two.
bool IsSecondHalf(wchar_t letter) {
    return letter >= 0xDC00 && letter <= 0xDFFF;
}

int LevelOf(HelpBlockKind kind) {
    switch (kind) {
        case HelpBlockKind::Title:
            return 1;
        case HelpBlockKind::Heading:
            return 2;
        case HelpBlockKind::Subheading:
            return 3;
        default:
            return 0;
    }
}

bool Holds(HelpRange range, size_t offset) {
    return offset >= range.start && offset - range.start < range.length;
}

// The place of a sorted list at or before a place, and the first after it.
size_t AtOrBefore(const std::vector<size_t>& places, size_t place) {
    const auto after = std::ranges::upper_bound(places, place);
    return after == places.begin() ? 0 : *(after - 1);
}

std::optional<size_t> After(const std::vector<size_t>& places, size_t place) {
    const auto after = std::ranges::upper_bound(places, place);
    return after == places.end() ? std::nullopt : std::optional(*after);
}

}  // namespace

HelpReading::HelpReading(const HelpPage& page, std::span<const std::vector<size_t>> lines)
    : blocks_(page.blocks) {
    for (size_t block = 0; block < blocks_.size(); ++block) {
        if (block > 0) {
            text_ += L'\n';
        }
        const size_t start = text_.size();
        starts_.push_back(start);
        lines_.push_back(start);
        const HelpBlock& of = blocks_[block];
        text_ += of.kind == HelpBlockKind::Picture ? of.description : of.text;
        const size_t length = text_.size() - start;
        if (block < lines.size()) {
            for (const size_t line : lines[block]) {
                if (line > 0 && line < length && start + line > lines_.back()) {
                    lines_.push_back(start + line);
                }
            }
        }
    }
}

size_t HelpReading::BlockAt(size_t place) const {
    const auto after = std::ranges::upper_bound(starts_, place);
    return after == starts_.begin() ? 0 : static_cast<size_t>(after - starts_.begin()) - 1;
}

size_t HelpReading::StartOf(size_t block) const {
    return block < starts_.size() ? starts_[block] : size();
}

size_t HelpReading::EndOf(size_t block) const {
    return block + 1 < starts_.size() ? starts_[block + 1] - 1 : size();
}

bool HelpReading::IsPlace(size_t place, HelpTextUnit unit) const {
    if (place == 0 || place >= size()) {
        return true;
    }
    switch (unit) {
        case HelpTextUnit::Character:
            return !IsSecondHalf(text_[place]);
        case HelpTextUnit::Word:
            return !IsSpace(text_[place]) && IsSpace(text_[place - 1]);
        case HelpTextUnit::Format:
            return std::ranges::binary_search(starts_, place) ||
                   StrongAt(place) != StrongAt(place - 1) || LinkAt(place) != LinkAt(place - 1);
        case HelpTextUnit::Line:
            return std::ranges::binary_search(lines_, place);
        case HelpTextUnit::Paragraph:
            return std::ranges::binary_search(starts_, place);
        default:
            return false;  // a page and the whole text begin and end with the text
    }
}

size_t HelpReading::UnitStart(size_t place, HelpTextUnit unit) const {
    place = std::min(place, size());
    if (place == size()) {
        return place;
    }
    switch (unit) {
        case HelpTextUnit::Line:
            return AtOrBefore(lines_, place);
        case HelpTextUnit::Paragraph:
            return AtOrBefore(starts_, place);
        case HelpTextUnit::Page:
        case HelpTextUnit::Document:
            return 0;
        default:
            while (!IsPlace(place, unit)) {
                --place;
            }
            return place;
    }
}

size_t HelpReading::NextPlace(size_t place, HelpTextUnit unit) const {
    if (place >= size()) {
        return size();
    }
    switch (unit) {
        case HelpTextUnit::Line:
            return After(lines_, place).value_or(size());
        case HelpTextUnit::Paragraph:
            return After(starts_, place).value_or(size());
        case HelpTextUnit::Page:
        case HelpTextUnit::Document:
            return size();
        default:
            do {
                ++place;
            } while (!IsPlace(place, unit));
            return place;
    }
}

size_t HelpReading::PreviousPlace(size_t place, HelpTextUnit unit) const {
    place = std::min(place, size());
    if (place == 0) {
        return 0;
    }
    switch (unit) {
        case HelpTextUnit::Line:
            return AtOrBefore(lines_, place - 1);
        case HelpTextUnit::Paragraph:
            return AtOrBefore(starts_, place - 1);
        case HelpTextUnit::Page:
        case HelpTextUnit::Document:
            return 0;
        default:
            do {
                --place;
            } while (!IsPlace(place, unit));
            return place;
    }
}

int HelpReading::Move(size_t& place, HelpTextUnit unit, int count) const {
    place = std::min(place, size());
    int moved = 0;
    while (moved < count && place < size()) {
        place = NextPlace(place, unit);
        ++moved;
    }
    while (moved > count && place > 0) {
        place = PreviousPlace(place, unit);
        --moved;
    }
    return moved;
}

int HelpReading::HeadingLevelAt(size_t place) const {
    return blocks_.empty() ? 0 : LevelOf(blocks_[BlockAt(place)].kind);
}

bool HelpReading::StrongAt(size_t place) const {
    if (blocks_.empty() || place >= size()) {
        return false;
    }
    const size_t block = BlockAt(place);
    const size_t offset = place - starts_[block];
    return blocks_[block].kind != HelpBlockKind::Picture &&
           std::ranges::any_of(blocks_[block].strong,
                               [offset](HelpRange range) { return Holds(range, offset); });
}

std::optional<size_t> HelpReading::LinkAt(size_t place) const {
    if (blocks_.empty() || place >= size()) {
        return std::nullopt;
    }
    const size_t block = BlockAt(place);
    const size_t offset = place - starts_[block];
    const std::vector<HelpLink>& links = blocks_[block].links;
    for (size_t link = 0; link < links.size(); ++link) {
        if (blocks_[block].kind != HelpBlockKind::Picture && Holds(links[link].range, offset)) {
            return link;
        }
    }
    return std::nullopt;
}

}  // namespace polarpins::core
