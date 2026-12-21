// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/shading.hpp"

#include <algorithm>
#include <utility>

namespace polarpins::core {

ShadedOrder SplitForShading(std::span<const PhotoId> topToBottom,
                            std::span<const PhotoId> attended) {
    ShadedOrder order;
    for (const PhotoId id : topToBottom) {
        const bool isAttended = std::ranges::find(attended, id) != attended.end();
        (isAttended ? order.lit : order.dimmed).push_back(id);
    }
    if (order.lit.empty()) {
        order.lit = std::move(order.dimmed);
        order.dimmed.clear();
    }
    return order;
}

}  // namespace polarpins::core
