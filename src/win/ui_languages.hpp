// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <string>
#include <vector>

namespace polarpins::win {

// The languages that Windows shows its own texts in for this user, by their
// names, such as `pt-BR`. The first is the one that the user sees, and the
// others are those that Windows falls back to, in their order. Empty if Windows
// does not tell.
std::vector<std::wstring> PreferredUiLanguages();

}  // namespace polarpins::win
