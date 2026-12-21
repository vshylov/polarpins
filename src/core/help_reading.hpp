// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/help_page.hpp"

namespace polarpins::core {

// The parts of a text that a screen reader moves by, in the order of UI Automation.
enum class HelpTextUnit {
    Character,
    Format,  // letters of one look: plain, bold, a key, a link
    Word,
    Line,
    Paragraph,  // a block
    Page,       // the whole text, as the help has no pages
    Document,
};

// The text of a page of the help as a screen reader reads it: the text of every block, a
// picture as what it shows, each block a paragraph that ends with a line end, but for the last.
// A place in it is a number from 0 to size(). Between two places of a unit there is no other
// place of it, and the end of the text is the last place of every unit.
class HelpReading {
public:
    // `lines` has, for each block, where its lines begin in its text, as the page is laid out:
    // without it, each block is one line.
    explicit HelpReading(const HelpPage& page, std::span<const std::vector<size_t>> lines = {});

    const std::wstring& text() const { return text_; }
    size_t size() const { return text_.size(); }

    // The block of a place, where its line end belongs to it, and where the text of a block
    // begins and ends, before its line end. A place past the text is in the last block.
    size_t BlockAt(size_t place) const;
    size_t StartOf(size_t block) const;
    size_t EndOf(size_t block) const;

    // The place of a unit at or before a place, the first one after it, and the last one before
    // it. After the last there is the end of the text, and before the first the beginning.
    size_t UnitStart(size_t place, HelpTextUnit unit) const;
    size_t NextPlace(size_t place, HelpTextUnit unit) const;
    size_t PreviousPlace(size_t place, HelpTextUnit unit) const;
    // Moves a place by `count` places of a unit, forward or backward, and says by how many it
    // has moved: fewer at an end of the text.
    int Move(size_t& place, HelpTextUnit unit, int count) const;

    // What a letter is: of a heading of a level (0 for none), bold, and in which link.
    int HeadingLevelAt(size_t place) const;
    bool StrongAt(size_t place) const;
    std::optional<size_t> LinkAt(size_t place) const;

private:
    bool IsPlace(size_t place, HelpTextUnit unit) const;

    std::vector<HelpBlock> blocks_;
    std::wstring text_;
    std::vector<size_t> starts_;  // of the text of each block
    std::vector<size_t> lines_;   // where every line begins, in the order of the text
};

}  // namespace polarpins::core
