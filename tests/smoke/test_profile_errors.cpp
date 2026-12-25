// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <psapi.h>

#include "smoke_helpers.hpp"
#include "vast_picture.hpp"
#include "win/handles.hpp"

using namespace polarpins;
using namespace polarpins::smoke;

namespace {

// A profile with one photo of 300 by 200 pixels, whose picture 00001.jpeg
// becomes a .jpg when it is turned, so it gets another name. The Crop Board
// stays open after Apply.
void MakeProfileWithAJpeg(const std::filesystem::path& profile) {
    const auto images = profile / L"images";
    MakeProfile(profile, 1);
    std::filesystem::rename(images / L"00001.jpg", images / L"00001.jpeg");
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    CHECK(records.size() == 1);
    if (!records.empty()) {
        records.front().pictureFile = L"00001.jpeg";
    }
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    core::AppOptions options = OptionsOf(profile);
    options.settings.cropBoard.autoClose = false;
    CHECK(win::WriteTextFileAtomic(profile / L"options.ini",
                                   core::WriteOptions(options).Serialize()));
}

// Opens the Crop Board of the first photo and gives it the commands.
void UseCropBoard(const HiddenDesktop& desktop, std::initializer_list<WPARAM> commands) {
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        HWND board = nullptr;
        // The command does nothing until the photo has been loaded, and the
        // board shows once it has the picture.
        CHECK(WaitUntil(
            [&] {
                PostMessageW(main, kDeferredCommandMessage, kMenuCrop, 1);
                board = FindWindowW(L"PolarPins.Sdi", nullptr);
                return board && IsWindowVisible(board);
            },
            kStartMs));
        for (const WPARAM command : commands) {
            PostMessageW(board, WM_COMMAND, command, 0);
        }
    });
}

// The size of the picture that the first photo of the list names.
SIZE PictureSizeOfFirstPhoto(const std::filesystem::path& profile) {
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 1);
    if (photos.empty()) {
        return {};
    }
    render::ImageCodec codec;
    const render::DecodedImage picture =
        codec.Decode(profile / L"images" / photos.front().pictureFile, 1000, {});
    return {picture.fullWidth, picture.fullHeight};
}

struct ListValue {
    core::PhotoId photo;
    const wchar_t* key;
    const wchar_t* value;
};

// Gives photos of the list values as they are written here, which the program may never save.
void WriteIntoList(const std::filesystem::path& profile, std::initializer_list<ListValue> values) {
    const auto list = profile / L"photos.ini";
    core::IniDocument ini = core::IniDocument::Parse(win::ReadTextFile(list).value_or(L""));
    for (const ListValue& value : values) {
        ini.Set(core::PhotoIdString(value.photo), value.key, value.value);
    }
    CHECK(win::WriteTextFileAtomic(list, ini.Serialize()));
}

// The most memory that the program has had of its own since it started, in megabytes.
SIZE_T MostMemoryOf(const Process& running) {
    const win::UniqueHandle process(
        OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, running.id()));
    PROCESS_MEMORY_COUNTERS counters{sizeof(counters)};
    CHECK(process && GetProcessMemoryInfo(process.get(), &counters, sizeof(counters)));
    return counters.PeakPagefileUsage / (1024 * 1024);
}

// Opens the Photo Manager and waits until it has so many photos and none that is still loading,
// or the program has ended.
void WaitForPhotosInManager(const HiddenDesktop& desktop, const Process& running, int photos) {
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        CHECK(WaitUntil([&] { return !running.Running() || HasLoadedPhotos(manager, photos); },
                        kStartMs));
    });
    CHECK(running.Running());
}

// Gives the program no more memory of its own than so many megabytes, as a computer has it
// that is short of memory. Windows then refuses the program what would go beyond that, for as
// long as it runs.
win::UniqueHandle LimitMemoryOf(const Process& running, SIZE_T megabytes) {
    win::UniqueHandle job(CreateJobObjectW(nullptr, nullptr));
    const win::UniqueHandle process(
        OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE, FALSE, running.id()));
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_PROCESS_MEMORY;
    limits.ProcessMemoryLimit = megabytes * 1024 * 1024;
    CHECK(job && process &&
          SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &limits,
                                  sizeof(limits)) &&
          AssignProcessToJobObject(job.get(), process.get()));
    return job;
}

// Tells the program that the session ends, as Windows does when it shuts down, and waits for
// its answer. Windows would end the program soon after. Here it runs on until the test ends.
bool EndSession(HWND main, LPARAM why = 0) {
    DWORD_PTR answer = 0;
    return SendMessageTimeoutW(main, WM_ENDSESSION, TRUE, why, SMTO_ABORTIFHUNG, kExitMs,
                               &answer) != 0;
}

// Opens a menu of the program and waits for it: that of the first photo, as a right click on
// the photo does, or that of the icon in the notification area. A desktop without Explorer
// has neither the window of a photo nor the icon, so the main window gets the message that
// each of them would have sent.
HWND OpenMenu(bool ofPhoto) {
    const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
    if (ofPhoto) {
        PostMessageW(main, kPhotoMenuMessage, 1, MAKELPARAM(200, 200));
    } else {
        PostMessageW(main, kTrayMessage, MAKEWPARAM(200, 200), WM_CONTEXTMENU);
    }
    return WaitForWindow(L"#32768");
}

const wchar_t* NameOfMenu(bool ofPhoto) {
    return ofPhoto ? L"the menu of a photo" : L"the menu of the icon";
}

// What a message of the program says. GetWindowText does not ask a window of another process.
std::wstring TextOfMessage(HWND message) {
    const HWND edit = FindWindowExW(message, nullptr, L"Edit", nullptr);
    CHECK(edit != nullptr);
    wchar_t text[512]{};
    SendMessageW(edit, WM_GETTEXT, std::size(text), reinterpret_cast<LPARAM>(text));
    return text;
}

// Waits for the question of a program that closes and cannot save, on the desktop of this
// thread, and gives null if it has not come. It has two buttons: the window that says the
// program keeps trying to save has the same title and OK alone.
HWND WaitForQuestionAboutSaving() {
    HWND question = nullptr;
    WaitUntil(
        [&] {
            for (HWND window = FindWindowExW(nullptr, nullptr, kDialogClass, L"Error"); window;
                 window = FindWindowExW(nullptr, window, kDialogClass, L"Error")) {
                if (IsShown(window) && GetDlgItem(window, IDCANCEL)) {
                    question = window;
                    return true;
                }
            }
            return false;
        },
        kStartMs);
    return question;
}

}  // namespace

TEST(PhotoKeepsItsPictureWhenAnEditIsAppliedTwiceInARow) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto images = profile / L"images";
    MakeProfileWithAJpeg(profile);

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    UseCropBoard(desktop, {kCropRotateRight, kCropApply, kCropApply});
    CHECK(WaitUntil([&] { return !std::filesystem::exists(images / L"00001.jpeg"); }, kStartMs));
    Quit(program, running);

    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 1 && photos.front().pictureFile == L"00001.jpg");
    const SIZE size = PictureSizeOfFirstPhoto(profile);
    CHECK(size.cx == 200 && size.cy == 300);  // turned once
}

TEST(EditedPhotoDoesNotReplaceAPictureThatNoListNames) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto images = profile / L"images";
    MakeProfileWithAJpeg(profile);
    // Left by an edit whose list could not be saved.
    LeavePictures(profile, {L"00001.jpg"});

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    UseCropBoard(desktop, {kCropRotateRight, kCropApply});
    CHECK(WaitUntil([&] { return !std::filesystem::exists(images / L"00001.jpeg"); }, kStartMs));
    Quit(program, running);

    CHECK(HasLeftPicture(profile, L"00001.jpg"));
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 1 && photos.front().pictureFile == L"00001-2.jpg");
    const SIZE size = PictureSizeOfFirstPhoto(profile);
    CHECK(size.cx == 200 && size.cy == 300);
}

// An older profile may have such a photo. Its picture can be turned only after a
// part of it has been selected.
TEST(CropBoardSaysThatAPhotoWouldBeTooLongAndNarrow) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);  // the Crop Board closes after applying
    render::ImageCodec codec;
    CHECK(codec.SaveJpeg(profile / L"images" / L"00001.jpg",
                         test::SolidPicture(1000, 100, test::kBlue)));
    const std::string before = test::ReadBytes(profile / L"images" / L"00001.jpg");

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    UseCropBoard(desktop, {kCropRotateRight, kCropApply});
    test::OnDesktop(desktop, [&] {
        const HWND message = WaitForWindow(kDialogClass, L"Crop Board");
        CHECK(message != nullptr);
        const HWND edit = FindWindowExW(message, nullptr, L"Edit", nullptr);
        CHECK(edit != nullptr);
        wchar_t text[512]{};
        SendMessageW(edit, WM_GETTEXT, std::size(text), reinterpret_cast<LPARAM>(text));
        const std::wstring said = text;
        CHECK_FOR(said.starts_with(L"One side of a photo can be at most 4 times as long as the "
                                   L"other."),
                  said);
        // Applying again says it in the message that is there already. Sent, not
        // posted, so that the board has handled it before the windows are counted.
        const HWND board = FindWindowW(L"PolarPins.Sdi", nullptr);
        DWORD_PTR handled = 0;
        CHECK(SendMessageTimeoutW(board, WM_COMMAND, kCropApply, 0, SMTO_ABORTIFHUNG, kStartMs,
                                  &handled) != 0);
        CHECK(IsWindow(message));
        // Only one message, and the board stays with the turn that was not applied.
        int messages = 0;
        for (HWND found = FindWindowExW(nullptr, nullptr, kDialogClass, L"Crop Board"); found;
             found = FindWindowExW(nullptr, found, kDialogClass, L"Crop Board")) {
            ++messages;
        }
        CHECK(messages == 1);
        CHECK(board != nullptr && IsWindowVisible(board));
        PostMessageW(message, WM_COMMAND, IDOK, 0);
        CHECK(WaitUntil([&] { return !IsWindow(message); }, kStartMs));
    });
    Quit(program, running);

    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 1 && photos.front().pictureFile == L"00001.jpg");
    CHECK(test::ReadBytes(profile / L"images" / L"00001.jpg") == before);
    CHECK(program.Log().find(L"cannot change the picture") == std::wstring::npos);
}

TEST(ProgramSaysThatItCannotSaveUntilItCan) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto list = profile / L"photos.ini";
    MakeProfile(profile, 2);
    MarkAsNotSaved(list);
    SetReplaceable(list, false);

    // Saving a backup saves the profile first.
    const Process running =
        program.Start(ProfileArgument(profile) + PathArgument(L"--backup", folder / L"backup.zip"));
    CHECK(program.WaitForLog(L"Cannot save photos.ini, error 5", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        const HWND message = WaitForWindow(kDialogClass, L"Error");
        CHECK(message != nullptr);
        CHECK(IsMarked(list));
        SetReplaceable(list, true);
        CHECK(WaitUntil([&] { return !IsWindow(message) || !IsWindowVisible(message); }, kStartMs));
    });
    CHECK(!IsMarked(list));
    CHECK(PhotosOf(profile).size() == 2);

    // It asks when it closes, and tries again if it is told to.
    MarkAsNotSaved(list);
    SetReplaceable(list, false);
    CHECK(program.Run(L"--quit", kExitMs) == 0u);
    test::OnDesktop(desktop, [&] {
        const HWND question = WaitForQuestionAboutSaving();
        CHECK(question != nullptr && running.Running());
        const std::wstring said = TextOfMessage(question);
        CHECK_FOR(said.starts_with(L"The latest changes have not been saved. Another program "
                                   L"may be using the file, or access to it is denied."),
                  said);
        CHECK_FOR(said.ends_with(L"If the program closes now, they will be lost."), said);
        CHECK(IsMarked(list));
        SetReplaceable(list, true);
        PostMessageW(question, WM_COMMAND, IDOK, 0);  // "Try again"
    });
    CHECK(running.WaitForExit(kExitMs) == 0u);
    CHECK(!IsMarked(list));
    CHECK(PhotosOf(profile).size() == 2);
    CHECK(program.Log().ends_with(L" Exit\r\n"));
}

TEST(ProgramCanBeClosedWithoutSaving) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto list = profile / L"photos.ini";
    MakeProfile(profile, 2);
    SetReplaceable(list, false);
    const std::string before = test::ReadBytes(list);

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
    HWND settings = nullptr;
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage, kMenuOptions,
                     0);
        settings = WaitForWindow(kDialogClass, L"Settings");
        CHECK(settings != nullptr && IsWindowEnabled(settings));
    });
    CHECK(program.Run(L"--quit", kExitMs) == 0u);
    test::OnDesktop(desktop, [&] {
        const HWND question = WaitForQuestionAboutSaving();
        CHECK(question != nullptr);
        // A window that was open is still there, and cannot be used before the question is
        // answered: the photos are off the desk by now.
        CHECK(IsWindow(settings) && IsShown(settings));
        CHECK(!IsWindowEnabled(settings));
        // Neither of these does anything while the question is there.
        CHECK(program.Run(L"--quit", kExitMs) == 0u);
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuDefaultStyle, 0);
        Sleep(300);
        CHECK(running.Running() && IsWindow(question));
        CHECK(FindWindowW(kDialogClass, L"Default photo style") == nullptr);
        PostMessageW(question, WM_COMMAND, IDCANCEL, 0);
    });
    CHECK(running.WaitForExit(kExitMs) == 0u);
    CHECK(test::ReadBytes(list) == before);
    CHECK((FilesIn(profile / L"images") == std::vector<std::wstring>{L"00001.jpg", L"00002.png"}));
    SetReplaceable(list, true);
}

// The program waits for the answer inside its closing then. Windows gives it half a minute to
// end by itself, as when it updates the package of the program.
TEST(ProgramThatAsksAboutSavingEndsWhenWindowsNeedsItsFiles) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto list = profile / L"photos.ini";
    MakeProfile(profile, 2);
    SetReplaceable(list, false);
    const std::string before = test::ReadBytes(list);

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
    CHECK(program.Run(L"--quit", kExitMs) == 0u);
    test::OnDesktop(desktop, [&] {
        CHECK(WaitForQuestionAboutSaving() != nullptr && running.Running());
        CHECK(EndSession(FindWindowW(L"PolarPins.Main", nullptr), ENDSESSION_CLOSEAPP));
    });
    CHECK(running.WaitForExit(kExitMs) == 0u);
    CHECK(test::ReadBytes(list) == before);
    CHECK(program.Log().ends_with(L" Exit\r\n"));
    SetReplaceable(list, true);
}

// When Windows shuts down, the program saves, takes the photos off the desktop and runs on
// until Windows ends it. A list made in that time would have none of the photos. The Options
// window is still there, and its OK saves at once: that wrote the list without them.
TEST(NothingIsSavedOnceClosingHasSavedTheProfile) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto list = profile / L"photos.ini";
    MakeProfile(profile, 2);

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
    // Only a photo that has been loaded is on the desk, and leaves it when the program closes.
    WaitForPhotosInManager(desktop, running, 2);
    MarkAsNotSaved(list);
    HWND options = nullptr;
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        PostMessageW(main, kDeferredCommandMessage, kMenuOptions, 0);
        options = WaitForWindow(kDialogClass, L"Settings");
        CHECK(options != nullptr);
        CHECK(EndSession(main));
    });
    // The profile is saved by the time the program has answered Windows.
    CHECK(running.Running());
    CHECK(!IsMarked(list));
    CHECK_EQ(PhotosOf(profile).size(), std::size_t{2});

    MarkAsNotSaved(list);
    test::OnDesktop(desktop, [&] { PressButtons(options, {IDOK}); });
    // Long enough for the thread that writes the files to have written one.
    CHECK(!WaitUntil([&] { return !IsMarked(list); }, 1500));
    CHECK_EQ(PhotosOf(profile).size(), std::size_t{2});
    CHECK(running.Running());
}

namespace {

// A profile of two photos that are on the desk, with a menu of the program open: the menu of
// a photo used to run inside the handler of that photo's window, which closing destroys.
struct ProgramWithAMenu {
    explicit ProgramWithAMenu(bool ofPhoto)
        : program(folder, desktop),
          profile(folder / L"profile"),
          list(profile / L"photos.ini"),
          running((MakeProfile(profile, 2), program.Start(ProfileArgument(profile)))) {
        CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
        WaitForPhotosInManager(desktop, running, 2);
        MarkAsNotSaved(list);
        test::OnDesktop(desktop, [&] { menu = OpenMenu(ofPhoto); });
        CHECK_FOR(menu != nullptr, NameOfMenu(ofPhoto));
    }

    // Asked on the desktop of the program.
    bool MenuIsGone() const { return !IsWindow(menu) || !IsWindowVisible(menu); }

    ScratchFolder folder;
    HiddenDesktop desktop;
    ProgramCopy program;
    std::filesystem::path profile;
    std::filesystem::path list;
    Process running;
    HWND menu = nullptr;
};

}  // namespace

// The request for the menu of a photo waits for its turn at the main window, and the photo may
// be deleted before that.
TEST(PhotoThatIsNotThereGetsNoMenu) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForLog(L"Profile has 1 photo(s)", running, kStartMs));
    WaitForPhotosInManager(desktop, running, 1);
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        PostMessageW(main, kPhotoMenuMessage, 99, MAKELPARAM(200, 200));
        // A menu would be there at once and stay. A window of the program that opens would
        // close it, so nothing else is asked of the program meanwhile.
        CHECK(!WaitUntil([] { return FindWindowW(L"#32768", nullptr) != nullptr; }, 500));
        CHECK(running.Running());
    });
    Quit(program, running);
}

// Closing then runs inside the menu, down to the question about what cannot be saved, which
// closes the menu. With the menu of the icon this went well before, too.
TEST(ProgramClosesWhileOneOfItsMenusIsOpen) {
    for (const bool ofPhoto : {true, false}) {
        const wchar_t* what = NameOfMenu(ofPhoto);
        const ProgramWithAMenu with(ofPhoto);
        SetReplaceable(with.list, false);
        CHECK_FOR(with.program.Run(L"--quit", kExitMs) == 0u, what);
        test::OnDesktop(with.desktop, [&] {
            const HWND question = WaitForQuestionAboutSaving();
            CHECK_FOR(question != nullptr && with.running.Running(), what);
            CHECK_FOR(with.MenuIsGone(), what);
            SetReplaceable(with.list, true);
            PostMessageW(question, WM_COMMAND, IDOK, 0);  // "Try again"
        });
        CHECK_FOR(with.running.WaitForExit(kExitMs) == 0u, what);
        CHECK_FOR(!IsMarked(with.list), what);
        CHECK_FOR(PhotosOf(with.profile).size() == 2, what);
        CHECK_FOR(with.program.Log().ends_with(L" Exit\r\n"), what);
    }
}

// Windows does not wait for a menu when it shuts down: the program saves at once, inside the
// menu. It closes the menu too, whose commands are for photos that are no longer on the desk.
TEST(ProgramSavesWhileOneOfItsMenusIsOpenWhenWindowsShutsDown) {
    for (const bool ofPhoto : {true, false}) {
        const wchar_t* what = NameOfMenu(ofPhoto);
        const ProgramWithAMenu with(ofPhoto);
        test::OnDesktop(with.desktop, [&] {
            CHECK_FOR(EndSession(FindWindowW(L"PolarPins.Main", nullptr)), what);
            CHECK_FOR(WaitUntil([&] { return with.MenuIsGone(); }, kStartMs), what);
        });
        CHECK_FOR(with.running.Running(), what);
        CHECK_FOR(!IsMarked(with.list), what);
        CHECK_FOR(PhotosOf(with.profile).size() == 2, what);
        CHECK_FOR((FilesIn(with.profile / L"images") ==
                   std::vector<std::wstring>{L"00001.jpg", L"00002.png"}),
                  what);
    }
}

// As when it updates the package of the program: Windows itself goes on, and would end the
// program by force after half a minute.
TEST(ProgramSavesAndEndsWhenWindowsNeedsItsFiles) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto list = profile / L"photos.ini";
    MakeProfile(profile, 2);
    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
    MarkAsNotSaved(list);
    test::OnDesktop(desktop, [&] {
        CHECK(EndSession(FindWindowW(L"PolarPins.Main", nullptr), ENDSESSION_CLOSEAPP));
    });
    CHECK(WaitUntil([&] { return !running.Running(); }, kExitMs));
    CHECK(!IsMarked(list));
    CHECK_EQ(PhotosOf(profile).size(), std::size_t{2});
}

// On the desktop it would be a strip, hard to see and to take hold of.
TEST(ProgramDoesNotAddAPictureTooLongAndNarrowForAPhoto) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto source = folder / L"panorama.png";
    render::ImageCodec codec;
    CHECK(codec.SavePng(source, test::SolidPicture(401, 100, test::kGreen)));

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        DropFile(manager, source);
        const HWND message = WaitForWindow(kDialogClass, L"Error");
        CHECK(message != nullptr);
        // GetWindowText does not ask a window of another process for its text.
        const HWND edit = FindWindowExW(message, nullptr, L"Edit", nullptr);
        CHECK(edit != nullptr);
        wchar_t text[512]{};
        SendMessageW(edit, WM_GETTEXT, std::size(text), reinterpret_cast<LPARAM>(text));
        const std::wstring said = text;
        // The file can be read: it is its shape that does not fit.
        CHECK_FOR(said.starts_with(L"Sorry, cannot add "), said);
        CHECK_FOR(said.find(L"panorama.png") != std::wstring::npos, said);
        CHECK_FOR(
            said.find(L"One side of the picture is more than 4 times as long as the other.") !=
                std::wstring::npos,
            said);
        PostMessageW(message, WM_COMMAND, IDOK, 0);
    });
    CHECK(program.WaitForLog(L"Batch finished: 1 of 1 failed", running, kStartMs));
    Quit(program, running);
    CHECK(PhotosOf(profile).empty());
    CHECK(FilesIn(profile / L"images").empty());
    CHECK(FilesIn(profile / L"thumbs").empty());
}

TEST(NewPhotosDoNotReplacePicturesThatNoListNames) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    // Someone has deleted both INI files to start again.
    LeavePictures(profile, {L"00001.jpg", L"00002-2.jpg"});
    const auto source = folder / L"new.jpg";
    render::ImageCodec codec;
    CHECK(codec.SaveJpeg(source, test::SolidPicture(120, 160, test::kGreen)));

    const Process running = program.Start(ProfileArgument(profile));
    AddPhoto(program, desktop, running, source);
    Quit(program, running);

    CHECK(HasLeftPicture(profile, L"00001.jpg"));
    CHECK(HasLeftPicture(profile, L"00002-2.jpg"));
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 1);
    if (photos.size() == 1) {
        CHECK(photos.front().id == 3 && photos.front().pictureFile == L"00003.jpg");
        CHECK(test::ReadBytes(profile / L"images" / photos.front().pictureFile) ==
              test::ReadBytes(source));
    }
    CHECK(OptionsOf(profile).photoIdCounter == 4);
}

// Someone has deleted the INI files and the pictures, but not the thumbnails.
// The Photo Manager would show the old ones.
TEST(NewPhotoDoesNotKeepAThumbnailThatWasLeft) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    LeaveThumbnails(profile, {L"00001.jpg"});
    const auto source = folder / L"new.jpg";
    render::ImageCodec codec;
    CHECK(codec.SaveJpeg(source, test::SolidPicture(120, 160, test::kGreen)));

    const Process running = program.Start(ProfileArgument(profile));
    AddPhoto(program, desktop, running, source);
    Quit(program, running);

    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 1 && photos.front().id == 1);
    const SIZE thumb = ThumbnailSize(profile, L"00001.jpg");
    CHECK(thumb.cx == 120 && thumb.cy == 160);
}

TEST(NewPhotosDoNotReplaceOneThatCouldNotBeSaved) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 1);
    render::ImageCodec codec;
    const auto first = folder / L"first.jpg";
    const auto second = folder / L"second.jpg";
    CHECK(codec.SaveJpeg(first, test::SolidPicture(120, 160, test::kGreen)));
    CHECK(codec.SaveJpeg(second, test::SolidPicture(120, 160, test::kRed)));

    // The photo is added, but neither it nor the number after it can be saved.
    for (const wchar_t* name : {L"photos.ini", L"options.ini"}) {
        SetReplaceable(profile / name, false);
    }
    {
        const Process running = program.Start(ProfileArgument(profile));
        AddPhoto(program, desktop, running, first);
        CHECK(program.Run(L"--quit", kExitMs) == 0u);
        test::OnDesktop(desktop, [&] {
            const HWND question = WaitForQuestionAboutSaving();
            CHECK(question != nullptr);
            PostMessageW(question, WM_COMMAND, IDCANCEL, 0);
        });
        CHECK(running.WaitForExit(kExitMs) == 0u);
    }
    for (const wchar_t* name : {L"photos.ini", L"options.ini"}) {
        SetReplaceable(profile / name, true);
    }
    CHECK(OptionsOf(profile).photoIdCounter == 2 && PhotosOf(profile).size() == 1);
    const std::string left = test::ReadBytes(profile / L"images" / L"00002.jpg");
    CHECK(!left.empty() && left == test::ReadBytes(first));

    const Process running = program.Start(ProfileArgument(profile));
    AddPhoto(program, desktop, running, second);
    Quit(program, running);
    CHECK(test::ReadBytes(profile / L"images" / L"00002.jpg") == left);
    CHECK(test::ReadBytes(profile / L"images" / L"00003.jpg") == test::ReadBytes(second));
    CHECK(PhotosOf(profile).size() == 2);
}

// The program is told to close while it adds photos. A photo whose picture the loader has put
// into the profile by then is kept: it is in the list, and the next start shows it. The program
// once dropped what the loader had finished at that moment, and the picture and its thumbnail
// lay in their folders for good, without a photo. The files that the loader has not come to
// are not added, and nothing of them is in the profile.
TEST(PhotosAddedWhileTheProgramClosesAreKept) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto images = profile / L"images";
    const auto thumbs = profile / L"thumbs";
    MakeProfile(profile, 1);
    SetDefaultStyle(profile, ChosenLook());
    // Pictures so large that the loader is still at work on them when the program closes.
    render::ImageCodec codec;
    std::vector<std::filesystem::path> sources{folder / L"new0.png"};
    CHECK(codec.SavePng(sources.front(), test::SplitPicture(4000, 3000, test::kBlue, test::kRed)));
    for (int i = 1; i < 8; ++i) {
        sources.push_back(folder / std::format(L"new{}.png", i));
        std::filesystem::copy_file(sources.front(), sources.back());
    }
    const std::string picture = test::ReadBytes(sources.front());

    {
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
        CHECK(WaitForFile(thumbs / L"00001.jpg", running, kStartMs));  // its own photo is there
        test::OnDesktop(desktop, [&] {
            const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
            PostMessageW(main, kDeferredCommandMessage, kMenuPhotoManager, 0);
            const HWND manager = WaitForWindow(L"PolarPins.Sdi");
            CHECK(manager != nullptr);
            for (const std::filesystem::path& source : sources) {
                DropFile(manager, source);
            }
            // Once a picture is in the profile, its photo is one that is being added: the
            // loader has its thumbnail to make yet.
            const ULONGLONG deadline = GetTickCount64() + kStartMs;
            while (FilesIn(images).size() < 2 && GetTickCount64() < deadline) {
                Sleep(1);
            }
            // As "PolarPins.exe --quit" does, but at once.
            PostMessageW(main, WM_CLOSE, 0, 0);
        });
        CHECK(running.WaitForExit(kExitMs) == 0u);
    }

    // The photo that the profile had, and at least the one whose picture was seen there.
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK_FOR(photos.size() >= 2, std::to_wstring(photos.size()));
    std::vector<std::wstring> pictures;
    std::vector<std::wstring> thumbnails;
    for (const core::PhotoRecord& photo : photos) {
        pictures.push_back(photo.pictureFile);
        thumbnails.push_back(core::PhotoIdString(photo.id) + L".jpg");
    }
    std::ranges::sort(pictures);
    std::ranges::sort(thumbnails);
    // Every picture in the folder has its photo, and every photo its picture.
    const std::vector<std::wstring> inImages = FilesIn(images);
    CHECK_FOR(inImages == pictures, std::format(L"{} pictures in the folder, {} photos in the list",
                                                inImages.size(), pictures.size()));
    for (const std::wstring& thumbnail : FilesIn(thumbs)) {
        CHECK_FOR(std::ranges::binary_search(thumbnails, thumbnail), thumbnail);
    }
    // The new photos lie on top of the one that was there, in the order of their numbers,
    // with the look of new photos and a place on a screen.
    REQUIRE(!photos.empty());
    CHECK(photos.front().id == 1);
    for (size_t i = 1; i < photos.size(); ++i) {
        const core::PhotoRecord& photo = photos[i];
        const std::wstring name = photo.pictureFile;
        CHECK_FOR(photo.id == static_cast<core::PhotoId>(i + 1), name);
        CHECK_FOR(test::ReadBytes(images / photo.pictureFile) == picture, name);
        CHECK_FOR(photo.style == ChosenLook(), name);
        CHECK_FOR(photo.placement.sideLength > 0 && photo.monitor.width > 0, name);
    }

    // They are photos like any other. The next start reads their pictures: without the
    // thumbnails, it makes them again from what it has read.
    for (const std::wstring& thumbnail : FilesIn(thumbs)) {
        std::filesystem::remove(thumbs / thumbnail);
    }
    {
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForLog(std::format(L"Profile has {} photo(s)", photos.size()), running,
                                 kStartMs));
        for (const std::wstring& thumbnail : thumbnails) {
            CHECK_FOR(WaitForFile(thumbs / thumbnail, running, kStartMs), thumbnail);
        }
        Quit(program, running);
    }
    CHECK(program.Log().find(L"cannot load") == std::wstring::npos);
    CHECK(PhotosOf(profile).size() == photos.size());
}

TEST(ProgramWaitsForAProfileThatCannotBeRead) {
    for (const wchar_t* name : {L"photos.ini", L"options.ini", L"images"}) {
        const ScratchFolder folder;
        const HiddenDesktop desktop;
        const ProgramCopy program(folder, desktop);
        const auto profile = folder / L"profile";
        MakeProfile(profile, 2);
        const auto pictures = ContentsOf(profile / L"images");
        win::UniqueHandle lock = LockFile(profile / name);
        {
            const Process running = program.Start(ProfileArgument(profile));
            CHECK_FOR(program.WaitForLog(std::wstring(L"Cannot read ") + name + L", error 32",
                                         running, kStartMs),
                      name);
            Sleep(1200);  // for more attempts
            CHECK_FOR(program.Log().find(L"Profile has") == std::wstring::npos, name);
            lock.reset();
            CHECK_FOR(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs), name);
            Quit(program, running);
        }
        CHECK_FOR(PhotosOf(profile).size() == 2, name);
        CHECK_FOR(OptionsOf(profile).photoIdCounter == 3, name);
        CHECK_FOR(!OptionsOf(profile).settings.naturalShuffling, name);
        CHECK_FOR(ContentsOf(profile / L"images") == pictures, name);
    }
}

TEST(ProgramAsksAboutAProfileThatStaysUnreadable) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 2);
    const std::string list = test::ReadBytes(profile / L"photos.ini");
    const std::string options = test::ReadBytes(profile / L"options.ini");
    {
        const win::UniqueHandle lock = LockFile(profile / L"photos.ini");
        const Process running = program.Start(ProfileArgument(profile));
        test::OnDesktop(desktop, [&] {
            const HWND first = WaitForWindow(kDialogClass, L"Polar Pins");
            CHECK(first != nullptr);
            // "Yes" tries at once, and asks again.
            PostMessageW(first, WM_COMMAND, IDOK, 0);
            CHECK(WaitUntil([&] { return !IsWindow(first); }, kStartMs));
            const HWND second = WaitForWindow(kDialogClass, L"Polar Pins");
            CHECK(second != nullptr && running.Running());
            PostMessageW(second, WM_COMMAND, IDCANCEL, 0);
        });
        CHECK(running.WaitForExit(kExitMs) == 0u);
    }
    CHECK(program.Log().ends_with(L" Exit\r\n"));
    CHECK(test::ReadBytes(profile / L"photos.ini") == list);
    CHECK(test::ReadBytes(profile / L"options.ini") == options);
    CHECK((FilesIn(profile) ==
           std::vector<std::wstring>{L"PolarPins.log", L"images", L"options.ini", L"photos.ini"}));

    // The question goes by itself once the file can be read.
    win::UniqueHandle lock = LockFile(profile / L"photos.ini");
    const Process running = program.Start(ProfileArgument(profile));
    test::OnDesktop(desktop, [&] {
        const HWND question = WaitForWindow(kDialogClass, L"Polar Pins");
        CHECK(question != nullptr);
        lock.reset();
        CHECK(
            WaitUntil([&] { return !IsWindow(question) || !IsWindowVisible(question); }, kStartMs));
    });
    CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
    Quit(program, running);
    CHECK(PhotosOf(profile).size() == 2);
}

TEST(ProgramClosedBeforeItHasReadTheProfileChangesNothing) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 2);
    const std::string list = test::ReadBytes(profile / L"photos.ini");
    const std::string options = test::ReadBytes(profile / L"options.ini");
    {
        const win::UniqueHandle lock = LockFile(profile / L"photos.ini");
        // Neither a backup nor a restoration starts without the profile.
        const Process running = program.Start(ProfileArgument(profile) +
                                              PathArgument(L"--backup", folder / L"backup.zip"));
        CHECK(program.WaitForLog(L"Cannot read photos.ini", running, kStartMs));
        Quit(program, running);
    }
    CHECK(test::ReadBytes(profile / L"photos.ini") == list);
    CHECK(test::ReadBytes(profile / L"options.ini") == options);
    CHECK((FilesIn(profile) ==
           std::vector<std::wstring>{L"PolarPins.log", L"images", L"options.ini", L"photos.ini"}));
    CHECK(!std::filesystem::exists(folder / L"backup.zip"));
}

TEST(ProgramDoesNotOpenAProfileOfANewerVersion) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    MakeProfile(profile, 2);
    SetFormatVersion(profile / L"photos.ini", core::kProfileFormatVersion + 1);
    const std::string list = test::ReadBytes(profile / L"photos.ini");
    const std::string options = test::ReadBytes(profile / L"options.ini");

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForLog(L"A newer version has saved the profile", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        const HWND message = WaitForWindow(kDialogClass, L"Polar Pins");
        CHECK(message != nullptr && running.Running());
        PostMessageW(message, WM_COMMAND, IDOK, 0);
    });
    CHECK(running.WaitForExit(kExitMs) == 0u);
    CHECK(program.Log().find(L"Profile has") == std::wstring::npos);
    CHECK(test::ReadBytes(profile / L"photos.ini") == list);
    CHECK(test::ReadBytes(profile / L"options.ini") == options);
    CHECK((FilesIn(profile) ==
           std::vector<std::wstring>{L"PolarPins.log", L"images", L"options.ini", L"photos.ini"}));
}

// A list that someone else has made, or a damaged one, can give a photo numbers that are far
// from those of any screen. They are numbers, so the program reads them as they are.
TEST(ProgramLoadsPhotosWhoseNumbersNoScreenHas) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    constexpr int kPhotos = 12;
    MakeProfile(profile, kPhotos);
    // Started once, every photo has its thumbnail, as in a profile that has been used. The
    // pictures are then decoded for the photos alone, at the size that the list gives.
    {
        const Process running = program.Start(ProfileArgument(profile));
        for (int id = 1; id <= kPhotos; ++id) {
            CHECK(WaitForFile(profile / L"thumbs" / (core::PhotoIdString(id) + L".jpg"), running,
                              kStartMs));
        }
        Quit(program, running);
    }
    WriteIntoList(profile, {{1, L"SideLength", L"-500"},
                            {2, L"SideLength", L"-1000000000"},
                            {3, L"SideLength", L"0"},
                            {4, L"SideLength", L"1000000000"},
                            {5, L"ScreenBounds.Scale", L"1000000000"},
                            {6, L"ScreenBounds.Scale", L"1e-40"},
                            {7, L"ScreenBounds.Scale", L"-2"},
                            {7, L"SideLength", L"-1e9"},
                            {8, L"ScreenBounds.Width", L"1000000000"},
                            {8, L"ScreenBounds.Height", L"1000000000"},
                            {8, L"SideLength", L"1000000000"},
                            {9, L"Position.X", L"1000000000"},
                            {9, L"Position.Y", L"-1000000000"},
                            {10, L"ScreenBounds.X", L"-1000000000"},
                            {10, L"ScreenBounds.Y", L"1000000000"},
                            {11, L"SideLength", L"-1e9"},
                            {11, L"Position.X", L"-1e9"},
                            {11, L"Position.Y", L"1e9"},
                            {11, L"ScreenBounds.Width", L"1"},
                            {11, L"ScreenBounds.Height", L"1"},
                            {11, L"ScreenBounds.Scale", L"1e9"},
                            {12, L"ScreenBounds.Width", L"0"},
                            {12, L"SideLength", L"1e9"}});
    const auto pictures = ContentsOf(profile / L"images");

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 12 photo(s)", running, kStartMs));
    WaitForPhotosInManager(desktop, running, kPhotos);
    Quit(program, running);

    const std::wstring log = program.Log();
    CHECK(log.ends_with(L" Exit\r\n"));
    CHECK(log.find(L"cannot") == std::wstring::npos);
    CHECK(ContentsOf(profile / L"images") == pictures);
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == kPhotos);
    const std::vector<core::MonitorBounds> monitors = MonitorsOfTheProgram();
    for (const core::PhotoRecord& photo : photos) {
        const std::wstring id = core::PhotoIdString(photo.id);
        CHECK_FOR(photo.placement.sideLength >= core::kMinSideLength, id);
        // While nobody is connected to the session, a photo keeps the monitor that its list
        // names.
        if (!core::IsDisconnected(monitors)) {
            CHECK_FOR(std::ranges::find(monitors, photo.monitor) != monitors.end(), id);
            CHECK_FOR(photo.placement.sideLength <=
                          std::max(core::kMinSideLength, core::MaxSideLengthFor(photo.monitor)),
                      id);
        }
    }
}

// The place and the size of a photo are reckoned from the monitor that its list names to the
// one that shows it. From a monitor that no screen could be, a photo went to the corner of its
// monitor or far from every screen, or took the smallest or the largest size that there is,
// and was saved so. Such a monitor counts as none (decision 0054): the photo takes the
// monitor that it lies on, and stays as it is. Each monitor of the session has such photos
// here, so with two monitors this also shows that a photo is not taken to the primary one.
TEST(ProgramLeavesAPhotoAsItIsWhenItsMonitorCouldBeNoScreen) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const std::vector<core::MonitorBounds> monitors = MonitorsOfTheProgram();
    CHECK(!monitors.empty());
    using Values = std::vector<std::pair<const wchar_t*, const wchar_t*>>;
    const std::vector<Values> noScreens{
        {{L"ScreenBounds.Scale", L"1000000000"}},
        {{L"ScreenBounds.Scale", L"1e-40"}},
        {{L"ScreenBounds.Scale", L"500"}},
        {{L"ScreenBounds.Width", L"1"}, {L"ScreenBounds.Height", L"1"}},
        {{L"ScreenBounds.Width", L"1000000000"}, {L"ScreenBounds.Height", L"1000000000"}},
        {{L"ScreenBounds.X", L"-1000000000"}, {L"ScreenBounds.Y", L"1000000000"}}};
    const int photos = static_cast<int>(monitors.size() * noScreens.size());
    MakeProfile(profile, photos);

    // Near the middle of each monitor, a photo for each of them: its monitor in the list is
    // this one but for those values.
    {
        const auto list = profile / L"photos.ini";
        core::IniDocument ini = core::IniDocument::Parse(win::ReadTextFile(list).value_or(L""));
        core::PhotoId id = 0;
        for (const core::MonitorBounds& monitor : monitors) {
            for (size_t kind = 0; kind < noScreens.size(); ++kind) {
                const std::wstring photo = core::PhotoIdString(++id);
                const double aside = 40.0 * (static_cast<double>(kind) - 2.5);
                ini.Set(photo, L"Position.X",
                        std::format(L"{}", monitor.x + monitor.width / 2.0 + aside));
                ini.Set(photo, L"Position.Y", std::format(L"{}", monitor.y + monitor.height / 2.0));
                ini.Set(photo, L"ScreenBounds.X", std::to_wstring(monitor.x));
                ini.Set(photo, L"ScreenBounds.Y", std::to_wstring(monitor.y));
                ini.Set(photo, L"ScreenBounds.Width", std::to_wstring(monitor.width));
                ini.Set(photo, L"ScreenBounds.Height", std::to_wstring(monitor.height));
                ini.Set(photo, L"ScreenBounds.Scale", std::format(L"{}", monitor.scale));
                ini.Set(photo, L"ScreenBounds.Device", monitor.device);
                for (const auto& [key, value] : noScreens[kind]) {
                    ini.Set(photo, key, value);
                }
            }
        }
        CHECK(win::WriteTextFileAtomic(list, ini.Serialize()));
    }
    const std::vector<core::PhotoRecord> written = PhotosOf(profile);
    CHECK(written.size() == static_cast<size_t>(photos));

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    WaitForPhotosInManager(desktop, running, photos);
    Quit(program, running);

    CHECK(program.Log().find(std::format(L"Profile has {} photo(s)", photos)) !=
          std::wstring::npos);
    const std::vector<core::PhotoRecord> saved = PhotosOf(profile);
    CHECK(saved.size() == written.size());
    for (const core::PhotoRecord& before : written) {
        const size_t index = static_cast<size_t>(before.id - 1);
        const core::MonitorBounds& monitor = monitors[index / noScreens.size()];
        std::wstring what = monitor.device + L":";
        for (const auto& [key, value] : noScreens[index % noScreens.size()]) {
            what += std::format(L" {}={}", key, value);
        }
        const auto after = std::ranges::find(saved, before.id, &core::PhotoRecord::id);
        CHECK_FOR(after != saved.end(), what);
        if (after == saved.end()) {
            continue;
        }
        CHECK_FOR(after->monitor == monitor, what);
        CHECK_FOR(std::abs(after->placement.centerX - before.placement.centerX) < 1e-6 &&
                      std::abs(after->placement.centerY - before.placement.centerY) < 1e-6,
                  what);
        // As large as it was, unless this monitor allows less.
        const float allowed = std::max(core::kMinSideLength, core::MaxSideLengthFor(monitor));
        CHECK_FOR(std::abs(after->placement.sideLength -
                           std::min(before.placement.sideLength, allowed)) < 1e-3f,
                  what);
    }
}

// A list can give a photo a side of a billion pixels and no monitor to limit it. The picture
// was then decoded whole: 96 megabytes for each of these, of which the photo shows a few
// hundred pixels.
TEST(ProgramDecodesPicturesForTheScreenWhateverSideTheListGives) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    constexpr int kPhotos = 8;
    MakeProfile(profile, kPhotos);
    // Pictures as a camera makes them, of 24 megapixels.
    {
        render::ImageCodec codec;
        const auto large = folder / L"large.jpg";
        CHECK(codec.SaveJpeg(large, test::SplitPicture(6000, 4000, test::kBlue, test::kRed)));
        const std::string bytes = test::ReadBytes(large);
        for (int id = 1; id <= kPhotos; ++id) {
            const std::wstring name = core::PhotoIdString(id) + L".jpg";
            std::filesystem::remove(profile / L"images" / (core::PhotoIdString(id) + L".png"));
            test::WriteBytes(profile / L"images" / name, bytes);
            WriteIntoList(profile, {{id, L"Picture", name.c_str()}});
        }
    }
    const auto start = [&] {
        const Process running = program.Start(ProfileArgument(profile));
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has 8 photo(s)", running, kStartMs));
        WaitForPhotosInManager(desktop, running, kPhotos);
        const SIZE_T most = MostMemoryOf(running);
        Quit(program, running);
        return most;
    };
    const SIZE_T usual = start();
    for (int id = 1; id <= kPhotos; ++id) {
        WriteIntoList(profile, {{id, L"SideLength", L"1000000000"},
                                {id, L"ScreenBounds.Width", L"0"},
                                {id, L"ScreenBounds.Height", L"0"}});
    }
    const SIZE_T most = start();
    // Not as much more as one of the pictures takes whole.
    constexpr SIZE_T kWholePicture = 6000 * 4000 * 4 / (1024 * 1024);
    CHECK_FOR(most < usual + kWholePicture, std::format(L"{} and {}", usual, most));
    CHECK(program.Log().find(L"cannot") == std::wstring::npos);
    CHECK(PhotosOf(profile).size() == kPhotos);
}

// To turn a picture, the program reads all of it, turns it and saves it, and holds its pixels
// twice meanwhile. For 8000 by 8000 pixels that is 256 million bytes each time: 244 MB as they
// are counted here, of 1024 times 1024 bytes. With less memory than twice that, the second time
// is refused. That ended the program from a thread of the loader, and the photos were gone
// from the desktop without a word. Later it said that the file was unreadable, which it was
// not: the message now speaks of memory.
TEST(ProgramGoesOnAfterAPictureWasTooLargeForItsMemoryToTurn) {
    constexpr int kSide = 8000;
    constexpr SIZE_T kWholePicture = kSide * kSide * 4 / (1024 * 1024);
    // Room for the pixels once, with all that the program has besides, and not for twice.
    constexpr SIZE_T kLimit = 480;
    static_assert(kWholePicture < kLimit && kLimit < 2 * kWholePicture);
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";
    const auto images = profile / L"images";
    MakeProfile(profile, 1);
    std::filesystem::remove(images / L"00001.jpg");
    REQUIRE(test::SaveBlankPng(images / L"00001.png", kSide, kSide));
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    REQUIRE(records.size() == 1);
    records.front().pictureFile = L"00001.png";
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    const std::string before = test::ReadBytes(images / L"00001.png");

    const Process running = program.Start(ProfileArgument(profile));
    const win::UniqueHandle limit = LimitMemoryOf(running, kLimit);
    CHECK(program.WaitForMainWindow(running, kStartMs));
    UseCropBoard(desktop, {kCropRotateRight, kCropApply});
    test::OnDesktop(desktop, [&] {
        const HWND message = WaitForWindow(kDialogClass, L"Error");
        CHECK(message != nullptr);
        const HWND edit = FindWindowExW(message, nullptr, L"Edit", nullptr);
        CHECK(edit != nullptr);
        wchar_t text[512]{};
        SendMessageW(edit, WM_GETTEXT, std::size(text), reinterpret_cast<LPARAM>(text));
        const std::wstring said = text;
        CHECK_FOR(said ==
                      L"Sorry, cannot change the picture. There is not enough memory for a "
                      L"picture this large.",
                  said);
        PostMessageW(message, WM_COMMAND, IDOK, 0);
    });
    CHECK(running.Running());
    // The pixels were held once, and it was the second time that was refused. Only the pixels
    // tell that. Whatever else the program has is far less, and not the same in every run: 8 MB
    // when this was written, and 34 MB more for the picture of the Crop Board if the board,
    // which closes with Apply, is still there when the loader asks for the whole picture. That
    // depends on which of the two threads is first, so the most memory was 287 MB or, a few
    // times in a hundred, 253 MB.
    const SIZE_T most = MostMemoryOf(running);
    CHECK_FOR(most >= kWholePicture && most < 2 * kWholePicture, std::to_wstring(most));
    const std::wstring log = program.Log();
    CHECK_FOR(log.find(L"Photo 1: the task threw: bad allocation") != std::wstring::npos, log);
    CHECK_FOR(log.find(L"Photo 1: cannot change the picture") != std::wstring::npos, log);
    // The program still does what it is asked.
    WaitForPhotosInManager(desktop, running, 1);
    Quit(program, running);

    CHECK(test::ReadBytes(images / L"00001.png") == before);
    CHECK(FilesIn(images) == std::vector<std::wstring>{L"00001.png"});
    const std::vector<core::PhotoRecord> photos = PhotosOf(profile);
    CHECK(photos.size() == 1 && photos.front().pictureFile == L"00001.png");
}

TEST(ProgramEndsIfItCannotMakeItsFolders) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    test::WriteBytes(folder / L"file", "not a folder");
    const auto profile = folder / L"file" / L"profile";
    // However the message is closed: with its button, and as the cross in its title bar does.
    for (const UINT closing : {static_cast<UINT>(WM_COMMAND), static_cast<UINT>(WM_CLOSE)}) {
        const std::wstring how = closing == WM_COMMAND ? L"OK" : L"closed";
        const Process running = program.Start(ProfileArgument(profile));
        test::OnDesktop(desktop, [&] {
            const HWND message = WaitForWindow(kDialogClass, L"Polar Pins");
            CHECK_FOR(message != nullptr && running.Running(), how);
            const std::wstring said = TextOfMessage(message);
            CHECK_FOR(said == L"Cannot create the profile folder:\r\n" + profile.wstring(), said);
            CHECK_FOR(GetDlgItem(message, IDCANCEL) == nullptr, how);
            PostMessageW(message, closing, closing == WM_COMMAND ? IDOK : 0, 0);
        });
        CHECK_FOR(running.WaitForExit(kExitMs) == 1u, how);
    }
    CHECK(test::ReadBytes(folder / L"file") == "not a folder");
}
