// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <filesystem>
#include <system_error>

#include "app/profile_place.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/file_io.hpp"
#include "win/handles.hpp"

using namespace polarpins;
using app::FindProfile;
using app::ProfileKind;
using app::ProfilePlace;
using test::ScratchFolder;

namespace {

// Where the program of these tests would be. Only its folder matters.
std::filesystem::path ProgramIn(const ScratchFolder& folder) {
    return folder / L"PolarPins.exe";
}

// The place is the profile of the account. These tests only ask where that is.
void CheckIsOfTheAccount(const ProfilePlace& place) {
    CHECK(place.kind == ProfileKind::Account);
    CHECK(place.folder == win::DefaultProfileDirectory());
    CHECK(place.ManagesAutoStart());
}

void CheckIsBesideTheProgram(const ProfilePlace& place, const ScratchFolder& folder) {
    CHECK(place.kind == ProfileKind::Portable);
    CHECK(place.folder == folder / L"Data");
    CHECK(!place.ManagesAutoStart());
    CHECK(!place.passedOverData);
}

}  // namespace

TEST(ProfileIsThatOfTheAccountUnlessSomethingSaysOtherwise) {
    const ScratchFolder folder;
    const ProfilePlace place = FindProfile(L"", ProgramIn(folder));
    CheckIsOfTheAccount(place);
    CHECK(!place.passedOverData);
    // Asking does not make the folder: the copy would be a portable one from then on.
    CHECK(!std::filesystem::exists(folder / L"Data"));
}

TEST(EmptyFolderBesideTheProgramIsTheProfile) {
    const ScratchFolder folder;
    std::filesystem::create_directory(folder / L"Data");
    CheckIsBesideTheProgram(FindProfile(L"", ProgramIn(folder)), folder);
}

TEST(FolderWithAProfileBesideTheProgramIsTheProfileWhateverElseItHas) {
    const ScratchFolder folder;
    std::filesystem::create_directories(folder / L"Data" / L"images");
    test::WriteBytes(folder / L"Data" / L"photos.ini", "");
    test::WriteBytes(folder / L"Data" / L"notes of the user.txt", "mine");
    CheckIsBesideTheProgram(FindProfile(L"", ProgramIn(folder)), folder);
}

// The program makes the folders for the pictures first and the lists a little later. If the
// computer is turned off in between, its next start must not look elsewhere for the photos.
TEST(FolderOfAStartThatWasCutShortIsStillTheProfile) {
    const ScratchFolder folder;
    for (const wchar_t* name : {L"images", L"thumbs", L"languages"}) {
        std::filesystem::create_directories(folder / L"Data" / name);
    }
    test::WriteBytes(folder / L"Data" / L"options.ini.tmp", "");
    CheckIsBesideTheProgram(FindProfile(L"", ProgramIn(folder)), folder);
}

// Many programs have a folder of this name. The program would write its files among theirs, and
// remove a folder "restore" there when it starts.
TEST(FolderOfSomethingElseBesideTheProgramIsLeftAlone) {
    const ScratchFolder folder;
    std::filesystem::create_directories(folder / L"Data" / L"images");
    test::WriteBytes(folder / L"Data" / L"database.bin", "not a profile");
    const ProfilePlace place = FindProfile(L"", ProgramIn(folder));
    CheckIsOfTheAccount(place);
    CHECK(place.passedOverData);
}

TEST(FileBesideTheProgramIsNoProfile) {
    const ScratchFolder folder;
    test::WriteBytes(folder / L"Data", "a file");
    const ProfilePlace place = FindProfile(L"", ProgramIn(folder));
    CheckIsOfTheAccount(place);
    CHECK(!place.passedOverData);
}

// Another program can hold the folder for a moment, as a virus scanner does. Nobody knows then
// what is in it, and the profile waits and asks when it cannot be read. With the profile of the
// account instead, the photos would seem to be lost.
TEST(FolderBesideTheProgramThatCannotBeListedIsTheProfile) {
    const ScratchFolder folder;
    std::filesystem::create_directory(folder / L"Data");
    const win::UniqueHandle held(CreateFileW((folder / L"Data").c_str(), GENERIC_READ, 0, nullptr,
                                             OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr));
    REQUIRE(held.get() != INVALID_HANDLE_VALUE);
    std::error_code error;
    const std::filesystem::directory_iterator items(folder / L"Data", error);
    CHECK(error);  // or this test shows nothing
    CheckIsBesideTheProgram(FindProfile(L"", ProgramIn(folder)), folder);
}

TEST(ProfileThatIsNamedGoesBeforeTheOneBesideTheProgram) {
    const ScratchFolder folder;
    std::filesystem::create_directory(folder / L"Data");
    const ProfilePlace place = FindProfile(folder / L"mine", ProgramIn(folder));
    CHECK(place.kind == ProfileKind::Named);
    CHECK(place.folder == folder / L"mine");
    CHECK(!place.ManagesAutoStart());
    CHECK(!place.passedOverData);
}

// A path without a drive is counted from the current folder, and the dialogs for opening and
// saving files change that while the program runs. The profile must not move along.
TEST(ProfileNamedWithoutItsDriveStaysWhereItWasAtTheStart) {
    const ScratchFolder folder;
    const ProfilePlace place = FindProfile(L"mine", ProgramIn(folder));
    CHECK(place.folder.is_absolute());
    CHECK(place.folder == std::filesystem::current_path() / L"mine");
}

TEST(PackageHasItsProfileInTheFolderForItsData) {
    const ScratchFolder folder;
    // Not even a folder beside the program counts: nobody can write there.
    std::filesystem::create_directory(folder / L"Data");
    const ProfilePlace place = FindProfile(L"", ProgramIn(folder), folder / L"LocalState");
    CHECK(place.kind == ProfileKind::Package);
    CHECK(place.folder == folder / L"LocalState" / L"PolarPins");
    CHECK(place.ManagesAutoStart());

    const ProfilePlace named =
        FindProfile(folder / L"named", ProgramIn(folder), folder / L"LocalState");
    CHECK(named.kind == ProfileKind::Named);
    CHECK(named.folder == folder / L"named");
}

// Windows may fail to name the folder of a package. The program then took the profile of the
// account, where Windows mixes what the package writes with the profile of a copy that was
// installed in another way. It has no profile now, and does not start.
TEST(PackageThatWindowsNamesNoFolderForHasNoProfile) {
    const ScratchFolder folder;
    std::filesystem::create_directory(folder / L"Data");
    const ProfilePlace place = FindProfile(L"", ProgramIn(folder), std::filesystem::path());
    CHECK(place.kind == ProfileKind::Package);
    CHECK(place.folder.empty());
    CHECK(!place.passedOverData);

    // A folder that is named needs nothing of the package.
    const ProfilePlace named =
        FindProfile(folder / L"named", ProgramIn(folder), std::filesystem::path());
    CHECK(named.kind == ProfileKind::Named);
    CHECK(named.folder == folder / L"named");
}
