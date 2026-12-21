// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cstddef>
#include <cwctype>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/pixel_buffer.hpp"
#include "core/profile_backup.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

std::optional<std::wstring> FolderOf(std::vector<std::wstring> names) {
    return FindBackupFolder(names);
}

PhotoRecord Saved(std::wstring pictureFile, int listIndex) {
    PhotoRecord record;
    record.id = 100 + listIndex;
    record.pictureFile = std::move(pictureFile);
    record.listIndex = listIndex;
    record.placement.sideLength = 200.0f + static_cast<float>(listIndex);
    return record;
}

}  // namespace

TEST(BackupIsNamedAfterItsDay) {
    CHECK(BackupFileName(2026, 11, 30) == L"Polar Pins 2026-11-30.zip");
    CHECK(BackupFileName(2027, 1, 5) == L"Polar Pins 2027-01-05.zip");
}

TEST(BackupFilesAreLookedUpInOneSpelling) {
    CHECK(BackupLookupName(L"Images\\00001.JPG") == L"images/00001.jpg");
    CHECK(BackupLookupName(L"languages/Русский AZ.ini") == L"languages/Русский az.ini");
}

TEST(BackupIsFoundAtTheTopOrInAFolder) {
    CHECK(FolderOf({L"images/00001.jpg", L"photos.ini", L"options.ini"}) == L"");
    CHECK(FolderOf({L"copy/", L"copy/options.ini", L"copy/photos.ini"}) == L"copy/");
    // The one highest up is the profile, in whatever order they come.
    CHECK(FolderOf({L"a/b/photos.ini", L"a/photos.ini"}) == L"a/");
    CHECK(FolderOf({L"photos.ini", L"old/photos.ini"}) == L"");
}

TEST(BackupNeedsAPhotosFile) {
    CHECK(!FolderOf({}));
    CHECK(!FolderOf({L"options.ini", L"images/00001.jpg"}));
    CHECK(!FolderOf({L"my photos.ini", L"photos.ini.bak", L"photos.ini/"}));
}

TEST(PlainFileNamesHaveNoPaths) {
    CHECK(IsPlainFileName(L"00001.jpg"));
    CHECK(IsPlainFileName(L"Русский язык.ini"));
    CHECK(IsPlainFileName(L"..jpg"));
    for (const wchar_t* name :
         {L"", L".", L"..", L"..\\00001.jpg", L"a/b.jpg", L"C:b.jpg", L"a.jpg:stream", L"a*.jpg",
          L"a?.jpg", L"a\tb.jpg", L"\"a\"", L"<a>", L"a|b"}) {
        CHECK_FOR(!IsPlainFileName(name), name);
    }
}

// Windows keeps some names for devices, in every folder and with any extension: to a Windows 10,
// "COM1.jpg" among the pictures is the serial port and no file. A name from a list or a backup
// that someone else has made is joined to a folder and opened, so such a name is none of a file.
TEST(NamesOfDevicesAreNoFileNames) {
    for (const wchar_t* name :
         {L"NUL", L"nul", L"Nul.jpg", L"NUL.tar.gz", L"CON", L"con.ini", L"PRN", L"prn.bmp", L"AUX",
          L"aux.jpg", L"COM1", L"com9.ini", L"COM0", L"LPT1.txt", L"lpt9", L"LPT0.ini", L"CONIN$",
          L"conout$.ini",
          // The digits 1 to 3 that are written above the line count as digits of a port.
          L"COM\x00B9.ini", L"com\x00B2", L"LPT\x00B3",
          // Spaces before the first point change nothing, nor does anything after it.
          L"NUL .jpg", L"com1  .jpg", L"NUL.", L"con. .x", L"aux.a.b"}) {
        CHECK_FOR(!IsPlainFileName(name), name);
    }
    // A name that only begins or ends like that of a device is one of a file.
    for (const wchar_t* name :
         {L"NULL.jpg", L"COM.ini", L"COM10.ini", L"COM1x.ini", L"LPT.ini", L"LPT12", L"CONSOLE.ini",
          L"CONIN.ini", L"aux2.jpg", L" NUL.jpg", L"my nul.jpg", L"00001.nul", L"a.con",
          L"nul-2.jpg", L"com1-2.jpg", L"COM\x2074.ini", L"$", L"CO"}) {
        CHECK_FOR(IsPlainFileName(name), name);
    }
}

TEST(BackupGivesPhotosAndOptions) {
    AppOptions options;
    options.settings.language = L"russian";
    options.settings.photoManager.thumbSizeIndex = 5;
    std::vector<PhotoRecord> records(2);
    records[0].id = 3;
    records[0].pictureFile = L"00003.png";
    records[0].order = 1;
    records[1].id = 8;
    records[1].pictureFile = L"00008.jpg";
    records[1].order = 0;
    const std::wstring photosIni = WritePhotoRecords(records).Serialize();

    const auto profile = ReadBackupProfile(photosIni, WriteOptions(options).Serialize());
    CHECK(profile && profile->options && profile->records.size() == 2);
    if (profile && profile->options && profile->records.size() == 2) {
        CHECK(profile->options->settings.language == L"russian");
        CHECK(profile->options->settings.photoManager.thumbSizeIndex == 5);
        // From the bottom photo to the top one, and still in their own order in the list.
        CHECK(profile->records[0].id == 8 && profile->records[0].listIndex == 1);
        CHECK(profile->records[1].pictureFile == L"00003.png");
    }
    const auto withoutOptions = ReadBackupProfile(photosIni, std::nullopt);
    CHECK(withoutOptions && !withoutOptions->options);
}

TEST(BackupMayHaveNoPhotos) {
    const auto profile = ReadBackupProfile(WritePhotoRecords({}).Serialize(), std::nullopt);
    CHECK(profile && profile->records.empty());
}

TEST(BackupIsOfThisProgramAndNotNewer) {
    // A file without the version is not one of this program.
    CHECK(!ReadBackupProfile(L"[00001]\nSideLength=200\n", std::nullopt));
    CHECK(!ReadBackupProfile(L"", std::nullopt));
    CHECK(!ReadBackupProfile(L"[Format]\n[00001]\nSideLength=200\n", std::nullopt));
    CHECK(ReadBackupProfile(L"[Format]\nVersion=2\n", std::nullopt));
    CHECK(!ReadBackupProfile(L"[Format]\nVersion=3\n", std::nullopt));
}

TEST(PhotoIdThatDoesNotFitIsNoPhoto) {
    const auto profile = ReadBackupProfile(
        L"[Format]\nVersion=2\n[99999999999]\nSideLength=200\n[999999999]\nSideLength=200\n",
        std::nullopt);
    CHECK(profile && profile->records.size() == 1);
    CHECK(profile && !profile->records.empty() && profile->records.front().id == 999999999);
}

TEST(RestoredPhotosGetNewIdsAndNames) {
    PhotoId counter = 40;
    const RestorePlan plan =
        PlanRestore({Saved(L"00106.BMP", 1), Saved(L"Photo.Jpeg", 0), Saved(L"noext", 2)}, counter);
    CHECK(counter == 43);
    CHECK(plan.records.size() == 3);
    CHECK(plan.records[0].id == 40);
    CHECK(plan.records[0].pictureFile == L"00040.bmp");
    CHECK(plan.records[1].pictureFile == L"00041.jpeg");
    CHECK(plan.records[2].pictureFile == L"00042");
    CHECK_NEAR(plan.records[2].placement.sideLength, 202, 1e-6);
}

// A backup can name any file as the picture of a photo, and the restored file is put among the
// pictures under the number of its photo. With the extension that the backup has for it, it could
// be 00040.exe there. So it keeps only an extension of a picture that the program knows. A picture
// that was added from "All files" under another one loses it and is shown as before: the decoder
// goes by what is in a file and not by its name.
TEST(RestoredPictureKeepsOnlyTheExtensionOfAPicture) {
    const std::vector<std::wstring> others{L"x.exe", L"SETUP.EXE", L"00002.avif", L"a.jpg.lnk",
                                           L"b.png ", L"c.jpg.", L"d.cmd", L".exe", L"e.jp",
                                           L"f.jpg2", L"g. jpg", L"h.jpg;.exe", L"photo.JXL",
                                           L"i.png.", L"j.", L"k.ini",
                                           // The stream of a file is no part of its extension.
                                           L"l.exe:m.png"};
    std::vector<PhotoRecord> records;
    for (size_t i = 0; i < others.size(); ++i) {
        records.push_back(Saved(others[i], static_cast<int>(i)));
    }
    PhotoId counter = 40;
    const RestorePlan plan = PlanRestore(std::move(records), counter);
    REQUIRE(plan.records.size() == others.size());
    for (size_t i = 0; i < others.size(); ++i) {
        CHECK_FOR(plan.records[i].pictureFile == PhotoIdString(40 + static_cast<PhotoId>(i)),
                  others[i] + L" gives " + plan.records[i].pictureFile);
    }

    PhotoId next = 7;
    const RestorePlan withStream = PlanRestore({Saved(L"n.jpg:o.exe", 0)}, next);
    CHECK(withStream.records.front().pictureFile == L"00007.jpg");

    // Every extension that the window for adding pictures offers is kept, in small letters.
    for (const PictureFormat& format : PictureFormats()) {
        std::wstring_view rest = format.patterns;
        while (!rest.empty()) {
            const size_t end = std::min(rest.find(L';'), rest.size());
            const std::wstring extension(rest.substr(1, end - 1));  // without the star
            std::wstring name = L"Photo" + extension;
            for (wchar_t& c : name) {
                c = static_cast<wchar_t>(towupper(c));
            }
            next = 7;
            const RestorePlan one = PlanRestore({Saved(name, 0)}, next);
            REQUIRE(one.records.size() == 1);
            CHECK_FOR(one.records.front().pictureFile == L"00007" + extension, name);
            rest.remove_prefix(std::min(end + 1, rest.size()));
        }
    }
}

TEST(RestoredPhotosKeepTheirListOrder) {
    PhotoId counter = 1;
    const RestorePlan plan =
        PlanRestore({Saved(L"a.jpg", 2), Saved(L"b.jpg", 0), Saved(L"c.jpg", 1)}, counter);
    CHECK((plan.listOrder == std::vector<PhotoId>{2, 3, 1}));
}

TEST(RestoringNothingKeepsTheCounter) {
    PhotoId counter = 7;
    const RestorePlan plan = PlanRestore({}, counter);
    CHECK(counter == 7);
    CHECK(plan.records.empty() && plan.listOrder.empty());
}
