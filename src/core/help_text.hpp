// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/help_page.hpp"

namespace polarpins::core {

// The text of a block as DirectWrite gets it for laying out. DirectWrite breaks lines by the
// rules of Unicode as they were some versions ago, and the browser that the pages were written
// for by newer ones and by some of its own. Marks without a width make up for what the pages
// run into:
// - the keys of one press stay on one line, as `white-space: nowrap` kept them;
// - no line breaks after a slash, which would break an address;
// - a line may break between a closing quotation mark and a bracket, as in a name of a menu
//   that is followed by its keys in brackets.
struct HelpLayoutText {
    std::wstring text;
    // For every letter of the text of the block, and for its end, where that is in `text`.
    std::vector<size_t> places;

    // A part of the text of the block as the part of `text` that shows it.
    HelpRange Shown(HelpRange range) const;
};

HelpLayoutText HelpTextForLayout(const HelpBlock& block);

}  // namespace polarpins::core
