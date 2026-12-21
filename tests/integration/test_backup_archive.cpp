// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "app/backup_archive.hpp"
#include "app/profile.hpp"
#include "core/crc32.hpp"
#include "core/profile_backup.hpp"
#include "core/zip_format.hpp"
#include "refused_memory.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/file_io.hpp"
#include "win/random_access_file.hpp"

using namespace polarpins;
using app::BackupError;
using test::ReadBytes;
using test::ScratchFolder;
using test::WriteBytes;

namespace {

core::PhotoRecord Record(core::PhotoId id, const std::wstring& extension, int order) {
    core::PhotoRecord record;
    record.id = id;
    record.pictureFile = core::PhotoIdString(id) + extension;
    record.order = order;
    record.style.text = L"Снимок " + std::to_wstring(id);
    record.monitor = {0, 0, 1920, 1080, 1.0f};
    return record;
}

// Any bytes do for a picture here. These are not the same twice.
std::string PictureBytes(core::PhotoId id, size_t size) {
    std::string bytes(size, '\0');
    std::uint32_t value = static_cast<std::uint32_t>(id);
    for (char& byte : bytes) {
        value = value * 1103515245 + 12345;
        byte = static_cast<char>(value >> 16);
    }
    return bytes;
}

// Keeps what the work reports, and cancels it after so many questions.
struct Monitor {
    std::vector<std::pair<int, int>> reports;
    int cancelAfter = -1;  // never
    int asked = 0;

    app::BackupMonitor Get() {
        return {[this](int done, int total) { reports.emplace_back(done, total); },
                [this] { return cancelAfter >= 0 && asked++ >= cancelAfter; }};
    }
};

// A profile with three photos, where the list has another order than the desktop.
class Bench {
public:
    Bench() : profile_(folder_ / L"profile") {
        CHECK(profile_.Open().status == app::ProfileStatus::Ready);
        snapshot_.options.settings.language = L"мой язык";
        snapshot_.options.settings.photoManager.thumbSizeIndex = 5;
        snapshot_.options.photoIdCounter = 10;
        snapshot_.records = {Record(7, L".jpg", 0), Record(2, L".bmp", 2), Record(5, L".png", 1)};
        for (const core::PhotoRecord& record : snapshot_.records) {
            // One is larger than what is read and written in one go.
            WriteBytes(profile_.PicturePath(record.pictureFile),
                       PictureBytes(record.id, record.id == 2 ? 2500000 : 5000));
            WriteBytes(profile_.ThumbPath(record.id), "thumbnail");
        }
        std::filesystem::create_directories(profile_.LanguagesFolder());
        CHECK(win::WriteTextFileAtomic(profile_.LanguagesFolder() / L"мой язык.ini",
                                       L"[Main]\nName=Мой\n[Strings]\n"));
        WriteBytes(profile_.LanguagesFolder() / L"notes.txt", "not a language");
    }

    const ScratchFolder& folder() const { return folder_; }
    const app::Profile& profile() const { return profile_; }
    app::ProfileSnapshot& snapshot() { return snapshot_; }
    std::filesystem::path Archive() const { return folder_ / L"Копия.zip"; }

    app::SavedBackup Save() { return Save(monitor); }
    app::SavedBackup Save(Monitor& with) {
        return app::SaveBackup(profile_, snapshot_, Archive(), with.Get());
    }
    app::UnpackedBackup Unpack() { return Unpack(monitor); }
    app::UnpackedBackup Unpack(Monitor& with) {
        return app::UnpackBackup(profile_, Archive(), with.Get());
    }
    bool RestoreFolderExists() const { return std::filesystem::exists(profile_.RestoreFolder()); }

    Monitor monitor;

private:
    ScratchFolder folder_;
    app::Profile profile_;
    app::ProfileSnapshot snapshot_;
};

struct File {
    std::string name;
    std::string data;
    bool deflated = false;
};

std::span<const std::uint8_t> BytesOf(const std::string& text) {
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

// Deflate can also hold data as it is, in blocks of up to 65535 bytes.
std::string Deflate(const std::string& data) {
    std::string packed;
    size_t at = 0;
    do {
        const size_t size = std::min<size_t>(data.size() - at, 65535);
        packed += at + size == data.size() ? '\1' : '\0';
        for (const size_t value : {size, ~size}) {
            packed += static_cast<char>(value & 0xFF);
            packed += static_cast<char>(value >> 8 & 0xFF);
        }
        packed += data.substr(at, size);
        at += size;
    } while (at < data.size());
    return packed;
}

// An archive as other programs make it.
void MakeArchive(const std::filesystem::path& path, const std::vector<File>& files) {
    win::RandomAccessFile file;
    CHECK(file.Create(path));
    core::ZipWriter zip(file);
    std::vector<core::ZipEntry> entries;
    for (const File& source : files) {
        const std::string packed = source.deflated ? Deflate(source.data) : source.data;
        core::ZipEntry entry;
        entry.name = source.name;
        entry.method = source.deflated ? 8 : 0;
        entry.crc = core::Crc32(BytesOf(source.data));
        entry.packedSize = packed.size();
        entry.size = source.data.size();
        entry.offset = zip.size();
        entries.push_back(entry);
        CHECK(zip.BeginEntry(source.name, {}) && zip.Append(BytesOf(packed)) && zip.EndEntry());
    }
    const std::uint64_t end = zip.size();
    CHECK(file.Write(end, core::ZipDirectory(entries, end)));
}

std::string PhotosIni(const std::vector<core::PhotoRecord>& records) {
    return win::EncodeText(core::WritePhotoRecords(records).Serialize());
}

void ChangeByte(const std::filesystem::path& path, std::string_view after) {
    std::string bytes = ReadBytes(path);
    const size_t at = bytes.find(after);
    CHECK(at != std::string::npos);
    if (at != std::string::npos) {
        bytes[at + after.size()] ^= 1;
        WriteBytes(path, bytes);
    }
}

}  // namespace

TEST(BackupHoldsTheWholeProfileWithoutThumbnails) {
    Bench bench;
    const app::SavedBackup saved = bench.Save();
    CHECK(saved.error == BackupError::None && saved.photos == 3 && saved.leftOut == 0);
    CHECK(!bench.monitor.reports.empty() && bench.monitor.reports.back() == std::pair(3, 3));
    CHECK(!std::filesystem::exists(bench.folder() / L"Копия.zip.tmp"));

    win::RandomAccessFile file;
    CHECK(file.Open(bench.Archive()));
    const auto entries = core::ReadZipDirectory(file);
    CHECK(entries.has_value());
    std::vector<std::string> names;
    for (const core::ZipEntry& entry : entries.value_or(std::vector<core::ZipEntry>{})) {
        names.push_back(entry.name);
    }
    std::ranges::sort(names);
    const std::string language =
        "languages/\xD0\xBC\xD0\xBE\xD0\xB9 \xD1\x8F\xD0\xB7\xD1\x8B\xD0\xBA.ini";
    CHECK((names == std::vector<std::string>{"images/00002.bmp", "images/00005.png",
                                             "images/00007.jpg", language, "options.ini",
                                             "photos.ini"}));
}

TEST(BackupComesBackAsItWas) {
    Bench bench;
    CHECK(bench.Save().error == BackupError::None);
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.lost == 0);
    CHECK(backup.options && backup.options->settings.language == L"мой язык" &&
          backup.options->settings.photoManager.thumbSizeIndex == 5);
    CHECK(backup.records.size() == 3 && backup.pictures.size() == 3);
    if (backup.records.size() != 3 || backup.pictures.size() != 3) {
        return;
    }
    // From the bottom photo to the top one, with their places in the list.
    CHECK(backup.records[0].id == 7 && backup.records[0].listIndex == 0);
    CHECK(backup.records[1].id == 5 && backup.records[1].listIndex == 2);
    CHECK(backup.records[2].id == 2 && backup.records[2].listIndex == 1);
    CHECK(backup.records[2].style.text == L"Снимок 2");
    for (size_t i = 0; i < 3; ++i) {
        CHECK(ReadBytes(backup.pictures[i]) ==
              ReadBytes(bench.profile().PicturePath(backup.records[i].pictureFile)));
    }
    CHECK(backup.languages.size() == 1);

    // The pictures get the names of their new ids.
    const std::vector<std::filesystem::path> places{bench.profile().PicturePath(L"00010.jpg"),
                                                    bench.profile().PicturePath(L"00011.png"),
                                                    bench.profile().PicturePath(L"00012.bmp")};
    std::filesystem::remove_all(bench.profile().LanguagesFolder());
    CHECK(app::InstallBackup(bench.profile(), backup, places));
    CHECK(ReadBytes(places[0]) == PictureBytes(7, 5000));
    CHECK(ReadBytes(places[1]) == PictureBytes(5, 5000));
    CHECK(ReadBytes(places[2]) == PictureBytes(2, 2500000));
    const auto language = win::ReadTextFile(bench.profile().LanguagesFolder() / L"мой язык.ini");
    CHECK(language && language->find(L"Name=Мой") != std::wstring::npos);
    CHECK(!bench.RestoreFolderExists());
    // The current pictures are still there.
    CHECK(ReadBytes(bench.profile().PicturePath(L"00007.jpg")) == PictureBytes(7, 5000));
}

TEST(BackupWithoutPhotosKeepsTheOptions) {
    Bench bench;
    bench.snapshot().records.clear();
    const app::SavedBackup saved = bench.Save();
    CHECK(saved.error == BackupError::None && saved.photos == 0);
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.records.empty());
    CHECK(backup.options && backup.options->settings.photoManager.thumbSizeIndex == 5);
    CHECK(app::InstallBackup(bench.profile(), backup, {}));
}

TEST(BackupLeavesOutPhotosWithoutPictures) {
    Bench bench;
    std::filesystem::remove(bench.profile().PicturePath(L"00002.bmp"));
    // A picture that another program writes cannot be read.
    const HANDLE busy =
        CreateFileW(bench.profile().PicturePath(L"00005.png").c_str(), GENERIC_WRITE, 0, nullptr,
                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(busy != INVALID_HANDLE_VALUE);
    const app::SavedBackup saved = bench.Save();
    CloseHandle(busy);
    CHECK(saved.error == BackupError::None && saved.photos == 1 && saved.leftOut == 2);

    // So it has no photos that could not be restored.
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.lost == 0);
    CHECK(backup.records.size() == 1 && backup.records.front().id == 7);
}

TEST(CanceledBackupKeepsTheOldFile) {
    Bench bench;
    WriteBytes(bench.Archive(), "the old backup");
    for (int cancelAfter = 0; cancelAfter < 7; ++cancelAfter) {
        Monitor monitor;
        monitor.cancelAfter = cancelAfter;
        CHECK(bench.Save(monitor).error == BackupError::Canceled);
        CHECK(ReadBytes(bench.Archive()) == "the old backup");
        CHECK(!std::filesystem::exists(bench.folder() / L"Копия.zip.tmp"));
    }
    CHECK(bench.Save().error == BackupError::None);
    CHECK(ReadBytes(bench.Archive()).starts_with("PK"));
}

// Whatever is thrown while a backup is written or read, here the refusal of each larger piece of
// memory in turn, is an error like the others, and the files are cleared away as after any of
// them. It ended the program, from the thread of the backup.
TEST(BackupThatIsRefusedMemoryFailsAndLeavesNothing) {
    constexpr std::size_t kMuchMemory = 200 * 1024;
    Bench bench;
    WriteBytes(bench.Archive(), "the old backup");
    std::size_t refusedWriting = 0;
    for (std::size_t which = 0;; ++which) {
        REQUIRE(which < 50);
        const test::RefusedMemory memory(kMuchMemory, which);
        const BackupError error = bench.Save().error;
        if (memory.refused() == 0) {
            CHECK(error == BackupError::None);
            break;
        }
        ++refusedWriting;
        CHECK(error == BackupError::CannotWrite);
        CHECK(ReadBytes(bench.Archive()) == "the old backup");
        CHECK(!std::filesystem::exists(bench.folder() / L"Копия.zip.tmp"));
    }
    CHECK(refusedWriting > 0);

    std::size_t refusedReading = 0;
    for (std::size_t which = 0;; ++which) {
        REQUIRE(which < 50);
        const test::RefusedMemory memory(kMuchMemory, which);
        const app::UnpackedBackup backup = bench.Unpack();
        if (memory.refused() == 0) {
            CHECK(backup.error == BackupError::None && backup.records.size() == 3);
            break;
        }
        ++refusedReading;
        CHECK(backup.error == BackupError::Unreadable);
        CHECK(backup.records.empty() && backup.pictures.empty());
        CHECK(!bench.RestoreFolderExists());
    }
    CHECK(refusedReading > 0);
}

TEST(BackupThatCannotBeWrittenSaysSo) {
    Bench bench;
    Monitor monitor;
    const auto nowhere = bench.folder() / L"missing" / L"backup.zip";
    CHECK(app::SaveBackup(bench.profile(), bench.snapshot(), nowhere, monitor.Get()).error ==
          BackupError::CannotWrite);

    // A backup that another program has open stays, and nothing is left beside it.
    WriteBytes(bench.Archive(), "in use");
    const HANDLE busy = CreateFileW(bench.Archive().c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(busy != INVALID_HANDLE_VALUE);
    CHECK(bench.Save().error == BackupError::CannotWrite);
    CloseHandle(busy);
    CHECK(ReadBytes(bench.Archive()) == "in use");
    CHECK(!std::filesystem::exists(bench.folder() / L"Копия.zip.tmp"));
}

TEST(OtherFilesAreNoBackups) {
    Bench bench;
    CHECK(bench.Unpack().error == BackupError::Unreadable);  // there is no file
    WriteBytes(bench.Archive(), "This is not an archive, only a text with its name.");
    CHECK(bench.Unpack().error == BackupError::NotABackup);
    MakeArchive(bench.Archive(), {{"readme.txt", "hello"}});
    CHECK(bench.Unpack().error == BackupError::NotABackup);
    // Photos without a version, and a profile of a newer version.
    MakeArchive(bench.Archive(), {{"photos.ini", "[00001]\r\nPicture=00001.jpg\r\n"},
                                  {"images/00001.jpg", "picture"}});
    CHECK(bench.Unpack().error == BackupError::NotABackup);
    MakeArchive(bench.Archive(), {{"photos.ini", "[Format]\r\nVersion=99\r\n"}});
    CHECK(bench.Unpack().error == BackupError::NotABackup);
    CHECK(!bench.RestoreFolderExists());
}

TEST(BackupPackedAgainIsStillABackup) {
    // Explorer compresses the files and may put them in a folder, and other
    // programs write backslashes between the names.
    Bench bench;
    const std::string text =
        win::EncodeText(core::WriteOptions(bench.snapshot().options).Serialize());
    const std::string picture = PictureBytes(7, 200000);
    MakeArchive(
        bench.Archive(),
        {{"Backup/", ""},
         {"Backup/Images/00007.JPG", picture, true},
         {"Backup\\images\\00005.png", PictureBytes(5, 70000), true},
         {"Backup/options.ini", text, true},
         {"Backup/Photos.ini", PhotosIni({Record(7, L".jpg", 0), Record(5, L".png", 1)}), true}});
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.lost == 0);
    CHECK(backup.options && backup.options->settings.photoManager.thumbSizeIndex == 5);
    CHECK(backup.pictures.size() == 2);
    if (backup.pictures.size() == 2) {
        CHECK(ReadBytes(backup.pictures[0]) == picture);
        CHECK(ReadBytes(backup.pictures[1]) == PictureBytes(5, 70000));
    }
}

TEST(BackupWithoutOptionsHasOnlyPhotos) {
    Bench bench;
    MakeArchive(bench.Archive(), {{"photos.ini", PhotosIni({Record(1, L".jpg", 0)})},
                                  {"images/00001.jpg", "picture"}});
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && !backup.options && backup.records.size() == 1);
}

TEST(DamagedPicturesAreCounted) {
    Bench bench;
    CHECK(bench.Save().error == BackupError::None);
    ChangeByte(bench.Archive(), "images/00005.png");  // the first byte of the data
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.lost == 1);
    CHECK(backup.records.size() == 2 && backup.pictures.size() == 2);
    for (size_t i = 0; i < backup.records.size() && i < backup.pictures.size(); ++i) {
        CHECK(backup.records[i].id != 5);
        CHECK(ReadBytes(backup.pictures[i]) ==
              ReadBytes(bench.profile().PicturePath(backup.records[i].pictureFile)));
    }
}

TEST(DamagedBackupIsRefused) {
    Bench bench;
    CHECK(bench.Save().error == BackupError::None);
    ChangeByte(bench.Archive(), "options.ini");
    CHECK(bench.Unpack().error == BackupError::Unreadable);
    // All the pictures are missing.
    MakeArchive(bench.Archive(), {{"photos.ini", PhotosIni({Record(1, L".jpg", 0)})}});
    CHECK(bench.Unpack().error == BackupError::Unreadable);
    CHECK(!bench.RestoreFolderExists());
}

TEST(BackupCannotNameFilesOutsideTheProfile) {
    Bench bench;
    core::PhotoRecord outside = Record(1, L".jpg", 0);
    outside.pictureFile = L"..\\..\\outside.jpg";
    core::PhotoRecord stream = Record(2, L".jpg", 1);
    stream.pictureFile = L"00002.jpg:stream";
    MakeArchive(bench.Archive(),
                {{"photos.ini", PhotosIni({outside, stream, Record(3, L".jpg", 2)})},
                 {"images/../../outside.jpg", "outside"},
                 {"images/00002.jpg:stream", "stream"},
                 {"images/00003.jpg", "picture"},
                 {"languages/../outside.ini", "outside"},
                 {"languages/folder/inside.ini", "inside"},
                 {"languages/mine.txt", "text"},
                 {"languages/mine.ini", "[Strings]"}});
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.lost == 2);
    CHECK(backup.records.size() == 1 && backup.records.front().id == 3);
    CHECK(backup.languages.size() == 1);

    size_t files = 0;
    for (const auto& item :
         std::filesystem::recursive_directory_iterator(bench.profile().RestoreFolder())) {
        files += item.is_regular_file() ? 1 : 0;
    }
    CHECK(files == 2);
    CHECK(!std::filesystem::exists(bench.profile().directory() / L"outside.ini"));
    CHECK(!std::filesystem::exists(bench.folder() / L"outside.jpg"));
}

// A backup can hold files named after devices: one from a Windows 11, where most of these names
// are files like any other, or one that someone has put together. To a Windows 10, the file that
// is unpacked under such a name is the device itself, which would then get what the archive has
// for it. Here they are only those that every Windows has, and that take what they are given.
TEST(BackupCannotNameDevices) {
    Bench bench;
    core::PhotoRecord device = Record(1, L".jpg", 0);
    device.pictureFile = L"NUL";
    MakeArchive(bench.Archive(), {{"photos.ini", PhotosIni({device, Record(3, L".jpg", 1)})},
                                  {"images/NUL", "nothing"},
                                  {"images/00003.jpg", "picture"},
                                  {"languages/NUL.ini", "[Strings]"},
                                  {"languages/nul .INI", "[Strings]"},
                                  {"languages/mine.ini", "[Strings]"}});
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.lost == 1);
    CHECK(backup.records.size() == 1 && backup.records.front().id == 3);
    CHECK(backup.languages.size() == 1 && backup.languages.front().filename() == L"mine.ini");

    std::vector<std::wstring> files;
    for (const auto& item :
         std::filesystem::recursive_directory_iterator(bench.profile().RestoreFolder())) {
        if (item.is_regular_file()) {
            files.push_back(item.path().filename().wstring());
        }
    }
    std::ranges::sort(files);
    CHECK((files == std::vector<std::wstring>{L"1", L"mine.ini"}));
}

// A backup can name any file as the picture of a photo. The restored pictures are named as the
// plan for restoring has them: with the number of the photo, and with the extension of the backup
// only if it is one of a picture. So nothing of a backup comes to be among the pictures under the
// name of a program.
TEST(RestoredPictureIsPutInPlaceWithoutAnExtensionThatIsNotOfAPicture) {
    Bench bench;
    MakeArchive(bench.Archive(),
                {{"photos.ini",
                  PhotosIni({Record(1, L".exe", 0), Record(2, L".JXL", 1), Record(3, L".PNG", 2)})},
                 {"images/00001.exe", "a program"},
                 {"images/00002.JXL", "a picture of another kind"},
                 {"images/00003.PNG", "a picture"}});
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.error == BackupError::None && backup.lost == 0);
    REQUIRE(backup.records.size() == 3 && backup.pictures.size() == 3);

    core::PhotoId counter = 10;
    const core::RestorePlan plan = core::PlanRestore(backup.records, counter);
    std::vector<std::filesystem::path> places;
    for (const core::PhotoRecord& record : plan.records) {
        places.push_back(bench.profile().PicturePath(record.pictureFile));
    }
    CHECK(app::InstallBackup(bench.profile(), backup, places));

    std::vector<std::wstring> files;
    for (const auto& item :
         std::filesystem::directory_iterator(bench.profile().directory() / core::kImagesFolder)) {
        files.push_back(item.path().filename().wstring());
    }
    std::ranges::sort(files);
    // The three pictures that the profile had, and the three of the backup.
    CHECK((files == std::vector<std::wstring>{L"00002.bmp", L"00005.png", L"00007.jpg", L"00010",
                                              L"00011", L"00012.png"}));
    CHECK(ReadBytes(bench.profile().PicturePath(L"00010")) == "a program");
    CHECK(ReadBytes(bench.profile().PicturePath(L"00011")) == "a picture of another kind");
    CHECK(ReadBytes(bench.profile().PicturePath(L"00012.png")) == "a picture");
}

TEST(CanceledRestoringLeavesNothing) {
    Bench bench;
    CHECK(bench.Save().error == BackupError::None);
    for (int cancelAfter = 0; cancelAfter < 8; ++cancelAfter) {
        Monitor monitor;
        monitor.cancelAfter = cancelAfter;
        CHECK(bench.Unpack(monitor).error == BackupError::Canceled);
        CHECK(!bench.RestoreFolderExists());
    }
}

TEST(FailedInstallationTakesThePicturesBack) {
    Bench bench;
    CHECK(bench.Save().error == BackupError::None);
    const app::UnpackedBackup backup = bench.Unpack();
    CHECK(backup.pictures.size() == 3);
    const std::vector<std::filesystem::path> places{bench.profile().PicturePath(L"00010.jpg"),
                                                    bench.profile().PicturePath(L"00011.png"),
                                                    bench.folder() / L"missing" / L"00012.bmp"};
    CHECK(!app::InstallBackup(bench.profile(), backup, places));
    CHECK(!std::filesystem::exists(places[0]));
    CHECK(!std::filesystem::exists(places[1]));
    CHECK(!bench.RestoreFolderExists());
    CHECK(std::filesystem::exists(bench.profile().PicturePath(L"00007.jpg")));
}

TEST(ProfileClearsAwayAnInterruptedRestoration) {
    Bench bench;
    CHECK(bench.Save().error == BackupError::None);
    CHECK(bench.Unpack().error == BackupError::None);
    CHECK(bench.RestoreFolderExists());
    app::Profile again(bench.profile().directory());
    CHECK(again.Open().status == app::ProfileStatus::Ready);
    CHECK(!bench.RestoreFolderExists());
    CHECK(std::filesystem::exists(again.PicturePath(L"00007.jpg")));
}
