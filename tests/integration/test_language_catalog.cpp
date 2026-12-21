// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "app/language_catalog.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "ui/strings.hpp"
#include "win/file_io.hpp"
#include "win/ui_languages.hpp"

using namespace polarpins;
using test::ScratchFolder;

namespace {

std::wstring MoreFilesText() {
    return ui::strings::kErrorMoreFiles;
}

std::wstring LanguageFile(const wchar_t* name, const wchar_t* moreFiles) {
    return std::wstring(L"[Main]\r\nName=") + name + L"\r\n[Strings]\r\nMain.Error.MoreFiles=" +
           moreFiles + L"\r\n";
}

// Every test leaves the interface in English, as it found it.
class EnglishAfterwards {
public:
    ~EnglishAfterwards() { ui::strings::SetLanguage(nullptr); }
};

// The list of the options, as lines of "file: name".
std::vector<std::wstring> Listed(const app::LanguageCatalog& catalog) {
    std::vector<std::wstring> lines;
    for (const auto& language : catalog.List()) {
        lines.push_back(language.id + L": " + language.name);
    }
    return lines;
}

bool Has(const std::vector<std::wstring>& lines, const wchar_t* line) {
    return std::ranges::find(lines, line) != lines.end();
}

// Whether this Windows takes the path for a file. It makes a path of a device from the name of
// one, in whatever folder: Windows 10 from far more names than Windows 11.
bool IsFileToWindows(const std::filesystem::path& path) {
    std::wstring full(GetFullPathNameW(path.c_str(), 0, nullptr, nullptr), L'\0');
    const DWORD length =
        GetFullPathNameW(path.c_str(), static_cast<DWORD>(full.size()), full.data(), nullptr);
    return length > 0 && length < full.size() && !full.starts_with(L"\\\\.\\");
}

}  // namespace

// Each language under the name that its speakers call it by: Latin letters first, then
// Cyrillic ones, then the rest, which is the order of their numbers.
TEST(BuiltInLanguagesFollowEnglish) {
    const ScratchFolder folder;
    const app::LanguageCatalog catalog(folder / L"languages");  // the folder does not exist
    const std::vector<std::wstring> expected = {
        std::wstring(L": ") + ui::strings::kLanguageDefault,
        L"german: Deutsch",
        L"spanish: Español",
        L"french: Français",
        L"italian: Italiano",
        L"polish: Polski",
        L"portuguese_brazil: Português (Brasil)",
        L"portuguese_portugal: Português (Portugal)",
        L"czech: Čeština",
        L"russian: Русский",
        L"ukrainian: Українська",
        L"japanese: 日本語",
        L"chinese_simplified: 简体中文",
        L"korean: 한국어",
    };
    const std::vector<std::wstring> listed = Listed(catalog);
    CHECK(listed.size() == expected.size());
    for (size_t i = 0; i < listed.size() && i < expected.size(); ++i) {
        CHECK_FOR(listed[i] == expected[i], listed[i] + L" in the place of " + expected[i]);
    }
}

TEST(LanguageFilesAreAddedAndSortedByName) {
    const ScratchFolder folder;
    const size_t builtIn = app::LanguageCatalog(folder / L"languages").List().size();
    CHECK(win::WriteTextFileAtomic(folder / L"dutch.ini", LanguageFile(L"Nederlands", L"en %i.")));
    CHECK(win::WriteTextFileAtomic(folder / L"icelandic.ini", LanguageFile(L"Íslenska", L"%i")));
    CHECK(win::WriteTextFileAtomic(folder / L"readme.txt", LanguageFile(L"Readme", L"%i")));
    CHECK(win::WriteTextFileAtomic(folder / L"broken.ini", L"[Main]\r\nName=Broken\r\n"));
    const app::LanguageCatalog catalog(folder.path());
    const std::vector<std::wstring> listed = Listed(catalog);
    CHECK(listed.size() == builtIn + 2);
    CHECK(Has(listed, L"dutch: Nederlands"));
    CHECK(Has(listed, L"icelandic: Íslenska"));

    std::vector<std::wstring> names;
    for (const auto& language : catalog.List()) {
        names.push_back(language.name);
    }
    CHECK(!names.empty() && names.front() == ui::strings::kLanguageDefault);
    CHECK(names.size() > 1 && std::is_sorted(names.begin() + 1, names.end()));
    const auto after = [&names](const wchar_t* name) {
        const auto found = std::ranges::find(names, name);
        return found == names.end() || found + 1 == names.end() ? std::wstring() : *(found + 1);
    };
    CHECK(after(L"Italiano") == L"Nederlands");
    // A letter with a mark has a larger number than any without one.
    CHECK(after(L"Português (Portugal)") == L"Íslenska");
    CHECK(after(L"Íslenska") == L"Čeština");
}

TEST(LanguageFileReplacesTheBuiltInOne) {
    const ScratchFolder folder;
    const EnglishAfterwards restore;
    const size_t builtIn = app::LanguageCatalog(folder / L"languages").List().size();
    CHECK(win::WriteTextFileAtomic(folder / L"Russian.ini",
                                   LanguageFile(L"Russian (mine)", L"...и %i.")));
    const app::LanguageCatalog catalog(folder.path());
    const std::vector<std::wstring> listed = Listed(catalog);
    CHECK(listed.size() == builtIn);
    CHECK(Has(listed, L"Russian: Russian (mine)"));
    CHECK(!Has(listed, L"russian: Русский"));
    catalog.Activate(L"russian");
    CHECK(MoreFilesText() == L"...и {}.");
}

TEST(ActivatedLanguageChangesTheTexts) {
    const ScratchFolder folder;
    const EnglishAfterwards restore;
    const app::LanguageCatalog catalog(folder.path());
    CHECK(MoreFilesText() == L"...and {} more.");
    catalog.Activate(L"russian");
    CHECK(MoreFilesText() == L"...и ещё {}.");
    catalog.Activate(L"");
    CHECK(MoreFilesText() == L"...and {} more.");
}

TEST(CatalogHasALanguageForThoseOfWindows) {
    const ScratchFolder folder;
    using Preferred = std::vector<std::wstring>;
    const app::LanguageCatalog builtIn(folder / L"languages");  // the folder does not exist
    CHECK(builtIn.ForLocales(Preferred{L"ru-RU"}) == L"russian");
    // Kazakh is a language that the program has no file for.
    CHECK(builtIn.ForLocales(Preferred{L"kk-KZ", L"ru-RU", L"en-US"}) == L"russian");
    // English has no file, and is what the program speaks without one.
    CHECK(builtIn.ForLocales(Preferred{L"en-US", L"ru-RU"}).empty());
    CHECK(builtIn.ForLocales(Preferred{L"nl-NL"}).empty());
    CHECK(builtIn.ForLocales(Preferred{}).empty());

    // A file that someone has put into the profile before the first start counts too.
    CHECK(win::WriteTextFileAtomic(
        folder / L"Dutch.ini",
        L"[Main]\r\nName=Nederlands\r\nLocale=nl\r\n[Strings]\r\nMain.Error.MoreFiles=%i\r\n"));
    // One without `Locale=` is for nobody until it is chosen, and one that is no language at
    // all is for nobody ever.
    CHECK(win::WriteTextFileAtomic(folder / L"icelandic.ini", LanguageFile(L"Íslenska", L"%i")));
    CHECK(win::WriteTextFileAtomic(folder / L"broken.ini",
                                   L"[Main]\r\nName=Broken\r\nLocale=sv\r\n"));
    const app::LanguageCatalog catalog(folder.path());
    CHECK(catalog.ForLocales(Preferred{L"nl-BE", L"ru-RU"}) == L"Dutch");
    CHECK(catalog.ForLocales(Preferred{L"is-IS", L"ru-RU"}) == L"russian");
    CHECK(catalog.ForLocales(Preferred{L"sv-SE"}).empty());

    // A file that replaces a built-in language also says what that language is for.
    CHECK(
        win::WriteTextFileAtomic(folder / L"Russian.ini", LanguageFile(L"Russian (mine)", L"%i")));
    CHECK(catalog.ForLocales(Preferred{L"ru-RU", L"nl-NL"}) == L"Dutch");
}

// The names that Windows has for its languages, and the built-in file that each of them gets.
// A wrong `Locale=` in a file would otherwise be seen only on a Windows in that language.
TEST(EveryLanguageOfWindowsGetsItsBuiltInLanguage) {
    const ScratchFolder folder;
    const app::LanguageCatalog catalog(folder / L"languages");  // the folder does not exist
    struct Case {
        const wchar_t* windows;
        const wchar_t* language;
    };
    const Case cases[] = {
        {L"cs-CZ", L"czech"},
        {L"de-DE", L"german"},
        {L"de-AT", L"german"},
        {L"de-CH", L"german"},
        {L"es-ES", L"spanish"},
        {L"es-MX", L"spanish"},
        {L"es-419", L"spanish"},
        {L"fr-FR", L"french"},
        {L"fr-CA", L"french"},
        {L"it-IT", L"italian"},
        {L"it-CH", L"italian"},
        {L"ja-JP", L"japanese"},
        {L"ko-KR", L"korean"},
        {L"pl-PL", L"polish"},
        {L"ru-RU", L"russian"},
        {L"uk-UA", L"ukrainian"},
        // Portuguese as in Brazil for Brazil alone, and as in Portugal for every other country.
        {L"pt-BR", L"portuguese_brazil"},
        {L"pt-PT", L"portuguese_portugal"},
        {L"pt-AO", L"portuguese_portugal"},
        {L"pt", L"portuguese_portugal"},
        // Simplified Chinese under each of its names, and nothing for Traditional Chinese.
        {L"zh-CN", L"chinese_simplified"},
        {L"zh-SG", L"chinese_simplified"},
        {L"zh-Hans", L"chinese_simplified"},
        {L"zh-Hans-CN", L"chinese_simplified"},
        {L"zh-Hans-HK", L"chinese_simplified"},
        {L"zh-TW", L""},
        {L"zh-HK", L""},
        {L"zh-MO", L""},
        {L"zh-Hant", L""},
        {L"zh-Hant-TW", L""},
        {L"zh", L""},
        // English, and languages that the program does not have.
        {L"en-US", L""},
        {L"en-GB", L""},
        {L"sk-SK", L""},
        {L"be-BY", L""},
    };
    for (const Case& given : cases) {
        const std::wstring found = catalog.ForLocales({std::wstring(given.windows)});
        CHECK_FOR(found == given.language,
                  std::wstring(given.windows) + L" gets \"" + found + L"\"");
    }
    // Windows names what it falls back to after the language itself.
    using Preferred = std::vector<std::wstring>;
    CHECK(catalog.ForLocales(Preferred{L"pt-BR", L"pt-PT", L"en-US"}) == L"portuguese_brazil");
    CHECK(catalog.ForLocales(Preferred{L"ca-ES", L"es-ES", L"en-US"}) == L"spanish");
    CHECK(catalog.ForLocales(Preferred{L"zh-TW", L"zh-Hant", L"en-US"}).empty());
}

TEST(CatalogKnowsALanguageByItsName) {
    const ScratchFolder folder;
    const auto languages = folder / L"languages";
    std::filesystem::create_directories(languages);
    CHECK(win::WriteTextFileAtomic(languages / L"German.ini", LanguageFile(L"Deutsch", L"%i")));
    CHECK(win::WriteTextFileAtomic(languages / L"broken.ini", L"[Main]\r\nName=Broken\r\n"));
    // Outside the languages folder, so no name may lead there.
    CHECK(win::WriteTextFileAtomic(folder / L"secret.ini", LanguageFile(L"Secret", L"x %i")));
    const app::LanguageCatalog catalog(languages);
    CHECK(catalog.IdOf(L"russian") == L"russian");
    CHECK(catalog.IdOf(L"RUSSIAN") == L"russian");
    // As the list of the options has it, which is the name of the file.
    CHECK(catalog.IdOf(L"german") == L"German");
    // English is the language without a file, whatever it is called.
    for (const wchar_t* name : {L"", L"english", L"klingon", L"broken", L"..\\secret", L"."}) {
        CHECK_FOR(catalog.IdOf(name).empty(), std::wstring(name));
    }
}

// What Windows says here is another thing on every computer, so the test asks only whether
// it is a list of languages that begins with the one that Windows itself goes by.
TEST(WindowsNamesTheLanguagesOfItsUser) {
    const std::vector<std::wstring> languages = win::PreferredUiLanguages();
    CHECK(!languages.empty());
    for (const std::wstring& name : languages) {
        CHECK_FOR(IsValidLocaleName(name.c_str()), name);
    }
    if (!languages.empty()) {
        CHECK(LANGIDFROMLCID(LocaleNameToLCID(languages.front().c_str(), 0)) ==
              GetUserDefaultUILanguage());
    }
    // Whatever they are, the program has an answer, and it is English or a language it has.
    const ScratchFolder folder;
    const app::LanguageCatalog catalog(folder / L"languages");
    const std::wstring id = catalog.ForLocales(languages);
    CHECK(id.empty() || catalog.IdOf(id) == id);
}

// The name of a language comes from the options or the command line and is joined to the folder
// of the languages, so one that Windows keeps for a device would open the device. It is no
// language, also where Windows lets a file have the name, as Windows 11 does here.
TEST(LanguageNamedAfterADeviceIsNone) {
    const ScratchFolder folder;
    const EnglishAfterwards restore;
    const auto languages = folder / L"languages";
    std::filesystem::create_directories(languages);
    // Where the name is the device, there is no such file to write, and nothing to read.
    const bool isFile =
        IsFileToWindows(languages / L"nul.ini") && IsFileToWindows(languages / L"nul.ini.tmp");
    if (isFile) {
        CHECK(win::WriteTextFileAtomic(languages / L"nul.ini", LanguageFile(L"Nothing", L"x %i")));
    }
    const app::LanguageCatalog catalog(languages);
    for (const wchar_t* id : {L"nul", L"NUL", L"Nul ", L"nul.x"}) {
        catalog.Activate(L"russian");
        catalog.Activate(id);
        CHECK_FOR(MoreFilesText() == L"...and {} more.", std::wstring(id));
        CHECK_FOR(catalog.IdOf(id).empty(), std::wstring(id));
    }
    CHECK(!Has(Listed(catalog), L"nul: Nothing"));
}

TEST(UnknownLanguagesGiveEnglish) {
    const ScratchFolder folder;
    const EnglishAfterwards restore;
    const auto languages = folder / L"languages";
    std::filesystem::create_directories(languages);
    CHECK(win::WriteTextFileAtomic(languages / L"broken.ini", L"[Main]\r\nName=Broken\r\n"));
    // Outside the languages folder, so no name may lead there.
    CHECK(win::WriteTextFileAtomic(folder / L"secret.ini", LanguageFile(L"Secret", L"x %i")));
    const app::LanguageCatalog catalog(languages);
    for (const wchar_t* id : {L"klingon", L"broken", L"..\\secret", L"C:secret", L"..", L"."}) {
        catalog.Activate(L"russian");
        catalog.Activate(id);
        CHECK(MoreFilesText() == L"...and {} more.");
    }
}
