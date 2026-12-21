// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <vector>

namespace polarpins::core {

// A column of text in a status bar: where its text begins and where it has to
// end, in the bar's pixels.
struct StatusColumn {
    int left = 0;
    int right = 0;

    friend bool operator==(const StatusColumn&, const StatusColumn&) = default;
};

// Where the columns of a status bar are. Each begins where the one before it
// ends, and ends at the edge it was given. The last one has no edge of its own
// and takes the rest, up to the limit.
//
// A text that does not end a gap before the edge of its column moves the edge
// to a gap after its own end, and so the next column begins later. The columns
// have the widths that the English texts need, and a translation can be
// longer. Columns whose texts have the room stay where they were given, so
// nothing moves in a bar that had it. No column reaches beyond the limit: what
// does not fit even so is cut by whoever draws it.
//
// textWidths has one width for each column, the last one included.
std::vector<StatusColumn> LayoutStatusColumns(int left, const std::vector<int>& rightEdges,
                                              const std::vector<int>& textWidths, int gap,
                                              int limit);

}  // namespace polarpins::core
