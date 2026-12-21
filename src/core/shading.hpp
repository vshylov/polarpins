// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <span>
#include <vector>

#include "core/photo.hpp"

namespace polarpins::core {

// While some photos are being edited, the others are dimmed by a translucent
// layer between the two groups. Both lists go from the top photo to the bottom.
struct ShadedOrder {
    std::vector<PhotoId> lit;
    std::vector<PhotoId> dimmed;

    bool NeedsWall() const { return !lit.empty() && !dimmed.empty(); }
};

// Attended photos that are no longer on the desk are ignored. When nothing or
// everything is attended, no photo is dimmed.
ShadedOrder SplitForShading(std::span<const PhotoId> topToBottom,
                            std::span<const PhotoId> attended);

}  // namespace polarpins::core
