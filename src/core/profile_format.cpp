// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/profile_format.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <format>
#include <unordered_set>

#include "core/geometry.hpp"
#include "core/photo_style.hpp"
#include "core/profile_backup.hpp"
#include "core/recent_colors.hpp"

namespace polarpins::core {
namespace {

constexpr wchar_t kFormatSection[] = L"Format";
constexpr wchar_t kDefaultStyleSection[] = L"DefaultStyle";
constexpr int kMinPhotoIdDigits = 5;
constexpr int kMaxPhotoIdDigits = 9;  // more may not fit a PhotoId
constexpr PhotoId kMaxPhotoId = 999'999'999;
// Many more than there are new photos before the profile is opened again.
constexpr PhotoId kClearPhotoIds = 1'000'000;

// No number of a profile comes near it: not a position or a size in pixels, nor the counter of the
// photos, which ends at kMaxPhotoId. Every number within it fits an int and a float, so a larger
// one, as in a damaged file, counts as missing. A float would have made it infinite.
constexpr double kLargestNumber = 1e9;
static_assert(kLargestNumber >= kMaxPhotoId);

bool IsUsable(double value) {
    return std::isfinite(value) && std::abs(value) <= kLargestNumber;
}

double ParseNumber(const std::wstring& text, double fallback) {
    std::wstring normalized = text;
    std::ranges::replace(normalized, L',', L'.');
    wchar_t* end = nullptr;
    const double value = std::wcstod(normalized.c_str(), &end);
    return end == normalized.c_str() || !IsUsable(value) ? fallback : value;
}

double ReadNumber(const IniDocument& ini, std::wstring_view section, std::wstring_view key,
                  double fallback) {
    const std::wstring* value = ini.Find(section, key);
    return value ? ParseNumber(*value, fallback) : fallback;
}

float ReadFloat(const IniDocument& ini, std::wstring_view section, std::wstring_view key,
                float fallback) {
    return static_cast<float>(ReadNumber(ini, section, key, fallback));
}

int ReadInt(const IniDocument& ini, std::wstring_view section, std::wstring_view key,
            int fallback) {
    return static_cast<int>(std::lround(ReadNumber(ini, section, key, fallback)));
}

bool ReadBool(const IniDocument& ini, std::wstring_view section, std::wstring_view key,
              bool fallback) {
    return ReadInt(ini, section, key, fallback ? 1 : 0) != 0;
}

std::wstring ReadString(const IniDocument& ini, std::wstring_view section, std::wstring_view key,
                        const std::wstring& fallback) {
    const std::wstring* value = ini.Find(section, key);
    return value ? *value : fallback;
}

// None if one of the numbers cannot be used, so that the value as a whole counts as missing.
std::vector<double> ParseNumbers(const std::wstring& text) {
    std::vector<double> numbers;
    const wchar_t* cursor = text.c_str();
    while (*cursor) {
        wchar_t* end = nullptr;
        const double value = std::wcstod(cursor, &end);
        if (end == cursor) {
            break;
        }
        if (!IsUsable(value)) {
            return {};
        }
        numbers.push_back(value);
        cursor = end;
    }
    return numbers;
}

std::uint8_t ToByte(double value) {
    return static_cast<std::uint8_t>(std::clamp(static_cast<int>(value), 0, 255));
}

// "R G B", or "A R G B" when the color is not opaque.
Color ReadColor(const IniDocument& ini, std::wstring_view section, std::wstring_view key,
                Color fallback) {
    const std::wstring* value = ini.Find(section, key);
    if (!value) {
        return fallback;
    }
    const std::vector<double> parts = ParseNumbers(*value);
    if (parts.size() == 3) {
        return {fallback.a, ToByte(parts[0]), ToByte(parts[1]), ToByte(parts[2])};
    }
    if (parts.size() == 4) {
        return {ToByte(parts[0]), ToByte(parts[1]), ToByte(parts[2]), ToByte(parts[3])};
    }
    return fallback;
}

std::wstring ColorText(Color color) {
    if (color.a < 255) {
        return std::format(L"{} {} {} {}", color.a, color.r, color.g, color.b);
    }
    return std::format(L"{} {} {}", color.r, color.g, color.b);
}

CropRatio ReadCrop(const IniDocument& ini, std::wstring_view section) {
    const std::wstring* value = ini.Find(section, L"CropRatio");
    if (!value) {
        return {};
    }
    const std::vector<double> parts = ParseNumbers(*value);
    if (parts.size() != 4) {
        return {};
    }
    return {static_cast<float>(parts[0]), static_cast<float>(parts[1]),
            static_cast<float>(parts[2]), static_cast<float>(parts[3])};
}

// A file names each of its keys once, in a function that describes a part of it and takes one of
// the two directions below. So a value is read from the key that it is written to.

// From a file to the program. A key that the file lacks, or with a value that cannot be used,
// leaves the value as it is, which is the built-in one.
class FromFile {
public:
    explicit FromFile(const IniDocument& ini) : ini_(ini) {}

    void Flag(std::wstring_view section, std::wstring_view key, bool& value) const {
        value = ReadBool(ini_, section, key, value);
    }

    void Number(std::wstring_view section, std::wstring_view key, int& value) const {
        value = ReadInt(ini_, section, key, value);
    }

    // A number that the user chooses within limits: a file may have any.
    void NumberWithin(std::wstring_view section, std::wstring_view key, int& value, int least,
                      int most) const {
        value = std::clamp(ReadInt(ini_, section, key, value), least, most);
    }

    void Text(std::wstring_view section, std::wstring_view key, std::wstring& value) const {
        value = ReadString(ini_, section, key, value);
    }

    // One of several, which the file has as a number. `from` says which one a number is, also a
    // number that none of them has.
    template <typename Choice, typename From>
    void OneOf(std::wstring_view section, std::wstring_view key, Choice& value, From from) const {
        value = from(ReadInt(ini_, section, key, static_cast<int>(value)));
    }

    void OneColor(std::wstring_view section, std::wstring_view key, Color& value) const {
        value = ReadColor(ini_, section, key, value);
    }

    void ColorList(std::wstring_view section, std::wstring_view key,
                   std::vector<Color>& value) const {
        value = ParseColorList(ReadString(ini_, section, key, {}));
    }

private:
    const IniDocument& ini_;
};

// From the program to a file.
class ToFile {
public:
    explicit ToFile(IniDocument& ini) : ini_(ini) {}

    void Flag(std::wstring_view section, std::wstring_view key, bool value) {
        ini_.Set(section, key, value ? L"1" : L"0");
    }

    void Number(std::wstring_view section, std::wstring_view key, int value) {
        ini_.Set(section, key, std::to_wstring(value));
    }

    void NumberWithin(std::wstring_view section, std::wstring_view key, int value, int, int) {
        Number(section, key, value);
    }

    void Text(std::wstring_view section, std::wstring_view key, const std::wstring& value) {
        ini_.Set(section, key, value);
    }

    template <typename Choice, typename From>
    void OneOf(std::wstring_view section, std::wstring_view key, Choice value, From) {
        Number(section, key, static_cast<int>(value));
    }

    void OneColor(std::wstring_view section, std::wstring_view key, Color value) {
        ini_.Set(section, key, ColorText(value));
    }

    void ColorList(std::wstring_view section, std::wstring_view key,
                   const std::vector<Color>& value) {
        ini_.Set(section, key, FormatColorList(value));
    }

private:
    IniDocument& ini_;
};

TextAlign TextAlignFrom(int value) {
    return static_cast<TextAlign>(std::clamp(value, 0, 2));
}

// The default style has the keys of a photo's look, and no caption among them.
enum class StyleKeys { OfPhoto, OfDefaultStyle };

// The keys of a look in the order of the file, each with the part of the look that it holds.
// `file` is one of the two directions, and `style` is const for the one that writes.
template <typename File, typename Style>
void DescribeStyle(File& file, std::wstring_view section, Style& style, StyleKeys keys) {
    // The limits are those of the sliders in the properties window, from photo_style.hpp.
    file.NumberWithin(section, L"Properties.Frame.Width", style.frameWidth, kMinFrameWidth,
                      kMaxFrameWidth);
    file.OneColor(section, L"Properties.Frame.Color", style.background);
    file.NumberWithin(section, L"Properties.Shadow.Width", style.shadowWidth, kMinShadowWidth,
                      kMaxShadowWidth);
    file.OneColor(section, L"Properties.Shadow.Color", style.shadow);
    if (keys == StyleKeys::OfPhoto) {
        file.Text(section, L"Properties.Text", style.text);
    }
    file.OneOf(section, L"Properties.TextAlign", style.textAlign, &TextAlignFrom);
    file.Text(section, L"Properties.Font.Name", style.font.name);
    file.NumberWithin(section, L"Properties.Font.Size", style.font.size, kMinFontSize,
                      kMaxFontSize);
    file.OneColor(section, L"Properties.Font.Color", style.textColor);
    file.Flag(section, L"Properties.Font.Bold", style.font.bold);
    file.Flag(section, L"Properties.Font.Italic", style.font.italic);
    file.Flag(section, L"Properties.Font.Underline", style.font.underline);
    file.Flag(section, L"Properties.Font.Strikeout", style.font.strikeout);
}

PhotoStyle ReadStyle(const IniDocument& ini, std::wstring_view section) {
    PhotoStyle style;
    const FromFile file(ini);
    DescribeStyle(file, section, style, StyleKeys::OfPhoto);
    return style;
}

void WriteStyle(IniDocument& ini, std::wstring_view section, const PhotoStyle& style) {
    ToFile file(ini);
    DescribeStyle(file, section, style, StyleKeys::OfPhoto);
}

// The keys of options.ini in the order of the file, each with the option that it holds. `file` is
// one of the two directions, and `o` is const for the one that writes.
template <typename File, typename Options>
void DescribeOptions(File& file, Options& o) {
    file.Text(L"Program", L"Language", o.settings.language);
    file.OneOf(L"Program", L"AutoStart", o.settings.autoStart, &AutoStartModeFrom);
    file.Flag(L"Program", L"SystemAccentColor", o.settings.systemAccentColor);
    file.Number(L"Photos", L"IdCounter", o.photoIdCounter);
    file.Flag(L"Photos", L"NaturalShuffling", o.settings.naturalShuffling);
    file.Flag(L"Photos", L"AdaptToResolution", o.settings.adaptToResolution);
    file.Flag(L"Photos", L"BringForward", o.settings.bringForward);
    file.Flag(L"Photos", L"Locked", o.photosLocked);
    file.Flag(L"Photos", L"TexturedBackground", o.texturedBackground);
    file.Flag(L"Photos", L"ConfirmDelete", o.settings.confirmDelete);
    file.Number(L"PhotoManager", L"Width", o.photoManager.width);
    file.Number(L"PhotoManager", L"Height", o.photoManager.height);
    file.Flag(L"PhotoManager", L"Maximized", o.photoManager.maximized);
    file.Number(L"PhotoManager", L"ThumbSize", o.settings.photoManager.thumbSizeIndex);
    file.Flag(L"PhotoManager", L"Reordering", o.settings.photoManager.reordering);
    file.Flag(L"PhotoManager", L"Dropping", o.settings.photoManager.dropping);
    file.Flag(L"PhotoManager", L"BringForward", o.settings.photoManager.bringForward);
    file.Flag(L"CropBoard", L"AutoClose", o.settings.cropBoard.autoClose);
    file.OneOf(L"CropBoard", L"MouseWheelAction", o.settings.cropBoard.wheelAction,
               &CropWheelActionFrom);
    file.OneOf(L"CropBoard", L"Grid", o.settings.cropBoard.grid, &CropGridFrom);
    file.Number(L"HelpBrowser", L"Width", o.help.width);
    file.Number(L"HelpBrowser", L"Height", o.help.height);
    file.Flag(L"HelpBrowser", L"Maximized", o.help.maximized);
    file.Number(L"HelpBrowser", L"SplitterPos", o.help.splitter);
    file.Flag(L"OptionEditor", L"Section.Program.Collapsed", o.optionsCollapsed.program);
    file.Flag(L"OptionEditor", L"Section.Photos.Collapsed", o.optionsCollapsed.photos);
    file.Flag(L"OptionEditor", L"Section.PhotoManager.Collapsed", o.optionsCollapsed.photoManager);
    file.Flag(L"OptionEditor", L"Section.CropBoard.Collapsed", o.optionsCollapsed.cropBoard);
    file.ColorList(L"ColorChooser", L"Recent", o.recentColors);
    // A profile from before the default style has the built-in look for it.
    DescribeStyle(file, kDefaultStyleSection, o.defaultStyle, StyleKeys::OfDefaultStyle);
}

// `SideLength` in the file is the side of a photo with its shadow, as every version has
// written it. The program itself counts the side without the shadow, so that another shadow
// leaves the photo as large as it is. The file keeps its meaning: an older program still shows
// the photos at their size, and the photos of an older profile stay as large as they were.
float SideLengthInFile(const PhotoRecord& record) {
    return record.placement.sideLength + static_cast<float>(record.style.shadowWidth);
}

// The program joins the name of a picture to the folder of the pictures. With a path in it, the
// name would be a file anywhere: one that the program then shows, replaces when the picture is
// turned, packs into a backup and removes with the photo. The name of a device, such as COM1.jpg,
// would be that device. A list that someone else has made can have such a name. It counts as
// missing, as in a damaged file, and the photo stays.
std::wstring ReadPictureName(const IniDocument& ini, const std::wstring& section) {
    const std::wstring* name = ini.Find(section, L"Picture");
    return name && IsPlainFileName(*name) ? *name : section + L".bmp";
}

void SortByOrder(std::vector<PhotoRecord>& records) {
    std::ranges::stable_sort(
        records, [](const PhotoRecord& a, const PhotoRecord& b) { return a.order < b.order; });
}

}  // namespace

std::wstring PhotoIdString(PhotoId id) {
    return std::format(L"{:05}", id);
}

bool IsPhotoIdString(std::wstring_view text) {
    return text.size() >= kMinPhotoIdDigits && text.size() <= kMaxPhotoIdDigits &&
           std::ranges::all_of(text, [](wchar_t c) { return c >= L'0' && c <= L'9'; });
}

std::wstring ProfilePictureName(PhotoId id, const std::filesystem::path& source) {
    std::wstring extension = source.extension().wstring();
    std::ranges::transform(extension, extension.begin(),
                           [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return PhotoIdString(id) + extension;
}

std::wstring NumberedPictureName(const std::filesystem::path& name, int number) {
    std::wstring stem = name.stem().wstring();
    const size_t dash = stem.find_last_not_of(L"0123456789");
    if (dash != std::wstring::npos && dash > 0 && dash + 1 < stem.size() && stem[dash] == L'-') {
        stem.resize(dash);
    }
    return std::format(L"{}-{}{}", stem, number, name.extension().wstring());
}

std::optional<PhotoId> PhotoIdOfPicture(std::wstring_view name) {
    const std::wstring_view digits = name.substr(0, name.find_first_not_of(L"0123456789"));
    if (!IsPhotoIdString(digits)) {
        return std::nullopt;
    }
    return std::stoi(std::wstring(digits));
}

PhotoId IdCounterClearOf(PhotoId counter, std::vector<PhotoId> taken) {
    std::ranges::sort(taken);
    for (const PhotoId id : taken) {
        if (id >= kMaxPhotoId || id - counter >= kClearPhotoIds) {
            break;
        }
        counter = std::max(counter, id + 1);
    }
    return counter;
}

int DisplaySideFor(const PhotoRecord& record, std::span<const MonitorBounds> monitors,
                   bool adaptToResolution) {
    // The monitor and the side that a window gives the photo, not those that a file may have.
    const MonitorBounds monitor =
        ChooseMonitor(record.monitor, record.placement.centerX, record.placement.centerY, monitors);
    const float side =
        AdaptPlacement(record.placement, record.monitor, monitor, adaptToResolution).sideLength;
    const double scale = monitor.IsValid() ? monitor.scale : 1.0;
    // A photo that keeps the monitor of its record may have one that is no screen: of a list,
    // within the limits of CouldBeAScreen, or of a record that was not read from a file.
    return static_cast<int>(
        std::clamp(std::ceil(side * scale), 1.0, static_cast<double>(kLargestDisplaySide)));
}

int DisplaySideFor(const PhotoRecord& record) {
    return DisplaySideFor(record, {}, false);
}

int ProfileFormatVersionOf(const IniDocument& ini) {
    return ReadInt(ini, kFormatSection, L"Version", 0);
}

bool IsNameInProfile(std::wstring_view name) {
    // The lists have company: the copy of the last start, and a file that is being written.
    const auto isList = [name](std::wstring_view list) {
        return EqualsIgnoreCase(name.substr(0, list.size()), list) &&
               (name.size() == list.size() || name[list.size()] == L'.');
    };
    constexpr std::array<std::wstring_view, 4> kFolders{kImagesFolder, kThumbsFolder,
                                                        kLanguagesFolder, kRestoreFolder};
    return isList(kOptionsFile) || isList(kPhotosFile) || EqualsIgnoreCase(name, kLogFile) ||
           std::ranges::any_of(kFolders, [name](std::wstring_view folder) {
               return EqualsIgnoreCase(name, folder);
           });
}

bool IsFromNewerVersion(const IniDocument& ini) {
    return ProfileFormatVersionOf(ini) > kProfileFormatVersion;
}

bool IsPhotoList(const IniDocument& ini) {
    const auto& sections = ini.SectionNames();
    return ProfileFormatVersionOf(ini) > 0 ||
           std::ranges::any_of(
               sections, [](const std::wstring& section) { return IsPhotoIdString(section); });
}

AutoStartMode AutoStartModeFrom(int value) {
    switch (value) {
        case static_cast<int>(AutoStartMode::Always):
            return AutoStartMode::Always;
        case static_cast<int>(AutoStartMode::Smart):
            return AutoStartMode::Smart;
        default:
            return AutoStartMode::Off;
    }
}

AppOptions ReadOptions(const IniDocument& ini) {
    AppOptions o;
    const FromFile file(ini);
    DescribeOptions(file, o);
    // It is the number of the next photo, and no photo has one below 1.
    o.photoIdCounter = std::max(o.photoIdCounter, 1);
    return o;
}

IniDocument WriteOptions(const AppOptions& o) {
    IniDocument ini;
    ini.Set(kFormatSection, L"Version", std::to_wstring(kProfileFormatVersion));
    ToFile file(ini);
    DescribeOptions(file, o);
    return ini;
}

std::vector<PhotoRecord> ReadPhotoRecords(const IniDocument& ini) {
    std::vector<PhotoRecord> records;
    std::unordered_set<PhotoId> ids;
    for (const std::wstring& section : ini.SectionNames()) {
        if (!IsPhotoIdString(section)) {
            continue;
        }
        const PhotoId id = std::stoi(section);
        // [00001] and [00000001] give one number. The program finds a photo by its number, so
        // only the first of them is read.
        if (!ids.insert(id).second) {
            continue;
        }
        PhotoRecord record;
        record.id = id;
        record.listIndex = static_cast<int>(records.size());
        record.pictureFile = ReadPictureName(ini, section);
        record.order = ReadInt(ini, section, L"OrderNum", record.order);
        record.placement.angle = NormalizeAngle(ReadFloat(ini, section, L"Angle", 0));
        record.placement.centerX = ReadNumber(ini, section, L"Position.X", 0);
        record.placement.centerY = ReadNumber(ini, section, L"Position.Y", 0);
        record.monitor.x = ReadInt(ini, section, L"ScreenBounds.X", 0);
        record.monitor.y = ReadInt(ini, section, L"ScreenBounds.Y", 0);
        record.monitor.width = ReadInt(ini, section, L"ScreenBounds.Width", 0);
        record.monitor.height = ReadInt(ini, section, L"ScreenBounds.Height", 0);
        record.monitor.scale = ReadFloat(ini, section, L"ScreenBounds.Scale", 1);
        record.monitor.device = ReadString(ini, section, L"ScreenBounds.Device", L"");
        // The place and the size of the photo are reckoned from this monitor to the one that
        // shows it. With numbers that no screen has, as a list that someone else has made can
        // have them, the photo would go where nobody finds it. It has no monitor then, and
        // takes the one that it lies on.
        if (!CouldBeAScreen(record.monitor)) {
            record.monitor = {};
        }
        record.crop = ReadCrop(ini, section);
        record.style = ReadStyle(ini, section);
        record.placement.sideLength =
            ReadFloat(ini, section, L"SideLength", SideLengthInFile(record)) -
            static_cast<float>(record.style.shadowWidth);
        records.push_back(std::move(record));
    }
    SortByOrder(records);
    return records;
}

IniDocument WritePhotoRecords(std::span<const PhotoRecord> records) {
    IniDocument ini;
    ini.Set(kFormatSection, L"Version", std::to_wstring(kProfileFormatVersion));
    for (const PhotoRecord& record : records) {
        const std::wstring section = PhotoIdString(record.id);
        ini.Set(section, L"Picture", record.pictureFile);
        ini.Set(section, L"SideLength", std::format(L"{}", SideLengthInFile(record)));
        ini.Set(section, L"Angle", std::format(L"{}", record.placement.angle));
        ini.Set(section, L"OrderNum", std::to_wstring(record.order));
        ini.Set(section, L"Position.X", std::format(L"{}", record.placement.centerX));
        ini.Set(section, L"Position.Y", std::format(L"{}", record.placement.centerY));
        ini.Set(section, L"ScreenBounds.X", std::to_wstring(record.monitor.x));
        ini.Set(section, L"ScreenBounds.Y", std::to_wstring(record.monitor.y));
        ini.Set(section, L"ScreenBounds.Width", std::to_wstring(record.monitor.width));
        ini.Set(section, L"ScreenBounds.Height", std::to_wstring(record.monitor.height));
        ini.Set(section, L"ScreenBounds.Scale", std::format(L"{}", record.monitor.scale));
        // An older version does not read the name, and saves the file without it.
        if (!record.monitor.device.empty()) {
            ini.Set(section, L"ScreenBounds.Device", record.monitor.device);
        }
        ini.Set(section, L"CropRatio",
                std::format(L"{} {} {} {}", record.crop.x, record.crop.y, record.crop.width,
                            record.crop.height));
        WriteStyle(ini, section, record.style);
    }
    return ini;
}

}  // namespace polarpins::core
