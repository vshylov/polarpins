// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "app/profile.hpp"
#include "core/ini_document.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/file_io.hpp"

using namespace polarpins;
using app::ProfileStatus;
using test::ScratchFolder;

namespace {

core::PhotoRecord Record(core::PhotoId id, int listIndex) {
    core::PhotoRecord record;
    record.id = id;
    record.pictureFile = core::PhotoIdString(id) + L".jpg";
    record.order = listIndex;
    record.listIndex = listIndex;
    record.placement.centerX = 100.0 * id;
    record.placement.centerY = 50;
    record.style.text = L"Photo " + std::to_wstring(id);
    record.monitor = {0, 0, 1920, 1080, 1.25f};
    return record;
}

// Every file and folder of the profile, and what is in the files.
std::map<std::wstring, std::string> ContentsOf(const std::filesystem::path& folder) {
    std::map<std::wstring, std::string> contents;
    for (const auto& item : std::filesystem::recursive_directory_iterator(folder)) {
        contents[item.path().lexically_relative(folder).wstring()] =
            item.is_directory() ? "a folder" : test::ReadBytes(item.path());
    }
    return contents;
}

// A profile with two photos, as it is found when the program starts. It has no
// folder for thumbnails yet, and a restoration has been cut short.
void MakeProfile(const std::filesystem::path& folder) {
    const std::vector<core::PhotoRecord> records{Record(1, 0), Record(2, 1)};
    core::AppOptions options;
    options.settings.language = L"russian";
    options.photoIdCounter = 3;
    std::filesystem::create_directories(folder / L"images");
    std::filesystem::create_directories(folder / L"restore");
    for (const core::PhotoRecord& record : records) {
        test::WriteBytes(folder / L"images" / record.pictureFile, "picture");
    }
    test::WriteBytes(folder / L"restore" / L"0", "left over");
    CHECK(win::WriteTextFileAtomic(folder / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    CHECK(
        win::WriteTextFileAtomic(folder / L"options.ini", core::WriteOptions(options).Serialize()));
}

// Everything that the program could do to a profile.
void TryToChange(app::Profile& profile) {
    profile.SavePhotos({});
    profile.SaveOptions({});
    profile.DeletePhotoFiles(Record(1, 0));
    profile.KeepFiles();
    profile.RemoveFile(profile.PicturePath(L"00002.jpg"));
    profile.ReleaseFiles();
    CHECK(profile.Flush());
}

}  // namespace

TEST(ProfileMakesItsFolders) {
    const ScratchFolder folder;
    app::Profile profile(folder / L"new" / L"profile");
    CHECK(profile.Open().status == ProfileStatus::Ready);
    CHECK(std::filesystem::is_directory(folder / L"new" / L"profile" / L"images"));
    CHECK(std::filesystem::is_directory(folder / L"new" / L"profile" / L"thumbs"));
    CHECK(profile.Open().status == ProfileStatus::Ready);  // again, with the folders in place
}

TEST(ProfileCannotLiveInsideAFile) {
    const ScratchFolder folder;
    CHECK(win::WriteTextFileAtomic(folder / L"file", L"x"));
    app::Profile profile(folder / L"file" / L"profile");
    CHECK(profile.Open().status == ProfileStatus::NoFolder);
}

TEST(ProfileNamesItsFiles) {
    const ScratchFolder folder;
    const app::Profile profile(folder.path());
    CHECK(profile.directory() == folder.path());
    CHECK(profile.PicturePath(L"00007.png") == folder / L"images" / L"00007.png");
    CHECK(profile.ThumbPath(7) == folder / L"thumbs" / L"00007.jpg");
    CHECK(profile.LanguagesFolder() == folder / L"languages");
}

TEST(EmptyProfileHasDefaults) {
    const ScratchFolder folder;
    app::Profile profile(folder.path());
    const app::ProfileContents contents = profile.Open();
    CHECK(contents.status == ProfileStatus::Ready);
    CHECK(contents.options.photoIdCounter == 1 && contents.options.settings.language.empty());
    CHECK(contents.photos.empty());
    CHECK(!std::filesystem::exists(folder / L"photos.ini.bak"));
}

TEST(ProfileIsNewWhileNothingOfItIsThere) {
    const ScratchFolder folder;
    app::Profile profile(folder / L"profile");
    CHECK(profile.Open().isNew);
    // The folders that opening it has made do not make it an old one.
    CHECK(profile.Open().isNew);
    // Nor does what else may lie there, such as a translation of the user.
    std::filesystem::create_directories(profile.LanguagesFolder());
    test::WriteBytes(profile.LanguagesFolder() / L"klingon.ini", "[Language]");
    test::WriteBytes(folder / L"profile" / L"images" / L"Summer.jpg", "not a photo's");
    CHECK(profile.Open().isNew);
}

TEST(ProfileWithEitherListIsNotNew) {
    const ScratchFolder folder;
    {
        app::Profile profile(folder / L"options");
        CHECK(profile.Open().isNew);
        profile.SaveOptions({});
        CHECK(profile.Flush());
    }
    CHECK(std::filesystem::exists(folder / L"options" / L"options.ini"));
    CHECK(!app::Profile(folder / L"options").Open().isNew);

    // The list of a profile whose last photo has been deleted.
    {
        app::Profile profile(folder / L"photos");
        CHECK(profile.Open().isNew);
        profile.SavePhotos({});
        CHECK(profile.Flush());
    }
    CHECK(std::filesystem::exists(folder / L"photos" / L"photos.ini"));
    CHECK(!std::filesystem::exists(folder / L"photos" / L"options.ini"));
    const app::ProfileContents emptied = app::Profile(folder / L"photos").Open();
    CHECK(emptied.status == ProfileStatus::Ready && emptied.photos.empty() && !emptied.isNew);
}

TEST(ProfileThatHasLostItsListsIsNotNew) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    CHECK(!app::Profile(folder.path()).Open().isNew);
    CHECK(std::filesystem::remove(folder / L"photos.ini"));
    CHECK(std::filesystem::remove(folder / L"options.ini"));
    std::filesystem::remove(folder / L"photos.ini.bak");
    // Its pictures are still there.
    const app::ProfileContents contents = app::Profile(folder.path()).Open();
    CHECK(contents.status == ProfileStatus::Ready && contents.photos.empty());
    CHECK(!contents.isNew);
}

TEST(ProfileThatCannotBeReadIsNotNew) {
    const ScratchFolder folder;
    test::WriteBytes(folder / L"photos.ini", "not a list");
    const app::ProfileContents contents = app::Profile(folder.path()).Open();
    CHECK(contents.status == ProfileStatus::Unreadable);
    CHECK(!contents.isNew);
}

TEST(ProfileKeepsOptionsAndPhotos) {
    const ScratchFolder folder;
    {
        app::Profile profile(folder.path());
        CHECK(profile.Open().status == ProfileStatus::Ready);
        core::AppOptions options;
        options.settings.language = L"russian";
        options.photoIdCounter = 12;
        options.settings.photoManager.thumbSizeIndex = 5;
        profile.SaveOptions(options);
        const std::vector<core::PhotoRecord> records{Record(3, 0), Record(11, 1)};
        profile.SavePhotos(records);
        profile.Flush();
    }
    app::Profile reopened(folder.path());
    const app::ProfileContents contents = reopened.Open();
    CHECK(contents.status == ProfileStatus::Ready);
    const core::AppOptions& options = contents.options;
    CHECK(options.settings.language == L"russian");
    CHECK(options.photoIdCounter == 12 && options.settings.photoManager.thumbSizeIndex == 5);
    const std::vector<core::PhotoRecord>& records = contents.photos;
    CHECK(records.size() == 2);
    if (records.size() == 2) {
        CHECK(records[0].id == 3 && records[1].id == 11);
        CHECK(records[1].pictureFile == L"00011.jpg");
        CHECK(records[1].style.text == L"Photo 11");
        CHECK_NEAR(records[1].placement.centerX, 1100, 1e-6);
        CHECK_NEAR(records[1].monitor.scale, 1.25, 1e-6);
    }
}

TEST(OpeningAProfileKeepsACopyOfTheList) {
    const ScratchFolder folder;
    app::Profile profile(folder.path());
    CHECK(profile.Open().status == ProfileStatus::Ready);
    const std::vector<core::PhotoRecord> records{Record(1, 0)};
    profile.SavePhotos(records);
    profile.Flush();
    CHECK(profile.Open().photos.size() == 1);
    CHECK(win::ReadTextFile(folder / L"photos.ini.bak") ==
          win::ReadTextFile(folder / L"photos.ini"));

    // A list without photos does not replace the copy.
    profile.SavePhotos({});
    profile.Flush();
    CHECK(profile.Open().photos.empty());
    CHECK(win::ReadTextFile(folder / L"photos.ini.bak")->find(L"[00001]") != std::wstring::npos);
}

TEST(ProfileThatCannotBeReadIsLeftAlone) {
    for (const wchar_t* name : {L"photos.ini", L"options.ini"}) {
        const ScratchFolder folder;
        MakeProfile(folder.path());
        const auto before = ContentsOf(folder.path());
        const auto path = folder / name;
        // Another program has the file open and does not share it.
        const HANDLE lock = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
        CHECK_FOR(lock != INVALID_HANDLE_VALUE, name);
        app::Profile profile(folder.path());
        const app::ProfileContents contents = profile.Open();
        CHECK_FOR(contents.status == ProfileStatus::Unreadable, name);
        CHECK_FOR(contents.file == path, name);
        CHECK_FOR(contents.error == ERROR_SHARING_VIOLATION, name);
        // The language of the message, if it is known.
        CHECK_FOR((contents.options.settings.language == L"russian") == (path.stem() == L"photos"),
                  name);
        CloseHandle(lock);
        // The file is free again, but it has not been read.
        TryToChange(profile);
        CHECK_FOR(ContentsOf(folder.path()) == before, name);

        // Another attempt is all that is needed.
        const app::ProfileContents again = profile.Open();
        CHECK_FOR(again.status == ProfileStatus::Ready, name);
        CHECK_FOR(again.photos.size() == 2 && again.options.photoIdCounter == 3, name);
        CHECK_FOR(!std::filesystem::exists(folder / L"restore"), name);
        TryToChange(profile);
        CHECK_FOR(std::filesystem::is_empty(folder / L"images"), name);
        CHECK_FOR(profile.Open().photos.empty(), name);
    }
}

TEST(ProfileThatBecomesUnreadableIsLeftAlone) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    app::Profile profile(folder.path());
    CHECK(profile.Open().status == ProfileStatus::Ready);
    const auto before = ContentsOf(folder.path());
    const HANDLE lock = CreateFileW((folder / L"photos.ini").c_str(), GENERIC_READ, 0, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(profile.Open().status == ProfileStatus::Unreadable);
    CloseHandle(lock);
    TryToChange(profile);
    CHECK(ContentsOf(folder.path()) == before);
}

TEST(NothingIsChangedBeforeTheProfileIsOpened) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    const auto before = ContentsOf(folder.path());
    app::Profile profile(folder.path());
    TryToChange(profile);
    CHECK(ContentsOf(folder.path()) == before);
}

TEST(DamagedListIsLeftAlone) {
    using namespace std::string_view_literals;
    for (const std::string_view damaged :
         {""sv, "\0\0\0\0\0\0\0\0"sv, "[Format]\r\n"sv, "not a profile"sv}) {
        const ScratchFolder folder;
        MakeProfile(folder.path());
        test::WriteBytes(folder / L"photos.ini", damaged);
        test::WriteBytes(folder / L"photos.ini.bak", "an earlier list");
        const auto before = ContentsOf(folder.path());
        app::Profile profile(folder.path());
        const app::ProfileContents contents = profile.Open();
        CHECK(contents.status == ProfileStatus::Unreadable);
        CHECK(contents.file == folder / L"photos.ini" && contents.error == ERROR_FILE_CORRUPT);
        TryToChange(profile);
        CHECK(ContentsOf(folder.path()) == before);
    }
}

TEST(OlderListsAndMissingFilesAreNoTrouble) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    // Neither a version nor options: the photos alone make it a profile.
    test::WriteBytes(folder / L"photos.ini", "[00007]\r\nSideLength=250\r\n");
    CHECK(std::filesystem::remove(folder / L"options.ini"));
    app::Profile profile(folder.path());
    const app::ProfileContents contents = profile.Open();
    CHECK(contents.status == ProfileStatus::Ready);
    CHECK(contents.photos.size() == 1 && contents.photos.front().id == 7);
    CHECK(contents.options.photoIdCounter == 8);
    TryToChange(profile);
    CHECK(profile.Open().photos.empty());
}

TEST(NewPhotosGetNumbersThatNoPictureHas) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    for (const wchar_t* name :
         {L"00009-2.jpg", L"00007.png.tmp", L"999999999.jpg", L"1234567890.jpg", L"Summer.jpg"}) {
        test::WriteBytes(folder / L"images" / name, "left over");
    }
    const auto before = ContentsOf(folder / L"images");
    const auto numberAfterOpening = [&folder] {
        app::Profile profile(folder.path());
        const app::ProfileContents contents = profile.Open();
        CHECK(contents.status == ProfileStatus::Ready);
        return contents.options.photoIdCounter;
    };
    const int withBothLists = numberAfterOpening();
    CHECK(withBothLists == 10);  // the options say 3
    CHECK(std::filesystem::remove(folder / L"photos.ini"));
    const int withOptions = numberAfterOpening();
    CHECK(withOptions == 10);
    CHECK(std::filesystem::remove(folder / L"options.ini"));
    const int withoutLists = numberAfterOpening();
    CHECK(withoutLists == 10);
    CHECK(ContentsOf(folder / L"images") == before);
}

TEST(NewPhotosGetNumbersThatNoPhotoHas) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    // Neither photo has a picture. One is far above the counter and all the
    // pictures, until there is a picture with the next number.
    const std::vector<core::PhotoRecord> records{Record(5000000, 0), Record(4, 1)};
    CHECK(win::WriteTextFileAtomic(folder / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    app::Profile profile(folder.path());
    CHECK(profile.Open().options.photoIdCounter == 5000001);
    test::WriteBytes(folder / L"images" / L"5000001.jpg", "left over");
    CHECK(profile.Open().options.photoIdCounter == 5000002);
}

TEST(ProfileWhosePicturesCannotBeListedIsLeftAlone) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    const auto images = folder / L"images";
    test::WriteBytes(images / L"00009.jpg", "left over");
    const auto before = ContentsOf(folder.path());
    // Another program has the folder open and does not share it. Its files
    // could still be replaced, so a new photo would need to know them.
    const HANDLE lock = CreateFileW(images.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                    FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    app::Profile profile(folder.path());
    const app::ProfileContents contents = profile.Open();
    CHECK(contents.status == ProfileStatus::Unreadable);
    CHECK(contents.file == images && contents.error == ERROR_SHARING_VIOLATION);
    CHECK(contents.options.settings.language == L"russian");  // for the message
    CloseHandle(lock);
    TryToChange(profile);
    CHECK(ContentsOf(folder.path()) == before);

    const app::ProfileContents again = profile.Open();
    CHECK(again.status == ProfileStatus::Ready && again.options.photoIdCounter == 10);
}

TEST(ProfileWithAFileInPlaceOfItsPicturesCannotBeUsed) {
    const ScratchFolder folder;
    MakeProfile(folder.path());
    std::filesystem::remove_all(folder / L"images");
    test::WriteBytes(folder / L"images", "not a folder");
    app::Profile profile(folder.path());
    CHECK(profile.Open().status == ProfileStatus::NoFolder);
    CHECK(test::ReadBytes(folder / L"images") == "not a folder");
}

TEST(NewerProfileIsLeftAlone) {
    for (const wchar_t* name : {L"photos.ini", L"options.ini"}) {
        const ScratchFolder folder;
        MakeProfile(folder.path());
        core::IniDocument ini =
            core::IniDocument::Parse(win::ReadTextFile(folder / name).value_or(L""));
        ini.Set(L"Format", L"Version", std::to_wstring(core::kProfileFormatVersion + 1));
        CHECK(win::WriteTextFileAtomic(folder / name, ini.Serialize()));
        const auto before = ContentsOf(folder.path());
        app::Profile profile(folder.path());
        const app::ProfileContents contents = profile.Open();
        CHECK_FOR(contents.status == ProfileStatus::Newer, name);
        CHECK_FOR(contents.options.settings.language == L"russian", name);
        TryToChange(profile);
        CHECK_FOR(ContentsOf(folder.path()) == before, name);

        // Waiting for the other file would not help.
        const wchar_t* other =
            std::wstring_view(name) == L"photos.ini" ? L"options.ini" : L"photos.ini";
        const HANDLE lock = CreateFileW((folder / other).c_str(), GENERIC_READ, 0, nullptr,
                                        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        CHECK_FOR(profile.Open().status == ProfileStatus::Newer, name);
        CloseHandle(lock);
    }
}

TEST(ProfileDeletesTheFilesOfAPhoto) {
    const ScratchFolder folder;
    app::Profile profile(folder.path());
    CHECK(profile.Open().status == ProfileStatus::Ready);
    const core::PhotoRecord record = Record(4, 0);
    CHECK(win::WriteTextFileAtomic(profile.PicturePath(record.pictureFile), L"picture"));
    CHECK(win::WriteTextFileAtomic(profile.ThumbPath(record.id), L"thumb"));
    CHECK(win::WriteTextFileAtomic(folder / L"images" / L"old.png", L"old"));
    profile.DeletePhotoFiles(record);
    profile.RemoveFile(folder / L"images" / L"old.png");
    profile.Flush();
    CHECK(std::filesystem::is_empty(folder / L"images"));
    CHECK(std::filesystem::is_empty(folder / L"thumbs"));
}

TEST(PicturesStayWhileTheListCannotBeSaved) {
    const ScratchFolder folder;
    app::Profile profile(folder.path());
    CHECK(profile.Open().status == ProfileStatus::Ready);
    const core::PhotoRecord first = Record(1, 0);
    const core::PhotoRecord second = Record(2, 1);
    for (const core::PhotoRecord& record : {first, second}) {
        CHECK(win::WriteTextFileAtomic(profile.PicturePath(record.pictureFile), L"picture"));
    }
    const std::vector<core::PhotoRecord> records{first, second};
    profile.SavePhotos(records);
    CHECK(profile.Flush());
    const auto list = folder / L"photos.ini";
    SetFileAttributesW(list.c_str(), FILE_ATTRIBUTE_READONLY);

    profile.SavePhotos({});
    profile.DeletePhotoFiles(first);
    profile.KeepFiles();
    profile.DeletePhotoFiles(second);
    profile.ReleaseFiles();  // removals that were put off wait for the list, too
    profile.SaveOptions({});
    CHECK(!profile.Flush());
    CHECK(profile.saveFailure() && profile.saveFailure()->path == list);
    CHECK(std::filesystem::exists(folder / L"options.ini"));
    CHECK(std::filesystem::exists(profile.PicturePath(first.pictureFile)));
    CHECK(std::filesystem::exists(profile.PicturePath(second.pictureFile)));

    SetFileAttributesW(list.c_str(), FILE_ATTRIBUTE_NORMAL);
    CHECK(profile.Flush());
    CHECK(!profile.saveFailure());
    CHECK(std::filesystem::is_empty(folder / L"images"));
}

TEST(KeptFilesAreRemovedOnceTheyAreReleased) {
    const ScratchFolder folder;
    app::Profile profile(folder.path());
    CHECK(profile.Open().status == ProfileStatus::Ready);
    const core::PhotoRecord first = Record(1, 0);
    const core::PhotoRecord second = Record(2, 1);
    for (const core::PhotoRecord& record : {first, second}) {
        CHECK(win::WriteTextFileAtomic(profile.PicturePath(record.pictureFile), L"picture"));
    }
    profile.KeepFiles();
    CHECK(profile.filesKept());
    profile.DeletePhotoFiles(first);
    profile.SavePhotos({});  // what is saved does not wait
    profile.Flush();
    CHECK(std::filesystem::exists(profile.PicturePath(first.pictureFile)));
    CHECK(std::filesystem::exists(folder / L"photos.ini"));

    profile.ReleaseFiles();
    CHECK(!profile.filesKept());
    profile.Flush();
    CHECK(!std::filesystem::exists(profile.PicturePath(first.pictureFile)));
    CHECK(std::filesystem::exists(profile.PicturePath(second.pictureFile)));
    profile.DeletePhotoFiles(second);
    profile.Flush();
    CHECK(!std::filesystem::exists(profile.PicturePath(second.pictureFile)));
}
