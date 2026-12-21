// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace polarpins::core {

// Which windows of a row can stay where they are while the row gets from the order that it
// has into the order that it should have, so that as few of them as it takes are moved. Every
// move of a window in the Z-order is a step that can be seen, and Windows is asked for each.
//
// `places` has the windows as they lie now, from the top one down, each as the place that it
// should have: 0 for the top one. Every place from 0 on is there once.
//
// The answer says for each place whether its window stays. The others are moved one after
// another, from the top place down: each right under the window of the place above it, and the
// one of place 0 to the top. The windows that stay are a longest run of windows that already
// lie in the right order among themselves.
std::vector<bool> WindowsThatStay(std::span<const size_t> places);

}  // namespace polarpins::core
