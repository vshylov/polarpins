// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/profile_place.hpp"

#include <system_error>
#include <utility>

#include "core/profile_format.hpp"
#include "win/file_io.hpp"

namespace polarpins::app {
namespace {

// In the folder for the data of a package.
constexpr wchar_t kPackageFolder[] = L"PolarPins";

// Whether the folder has a profile, or nothing but what a start that was cut short has left of
// one. Many programs have a folder "Data", and the files of another one are not to be touched.
bool IsFreeForAProfile(const std::filesystem::path& folder) {
    std::error_code error;
    if (std::filesystem::exists(folder / core::kPhotosFile, error)) {
        return true;
    }
    for (std::filesystem::directory_iterator item(folder, error);
         !error && item != std::filesystem::directory_iterator(); item.increment(error)) {
        if (!core::IsNameInProfile(item->path().filename().native())) {
            return false;
        }
    }
    // Also if it cannot be listed at the moment: the photos may be in it. Profile::Open tries
    // it again, and then asks.
    return true;
}

ProfilePlace PlaceIn(std::filesystem::path folder, ProfileKind kind) {
    ProfilePlace place;
    place.kind = kind;
    place.folder = std::move(folder);
    return place;
}

}  // namespace

ProfilePlace FindProfile(const std::filesystem::path& named, const std::filesystem::path& program,
                         const std::optional<std::filesystem::path>& packageData) {
    std::error_code error;
    if (!named.empty()) {
        // The whole path, from the folder that is the current one now: a dialog for files makes
        // another one the current one.
        std::filesystem::path folder = std::filesystem::absolute(named, error);
        if (error) {
            folder = named;
        }
        return PlaceIn(std::move(folder), ProfileKind::Named);
    }

    if (packageData) {
        // No folder beside the program and none of the account stands in for the one that
        // Windows does not name: the program then ends, with no profile.
        return PlaceIn(
            packageData->empty() ? std::filesystem::path() : *packageData / kPackageFolder,
            ProfileKind::Package);
    }

    std::filesystem::path beside = program.parent_path() / kPortableFolder;
    const bool isThere = std::filesystem::is_directory(beside, error);
    if (isThere && IsFreeForAProfile(beside)) {
        return PlaceIn(std::move(beside), ProfileKind::Portable);
    }

    ProfilePlace place;
    place.folder = win::DefaultProfileDirectory();
    place.passedOverData = isThere;
    return place;
}

}  // namespace polarpins::app
