// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>
#include <shellscalingapi.h>
#include <shlobj.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "app/main_window_messages.hpp"
#include "core/ini_document.hpp"
#include "core/photo_list.hpp"
#include "core/placement.hpp"
#include "core/profile_format.hpp"
#include "program_under_test.hpp"
#include "render/image_codec.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/crop_board.hpp"
#include "ui/menus.hpp"
#include "ui/photo_manager.hpp"
#include "ui/properties_window.hpp"
#include "win/desktop.hpp"
#include "win/file_io.hpp"
#include "win/taskbar_theme.hpp"

namespace polarpins::smoke {

using test::HiddenDesktop;
using test::Process;
using test::ProgramCopy;
using test::ScratchFolder;

inline constexpr DWORD kStartMs = 20000;
inline constexpr DWORD kExitMs = 20000;

// What the tests post to the program: messages of its main window, commands of its menus and
// of the Crop Board, and the Defaults button of the properties. The numbers are those of the
// program's own lists. Written here as numbers, they stayed as they were when a list changed,
// and a test then ran another command, which it need not notice.
using app::kDeferredCommandMessage;
using app::kPhotoMenuMessage;
using app::kTrayMessage;
inline constexpr WPARAM kMenuPaste = static_cast<WPARAM>(ui::Command::PastePhotos);
inline constexpr WPARAM kMenuProperties = static_cast<WPARAM>(ui::Command::Properties);
inline constexpr WPARAM kMenuCrop = static_cast<WPARAM>(ui::Command::Crop);
inline constexpr WPARAM kMenuDelete = static_cast<WPARAM>(ui::Command::Delete);
inline constexpr WPARAM kMenuPhotoManager = static_cast<WPARAM>(ui::Command::PhotoManager);
inline constexpr WPARAM kMenuOptions = static_cast<WPARAM>(ui::Command::Options);
inline constexpr WPARAM kMenuDefaultStyle = static_cast<WPARAM>(ui::Command::DefaultStyle);
inline constexpr WPARAM kCropApply = ui::CropBoardWindow::kCmdApply;
inline constexpr WPARAM kCropRotateRight = ui::CropBoardWindow::kCmdRotateRight;
inline constexpr WPARAM kPropertiesDefaults = ui::PropertiesWindow::kIdDefaults;

// The class of the program's own messages and that of the system's message box.
inline constexpr wchar_t kDialogClass[] = L"PolarPins.Dialog";
inline constexpr wchar_t kBoxClass[] = L"#32770";

// A key that the program does not know, so it is gone once the file has been saved.
inline constexpr wchar_t kMark[] = L"MarkOfTheTest";

// A time long before the tests, early in 2001. Zero would leave the time as it is.
inline const std::filesystem::file_time_type kLongAgo{std::chrono::hours(24 * 365 * 400)};

// As a person would start the program with a profile folder of their own. A new
// profile then starts with five photos and the Photo Manager. It would also
// start in the language of Windows, which is another one on every computer,
// while the tests look for windows by their English titles: so they name it.
inline std::wstring WelcomingProfileArgument(const std::filesystem::path& folder) {
    return L"--profile=\"" + folder.wstring() + L"\" --language=english";
}

// For all the tests that are not about the first start: their new profiles
// start empty, so that every photo and every window in them is their own.
inline std::wstring ProfileArgument(const std::filesystem::path& folder) {
    return WelcomingProfileArgument(folder) + L" --no-welcome";
}

inline std::wstring PathArgument(const wchar_t* option, const std::filesystem::path& path) {
    return std::wstring(L" ") + option + L"=\"" + path.wstring() + L"\"";
}

// What the program writes when it gives the tray icon its glyph. On a desktop of its own it
// finds no taskbar and takes the scale of the primary monitor. These tests are not aware of
// scales, so they would be told 96 unless they ask as the program does.
inline std::wstring TrayIconLine() {
    const DPI_AWARENESS_CONTEXT before =
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    UINT dpi = 0;
    UINT unused = 0;
    GetDpiForMonitor(MonitorFromPoint(POINT{}, MONITOR_DEFAULTTOPRIMARY), MDT_EFFECTIVE_DPI, &dpi,
                     &unused);
    SetThreadDpiAwarenessContext(before);
    return std::format(L"Tray icon for a {} taskbar at {} DPI",
                       win::TaskbarIsLight() ? L"light" : L"dark", dpi);
}

// The program's own entry in the startup programs, which a test profile must leave alone.
inline std::wstring StartupEntry() {
    wchar_t value[MAX_PATH * 2]{};
    DWORD size = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                     L"Polar Pins", RRF_RT_REG_SZ, nullptr, value, &size) != ERROR_SUCCESS) {
        return L"(none)";
    }
    return value;
}

// Closes the program the way a second "PolarPins.exe --quit" does.
inline void Quit(const ProgramCopy& program, const Process& running) {
    CHECK(program.Run(L"--quit", kExitMs) == 0u);
    CHECK(running.WaitForExit(kExitMs) == 0u);
}

inline std::vector<core::PhotoRecord> PhotosOf(const std::filesystem::path& profile) {
    const auto text = win::ReadTextFile(profile / L"photos.ini");
    return text ? core::ReadPhotoRecords(core::IniDocument::Parse(*text))
                : std::vector<core::PhotoRecord>{};
}

inline core::AppOptions OptionsOf(const std::filesystem::path& profile) {
    const auto text = win::ReadTextFile(profile / L"options.ini");
    return text ? core::ReadOptions(core::IniDocument::Parse(*text)) : core::AppOptions{};
}

// What the function gives when it is asked as the program asks: the program is aware of the
// scales of the monitors, and these tests are not.
template <class Function>
auto AwareOfScales(Function function) {
    const DPI_AWARENESS_CONTEXT before =
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto result = function();
    SetThreadDpiAwarenessContext(before);
    return result;
}

inline std::vector<core::MonitorBounds> MonitorsOfTheProgram() {
    return AwareOfScales(win::EnumerateMonitors);
}

inline std::vector<core::ScreenRect> WorkAreasOfTheProgram() {
    return AwareOfScales(win::EnumerateWorkAreas);
}

// A profile without thumbnails. Its photos, from the bottom one to the top
// one, are a JPEG and a PNG by turns. Their monitor is the one that the program
// finds. The program would adapt them from another one to it, but not while
// nobody is connected to the session: then a photo keeps the monitor that it has.
inline void MakeProfile(const std::filesystem::path& profile, int photos) {
    std::filesystem::create_directories(profile / L"images");
    const std::vector<core::MonitorBounds> monitors = MonitorsOfTheProgram();
    CHECK(!monitors.empty());
    render::ImageCodec codec;
    std::vector<core::PhotoRecord> records;
    for (int i = 0; i < photos; ++i) {
        const bool jpeg = i % 2 == 0;
        core::PhotoRecord record;
        record.id = i + 1;
        record.pictureFile = core::ProfilePictureName(record.id, jpeg ? L"a.jpg" : L"a.png");
        record.order = i;
        record.monitor = monitors.empty() ? core::MonitorBounds{} : monitors.front();
        record.placement.centerX = record.monitor.x + 300.0 + 50 * i;
        record.placement.centerY = record.monitor.y + 300.0;
        record.placement.sideLength = jpeg ? 220.0f : 180.0f;
        record.placement.angle = jpeg ? 10.0f : 0.0f;
        const auto picture = profile / L"images" / record.pictureFile;
        CHECK(jpeg ? codec.SaveJpeg(picture, test::SplitPicture(300, 200, test::kBlue, test::kRed))
                   : codec.SavePng(picture, test::SolidPicture(120, 160, test::kGreen)));
        records.push_back(record);
    }
    core::AppOptions options;
    options.settings.naturalShuffling = false;
    options.photoIdCounter = photos + 1;
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
    CHECK(win::WriteTextFileAtomic(profile / L"options.ini",
                                   core::WriteOptions(options).Serialize()));
}

// The names of the files in the folder, in their order.
inline std::vector<std::wstring> FilesIn(const std::filesystem::path& folder) {
    std::vector<std::wstring> names;
    for (const auto& item : std::filesystem::directory_iterator(folder)) {
        names.push_back(item.path().filename().wstring());
    }
    std::ranges::sort(names);
    return names;
}

// Waits until there is a file, while the program runs.
inline bool WaitForFile(const std::filesystem::path& file, const Process& process,
                        DWORD milliseconds) {
    const ULONGLONG deadline = GetTickCount64() + milliseconds;
    while (!std::filesystem::exists(file)) {
        if (!process.Running() || GetTickCount64() > deadline) {
            return std::filesystem::exists(file);
        }
        Sleep(50);
    }
    return true;
}

// Waits until the condition holds.
template <class Condition>
bool WaitUntil(Condition condition, DWORD milliseconds) {
    const ULONGLONG deadline = GetTickCount64() + milliseconds;
    while (!condition()) {
        if (GetTickCount64() > deadline) {
            return false;
        }
        Sleep(50);
    }
    return true;
}

// Every file of the folder and what is in it.
inline std::map<std::wstring, std::string> ContentsOf(const std::filesystem::path& folder) {
    std::map<std::wstring, std::string> contents;
    for (const std::wstring& name : FilesIn(folder)) {
        contents[name] = test::ReadBytes(folder / name);
    }
    return contents;
}

// Keeps a file from being replaced, as a full disk would. It can still be read.
inline void SetReplaceable(const std::filesystem::path& file, bool replaceable) {
    CHECK(SetFileAttributesW(file.c_str(),
                             replaceable ? FILE_ATTRIBUTE_NORMAL : FILE_ATTRIBUTE_READONLY));
}

// Keeps the file or folder open and does not share it, as another program may do.
inline win::UniqueHandle LockFile(const std::filesystem::path& file) {
    const HANDLE handle = CreateFileW(file.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                      FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    CHECK_FOR(handle != INVALID_HANDLE_VALUE, file.wstring());
    return win::UniqueHandle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
}

inline void MarkAsNotSaved(const std::filesystem::path& file) {
    core::IniDocument ini = core::IniDocument::Parse(win::ReadTextFile(file).value_or(L""));
    ini.Set(L"00001", kMark, L"1");
    CHECK(win::WriteTextFileAtomic(file, ini.Serialize()));
}

inline bool IsMarked(const std::filesystem::path& file) {
    return win::ReadTextFile(file).value_or(L"").find(kMark) != std::wstring::npos;
}

// Whether a window that is not a child of another one is shown. IsWindowVisible asks the window of
// the desktop as well, which is visible only in the usual window station: in an OwnWindowStation it
// says no for every window.
inline bool IsShown(HWND window) {
    return (GetWindowLongW(window, GWL_STYLE) & WS_VISIBLE) != 0;
}

// Waits for a visible window of the class on the desktop of this thread, and gives null if none
// has come. Give the title too if the program may show others of the class.
inline HWND WaitForWindow(const wchar_t* className, const wchar_t* title = nullptr) {
    HWND found = nullptr;
    const bool shown = WaitUntil(
        [&] {
            found = FindWindowW(className, title);
            return found && IsShown(found);
        },
        kStartMs);
    return shown ? found : nullptr;
}

// Leaves pictures in the profile that no list names. Each has its own name in it.
inline void LeavePictures(const std::filesystem::path& profile,
                          std::initializer_list<const wchar_t*> names) {
    std::filesystem::create_directories(profile / L"images");
    for (const std::filesystem::path name : names) {
        test::WriteBytes(profile / L"images" / name, name.string());
    }
}

inline bool HasLeftPicture(const std::filesystem::path& profile,
                           const std::filesystem::path& name) {
    return test::ReadBytes(profile / L"images" / name) == name.string();
}

// Leaves thumbnails in the profile, of 40 by 40 pixels, that seem to have been
// made long ago.
inline void LeaveThumbnails(const std::filesystem::path& profile,
                            std::initializer_list<const wchar_t*> names) {
    std::filesystem::create_directories(profile / L"thumbs");
    render::ImageCodec codec;
    for (const wchar_t* name : names) {
        const auto thumb = profile / L"thumbs" / name;
        CHECK(codec.SaveJpeg(thumb, test::SolidPicture(40, 40, test::kRed)));
        std::filesystem::last_write_time(thumb, kLongAgo);
    }
}

// Whether the program has made the thumbnail since it was left. Asking for the
// time opens the file for a moment, just when the program may replace it. The
// program has to manage that, as it has when a virus scanner looks at the file.
inline bool IsMadeAgain(const std::filesystem::path& profile, const wchar_t* name) {
    std::error_code error;
    const auto time = std::filesystem::last_write_time(profile / L"thumbs" / name, error);
    return !error && time > kLongAgo;
}

inline SIZE ThumbnailSize(const std::filesystem::path& profile, const wchar_t* name) {
    render::ImageCodec codec;
    const render::DecodedImage thumb = codec.Decode(profile / L"thumbs" / name, 1000, {});
    return {thumb.fullWidth, thumb.fullHeight};
}

// The files as Explorer names them to a window on which they are dropped, and on the clipboard.
// Null if there is no memory for that.
inline HGLOBAL ListOfFiles(const std::vector<std::filesystem::path>& files, POINT at = {}) {
    std::wstring names;
    for (const std::filesystem::path& file : files) {
        names += file.native();
        names += L'\0';
    }
    // The memory is zeroed, and an empty name ends the list.
    const HGLOBAL memory =
        GlobalAlloc(GHND, sizeof(DROPFILES) + (names.size() + 1) * sizeof(wchar_t));
    auto* drop = memory ? static_cast<DROPFILES*>(GlobalLock(memory)) : nullptr;
    CHECK(drop != nullptr);
    if (!drop) {
        return nullptr;
    }
    drop->pFiles = sizeof(DROPFILES);
    drop->pt = at;
    drop->fWide = TRUE;
    std::ranges::copy(names, reinterpret_cast<wchar_t*>(drop + 1));
    GlobalUnlock(memory);
    return memory;
}

// Drops the files on the window, as Explorer does, at a point of its client area.
// Only a posted message brings the memory to the other process. The system
// then frees it here.
inline void DropFiles(HWND window, const std::vector<std::filesystem::path>& files, POINT at = {}) {
    const HGLOBAL memory = ListOfFiles(files, at);
    if (!memory) {
        return;
    }
    const bool posted =
        PostMessageW(window, WM_DROPFILES, reinterpret_cast<WPARAM>(memory), 0) != FALSE;
    CHECK(posted);
    if (!posted) {
        GlobalFree(memory);
    }
}

inline void DropFile(HWND window, const std::filesystem::path& file, POINT at = {}) {
    DropFiles(window, {file}, at);
}

// A black bitmap as a program puts it on the clipboard. Null if there is no memory for it.
inline HGLOBAL BlackBitmap(int width, int height) {
    const DWORD pixelBytes = static_cast<DWORD>(width) * height * 4;
    const HGLOBAL memory = GlobalAlloc(GHND, sizeof(BITMAPINFOHEADER) + pixelBytes);
    auto* header = memory ? static_cast<BITMAPINFOHEADER*>(GlobalLock(memory)) : nullptr;
    CHECK(header != nullptr);
    if (!header) {
        return nullptr;
    }
    header->biSize = sizeof(BITMAPINFOHEADER);
    header->biWidth = width;
    header->biHeight = height;
    header->biPlanes = 1;
    header->biBitCount = 32;
    header->biCompression = BI_RGB;
    header->biSizeImage = pixelBytes;
    GlobalUnlock(memory);
    return memory;
}

// Puts the memory on the clipboard, which owns it from then on. It asks for the station only so
// that no test can call it without one: the clipboard would be that of the person at the
// computer. Call it on the desktop of the test.
inline void Copy(const test::OwnWindowStation&, UINT format, HGLOBAL memory) {
    // Without a window that owns it, an emptied clipboard takes nothing.
    const HWND owner =
        CreateWindowExW(0, L"Static", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    bool copied = false;
    if (owner && memory && OpenClipboard(owner)) {
        copied = EmptyClipboard() && SetClipboardData(format, memory);
        CloseClipboard();
    }
    CHECK(copied);
    DestroyWindow(owner);
}

// Adds a photo by dropping its file on the Photo Manager. Once there is a main
// window, the log is no longer that of an earlier start.
inline void AddPhoto(const ProgramCopy& program, const HiddenDesktop& desktop,
                     const Process& running, const std::filesystem::path& file) {
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuPhotoManager, 0);
        const HWND manager = WaitForWindow(L"PolarPins.Sdi");
        CHECK(manager != nullptr);
        DropFile(manager, file);
    });
    CHECK(program.WaitForLog(L"Batch finished: 0 of 1 failed", running, kStartMs));
}

// A look that differs from the built-in one in everything but the caption.
inline core::PhotoStyle ChosenLook() {
    core::PhotoStyle look;
    look.frameWidth = 9;
    look.shadowWidth = 3;
    look.background = {255, 30, 160, 60};
    look.shadow = {255, 40, 40, 90};
    look.textColor = {255, 200, 0, 200};
    look.textAlign = core::TextAlign::Right;
    look.font.name = L"Tahoma";
    look.font.size = 14;
    look.font.italic = true;
    return look;
}

// Makes the look the default style of the profile, which may be a new one.
inline void SetDefaultStyle(const std::filesystem::path& profile, const core::PhotoStyle& look) {
    std::filesystem::create_directories(profile);
    core::AppOptions options = OptionsOf(profile);
    options.defaultStyle = look;
    CHECK(win::WriteTextFileAtomic(profile / L"options.ini",
                                   core::WriteOptions(options).Serialize()));
}

inline void SetStyleOfFirstPhoto(const std::filesystem::path& profile,
                                 const core::PhotoStyle& style) {
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    CHECK(!records.empty());
    if (!records.empty()) {
        records.front().style = style;
    }
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
}

// The center of the photo, in pixels of the screen.
inline void SetPlaceOfFirstPhoto(const std::filesystem::path& profile, double x, double y) {
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    REQUIRE(!records.empty());
    records.front().placement.centerX = x;
    records.front().placement.centerY = y;
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
}

inline void SetMonitorOfFirstPhoto(const std::filesystem::path& profile,
                                   const core::MonitorBounds& monitor) {
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    REQUIRE(!records.empty());
    records.front().monitor = monitor;
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
}

// Puts the sections of the list into the order of these photos. That is the order in which
// the Photo Manager shows them, and not the one in which they lie on the desktop.
inline void SetListOrder(const std::filesystem::path& profile,
                         const std::vector<core::PhotoId>& order) {
    const std::vector<core::PhotoRecord> records = core::OrderByList(PhotosOf(profile), order);
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
}

// The photos in the order of the sections of the list.
inline std::vector<core::PhotoId> ListOrderOf(const std::filesystem::path& profile) {
    return core::ListOrderOf(PhotosOf(profile));
}

// Gives the photo with the number the style, and leaves the sections in their order.
inline void SetStyleOfPhoto(const std::filesystem::path& profile, core::PhotoId id,
                            const core::PhotoStyle& style) {
    std::vector<core::PhotoRecord> records = PhotosOf(profile);
    const std::vector<core::PhotoId> order = core::ListOrderOf(records);
    for (core::PhotoRecord& record : records) {
        if (record.id == id) {
            record.style = style;
        }
    }
    records = core::OrderByList(std::move(records), order);
    CHECK(win::WriteTextFileAtomic(profile / L"photos.ini",
                                   core::WritePhotoRecords(records).Serialize()));
}

// The style of the photo with the number, as the profile has it.
inline core::PhotoStyle StyleOfPhoto(const std::filesystem::path& profile, core::PhotoId id) {
    for (const core::PhotoRecord& photo : PhotosOf(profile)) {
        if (photo.id == id) {
            return photo.style;
        }
    }
    CHECK_FOR(false, std::to_wstring(id));
    return {};
}

// The angle of the photo with the number, as the profile has it.
inline float AngleOfPhoto(const std::filesystem::path& profile, core::PhotoId id) {
    for (const core::PhotoRecord& photo : PhotosOf(profile)) {
        if (photo.id == id) {
            return photo.placement.angle;
        }
    }
    CHECK_FOR(false, std::to_wstring(id));
    return -1;
}

inline std::filesystem::path MakeSourcePicture(const ScratchFolder& folder, const wchar_t* name) {
    const auto source = folder / name;
    render::ImageCodec codec;
    CHECK(codec.SaveJpeg(source, test::SolidPicture(120, 160, test::kGreen)));
    return source;
}

// How often the program has written the text into its log.
inline int TimesInLog(const ProgramCopy& program, std::wstring_view text) {
    const std::wstring log = program.Log();
    int times = 0;
    for (size_t at = log.find(text); at != std::wstring::npos;
         at = log.find(text, at + text.size())) {
        ++times;
    }
    return times;
}

// Presses buttons of a window of the program, one after another, and waits
// until the window has closed.
inline void PressButtons(HWND window, std::initializer_list<WPARAM> buttons) {
    for (const WPARAM button : buttons) {
        PostMessageW(window, WM_COMMAND, button,
                     reinterpret_cast<LPARAM>(GetDlgItem(window, static_cast<int>(button))));
    }
    CHECK(WaitUntil([&] { return !IsWindow(window) || !IsShown(window); }, kStartMs));
}

// The control of a window of the program that has this text, wherever it is inside the window.
inline HWND ControlWithText(HWND window, std::wstring_view text) {
    struct Search {
        std::wstring_view text;
        HWND found;
    } search{text, nullptr};
    EnumChildWindows(
        window,
        [](HWND child, LPARAM data) -> BOOL {
            auto& wanted = *reinterpret_cast<Search*>(data);
            wchar_t caption[128]{};
            SendMessageTimeoutW(child, WM_GETTEXT, std::size(caption),
                                reinterpret_cast<LPARAM>(caption), SMTO_ABORTIFHUNG, kStartMs,
                                nullptr);
            if (caption != wanted.text) {
                return TRUE;
            }
            wanted.found = child;
            return FALSE;
        },
        reinterpret_cast<LPARAM>(&search));
    return search.found;
}

// Opens the window of the default style, as the menu of the tray icon does,
// and presses its buttons.
inline void UseDefaultStyleWindow(const HiddenDesktop& desktop,
                                  std::initializer_list<WPARAM> buttons) {
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage,
                     kMenuDefaultStyle, 0);
        const HWND window = WaitForWindow(kDialogClass, L"Default photo style");
        CHECK(window != nullptr);
        PressButtons(window, buttons);
    });
}

// Whether the Photo Manager has so many photos, and each of them is on the desk by now. Those
// that are still loading have their tiles already, but do not let themselves be selected.
inline bool HasLoadedPhotos(HWND manager, int photos) {
    const HWND list = FindWindowExW(manager, nullptr, WC_LISTVIEWW, nullptr);
    SendMessageW(manager, WM_COMMAND, ui::PhotoManagerWindow::kCmdSelectAll, 0);
    return list && SendMessageW(list, LVM_GETITEMCOUNT, 0, 0) == photos &&
           SendMessageW(list, LVM_GETSELECTEDCOUNT, 0, 0) == photos;
}

// A point on the first tile of the Photo Manager, in the pixels of the
// manager's client area, once the list has a tile. The program is aware of
// the scale of the screen and these tests are not, so the places are asked
// for as the program would ask.
inline POINT FirstTileOf(HWND manager) {
    const DPI_AWARENESS_CONTEXT before =
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const HWND list = FindWindowExW(manager, nullptr, WC_LISTVIEWW, nullptr);
    CHECK(list != nullptr);
    CHECK(WaitUntil([&] { return SendMessageW(list, LVM_GETITEMCOUNT, 0, 0) > 0; }, kStartMs));
    RECT place{};
    GetWindowRect(list, &place);
    POINT at{place.left, place.top};
    ScreenToClient(manager, &at);
    // The picture of a tile is in the middle of its width, and at its top.
    const LRESULT spacing = SendMessageW(list, LVM_GETITEMSPACING, FALSE, 0);
    at.x += LOWORD(spacing) / 2;
    at.y += HIWORD(spacing) / 3;
    SetThreadDpiAwarenessContext(before);
    return at;
}

// Saves the files of the profile as a program with this format version would.
inline void SetFormatVersion(const std::filesystem::path& file, int version) {
    const auto text = win::ReadTextFile(file);
    CHECK(text.has_value());
    core::IniDocument ini = core::IniDocument::Parse(text.value_or(L""));
    ini.Set(L"Format", L"Version", std::to_wstring(version));
    CHECK(win::WriteTextFileAtomic(file, ini.Serialize()));
}

}  // namespace polarpins::smoke
