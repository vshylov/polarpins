// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "smoke_helpers.hpp"

using namespace polarpins;
using namespace polarpins::smoke;

TEST(ProgramSavesABackupAndRestoresIt) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 2 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    CHECK(std::filesystem::exists(archive));
    CHECK(PhotosOf(profile).size() == 2);  // a backup changes nothing

    // A profile with other options and four photos, which the backup replaces
    // while they are still loading.
    const auto other = folder / L"other";
    MakeProfile(other, 4);
    core::AppOptions changed = OptionsOf(other);
    changed.settings.naturalShuffling = true;
    changed.settings.photoManager.thumbSizeIndex = 0;
    CHECK(
        win::WriteTextFileAtomic(other / L"options.ini", core::WriteOptions(changed).Serialize()));
    CHECK(PhotosOf(other).size() == 4);
    {
        const Process running =
            program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 2 photo(s) in place of 4", running, kStartMs));
        Quit(program, running);
    }
    const std::vector<core::PhotoRecord> photos = PhotosOf(other);
    CHECK(photos.size() == 2);
    if (photos.size() == 2) {
        CHECK(photos[0].id == 5 && photos[0].pictureFile == L"00005.jpg");
        CHECK(photos[1].id == 6 && photos[1].pictureFile == L"00006.png");
        CHECK_NEAR(photos[0].placement.angle, 10, 1e-3);
        CHECK_NEAR(photos[1].placement.sideLength, 180, 1e-3);
    }
    // Nothing is left of the photos before.
    CHECK((FilesIn(other / L"images") == std::vector<std::wstring>{L"00005.jpg", L"00006.png"}));
    for (const std::wstring& thumb : FilesIn(other / L"thumbs")) {
        CHECK_FOR(thumb == L"00005.jpg" || thumb == L"00006.jpg", thumb);
    }
    CHECK(test::ReadBytes(other / L"images" / L"00005.jpg") ==
          test::ReadBytes(profile / L"images" / L"00001.jpg"));
    CHECK(!std::filesystem::exists(other / L"restore"));
    const core::AppOptions options = OptionsOf(other);
    CHECK(!options.settings.naturalShuffling && options.settings.photoManager.thumbSizeIndex == 3);
    CHECK(options.photoIdCounter == 7);

    // The restored photos load like any others.
    {
        const Process running = program.Start(ProfileArgument(other));
        CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
}

// A backup has the order of the Photo Manager, and the restored photos are shown in it.
TEST(RestoredPhotosKeepTheOrderOfThePhotoManager) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 3);
    SetListOrder(profile, {3, 1, 2});
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 3 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    const auto other = folder / L"other";
    MakeProfile(other, 1);
    {
        const Process running =
            program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 3 photo(s) in place of 1", running, kStartMs));
        Quit(program, running);
    }
    // The photos have new numbers. Each is known by its place, which no two of them share:
    // from left to right they are the first, the second and the third of the backup.
    std::vector<core::PhotoRecord> restored = PhotosOf(other);
    CHECK(restored.size() == 3);
    if (restored.size() != 3) {
        return;
    }
    std::ranges::sort(restored, {},
                      [](const core::PhotoRecord& photo) { return photo.placement.centerX; });
    CHECK((ListOrderOf(other) ==
           std::vector<core::PhotoId>{restored[2].id, restored[0].id, restored[1].id}));
}

// The restored photos come onto the desk one after another, from the bottom one of the stack to
// the top one. In the Photo Manager all of them have their places at once, so that no tile
// moves while the others come.
TEST(RestoredPhotosHaveTheirTilesAtOnce) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 8);
    // So large that the loader takes a while for all of them.
    render::ImageCodec codec;
    const auto large = folder / L"large.png";
    CHECK(codec.SavePng(large, test::SplitPicture(4000, 3000, test::kBlue, test::kRed)));
    for (const core::PhotoRecord& photo : PhotosOf(profile)) {
        std::filesystem::copy_file(large, profile / L"images" / photo.pictureFile,
                                   std::filesystem::copy_options::overwrite_existing);
    }
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 8 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    const auto other = folder / L"other";
    MakeProfile(other, 1);
    const Process running =
        program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    std::vector<LRESULT> counts;  // each number of tiles that the list has had
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        const HWND list = FindWindowExW(manager, nullptr, WC_LISTVIEWW, nullptr);
        CHECK(list != nullptr);
        const ULONGLONG deadline = GetTickCount64() + kStartMs;
        while (!HasLoadedPhotos(manager, 8) && GetTickCount64() < deadline) {
            const LRESULT count = SendMessageW(list, LVM_GETITEMCOUNT, 0, 0);
            if (counts.empty() || counts.back() != count) {
                counts.push_back(count);
            }
        }
        CHECK(HasLoadedPhotos(manager, 8));
    });
    Quit(program, running);
    // The one of before, if the window was quick enough, and then all that were restored.
    CHECK(!counts.empty() && counts.back() == 8);
    CHECK(counts.size() <= 2 && (counts.size() < 2 || counts.front() == 1));
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
}

// The only photo of a backup has a picture that cannot be read. Its tile comes with the restored
// list and has to go again, although no other photo brings news to the Photo Manager.
TEST(RestoredPhotoWhosePictureCannotBeReadLosesItsTile) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 1);
    // So large that the window is open before the backup has been unpacked.
    test::WriteBytes(profile / L"images" / L"00001.jpg", std::string(64 << 20, 'x'));
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 1 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    const auto other = folder / L"other";
    MakeProfile(other, 2);
    const Process running =
        program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        CHECK(program.WaitForLog(L"cannot load the picture", running, kStartMs));
        CHECK(WaitUntil([&] { return HasLoadedPhotos(manager, 0); }, kStartMs));
    });
    Quit(program, running);
    CHECK(PhotosOf(other).size() == 1);
}

TEST(ProgramKeepsItsProfileIfABackupCannotBeRestored) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 2);
    test::WriteBytes(folder / L"broken.zip", "PK, but not an archive");
    {
        const Process running = program.Start(ProfileArgument(profile) +
                                              PathArgument(L"--restore", folder / L"broken.zip"));
        CHECK(program.WaitForLog(L"Cannot read the backup", running, kStartMs));
        Quit(program, running);
    }
    CHECK(PhotosOf(profile).size() == 2);
    CHECK((FilesIn(profile / L"images") == std::vector<std::wstring>{L"00001.jpg", L"00002.png"}));
    CHECK(OptionsOf(profile).photoIdCounter == 3);
}

TEST(OldPicturesStayIfTheRestoredListCannotBeSaved) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 2 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    const auto other = folder / L"other";
    MakeProfile(other, 4);
    const std::string list = test::ReadBytes(other / L"photos.ini");
    const auto pictures = ContentsOf(other / L"images");
    CHECK(pictures.size() == 4);
    SetReplaceable(other / L"photos.ini", false);
    {
        const Process running =
            program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 2 photo(s) in place of 4", running, kStartMs));
        Sleep(1000);  // for the removals, if there are any
        CHECK(test::ReadBytes(other / L"photos.ini") == list);
        const auto left = ContentsOf(other / L"images");
        for (const auto& [name, bytes] : pictures) {
            CHECK_FOR(left.contains(name) && left.at(name) == bytes, name);
        }
        // The program saves the list as soon as it can, and only then removes
        // them. Nothing has been done to the photos meanwhile.
        SetReplaceable(other / L"photos.ini", true);
        CHECK(WaitUntil([&] { return FilesIn(other / L"images").size() == 2; }, kStartMs));
        CHECK(PhotosOf(other).size() == 2);
        Quit(program, running);
    }
    CHECK((FilesIn(other / L"images") == std::vector<std::wstring>{L"00005.jpg", L"00006.png"}));
}

TEST(RestoredPhotosDoNotReplacePicturesThatNoListNames) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 2 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    const auto other = folder / L"other";
    LeavePictures(other, {L"00001.jpg", L"00002.png"});
    {
        const Process running =
            program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 2 photo(s) in place of 0", running, kStartMs));
        Quit(program, running);
    }
    CHECK(HasLeftPicture(other, L"00001.jpg"));
    CHECK(HasLeftPicture(other, L"00002.png"));
    CHECK((FilesIn(other / L"images") ==
           std::vector<std::wstring>{L"00001.jpg", L"00002.png", L"00003.jpg", L"00004.png"}));
    CHECK(PhotosOf(other).size() == 2);
}

// A list of photos that someone else has made can name a picture by a path, and so a file
// anywhere. The program once took such a file for the picture of the photo, and removed it with
// the photo: here, when a backup took the place of the photos.
TEST(ProgramRemovesNoFileThatItsListNamesOutsideTheProfile) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 2 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }

    // Two pictures that are not in the profile. Its list names one by the way out of the folder
    // of the pictures, and the other by its whole path.
    const auto other = folder / L"other";
    MakeProfile(other, 2);
    const auto beside = folder / L"beside.jpg";
    const auto elsewhere = folder / L"elsewhere" / L"picture.png";
    std::filesystem::create_directories(elsewhere.parent_path());
    std::filesystem::copy_file(other / L"images" / L"00001.jpg", beside);
    std::filesystem::copy_file(other / L"images" / L"00002.png", elsewhere);
    const std::string besideBytes = test::ReadBytes(beside);
    const std::string elsewhereBytes = test::ReadBytes(elsewhere);
    CHECK(!besideBytes.empty() && !elsewhereBytes.empty());
    std::vector<core::PhotoRecord> records = PhotosOf(other);
    REQUIRE(records.size() == 2);
    records[0].pictureFile = L"..\\..\\beside.jpg";
    records[1].pictureFile = elsewhere.wstring();
    CHECK(win::WriteTextFileAtomic(other / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    {
        const Process running =
            program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 2 photo(s) in place of 2", running, kStartMs));
        Quit(program, running);
    }
    CHECK(std::filesystem::exists(beside) && test::ReadBytes(beside) == besideBytes);
    CHECK(std::filesystem::exists(elsewhere) && test::ReadBytes(elsewhere) == elsewhereBytes);
    CHECK(PhotosOf(other).size() == 2);
}

// To every Windows, NUL in any folder is the device that holds nothing, and a Windows 10 knows
// more such names, those of the ports and of the console among them. A list that someone else
// has made can name one as the picture of a photo. The program once took the device for the
// picture: its backup counted the photo as saved, with a picture of no bytes.
TEST(ProgramTakesNoDeviceForThePictureOfAPhoto) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    REQUIRE(records.size() == 2);
    records[0].pictureFile = L"NUL";
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK_FOR(program.WaitForLog(L"Backup has 1 photo(s), 1 left out", running, kStartMs),
                  program.Log());
        Quit(program, running);
    }
    // The photo is still in the list, as one without a picture.
    CHECK(PhotosOf(profile).size() == 2);
    CHECK((FilesIn(profile / L"images") == std::vector<std::wstring>{L"00001.jpg", L"00002.png"}));
}

// A backup that someone else has made can name any file as the picture of a photo, and the
// program puts the restored pictures among its own. It once kept the extension that the backup
// had for a picture, so that a file of the backup came to be there as 00001.exe. Now a restored
// picture keeps only an extension of a picture that the program knows. A picture under another
// one is still a photo: the program reads a picture by what is in its file.
TEST(ProgramRestoresNoPictureUnderAnExtensionThatIsNotOfAPicture) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    REQUIRE(records.size() == 2);
    const auto images = profile / L"images";
    std::filesystem::rename(images / records[0].pictureFile, images / L"00001.exe");
    std::filesystem::rename(images / records[1].pictureFile, images / L"00002.JXL");
    records[0].pictureFile = L"00001.exe";
    records[1].pictureFile = L"00002.JXL";
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 2 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }

    const auto other = folder / L"other";
    {
        const Process running =
            program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 2 photo(s) in place of 0", running, kStartMs));
        // The program makes a thumbnail of a picture that it has read.
        CHECK(WaitForFile(other / L"thumbs" / L"00001.jpg", running, kStartMs));
        CHECK(WaitForFile(other / L"thumbs" / L"00002.jpg", running, kStartMs));
        Quit(program, running);
    }
    CHECK((FilesIn(other / L"images") == std::vector<std::wstring>{L"00001", L"00002"}));
    const std::vector<core::PhotoRecord> photos = PhotosOf(other);
    REQUIRE(photos.size() == 2);
    CHECK(photos[0].pictureFile == L"00001" && photos[1].pictureFile == L"00002");
    CHECK(test::ReadBytes(other / L"images" / L"00001") == test::ReadBytes(images / L"00001.exe"));
    const SIZE first = ThumbnailSize(other, L"00001.jpg");
    const SIZE second = ThumbnailSize(other, L"00002.jpg");
    CHECK(first.cx == 300 && first.cy == 200);
    CHECK(second.cx == 120 && second.cy == 160);
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
}

TEST(RestoredPhotosDoNotKeepThumbnailsThatWereLeft) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 2 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    const auto other = folder / L"other";
    LeaveThumbnails(other, {L"00001.jpg", L"00002.jpg"});
    {
        const Process running =
            program.Start(ProfileArgument(other) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 2 photo(s) in place of 0", running, kStartMs));
        CHECK(WaitUntil(
            [&] { return IsMadeAgain(other, L"00001.jpg") && IsMadeAgain(other, L"00002.jpg"); },
            kStartMs));
        Quit(program, running);
    }
    CHECK((FilesIn(other / L"images") == std::vector<std::wstring>{L"00001.jpg", L"00002.png"}));
    const SIZE first = ThumbnailSize(other, L"00001.jpg");
    const SIZE second = ThumbnailSize(other, L"00002.jpg");
    CHECK(first.cx == 300 && first.cy == 200);
    CHECK(second.cx == 120 && second.cy == 160);
}

// A start that restores a backup is not a first look at the program: the photos of the
// backup are what the profile is to have.
TEST(BackupRestoredIntoANewProfileBringsNoOtherPhotos) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto archive = folder / L"backup.zip";
    MakeProfile(profile, 2);
    {
        const Process running =
            program.Start(ProfileArgument(profile) + PathArgument(L"--backup", archive));
        CHECK(program.WaitForLog(L"Backup has 2 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }

    const auto fresh = folder / L"fresh";
    {
        const Process running =
            program.Start(WelcomingProfileArgument(fresh) + PathArgument(L"--restore", archive));
        CHECK(program.WaitForLog(L"Restored 2 photo(s) in place of 0", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(L"New profile") == std::wstring::npos);
    CHECK(PhotosOf(fresh).size() == 2);
    CHECK((FilesIn(fresh / L"images") == std::vector<std::wstring>{L"00001.jpg", L"00002.png"}));
    CHECK(OptionsOf(fresh).photoIdCounter == 3);

    // Nor is a start that only saves a backup of a profile that is not there yet.
    const auto other = folder / L"other";
    {
        const Process running = program.Start(WelcomingProfileArgument(other) +
                                              PathArgument(L"--backup", folder / L"none.zip"));
        CHECK(program.WaitForLog(L"Backup has 0 photo(s), 0 left out", running, kStartMs));
        Quit(program, running);
    }
    CHECK(program.Log().find(L"New profile") == std::wstring::npos);
    CHECK(PhotosOf(other).empty());
}
