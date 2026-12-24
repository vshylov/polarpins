// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/touch.hpp"

namespace polarpins::core {

bool FingerTrace::Has(bool marked, ScreenPoint at) {
    if (marked) {
        left_ = at;
        return true;
    }
    if (left_ == at) {
        return true;
    }
    left_.reset();
    return false;
}

}  // namespace polarpins::core
