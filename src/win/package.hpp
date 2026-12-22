// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <optional>

namespace polarpins::win {

// Whether this program runs from an MSIX package, as a copy from the Microsoft Store does.
bool IsPackaged();

// The folder that Windows keeps for the data of the package, and deletes with it. What is
// written there is not redirected, as what a package writes into %APPDATA% is. Nothing without
// a package, and an empty path in a package whose folder Windows does not name. The process
// must have joined a COM apartment.
std::optional<std::filesystem::path> PackageDataDirectory();

// Asks Windows to start the program again after it has closed it to update its package, and
// not after a crash or a restart of Windows.
bool RestartAfterUpdates();

}  // namespace polarpins::win
