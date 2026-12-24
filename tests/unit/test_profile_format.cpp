// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "core/ini_document.hpp"
#include "core/photo_style.hpp"
#include "core/profile_backup.hpp"
#include "core/profile_format.hpp"
#include "test_framework.hpp"
#include "time_by_length.hpp"

using namespace polarpins::core;
using namespace polarpins::test;

namespace {

// How long a list of so many photos takes to save and to read, the shortest
// of three times.
std::chrono::steady_clock::duration TimeToSaveAndRead(int photos) {
    std::vector<PhotoRecord> records(static_cast<size_t>(photos));
    for (size_t i = 0; i < records.size(); ++i) {
        records[i].id = static_cast<PhotoId>(i + 1);
        records[i].order = static_cast<int>(i);
        records[i].pictureFile = PhotoIdString(records[i].id) + L".jpg";
    }
    auto shortest = std::chrono::steady_clock::duration::max();
    for (int run = 0; run < 3; ++run) {
        const auto started = std::chrono::steady_clock::now();
        const std::wstring text = WritePhotoRecords(records).Serialize();
        const size_t read = ReadPhotoRecords(IniDocument::Parse(text)).size();
        shortest = std::min(shortest, std::chrono::steady_clock::now() - started);
        CHECK(read == records.size());
    }
    return shortest;
}

// A look with another value than the built-in one for every key that a look has in a file.
PhotoStyle LookWithEveryValueChanged() {
    PhotoStyle style;
    style.frameWidth = 9;
    style.shadowWidth = 3;
    style.background = {255, 250, 240, 200};
    style.shadow = {128, 40, 20, 0};
    style.textColor = {255, 90, 60, 30};
    style.textAlign = TextAlign::Left;
    style.font = {L"Georgia", 17, true, true, true, true};
    return style;
}

// Options with another value than the built-in one for every key of their file.
AppOptions OptionsWithEveryValueChanged() {
    AppOptions options;
    options.settings.language = L"russian";
    options.settings.autoStart = AutoStartMode::Smart;
    options.settings.systemAccentColor = true;
    options.photoIdCounter = 110;
    options.settings.naturalShuffling = false;
    options.settings.adaptToResolution = false;
    options.settings.bringForward = false;
    options.photosLocked = true;
    options.texturedBackground = false;
    options.settings.confirmDelete = false;
    options.photoManager.width = 991;
    options.photoManager.height = 707;
    options.photoManager.maximized = true;
    options.settings.photoManager.thumbSizeIndex = 5;
    options.settings.photoManager.reordering = false;
    options.settings.photoManager.dropping = true;
    options.settings.photoManager.bringForward = true;
    options.settings.cropBoard.autoClose = false;
    options.settings.cropBoard.grid = CropGrid::GoldenRatio;
    options.help.width = 1024;
    options.help.height = 768;
    options.help.maximized = true;
    options.help.splitter = 333;
    options.optionsCollapsed.program = true;
    options.optionsCollapsed.photos = true;
    options.optionsCollapsed.photoManager = true;
    options.optionsCollapsed.cropBoard = true;
    options.recentColors = {{255, 43, 108, 196}, {255, 0, 0, 0}};
    options.defaultStyle = LookWithEveryValueChanged();
    return options;
}

IniDocument ListOf(const PhotoRecord& record) {
    const std::vector<PhotoRecord> records{record};
    return WritePhotoRecords(records);
}

// The keys of a file as "Section/Key", in its order.
std::vector<std::wstring> KeysOf(const IniDocument& ini) {
    std::vector<std::wstring> keys;
    for (const std::wstring& section : ini.SectionNames()) {
        for (const std::wstring& key : ini.KeyNames(section)) {
            keys.push_back(section + L"/" + key);
        }
    }
    return keys;
}

void CheckKeys(const std::vector<std::wstring>& keys, const std::vector<std::wstring>& expected) {
    CHECK(keys.size() == expected.size());
    for (size_t i = 0; i < std::min(keys.size(), expected.size()); ++i) {
        CHECK_FOR(keys[i] == expected[i], expected[i]);
    }
}

}  // namespace

// The list is saved on the thread that the desktop waits for. The photos took
// 16 times as long for four times as many when each section was looked for
// among all the others, and 1000 photos took most of a second in Release.
TEST(LongListOfPhotosTakesNoLongerThanItsLength) {
    CHECK(TakesNoLongerThanItsLength(TimeToSaveAndRead, 250));
}

TEST(PhotoIdStrings) {
    CHECK(PhotoIdString(106) == L"00106");
    CHECK(PhotoIdString(123456) == L"123456");
    CHECK(IsPhotoIdString(L"00106"));
    CHECK(IsPhotoIdString(L"123456"));
    CHECK(!IsPhotoIdString(L"1234"));
    CHECK(!IsPhotoIdString(L"Format"));
    CHECK(!IsPhotoIdString(L"0010a"));
}

TEST(PictureNamesGetNumbers) {
    CHECK(NumberedPictureName(L"00006.jpg", 2) == L"00006-2.jpg");
    // The number changes, so the name does not grow.
    CHECK(NumberedPictureName(L"00006-2.jpg", 3) == L"00006-3.jpg");
    CHECK(NumberedPictureName(L"00006-19.png", 20) == L"00006-20.png");
    // Only a number after a dash at the end is taken for one.
    CHECK(NumberedPictureName(L"my-photo.png", 2) == L"my-photo-2.png");
    CHECK(NumberedPictureName(L"photo-.png", 2) == L"photo--2.png");
    CHECK(NumberedPictureName(L"-5.png", 2) == L"-5-2.png");
    CHECK(NumberedPictureName(L"00006", 2) == L"00006-2");
}

TEST(PictureNamesTellTheirPhoto) {
    for (const PhotoId id : {1, 99999, 100000, 999999999}) {
        const std::wstring name = ProfilePictureName(id, L"Summer.JPG");
        CHECK(PhotoIdOfPicture(name) == id);
        CHECK(PhotoIdOfPicture(NumberedPictureName(name, 12)) == id);
        CHECK(PhotoIdOfPicture(ProfilePictureName(id, L"no extension")) == id);
    }
    CHECK(PhotoIdOfPicture(L"00007.png.tmp") == 7);  // left by a write that was cut short
    CHECK(PhotoIdOfPicture(L"20260315_142233.jpg") == 20260315);
    for (const wchar_t* name : {L"", L".jpg", L"1.jpg", L"0001.jpg", L"Summer.jpg",
                                L"IMG_00001.jpg", L"-00001.jpg", L" 00001.jpg"}) {
        CHECK(!PhotoIdOfPicture(name));
    }
    // No photo has so many digits, and most such numbers do not fit an id.
    CHECK(!PhotoIdOfPicture(L"0000000001.jpg"));
    CHECK(!PhotoIdOfPicture(L"1000000000.jpg"));
    CHECK(!PhotoIdOfPicture(L"99999999999999999999.jpg"));
}

TEST(CounterKeepsClearOfTakenIds) {
    CHECK(IdCounterClearOf(1, {}) == 1);
    CHECK(IdCounterClearOf(7, {1, 2, 5}) == 7);  // it never goes back
    CHECK(IdCounterClearOf(6, {6}) == 7);
    CHECK(IdCounterClearOf(1, {3, 1, 3}) == 4);
    CHECK(IdCounterClearOf(5, {70000, 2, 900, 6}) == 70001);  // also past what is free between
}

TEST(TakenIdFarAboveTheCounterDoesNotMoveIt) {
    CHECK(IdCounterClearOf(1, {999999999}) == 1);
    CHECK(IdCounterClearOf(1, {999999998}) == 1);
    CHECK(IdCounterClearOf(1, {999999998, 2, 457239017}) == 3);
    // A million ids are kept clear.
    CHECK(IdCounterClearOf(1, {1000001}) == 1);
    CHECK(IdCounterClearOf(1, {1000000}) == 1000001);
    CHECK(IdCounterClearOf(3, {1000000, 1000003, 2000000}) == 2000001);
    CHECK(IdCounterClearOf(457239000, {2, 457239017}) == 457239018);
    // The id of a new photo can still be read, whatever is taken.
    CHECK(IsPhotoIdString(PhotoIdString(IdCounterClearOf(999999999, {999999999}))));
    CHECK(IdCounterClearOf(999999990, {999999995, 999999999}) == 999999996);
    CHECK(IdCounterClearOf(2147483647, {0, 999999999}) == 2147483647);
}

TEST(NewerProfilesAreRecognized) {
    const auto newer = [](const std::wstring& text) {
        return IsFromNewerVersion(IniDocument::Parse(text));
    };
    CHECK(newer(L"[Format]\nVersion=" + std::to_wstring(kProfileFormatVersion + 1)));
    CHECK(!newer(L"[Format]\nVersion=" + std::to_wstring(kProfileFormatVersion)));
    CHECK(!newer(L"[Format]\nVersion=1\n"));
    CHECK(!newer(L"[00001]\nSideLength=200\n"));
    CHECK(!newer(WriteOptions({}).Serialize()));
    CHECK(!newer(WritePhotoRecords({}).Serialize()));
}

TEST(PhotoListsAreToldFromDamagedFiles) {
    const auto isList = [](const std::wstring& text) {
        return IsPhotoList(IniDocument::Parse(text));
    };
    CHECK(isList(WritePhotoRecords({}).Serialize()));  // without photos
    CHECK(isList(L"[00001]\nSideLength=200\n"));       // without a version
    CHECK(!isList(L""));
    CHECK(!isList(std::wstring(300, L'\0')));  // what a power cut can leave
    CHECK(!isList(L"[Format]\n"));
    CHECK(!isList(L"not a profile"));
}

TEST(OptionsRoundTrip) {
    AppOptions options;
    options.settings.language = L"russian";
    options.settings.autoStart = AutoStartMode::Smart;
    options.photoIdCounter = 110;
    options.photosLocked = true;
    options.settings.naturalShuffling = false;
    options.photoManager.width = 991;
    options.settings.cropBoard.grid = CropGrid::GoldenRatio;
    options.settings.systemAccentColor = true;
    options.recentColors = {{255, 43, 108, 196}, {255, 0, 0, 0}};
    const AppOptions parsed = ReadOptions(IniDocument::Parse(WriteOptions(options).Serialize()));
    CHECK(parsed.recentColors == options.recentColors);
    CHECK(parsed.settings.language == L"russian");
    CHECK(parsed.settings.autoStart == AutoStartMode::Smart);
    CHECK(parsed.photoIdCounter == 110);
    CHECK(parsed.photosLocked);
    CHECK(!parsed.settings.naturalShuffling);
    CHECK(parsed.photoManager.width == 991);
    CHECK(parsed.settings.cropBoard.grid == CropGrid::GoldenRatio);
    CHECK(parsed.settings.systemAccentColor);
    CHECK(parsed.settings.confirmDelete);
}

TEST(SystemAccentColorIsOffUnlessTheProfileTurnsItOn) {
    const auto accentOf = [](const wchar_t* text) {
        return ReadOptions(IniDocument::Parse(text)).settings.systemAccentColor;
    };
    CHECK(!AppOptions{}.settings.systemAccentColor);
    CHECK(!accentOf(L"[Program]\r\nAutoStart=1\r\n"));
    CHECK(accentOf(L"[Program]\r\nSystemAccentColor=1\r\n"));
    CHECK(!accentOf(L"[Program]\r\nSystemAccentColor=0\r\n"));
    const IniDocument written = WriteOptions(AppOptions{});
    const std::wstring* value = written.Find(L"Program", L"SystemAccentColor");
    CHECK(value && *value == L"0");
}

TEST(CropBoardGridIsOffUnlessTheProfileKnowsIt) {
    const auto gridOf = [](const wchar_t* text) {
        return ReadOptions(IniDocument::Parse(text)).settings.cropBoard.grid;
    };
    CHECK(gridOf(L"[CropBoard]\r\nAutoClose=1\r\n") == CropGrid::Off);
    CHECK(gridOf(L"[CropBoard]\r\nGrid=1\r\n") == CropGrid::Thirds);
    CHECK(gridOf(L"[CropBoard]\r\nGrid=9\r\n") == CropGrid::Off);
}

TEST(AutoStartFallsBackToItsDefaultForUnknownValues) {
    CHECK(AutoStartModeFrom(0) == AutoStartMode::Off);
    CHECK(AutoStartModeFrom(1) == AutoStartMode::Always);
    CHECK(AutoStartModeFrom(2) == AutoStartMode::Smart);
    CHECK(AutoStartModeFrom(9) == AutoStartMode::Off);
    CHECK(AutoStartModeFrom(-1) == AutoStartMode::Off);
    const AppOptions parsed = ReadOptions(IniDocument::Parse(L"[Program]\r\nAutoStart=7\r\n"));
    CHECK(parsed.settings.autoStart == AutoStartMode::Off);
}

// Up to version 0.6.1 the wheel of the Crop Board could be set to scroll, see decision 0110. A
// profile of then says so in a line that is no longer read, and that is gone once the
// options are saved again.
TEST(OptionsOfAnOlderVersionMayNameWhatTheWheelDoes) {
    const AppOptions parsed = ReadOptions(
        IniDocument::Parse(L"[CropBoard]\r\nAutoClose=0\r\nMouseWheelAction=2\r\nGrid=1\r\n"));
    CHECK(!parsed.settings.cropBoard.autoClose);
    CHECK(parsed.settings.cropBoard.grid == CropGrid::Thirds);
    CHECK(WriteOptions(parsed).Serialize().find(L"MouseWheelAction") == std::wstring::npos);
}

TEST(OptionsThatAFileLacksKeepTheirDefaults) {
    const IniDocument ini = IniDocument::Parse(
        L"[Program]\r\nLanguage=\r\nAutoStart=0\r\n[Photos]\r\nIdCounter=110\r\nLocked=0\r\n"
        L"[PhotoManager]\r\nWidth=991\r\nThumbSize=5\r\nDropping=1\r\n");
    const AppOptions options = ReadOptions(ini);
    CHECK(options.photoIdCounter == 110);
    CHECK(options.photoManager.width == 991);
    CHECK(options.settings.photoManager.thumbSizeIndex == 5);
    CHECK(options.settings.photoManager.dropping);
    CHECK(options.photoManager.height == 460);  // default for a missing key
    CHECK(options.recentColors.empty());
}

// The counter is the number that the next photo gets, and the first photo has 1.
TEST(CounterOfThePhotoNumbersIsOneAtLeast) {
    const auto counterOf = [](const wchar_t* text) {
        return ReadOptions(IniDocument::Parse(text)).photoIdCounter;
    };
    CHECK(counterOf(L"") == 1);
    CHECK(counterOf(L"[Photos]\nIdCounter=0\n") == 1);
    CHECK(counterOf(L"[Photos]\nIdCounter=-7\n") == 1);
    CHECK(counterOf(L"[Photos]\nIdCounter=2\n") == 2);
}

// What is saved has to come back. An option that was written to one key and read from another
// would have its built-in value again at the next start, and nothing else would show it.
TEST(EveryOptionIsReadFromTheKeyThatItIsWrittenTo) {
    const AppOptions changed = OptionsWithEveryValueChanged();
    const IniDocument written = WriteOptions(changed);
    CHECK(ReadOptions(IniDocument::Parse(written.Serialize())) == changed);

    const IniDocument builtIn = WriteOptions({});
    for (const std::wstring& section : written.SectionNames()) {
        if (section == L"Format") {
            continue;
        }
        for (const std::wstring& key : written.KeyNames(section)) {
            const std::wstring name = section + L"/" + key;
            const std::wstring value = *written.Find(section, key);
            // The test has to change every value, or it would not try the key.
            const std::wstring* plain = builtIn.Find(section, key);
            CHECK_FOR(plain && *plain != value, name);
            // The key by itself, in a file that has the built-in values otherwise.
            IniDocument one = builtIn;
            one.Set(section, key, value);
            const IniDocument again =
                WriteOptions(ReadOptions(IniDocument::Parse(one.Serialize())));
            const std::wstring* kept = again.Find(section, key);
            CHECK_FOR(kept && *kept == value, name);
        }
    }
}

// The names of the keys are the format of the file. An option under another name is one that the
// profiles of the users do not have, so it would go back to its built-in value for everyone,
// and an older program would not find what a newer one has saved.
TEST(OptionsAreWrittenToTheKeysThatProfilesHave) {
    CheckKeys(KeysOf(WriteOptions({})), {L"Format/Version",
                                         L"Program/Language",
                                         L"Program/AutoStart",
                                         L"Program/SystemAccentColor",
                                         L"Photos/IdCounter",
                                         L"Photos/NaturalShuffling",
                                         L"Photos/AdaptToResolution",
                                         L"Photos/BringForward",
                                         L"Photos/Locked",
                                         L"Photos/TexturedBackground",
                                         L"Photos/ConfirmDelete",
                                         L"PhotoManager/Width",
                                         L"PhotoManager/Height",
                                         L"PhotoManager/Maximized",
                                         L"PhotoManager/ThumbSize",
                                         L"PhotoManager/Reordering",
                                         L"PhotoManager/Dropping",
                                         L"PhotoManager/BringForward",
                                         L"CropBoard/AutoClose",
                                         L"CropBoard/Grid",
                                         L"HelpBrowser/Width",
                                         L"HelpBrowser/Height",
                                         L"HelpBrowser/Maximized",
                                         L"HelpBrowser/SplitterPos",
                                         L"OptionEditor/Section.Program.Collapsed",
                                         L"OptionEditor/Section.Photos.Collapsed",
                                         L"OptionEditor/Section.PhotoManager.Collapsed",
                                         L"OptionEditor/Section.CropBoard.Collapsed",
                                         L"ColorChooser/Recent",
                                         L"DefaultStyle/Properties.Frame.Width",
                                         L"DefaultStyle/Properties.Frame.Color",
                                         L"DefaultStyle/Properties.Shadow.Width",
                                         L"DefaultStyle/Properties.Shadow.Color",
                                         L"DefaultStyle/Properties.TextAlign",
                                         L"DefaultStyle/Properties.Font.Name",
                                         L"DefaultStyle/Properties.Font.Size",
                                         L"DefaultStyle/Properties.Font.Color",
                                         L"DefaultStyle/Properties.Font.Bold",
                                         L"DefaultStyle/Properties.Font.Italic",
                                         L"DefaultStyle/Properties.Font.Underline",
                                         L"DefaultStyle/Properties.Font.Strikeout"});
}

TEST(DefaultStyleRoundTrip) {
    AppOptions options;
    options.defaultStyle.frameWidth = 9;
    options.defaultStyle.shadowWidth = 3;
    options.defaultStyle.background = {255, 250, 240, 200};
    options.defaultStyle.shadow = {128, 40, 20, 0};
    options.defaultStyle.textColor = {255, 90, 60, 30};
    options.defaultStyle.textAlign = TextAlign::Left;
    options.defaultStyle.font = {L"Georgia", 17, true, true, true, true};

    const IniDocument written = WriteOptions(options);
    const AppOptions parsed = ReadOptions(IniDocument::Parse(written.Serialize()));
    CHECK(parsed.defaultStyle == options.defaultStyle);
    // It is a look, and has no caption to save.
    CHECK(written.HasSection(L"DefaultStyle"));
    CHECK(written.Find(L"DefaultStyle", L"Properties.Text") == nullptr);
    CHECK(written.Find(L"DefaultStyle", L"Properties.Font.Name") != nullptr);
}

// A profile from before the default style, or one that an older program has
// saved since, has no section for it.
TEST(DefaultStyleOfAProfileWithoutOneIsTheBuiltInLook) {
    CHECK(ReadOptions(IniDocument::Parse(L"[Photos]\r\nIdCounter=110\r\n")).defaultStyle ==
          PhotoStyle{});
    // A key that the section lacks keeps its built-in value.
    const PhotoStyle style =
        ReadOptions(IniDocument::Parse(L"[DefaultStyle]\r\nProperties.Frame.Width=2\r\n"))
            .defaultStyle;
    PhotoStyle expected;
    expected.frameWidth = 2;
    CHECK(style == expected);
}

TEST(DefaultStyleIsClampedAndTakesNoCaption) {
    const PhotoStyle style =
        ReadOptions(IniDocument::Parse(L"[DefaultStyle]\r\nProperties.Frame.Width=99\r\n"
                                       L"Properties.Shadow.Width=0\r\nProperties.Font.Size=500\r\n"
                                       L"Properties.TextAlign=7\r\nProperties.Text=Mona Lisa\r\n"))
            .defaultStyle;
    CHECK(style.frameWidth == 10);
    CHECK(style.shadowWidth == 1);
    CHECK(style.font.size == 20);
    CHECK(style.textAlign == TextAlign::Right);
    CHECK(style.text.empty());
}

// A value that a photo's own section lacks is the built-in one, whatever the
// default style is: that style is for photos to come, and the list of photos
// is read without the options.
TEST(PhotoThatLacksAValueDoesNotTakeItFromTheDefaultStyle) {
    const auto records = ReadPhotoRecords(IniDocument::Parse(
        L"[DefaultStyle]\r\nProperties.Frame.Width=9\r\n[00001]\r\nProperties.Text=Mona Lisa\r\n"));
    CHECK(records.size() == 1 && records[0].style.frameWidth == PhotoStyle{}.frameWidth);
}

TEST(PhotoRecordRoundTrip) {
    PhotoRecord record;
    record.id = 42;
    record.pictureFile = L"00042.jpg";
    record.order = 2;
    record.placement.centerX = 1432.8125;
    record.placement.centerY = 643.5;
    record.placement.sideLength = 312.25f;
    record.placement.angle = 10.5f;
    record.monitor = {-1920, 100, 1920, 1080, 1.25f, L"\\\\.\\DISPLAY2"};
    record.crop = {0.25f, 0.5f, 0.5f, 0.25f};
    record.style.frameWidth = 3;
    record.style.background = {200, 10, 20, 30};
    record.style.text = L"Лето = 2010";
    record.style.textAlign = TextAlign::Right;
    record.style.font.name = L"Segoe UI";
    record.style.font.size = 17;
    record.style.font.italic = true;

    const std::vector<PhotoRecord> input{record};
    const auto parsed = ReadPhotoRecords(IniDocument::Parse(WritePhotoRecords(input).Serialize()));
    CHECK(parsed.size() == 1);
    const PhotoRecord& r = parsed[0];
    CHECK(r.id == 42);
    CHECK(r.pictureFile == L"00042.jpg");
    CHECK(r.order == 2);
    CHECK_NEAR(r.placement.centerX, 1432.8125, 1e-9);
    CHECK_NEAR(r.placement.centerY, 643.5, 1e-9);
    CHECK_NEAR(r.placement.sideLength, 312.25, 1e-4);
    CHECK_NEAR(r.placement.angle, 10.5, 1e-4);
    CHECK((r.monitor == MonitorBounds{-1920, 100, 1920, 1080, 1.25f, L"\\\\.\\DISPLAY2"}));
    CHECK((r.crop == CropRatio{0.25f, 0.5f, 0.5f, 0.25f}));
    CHECK(r.style.frameWidth == 3);
    CHECK((r.style.background == Color{200, 10, 20, 30}));
    CHECK(r.style.text == L"Лето = 2010");
    CHECK(r.style.textAlign == TextAlign::Right);
    CHECK(r.style.font.name == L"Segoe UI");
    CHECK(r.style.font.size == 17);
    CHECK(r.style.font.italic);
    CHECK(!r.style.font.bold);
}

// The look of a photo comes back as it was saved, each part of it from its own key.
TEST(EveryPropertyOfAPhotoIsReadFromTheKeyThatItIsWrittenTo) {
    PhotoRecord plain;
    plain.id = 1;
    PhotoRecord changed = plain;
    changed.style = LookWithEveryValueChanged();
    changed.style.text = L"Summer";
    const IniDocument written = ListOf(changed);
    const auto whole = ReadPhotoRecords(IniDocument::Parse(written.Serialize()));
    CHECK(whole.size() == 1 && whole[0].style == changed.style);

    const IniDocument builtIn = ListOf(plain);
    int properties = 0;
    for (const std::wstring& key : written.KeyNames(L"00001")) {
        if (!key.starts_with(L"Properties.")) {
            continue;
        }
        ++properties;
        const std::wstring value = *written.Find(L"00001", key);
        // The test has to change every value, or it would not try the key.
        const std::wstring* plainValue = builtIn.Find(L"00001", key);
        CHECK_FOR(plainValue && *plainValue != value, key);
        // The key by itself, in a photo that has the built-in look otherwise.
        IniDocument one = builtIn;
        one.Set(L"00001", key, value);
        const auto read = ReadPhotoRecords(IniDocument::Parse(one.Serialize()));
        REQUIRE(read.size() == 1);
        const IniDocument again = ListOf(read[0]);
        const std::wstring* kept = again.Find(L"00001", key);
        CHECK_FOR(kept && *kept == value, key);
    }
    CHECK(properties == 13);
}

// As for the options: the names of the keys are the format of the file.
TEST(PhotosAreWrittenToTheKeysThatProfilesHave) {
    PhotoRecord record;
    record.id = 1;
    record.monitor = {0, 0, 2560, 1440, 1.25f, L"\\\\.\\DISPLAY1"};
    CheckKeys(KeysOf(ListOf(record)), {L"Format/Version",
                                       L"00001/Picture",
                                       L"00001/SideLength",
                                       L"00001/Angle",
                                       L"00001/OrderNum",
                                       L"00001/Position.X",
                                       L"00001/Position.Y",
                                       L"00001/ScreenBounds.X",
                                       L"00001/ScreenBounds.Y",
                                       L"00001/ScreenBounds.Width",
                                       L"00001/ScreenBounds.Height",
                                       L"00001/ScreenBounds.Scale",
                                       L"00001/ScreenBounds.Device",
                                       L"00001/CropRatio",
                                       L"00001/Properties.Frame.Width",
                                       L"00001/Properties.Frame.Color",
                                       L"00001/Properties.Shadow.Width",
                                       L"00001/Properties.Shadow.Color",
                                       L"00001/Properties.Text",
                                       L"00001/Properties.TextAlign",
                                       L"00001/Properties.Font.Name",
                                       L"00001/Properties.Font.Size",
                                       L"00001/Properties.Font.Color",
                                       L"00001/Properties.Font.Bold",
                                       L"00001/Properties.Font.Italic",
                                       L"00001/Properties.Font.Underline",
                                       L"00001/Properties.Font.Strikeout"});
}

TEST(MonitorWithoutANameIsSavedWithout) {
    // A profile of an older version has no name, and neither has a monitor that was not found.
    PhotoRecord record;
    record.id = 1;
    record.monitor = {0, 0, 2560, 1440, 1.25f};
    const std::vector<PhotoRecord> input{record};
    const IniDocument ini = WritePhotoRecords(input);
    CHECK(ini.Find(L"00001", L"ScreenBounds.Width") != nullptr);
    CHECK(ini.Find(L"00001", L"ScreenBounds.Device") == nullptr);
    const auto parsed = ReadPhotoRecords(ini);
    CHECK(parsed.size() == 1 && parsed[0].monitor == record.monitor);
}

TEST(RecordsAreSortedFromBottomToTop) {
    PhotoRecord a;
    a.id = 1;
    a.order = 2;
    PhotoRecord b;
    b.id = 2;
    b.order = 0;
    const std::vector<PhotoRecord> input{a, b};
    const auto parsed = ReadPhotoRecords(IniDocument::Parse(WritePhotoRecords(input).Serialize()));
    CHECK(parsed[0].id == 2);
    CHECK(parsed[1].id == 1);
}

TEST(OutOfRangeStyleValuesAreClamped) {
    const auto records = ReadPhotoRecords(
        IniDocument::Parse(L"[00001]\nProperties.Frame.Width=99\nProperties.Shadow.Width=0\n"
                           L"Properties.Font.Size=500\nProperties.TextAlign=7\n"));
    CHECK(records[0].style.frameWidth == 10);
    CHECK(records[0].style.shadowWidth == 1);
    CHECK(records[0].style.font.size == 20);
    CHECK(records[0].style.textAlign == TextAlign::Right);
    // Each has a limit on the other side, too.
    const auto others = ReadPhotoRecords(
        IniDocument::Parse(L"[00001]\nProperties.Frame.Width=-3\nProperties.Shadow.Width=99\n"
                           L"Properties.Font.Size=1\nProperties.TextAlign=-4\n"));
    CHECK(others[0].style.frameWidth == 0);
    CHECK(others[0].style.shadowWidth == 10);
    CHECK(others[0].style.font.size == 7);
    CHECK(others[0].style.textAlign == TextAlign::Left);
}

// [00001] and [00000001] are two sections but one number, as the fuzzer found. Two photos with one
// number would share a thumbnail, and the program finds a photo by its number.
TEST(SecondSectionWithTheNumberOfAPhotoIsNotRead) {
    const auto records = ReadPhotoRecords(IniDocument::Parse(
        L"[00001]\nPicture=first.jpg\n[00002]\nPicture=two.jpg\n[00000001]\nPicture=again.jpg\n"));
    CHECK(records.size() == 2);
    if (records.size() == 2) {
        CHECK(records[0].id == 1 && records[0].pictureFile == L"first.jpg");
        CHECK(records[1].id == 2 && records[1].pictureFile == L"two.jpg");
        CHECK(records[1].listIndex == 1);
    }
}

// A number that is not finite, or larger than any the program uses, counts as missing, as in a
// damaged file. When fuzzed, Angle=3e101 became an infinite float, and then an angle that was not
// a number, which no clamp ever took away again.
TEST(NumbersTooLargeForTheProgramCountAsMissing) {
    const PhotoRecord plain = ReadPhotoRecords(IniDocument::Parse(L"[00001]\n"))[0];
    const auto records = ReadPhotoRecords(IniDocument::Parse(
        L"[00001]\nAngle=3e101\nPosition.X=1e300\nPosition.Y=-2e9\nSideLength=1e39\n"
        L"OrderNum=1e12\nScreenBounds.Width=-3e9\nScreenBounds.Scale=nan\n"
        L"CropRatio=0 0 1e300 1\nProperties.Frame.Color=1e300 0 0\n"
        L"Properties.Shadow.Color=9 inf 9\n"));
    CHECK(records.size() == 1);
    if (records.size() == 1) {
        const PhotoRecord& record = records[0];
        CHECK(record.placement.angle == plain.placement.angle);
        CHECK(record.placement.centerX == plain.placement.centerX);
        CHECK(record.placement.centerY == plain.placement.centerY);
        CHECK(record.placement.sideLength == plain.placement.sideLength);
        CHECK(record.order == plain.order);
        CHECK(record.monitor.width == plain.monitor.width);
        CHECK(record.monitor.scale == plain.monitor.scale);
        CHECK(record.crop == plain.crop);
        CHECK(record.style.background == plain.style.background);
        CHECK(record.style.shadow == plain.style.shadow);
    }
    const AppOptions options =
        ReadOptions(IniDocument::Parse(L"[PhotoManager]\nWidth=1e12\nHeight=-1e300\n"));
    CHECK(options.photoManager.width == AppOptions{}.photoManager.width);
    CHECK(options.photoManager.height == AppOptions{}.photoManager.height);
    // The largest number of a photo still counts.
    CHECK(ReadOptions(IniDocument::Parse(L"[Photos]\nIdCounter=999999999\n")).photoIdCounter ==
          999999999);
}

// The name of a picture is joined to the folder of the pictures, so a name with a path in it
// would be a file anywhere on the computer: the program would show it, replace it when the
// picture is turned, pack it into a backup and remove it with its photo. A list that someone
// else has made can have such a name. It counts as missing, as in a damaged file, and the photo
// stays.
TEST(PictureNameThatIsNotThatOfAFileCountsAsMissing) {
    for (const wchar_t* name :
         {L"..\\..\\outside.jpg", L"../outside.jpg", L"folder\\00007.jpg",
          L"C:\\Users\\Public\\a.jpg", L"C:a.jpg", L"\\\\server\\share\\a.jpg", L"\\a.jpg",
          L"00007.jpg:stream", L"..", L".", L""}) {
        const auto records = ReadPhotoRecords(
            IniDocument::Parse(std::wstring(L"[00007]\nPicture=") + name + L"\nAngle=30\n"));
        CHECK_FOR(records.size() == 1 && records[0].pictureFile == L"00007.bmp", name);
        CHECK_FOR(records.size() == 1 && records[0].placement.angle == 30, name);
    }
    for (const wchar_t* name : {L"00007.jpg", L"00007-2.PNG", L"my photo.jpeg", L"..jpg"}) {
        const auto records =
            ReadPhotoRecords(IniDocument::Parse(std::wstring(L"[00007]\nPicture=") + name + L"\n"));
        CHECK_FOR(records.size() == 1 && records[0].pictureFile == name, name);
    }
}

// To Windows, the name of a device is that device in every folder and with any extension: a
// picture named "COM1.jpg" is the serial port to a Windows 10, which the program would then read
// as the picture and write when the picture is turned. Such a name counts as missing, like one
// with a path.
TEST(PictureNamedAfterADeviceCountsAsMissing) {
    for (const wchar_t* name :
         {L"NUL", L"nul.jpg", L"COM1.jpg", L"Con", L"PRN.png", L"aux.bmp", L"LPT1 .jpg"}) {
        const auto records = ReadPhotoRecords(
            IniDocument::Parse(std::wstring(L"[00007]\nPicture=") + name + L"\nAngle=30\n"));
        CHECK_FOR(records.size() == 1 && records[0].pictureFile == L"00007.bmp", name);
        CHECK_FOR(records.size() == 1 && records[0].placement.angle == 30, name);
    }
    for (const wchar_t* name : {L"NULL.jpg", L"COM10.png", L"nul-2.jpg"}) {
        const auto records =
            ReadPhotoRecords(IniDocument::Parse(std::wstring(L"[00007]\nPicture=") + name + L"\n"));
        CHECK_FOR(records.size() == 1 && records[0].pictureFile == name, name);
    }
}

// The program names a picture after another one when it restores a backup and when a changed
// picture needs a name that is free. What it makes from the name of a file is one again, so that
// it can read its own list.
TEST(PictureNamesThatTheProgramMakesAreThoseOfFiles) {
    for (const wchar_t* name :
         {L"00007.jpg", L"00007-2.PNG", L"my photo.jpeg", L"..jpg", L".jpg", L"noext", L"a.b.c",
          L"COM.1", L"COM-1.jpg", L"lpt.png", L"NULL", L"-5.png"}) {
        CHECK_FOR(IsPlainFileName(name), name);
        CHECK_FOR(IsPlainFileName(ProfilePictureName(7, name)), ProfilePictureName(7, name));
        CHECK_FOR(IsPlainFileName(NumberedPictureName(name, 2)), NumberedPictureName(name, 2));
    }
}

TEST(PictureNameKeepsTheSourceExtensionInLowerCase) {
    CHECK(ProfilePictureName(7, L"C:\\Pictures\\Summer.JPG") == L"00007.jpg");
    CHECK(ProfilePictureName(123456, L"scan.tiff") == L"123456.tiff");
    CHECK(ProfilePictureName(8, L"README") == L"00008");
}

// The file has always held the side of a photo with its shadow, and still does: an
// older program shows the photos of a newer one at their size, and the photos of
// an older profile stay as large as they were. Inside, the side is the photo's own.
TEST(SideLengthInTheFileCountsTheShadow) {
    PhotoRecord record;
    record.id = 1;
    record.placement.sideLength = 242;
    const auto written = [&record] {
        const std::vector<PhotoRecord> records{record};
        const IniDocument ini = WritePhotoRecords(records);
        const std::wstring* side = ini.Find(L"00001", L"SideLength");
        return side ? *side : std::wstring();
    };
    CHECK(written() == L"250");
    record.style.shadowWidth = 3;
    record.placement.sideLength = 242.5f;
    CHECK(written() == L"245.5");

    const auto read = [](const wchar_t* text) {
        const auto records = ReadPhotoRecords(IniDocument::Parse(text));
        CHECK(records.size() == 1);
        return records.empty() ? 0.0f : records[0].placement.sideLength;
    };
    CHECK_NEAR(read(L"[00001]\nSideLength=250\nProperties.Shadow.Width=3\n"), 247, 1e-4);
    // The shadow of a photo that names none is the usual one, of 8.
    CHECK_NEAR(read(L"[00001]\nSideLength=250\n"), 242, 1e-4);
    // The file may have a shadow that is out of range. The one that is drawn is taken off.
    CHECK_NEAR(read(L"[00001]\nSideLength=250\nProperties.Shadow.Width=40\n"), 240, 1e-4);
    // Without a side, a photo has the usual one.
    CHECK_NEAR(read(L"[00001]\nProperties.Shadow.Width=3\n"), kDefaultSideLength, 1e-4);

    // Whatever the shadow, a photo comes back as it was saved.
    for (int shadow = kMinShadowWidth; shadow <= kMaxShadowWidth; ++shadow) {
        for (const float side : {72.0f, 250.0f, 311.375f, 383.9f}) {
            record.style.shadowWidth = shadow;
            record.placement.sideLength = side;
            const std::vector<PhotoRecord> saved{record};
            const auto parsed =
                ReadPhotoRecords(IniDocument::Parse(WritePhotoRecords(saved).Serialize()));
            CHECK(parsed.size() == 1 && std::abs(parsed[0].placement.sideLength - side) < 1e-4f);
        }
    }
}

TEST(DisplaySideFollowsTheMonitorScale) {
    PhotoRecord record;
    record.placement.sideLength = 250;
    record.monitor = {0, 0, 2560, 1440, 1.25f};
    CHECK(DisplaySideFor(record) == 313);
    record.monitor = {};  // unknown: logical pixels
    CHECK(DisplaySideFor(record) == 250);
    record.placement.sideLength = 250.2f;
    CHECK(DisplaySideFor(record) == 251);
}

// A picture is decoded for this side before a window has put the photo on a monitor and given
// it a size that the monitor allows. Until then the numbers are those of the file, and a list
// that someone else has made, or a damaged one, can have any. A negative side reached the
// decoder as a size of billions of pixels, and a huge one had the whole picture decoded,
// however large it is.
TEST(DisplaySideIsOneThatAScreenCanShow) {
    const auto sideFor = [](const std::wstring& values) {
        const auto records = ReadPhotoRecords(IniDocument::Parse(L"[00001]\n" + values));
        CHECK_FOR(records.size() == 1, values);
        return records.empty() ? 0 : DisplaySideFor(records[0]);
    };
    const std::wstring monitor =
        L"ScreenBounds.Width=2560\nScreenBounds.Height=1440\nScreenBounds.Scale=1.25\n";

    // As small and as large as a window makes the photo on its monitor: 72 logical pixels, and
    // a third of the shorter side.
    for (const wchar_t* side : {L"-500", L"0", L"8", L"79.9", L"-1000000000", L"-1e9"}) {
        CHECK_FOR(sideFor(std::wstring(L"SideLength=") + side + L"\n" + monitor) == 90, side);
        CHECK_FOR(sideFor(std::wstring(L"SideLength=") + side + L"\n") == 72, side);
    }
    for (const wchar_t* side : {L"393", L"5000", L"1000000000", L"1e9"}) {
        CHECK_FOR(sideFor(std::wstring(L"SideLength=") + side + L"\n" + monitor) == 480, side);
    }
    // The sides between them stay as they are.
    CHECK(sideFor(L"SideLength=80\n" + monitor) == 90);
    CHECK(sideFor(L"SideLength=258\n" + monitor) == 313);
    CHECK(sideFor(L"SideLength=392\n" + monitor) == 480);

    // Without a monitor nothing limits the side. No screen shows a photo larger than this.
    CHECK(sideFor(L"SideLength=4000\n") == 3992);
    for (const wchar_t* values : {L"SideLength=1000000000\n", L"SideLength=4105\n"}) {
        CHECK_FOR(sideFor(values) == kLargestDisplaySide, values);
    }
    // A monitor that no screen could be counts as none, whatever its numbers would have made
    // of the side: a scale of 1e9 made it the largest, and one of 1e-40 a single pixel.
    const int plain = sideFor(L"");
    CHECK(plain > 72 && plain < kLargestDisplaySide);
    for (const wchar_t* noScreen :
         {L"ScreenBounds.Width=2560\nScreenBounds.Height=1440\nScreenBounds.Scale=1e9\n",
          L"ScreenBounds.Width=2560\nScreenBounds.Height=1440\nScreenBounds.Scale=1e-40\n",
          L"ScreenBounds.Width=1\nScreenBounds.Height=1\nScreenBounds.Scale=1e-9\n",
          L"ScreenBounds.Width=1000000000\nScreenBounds.Height=1000000000\n"}) {
        CHECK_FOR(sideFor(noScreen) == plain, noScreen);
        CHECK_FOR(sideFor(std::wstring(L"SideLength=1e9\n") + noScreen) == kLargestDisplaySide,
                  noScreen);
        CHECK_FOR(sideFor(std::wstring(L"SideLength=-1e9\n") + noScreen) == 72, noScreen);
    }
    // The largest and the smallest monitor that a list can give a photo: a third of 32767
    // pixels is more than any screen shows, and 72 logical pixels at a scale of one half.
    CHECK(sideFor(L"SideLength=1e9\nScreenBounds.Width=32767\nScreenBounds.Height=32767\n"
                  L"ScreenBounds.Scale=10\n") == kLargestDisplaySide);
    CHECK(sideFor(L"SideLength=-1e9\nScreenBounds.Width=200\nScreenBounds.Height=200\n"
                  L"ScreenBounds.Scale=0.5\n") == 36);
}

// The monitor of a list may be another one than the photo will be on, none, as in the list of
// an older version, or one that no screen is. The picture is decoded for the monitor that a
// window gives the photo, at the size for it there.
TEST(DisplaySideIsThatOnTheMonitorThatThePhotoTakes) {
    const MonitorBounds wide{0, 0, 2560, 1440, 1.25f, L"\\\\.\\DISPLAY1"};
    const MonitorBounds small{2560, 0, 1920, 1080, 1.0f, L"\\\\.\\DISPLAY2"};
    const std::vector<MonitorBounds> monitors{wide, small};
    PhotoRecord record;
    record.placement.sideLength = 250;
    const auto bothWays = [&](std::span<const MonitorBounds> there) {
        return std::pair(DisplaySideFor(record, there, true), DisplaySideFor(record, there, false));
    };

    // On its own monitor a photo stays as large as it is.
    record.monitor = wide;
    CHECK(bothWays(monitors) == std::pair(313, 313));
    record.monitor = small;
    CHECK(bothWays(monitors) == std::pair(250, 250));
    // The monitor has another size and scale than it had: the photo keeps its part of the
    // screen, or its size in logical pixels.
    record.monitor = {0, 0, 2560, 1440, 1.25f, L"\\\\.\\DISPLAY2"};
    CHECK(bothWays(monitors) == std::pair(235, 250));
    record.monitor = {0, 0, 3840, 2160, 1.0f, L"\\\\.\\DISPLAY1"};
    CHECK(bothWays(monitors) == std::pair(167, 313));

    // Without a monitor the photo takes the one that it lies on, at a size that this one allows.
    record.monitor = {};
    CHECK(bothWays(monitors) == std::pair(313, 313));
    record.placement.centerX = 3000;
    CHECK(bothWays(monitors) == std::pair(250, 250));
    for (const float side : {1e9f, 361.0f}) {
        record.placement.sideLength = side;
        CHECK(bothWays(monitors) == std::pair(360, 360));
    }
    for (const float side : {-1e9f, -500.0f, 0.0f, 71.0f}) {
        record.placement.sideLength = side;
        CHECK(bothWays(monitors) == std::pair(72, 72));
    }
    record.placement.centerX = 1e9;  // the nearest one
    record.placement.centerY = -1e9;
    CHECK(bothWays(monitors) == std::pair(72, 72));
    record.placement.centerX = -1e9;
    CHECK(bothWays(monitors) == std::pair(90, 90));

    // A monitor that no screen is gives way to a real one, whatever its numbers make of the
    // side of the photo.
    record.placement = {};
    for (const MonitorBounds& none :
         {MonitorBounds{0, 0, 1, 1, 1e9f}, MonitorBounds{0, 0, 1'000'000'000, 1'000'000'000, 1},
          MonitorBounds{0, 0, 2560, 1440, 1e-40f},
          MonitorBounds{-1'000'000'000, 1'000'000'000, 1'000'000'000, 1'000'000'000, 1e9f}}) {
        record.monitor = none;
        for (const float side : {-1e9f, 250.0f, 1e9f}) {
            record.placement.sideLength = side;
            const auto [adapted, kept] = bothWays(monitors);
            const std::wstring what = std::format(L"{} at {}", side, none.scale);
            CHECK_FOR(adapted >= 90 && adapted <= 480, what);
            CHECK_FOR(kept >= 90 && kept <= 480, what);
        }
    }

    // While nobody is connected to the session, a photo keeps its monitor, and the picture is
    // decoded for that one. Only a photo without a monitor takes what there is.
    const std::vector<MonitorBounds> disconnected{
        {0, 0, 1024, 768, 1.0f, std::wstring(kDisconnectedMonitor)}};
    record.placement.sideLength = 250;
    record.monitor = wide;
    CHECK(bothWays(disconnected) == std::pair(313, 313));
    record.monitor = {};
    CHECK(bothWays(disconnected) == std::pair(250, 250));
    record.placement.sideLength = 1e9f;
    CHECK(bothWays(disconnected) == std::pair(256, 256));
    // A monitor that is kept and that no screen is: no more than any screen shows.
    record.monitor = {0, 0, 1, 1, 1e9f};
    CHECK(bothWays(disconnected) == std::pair(kLargestDisplaySide, kLargestDisplaySide));
    CHECK(bothWays({}) == std::pair(kLargestDisplaySide, kLargestDisplaySide));
    // And never less than a pixel, whatever the scale. A window that needs more asks for it.
    record.placement.sideLength = 250;
    record.monitor = {0, 0, 2560, 1440, 1e-40f};
    CHECK(bothWays(disconnected) == std::pair(1, 1));
    CHECK(bothWays({}) == std::pair(1, 1));
}

namespace {

using ValuesOfAList = std::vector<std::pair<const wchar_t*, const wchar_t*>>;

const wchar_t kLeftName[] = L"\\\\.\\DISPLAY2";
const MonitorBounds kLeftOfAList{-1920, 0, 1920, 1080, 1.0f, kLeftName};

// A photo as a list has it on the left one of two monitors. The values take the place of
// those that the list has for it.
PhotoRecord PhotoOfAList(const ValuesOfAList& values) {
    IniDocument ini = IniDocument::Parse(
        L"[00001]\nPosition.X=-900\nPosition.Y=500\nSideLength=200\n"
        L"ScreenBounds.X=-1920\nScreenBounds.Y=0\nScreenBounds.Width=1920\n"
        L"ScreenBounds.Height=1080\nScreenBounds.Scale=1\n");
    ini.Set(L"00001", L"ScreenBounds.Device", kLeftName);
    for (const auto& [key, value] : values) {
        ini.Set(L"00001", key, value);
    }
    const std::vector<PhotoRecord> records = ReadPhotoRecords(ini);
    CHECK(records.size() == 1);
    return records.empty() ? PhotoRecord{} : records[0];
}

std::wstring NamesOf(const ValuesOfAList& values) {
    std::wstring names;
    for (const auto& [key, value] : values) {
        names += std::format(L"{}={} ", key, value);
    }
    return names;
}

}  // namespace

// The monitor of a photo is six values of a file, and a list that someone else has made, or a
// damaged one, can have any. One that no screen could be counts as none, with its name
// (decision 0054): the place and the size of a photo are reckoned from its monitor.
TEST(MonitorOfAListThatNoScreenCouldBeCountsAsNone) {
    CHECK((PhotoOfAList({}).monitor == kLeftOfAList));
    for (const ValuesOfAList& values : std::vector<ValuesOfAList>{
             {{L"ScreenBounds.Scale", L"1000000000"}},
             {{L"ScreenBounds.Scale", L"1e-40"}},
             {{L"ScreenBounds.Scale", L"125"}},  // per cent, as Windows shows the scale
             {{L"ScreenBounds.Scale", L"0.49"}},
             {{L"ScreenBounds.Scale", L"10.01"}},
             {{L"ScreenBounds.Scale", L"0"}},
             {{L"ScreenBounds.Scale", L"-2"}},
             {{L"ScreenBounds.Width", L"1"}},
             {{L"ScreenBounds.Width", L"199"}},
             {{L"ScreenBounds.Width", L"32768"}},
             {{L"ScreenBounds.Width", L"1000000000"}},
             {{L"ScreenBounds.Width", L"0"}},
             {{L"ScreenBounds.Width", L"-1920"}},
             {{L"ScreenBounds.Height", L"1"}},
             {{L"ScreenBounds.Height", L"199"}},
             {{L"ScreenBounds.Height", L"32768"}},
             {{L"ScreenBounds.Height", L"1000000000"}},
             {{L"ScreenBounds.Height", L"0"}},
             {{L"ScreenBounds.X", L"-1000001"}},
             {{L"ScreenBounds.X", L"1000000000"}},
             {{L"ScreenBounds.Y", L"1000001"}},
             {{L"ScreenBounds.Y", L"-1000000000"}},
             {{L"ScreenBounds.Width", L"1"},
              {L"ScreenBounds.Height", L"1"},
              {L"ScreenBounds.Scale", L"1e9"}}}) {
        CHECK_FOR((PhotoOfAList(values).monitor == MonitorBounds{}), NamesOf(values));
    }
    // The smallest and the largest numbers that a monitor may have: far beyond those of the
    // screens that there are, so that none of them is taken for none.
    for (const ValuesOfAList& values :
         std::vector<ValuesOfAList>{{{L"ScreenBounds.Scale", L"0.5"}},
                                    {{L"ScreenBounds.Scale", L"5"}},
                                    {{L"ScreenBounds.Scale", L"10"}},
                                    {{L"ScreenBounds.Width", L"200"}},
                                    {{L"ScreenBounds.Width", L"32767"}},
                                    {{L"ScreenBounds.Height", L"200"}},
                                    {{L"ScreenBounds.Height", L"32767"}},
                                    {{L"ScreenBounds.X", L"-1000000"}},
                                    {{L"ScreenBounds.X", L"1000000"}},
                                    {{L"ScreenBounds.Y", L"-1000000"}},
                                    {{L"ScreenBounds.Y", L"1000000"}},
                                    {{L"ScreenBounds.Width", L"15360"},
                                     {L"ScreenBounds.Height", L"8640"},
                                     {L"ScreenBounds.Scale", L"5"}}}) {
        const MonitorBounds monitor = PhotoOfAList(values).monitor;
        CHECK_FOR(monitor.IsValid() && monitor.device == kLeftName, NamesOf(values));
    }
    // A monitor without a name is one of an older version, and none stays none.
    CHECK((PhotoOfAList({{L"ScreenBounds.Device", L""}}).monitor ==
           MonitorBounds{-1920, 0, 1920, 1080, 1.0f}));
    const auto none = ReadPhotoRecords(IniDocument::Parse(L"[00001]\n"));
    CHECK(none.size() == 1 && none[0].monitor == MonitorBounds{});
}

// With a monitor that no screen could be, the place of a photo was reckoned from that monitor
// to the real one. A scale of a billion took the photo to the corner of its monitor, a monitor
// of one pixel took it billions of pixels away, and both were saved. While nobody was
// connected to the session, the photo kept that monitor, and its window was to be as large as
// the scale made it: 61,928 by 59,026 pixels at a scale of 500.
TEST(PhotoWhoseMonitorNoScreenCouldBeStaysWhereItLies) {
    const MonitorBounds wide{0, 0, 2560, 1440, 1.25f, L"\\\\.\\DISPLAY1"};
    const std::vector<MonitorBounds> monitors{wide, kLeftOfAList};
    const std::vector<MonitorBounds> small{
        {0, 0, 1024, 768, 1.0f, std::wstring(kDisconnectedMonitor)}};
    const std::vector<MonitorBounds> ofTwo{
        {0, 0, 4480, 1440, 1.25f, std::wstring(kDisconnectedMonitor)}};
    const PhotoPlacement written = PhotoOfAList({}).placement;
    CHECK(written.centerX == -900 && written.centerY == 500);

    for (const ValuesOfAList& values : std::vector<ValuesOfAList>{
             {{L"ScreenBounds.Scale", L"1000000000"}},
             {{L"ScreenBounds.Scale", L"1e-40"}},
             {{L"ScreenBounds.Scale", L"500"}},
             {{L"ScreenBounds.Width", L"1"}, {L"ScreenBounds.Height", L"1"}},
             {{L"ScreenBounds.Width", L"1000000000"}, {L"ScreenBounds.Height", L"1000000000"}},
             {{L"ScreenBounds.X", L"-1000000000"}, {L"ScreenBounds.Y", L"1000000000"}},
             {{L"ScreenBounds.Width", L"1"},
              {L"ScreenBounds.Height", L"1"},
              {L"ScreenBounds.Scale", L"1e9"}}}) {
        const PhotoRecord photo = PhotoOfAList(values);
        for (const bool adapt : {false, true}) {
            const std::wstring what = NamesOf(values) + (adapt ? L"adapted" : L"kept");
            // It takes the monitor that it lies on, as a photo without a monitor does.
            const MonitorBounds target = ChooseMonitor(photo.monitor, photo.placement.centerX,
                                                       photo.placement.centerY, monitors);
            CHECK_FOR((target == kLeftOfAList), what);
            const PhotoPlacement placed =
                AdaptPlacement(photo.placement, photo.monitor, target, adapt);
            CHECK_FOR(placed.centerX == written.centerX && placed.centerY == written.centerY, what);
            CHECK_FOR(placed.sideLength == written.sideLength, what);
            CHECK_FOR(DisplaySideFor(photo, monitors, adapt) ==
                          static_cast<int>(std::ceil(written.sideLength)),
                      what);
            // And the stand-in while nobody is connected, at its place and at a size for that
            // one: a small one, and the one that two monitors of 2560 and of 1920 pixels left
            // in 2026-12, which does not reach as far left as the photo lies.
            for (const std::vector<MonitorBounds>& disconnected : {small, ofTwo}) {
                const MonitorBounds& standIn = disconnected.front();
                CHECK_FOR((ChooseMonitor(photo.monitor, photo.placement.centerX,
                                         photo.placement.centerY, disconnected) == standIn),
                          what);
                const PhotoPlacement there =
                    AdaptPlacement(photo.placement, photo.monitor, standIn, adapt);
                CHECK_FOR(there.centerX == written.centerX && there.centerY == written.centerY,
                          what);
                CHECK_FOR(DisplaySideFor(photo, disconnected, adapt) ==
                              static_cast<int>(std::ceil(written.sideLength * standIn.scale)),
                          what);
            }
        }
    }
}

// A folder beside the program is taken for a profile only if nothing else is in it.
TEST(NamesInAProfileAreThoseThatTheProgramMakes) {
    for (const wchar_t* name : {L"options.ini", L"photos.ini", L"photos.ini.bak", L"images",
                                L"thumbs", L"languages", L"restore", L"options.ini.tmp",
                                L"photos.ini.tmp", L"Languages", L"PHOTOS.INI", L"PolarPins.log"}) {
        CHECK_FOR(IsNameInProfile(name), name);
    }
    for (const wchar_t* name :
         {L"", L"photos", L"photos.txt", L"photos.initial", L"my photos.ini", L"image", L"images2",
          L"images.tmp", L"settings.ini", L"readme.txt", L"other.log"}) {
        CHECK_FOR(!IsNameInProfile(name), name);
    }
}
