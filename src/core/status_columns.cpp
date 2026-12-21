// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/status_columns.hpp"

#include <algorithm>

namespace polarpins::core {

std::vector<StatusColumn> LayoutStatusColumns(int left, const std::vector<int>& rightEdges,
                                              const std::vector<int>& textWidths, int gap,
                                              int limit) {
    std::vector<StatusColumn> columns;
    columns.reserve(textWidths.size());
    for (size_t i = 0; i < textWidths.size(); ++i) {
        int right = limit;
        if (i < rightEdges.size()) {
            // An empty column needs no gap after a text that it does not have.
            const int needed = textWidths[i] > 0 ? left + textWidths[i] + gap : left;
            right = std::max(rightEdges[i], needed);
        }
        columns.push_back({std::min(left, limit), std::min(right, limit)});
        left = right;
    }
    return columns;
}

}  // namespace polarpins::core
