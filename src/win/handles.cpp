// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/handles.hpp"

#include <combaseapi.h>

namespace polarpins::win {

void CoTaskMemDeleter::operator()(void* memory) const {
    if (memory) {
        CoTaskMemFree(memory);
    }
}

}  // namespace polarpins::win
