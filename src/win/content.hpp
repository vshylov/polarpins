// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>
#include <string_view>

namespace polarpins::win {

// A file built into the executable (see resources/content.rc), found by its
// name. The bytes stay valid for the lifetime of the process.
std::optional<std::string_view> FindContent(std::wstring_view name);

}  // namespace polarpins::win
