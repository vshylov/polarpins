// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/crop_view.hpp"
#include "core/ini_document.hpp"
#include "core/photo.hpp"
#include "core/placement.hpp"

namespace polarpins::core {

// Written to the format section of both files. A file without the section is
// not one of this program, and one with a larger version is of a newer one.
inline constexpr int kProfileFormatVersion = 2;

// What the folder of a profile has in it.
inline constexpr wchar_t kOptionsFile[] = L"options.ini";
inline constexpr wchar_t kPhotosFile[] = L"photos.ini";
inline constexpr wchar_t kImagesFolder[] = L"images";
inline constexpr wchar_t kThumbsFolder[] = L"thumbs";
inline constexpr wchar_t kLanguagesFolder[] = L"languages";
inline constexpr wchar_t kPhotosBackupFile[] = L"photos.ini.bak";  // the list at the last start
inline constexpr wchar_t kRestoreFolder[] = L"restore";            // a backup being restored
inline constexpr wchar_t kLogFile[] = L"PolarPins.log";            // of the last start

// Whether the program itself makes a file or a folder of this name in the folder of a profile.
bool IsNameInProfile(std::wstring_view name);

struct PhotoRecord {
    PhotoId id = 0;
    std::wstring pictureFile;  // file name inside the profile's images folder
    int order = -1;            // on the desktop, 0 is the bottom photo
    int listIndex = -1;        // position of the section in photos.ini, the Photo Manager's order
    PhotoPlacement placement;
    PhotoStyle style;
    CropRatio crop;
    MonitorBounds monitor;
};

// When Polar Pins starts with Windows. The values are those of the profile.
enum class AutoStartMode { Off = 0, Always = 1, Smart = 2 };

// A value from the profile, with one it does not know read as Off.
AutoStartMode AutoStartModeFrom(int value);

// Settings of the Photo Manager that the user can change from its window or from Options.
struct ManagerOptions {
    bool reordering = true;
    bool dropping = false;
    bool bringForward = false;
    int thumbSizeIndex = 3;

    bool operator==(const ManagerOptions&) const = default;
};

// The size of the Photo Manager's window, as it was left.
struct PhotoManagerState {
    int width = 620;
    int height = 460;
    bool maximized = false;

    bool operator==(const PhotoManagerState&) const = default;
};

// Settings of the Crop Board, shared by every open board.
struct CropBoardOptions {
    bool autoClose = true;
    CropWheelAction wheelAction = CropWheelAction::Zoom;
    CropGrid grid = CropGrid::Off;

    bool operator==(const CropBoardOptions&) const = default;
};

// The size of the help window, in logical pixels.
struct HelpGeometry {
    int width = 750;
    int height = 560;
    bool maximized = false;
    int splitter = 280;

    bool operator==(const HelpGeometry&) const = default;
};

// Which sections of the Settings window are collapsed.
struct OptionsCollapsed {
    bool program = false;
    bool photos = false;
    bool photoManager = false;
    bool cropBoard = false;

    bool operator==(const OptionsCollapsed&) const = default;
};

// What the Settings window shows, and what its OK button sets, all of it at once. The Photo
// Manager and the Crop Board change their parts from their own menus as well, and the question
// before a photo is deleted can be turned off where it is asked.
struct Settings {
    std::wstring language;
    AutoStartMode autoStart = AutoStartMode::Off;
    bool systemAccentColor = false;
    bool naturalShuffling = true;
    bool adaptToResolution = true;
    bool bringForward = true;
    bool confirmDelete = true;
    ManagerOptions photoManager;
    CropBoardOptions cropBoard;

    bool operator==(const Settings&) const = default;
};

// What options.ini holds: the settings, and what the program remembers by itself.
struct AppOptions {
    Settings settings;
    int photoIdCounter = 1;
    bool photosLocked = false;
    bool texturedBackground = true;
    PhotoManagerState photoManager;
    HelpGeometry help;
    OptionsCollapsed optionsCollapsed;
    // The colors chosen lately in the color chooser, the latest first.
    std::vector<Color> recentColors;
    // The look of a photo that is added by itself, and what the Defaults button
    // gives a photo. It has no caption. Photos that are there do not follow it.
    PhotoStyle defaultStyle;

    bool operator==(const AppOptions&) const = default;
};

std::wstring PhotoIdString(PhotoId id);
bool IsPhotoIdString(std::wstring_view text);

// The name of a photo's picture in the profile: its id with the source's
// extension in lower case.
std::wstring ProfilePictureName(PhotoId id, const std::filesystem::path& source);

// The same name with a number, such as 00001-2.jpg, which takes the place of
// the one that the name may have.
std::wstring NumberedPictureName(const std::filesystem::path& name, int number);

// The id of the photo that a file among the pictures is named after, as both
// functions above name them. Nothing if the name does not begin with an id.
std::optional<PhotoId> PhotoIdOfPicture(std::wstring_view name);

// The counter, moved on if need be so that neither its id nor any of the many
// after it is taken. An id that is taken far above it changes nothing: a
// single file could otherwise use up the ids, and a photo with a longer one
// is not read from the profile again.
PhotoId IdCounterClearOf(PhotoId counter, std::vector<PhotoId> taken);

// No screen shows a photo with a longer side than this, in physical pixels. A photo is at most
// a third of the shorter side of its monitor, which would have 12288 pixels.
inline constexpr int kLargestDisplaySide = 4096;

// The longer side that the photo's picture needs on its monitor, in physical pixels. A picture
// is decoded for it before a window has given the photo a monitor and a size that the monitor
// allows, and the record may be that of a file with numbers that no photo has. So this is the
// side of the photo on the one of the monitors that a window gives it, at the size for it
// (ChooseMonitor and AdaptPlacement). Without monitors, and while nobody is connected to the
// session, a photo keeps the monitor of its record, which may be larger than any screen that
// there is: the side is one pixel at least and kLargestDisplaySide at most. A window that
// needs more pixels than it got asks for them.
int DisplaySideFor(const PhotoRecord& record, std::span<const MonitorBounds> monitors,
                   bool adaptToResolution);

// The same for a photo that is on its monitor already, as that of a window is.
int DisplaySideFor(const PhotoRecord& record);

AppOptions ReadOptions(const IniDocument& ini);
IniDocument WriteOptions(const AppOptions& options);

// The version in the format section, or 0 without one.
int ProfileFormatVersionOf(const IniDocument& ini);

// Whether a newer version of the program has saved the file. This one would
// lose what it does not know.
bool IsFromNewerVersion(const IniDocument& ini);

// Whether the file is a list of photos, which may be empty. One that has
// neither a version nor a photo is damaged, or something else altogether.
bool IsPhotoList(const IniDocument& ini);

// Records come back sorted from the bottom photo to the top one. The picture of each has the
// name of a file and nothing more (IsPlainFileName): a name with a path, or that of a device,
// counts as missing.
std::vector<PhotoRecord> ReadPhotoRecords(const IniDocument& ini);
IniDocument WritePhotoRecords(std::span<const PhotoRecord> records);

}  // namespace polarpins::core
