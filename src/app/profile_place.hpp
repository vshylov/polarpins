// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <optional>

namespace polarpins::app {

// A folder of this name beside the program makes it a portable copy, with its profile there.
inline constexpr wchar_t kPortableFolder[] = L"Data";

enum class ProfileKind {
    Account,   // that of the Windows account, in %APPDATA%\PolarPins
    Package,   // in the folder that Windows keeps for an MSIX package
    Portable,  // in the folder beside the program, and goes wherever the program goes
    Named,     // in the folder that --profile names
};

// Which profile this run of the program has. That is decided once, at the start.
struct ProfilePlace {
    ProfileKind kind = ProfileKind::Account;
    std::filesystem::path folder;  // empty if Windows does not name one
    // There is a folder Data beside the program, but it has the files of something else.
    bool passedOverData = false;

    // Whether this run may make and remove the startup entry. The entry is one of the account.
    // A portable copy would leave it behind on every computer that it visits, and a run with a
    // folder of its own is mostly a test.
    bool ManagesAutoStart() const {
        return kind == ProfileKind::Account || kind == ProfileKind::Package;
    }
};

// The named folder goes before the one beside the program, and that before the one of the
// account. An empty path means that none was named. A package has the folder for its data
// instead of the last two, as win::PackageDataDirectory gives it: Windows would mix what it has
// in %APPDATA% with the profile of a copy that was installed in another way. So a package
// whose folder Windows does not name has no profile at all, rather than that one.
ProfilePlace FindProfile(const std::filesystem::path& named, const std::filesystem::path& program,
                         const std::optional<std::filesystem::path>& packageData = std::nullopt);

}  // namespace polarpins::app
