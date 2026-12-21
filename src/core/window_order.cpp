// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/window_order.hpp"

#include <algorithm>

namespace polarpins::core {

std::vector<bool> WindowsThatStay(std::span<const size_t> places) {
    const size_t count = places.size();
    // ends[k] is the window, by where it lies now, at which the best run of k + 1 windows ends:
    // the one with the lowest place. before[i] is the window before window i in its run.
    std::vector<size_t> ends;
    std::vector<size_t> before(count, count);
    for (size_t i = 0; i < count; ++i) {
        if (places[i] >= count) {
            return std::vector<bool>(count, false);  // no order of these windows: all are moved
        }
        const auto longer = std::ranges::lower_bound(
            ends, places[i], {}, [&places](size_t window) { return places[window]; });
        if (longer != ends.begin()) {
            before[i] = *(longer - 1);
        }
        if (longer == ends.end()) {
            ends.push_back(i);
        } else {
            *longer = i;
        }
    }
    std::vector<bool> stays(count, false);
    for (size_t window = ends.empty() ? count : ends.back(); window < count;
         window = before[window]) {
        stays[places[window]] = true;
    }
    return stays;
}

}  // namespace polarpins::core
