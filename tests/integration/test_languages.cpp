// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <format>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "app/language_catalog.hpp"
#include "built_in_files.hpp"
#include "core/ini_document.hpp"
#include "core/language_file.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "ui/strings.hpp"
#include "win/content.hpp"

using namespace polarpins;

namespace {

struct TextEntry {
    const wchar_t* key;
    const wchar_t* english;
    const wchar_t* shortcut;
};

// Every text of the program, straight from the list the program is built from.
constexpr TextEntry kTexts[] = {
#define POLARPINS_TEXT(name, key, english, shortcut) {key, english, shortcut},
#include "ui/strings.inc"
#undef POLARPINS_TEXT
};

// "russian" for the built-in file russian.ini, and so on.
std::vector<std::wstring> BuiltInLanguages() {
    std::vector<std::wstring> ids;
    for (const std::wstring& name : test::BuiltInNamesEndingWith(L".ini")) {
        ids.push_back(name.substr(0, name.size() - 4));
    }
    return ids;
}

// Menu items mark the letter of their keyboard access with &, and && is a plain &.
int AccessMarks(std::wstring_view text) {
    int marks = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == L'&') {
            if (i + 1 < text.size() && text[i + 1] == L'&') {
                ++i;
            } else {
                ++marks;
            }
        }
    }
    return marks;
}

// True if the program shows the translation rather than the English text.
// ResolveTranslation gives the English text back for a translation it rejects,
// so it is asked with a stand-in that no translation can be equal to.
bool IsAccepted(std::wstring_view raw, std::wstring_view english) {
    std::wstring standIn = L"";
    for (int i = 0; i < core::CountPlaceholders(english); ++i) {
        standIn += L"{}";
    }
    return core::ResolveTranslation(raw, standIn) != standIn;
}

class EnglishAfterwards {
public:
    ~EnglishAfterwards() { ui::strings::SetLanguage(nullptr); }
};

constexpr wchar_t kNoBreakSpace = 0x00A0;
constexpr wchar_t kApostrophe = 0x2019;
constexpr wchar_t kWideColon = 0xFF1A;
// The English help page has a name of the interface between these two.
constexpr wchar_t kNameStart = 0x201C;
constexpr wchar_t kNameEnd = 0x201D;
// "Photo", this arrow, and "Properties...": an item of a menu.
constexpr wchar_t kArrowOfAPath[] = {L' ', 0x2192, L' ', 0};

constexpr wchar_t kEnglishPage[] = L"help.htm";

// The pieces of a text that stand between two marks.
std::vector<std::wstring> Between(std::wstring_view text, std::wstring_view start,
                                  std::wstring_view end) {
    std::vector<std::wstring> pieces;
    for (size_t at = text.find(start); at != std::wstring_view::npos; at = text.find(start, at)) {
        at += start.size();
        const size_t last = text.find(end, at);
        if (last == std::wstring_view::npos) {
            break;
        }
        pieces.emplace_back(text.substr(at, last - at));
        at = last + end.size();
    }
    return pieces;
}

// A piece of a page as its reader sees it: without the tags, and with a plain space and a
// plain apostrophe for the ones that a page and a language file may write differently.
std::wstring Readable(std::wstring_view html) {
    constexpr std::wstring_view kSpace = L"&nbsp;";
    std::wstring text;
    bool inTag = false;
    for (size_t i = 0; i < html.size(); ++i) {
        const wchar_t sign = html[i];
        if (sign == L'<' || (inTag && sign == L'>')) {
            inTag = sign == L'<';
        } else if (inTag) {
            continue;
        } else if (html.substr(i).starts_with(kSpace)) {
            text += L' ';
            i += kSpace.size() - 1;
        } else if (sign == kNoBreakSpace) {
            text += L' ';
        } else {
            text += sign == kApostrophe ? L'\'' : sign;
        }
    }
    return text;
}

// What a reader sees of a built-in help page, from its body on: the contents are a comment
// before it.
std::wstring ReadableHelpPage(const std::wstring& name) {
    const std::wstring page = test::BuiltInText(name);
    return Readable(std::wstring_view(page).substr(std::min(page.find(L"<body"), page.size())));
}

// A text of the interface as the help names it: without the mark of its access letter, which
// is "&File" or "File(&F)", and without the colon that a label ends in.
std::wstring NameInTheHelp(std::wstring_view text) {
    std::wstring name;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text.substr(i).starts_with(L"(&") && i + 3 < text.size() && text[i + 3] == L')') {
            i += 3;
        } else if (text[i] == kNoBreakSpace) {
            name += L' ';
        } else if (text[i] != L'&') {
            name += text[i] == kApostrophe ? L'\'' : text[i];
        }
    }
    constexpr std::wstring_view kEnds = L" :";
    while (!name.empty() &&
           (kEnds.find(name.back()) != std::wstring_view::npos || name.back() == kWideColon)) {
        name.pop_back();
    }
    return name.substr(std::min(name.find_first_not_of(L' '), name.size()));
}

// What the English help page says in quotation marks, or in bold at the start of an option:
// the names of menus, items, buttons and options, and a few ordinary words among them.
std::set<std::wstring> NamesQuotedInTheEnglishHelp() {
    const std::wstring page = test::BuiltInText(kEnglishPage);
    std::vector<std::wstring> quoted =
        Between(page, std::wstring(1, kNameStart), std::wstring(1, kNameEnd));
    for (std::wstring& bold : Between(page, L"<strong>", L"</strong>")) {
        quoted.push_back(std::move(bold));
    }
    constexpr std::wstring_view kArrow = kArrowOfAPath;
    std::set<std::wstring> names;
    for (const std::wstring& piece : quoted) {
        // A link may stand inside the marks, and a path names a menu and its item.
        const std::wstring path = Readable(piece);
        for (size_t at = 0; at <= path.size();) {
            const size_t end = std::min(path.find(kArrow, at), path.size());
            names.insert(NameInTheHelp(std::wstring_view(path).substr(at, end - at)));
            at = end + kArrow.size();
        }
    }
    names.erase(L"");
    return names;
}

}  // namespace

TEST(TextKeysAreUnique) {
    std::set<std::wstring> keys;
    for (const TextEntry& text : kTexts) {
        CHECK_FOR(keys.insert(test::Lowercase(text.key)).second, text.key);
        CHECK_FOR(*text.english != L'\0', text.key);
        // The shortcut is added to the translated text, so the text itself has none.
        CHECK_FOR(std::wstring_view(text.english).find(L'\t') == std::wstring_view::npos, text.key);
        CHECK_FOR(*text.shortcut == L'\0' || *text.shortcut == L'\t', text.key);
    }
}

TEST(EveryBuiltInLanguageIsOffered) {
    const test::ScratchFolder folder;
    std::set<std::wstring> offered;
    for (const auto& language : app::LanguageCatalog(folder.path()).List()) {
        if (!language.id.empty()) {
            offered.insert(test::Lowercase(language.id));
        }
    }
    const std::vector<std::wstring> builtIn = BuiltInLanguages();
    CHECK(!builtIn.empty());
    CHECK((offered == std::set<std::wstring>(builtIn.begin(), builtIn.end())));
}

TEST(BuiltInLanguagesTranslateEveryText) {
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        CHECK_FOR(!core::LanguageName(file, L"").empty(), id);
        for (const TextEntry& text : kTexts) {
            const std::wstring what = id + L" " + text.key;
            const std::wstring* raw = file.Find(L"Strings", text.key);
            CHECK_FOR(raw != nullptr, what);
            if (!raw) {
                continue;
            }
            CHECK_FOR(IsAccepted(*raw, text.english), what);
            const std::wstring shown = core::ResolveTranslation(*raw, text.english);
            CHECK_FOR(AccessMarks(shown) == AccessMarks(text.english), what);
            CHECK_FOR(shown.find(L'\t') == std::wstring::npos, what);
        }
    }
}

// The menus of a photo and of the notification icon have no access letters, so no translation
// has any. The tests that look for two items with one letter walk the menu bars of the windows;
// these two menus exist only while they are shown. Letters in them need a test of their own.
TEST(ContextMenusHaveNoAccessLetters) {
    int items = 0;
    for (const TextEntry& text : kTexts) {
        const std::wstring_view key = text.key;
        if (key.starts_with(L"TrayMenu.") || key.starts_with(L"PhotoMenu.")) {
            CHECK_FOR(AccessMarks(text.english) == 0, text.key);
            ++items;
        }
    }
    CHECK(items > 0);
}

// Windows compares the letter of a menu with the key that was pressed without taking marks
// off: Alt+E does not choose "&Édition", and some keyboards type such a letter only with
// AltGr. Russian and Ukrainian have Cyrillic letters in their menus; every other language,
// Japanese, Chinese and Korean with "(&F)" among them, has plain Latin letters A to Z.
TEST(MenuAccessLettersHaveNoMarks) {
    const auto isPlainLatin = [](wchar_t sign) {
        return (sign >= L'A' && sign <= L'Z') || (sign >= L'a' && sign <= L'z');
    };
    const auto isPlainCyrillic = [](wchar_t sign) {
        return (sign >= 0x0410 && sign <= 0x044F) || sign == 0x0406 || sign == 0x0456;
    };
    const auto checkMarks = [&](std::wstring_view where, std::wstring_view text, bool latin) {
        int seen = 0;
        for (size_t i = 0; i + 1 < text.size(); ++i) {
            if (text[i] != L'&') {
                continue;
            }
            if (text[i + 1] == L'&') {
                ++i;
                continue;
            }
            const wchar_t letter = text[i + 1];
            const bool allowed = latin ? isPlainLatin(letter) : isPlainCyrillic(letter);
            CHECK_FOR(allowed, std::wstring(where) + L": " + std::wstring(text));
            ++seen;
        }
        return seen;
    };
    int marks = 0;
    for (const TextEntry& text : kTexts) {
        marks += checkMarks(text.key, text.english, true);
    }
    CHECK(marks > 50);
    for (const std::wstring& id : BuiltInLanguages()) {
        const bool latin = id != L"russian" && id != L"ukrainian";
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        for (const TextEntry& text : kTexts) {
            if (const std::wstring* raw = file.Find(L"Strings", text.key)) {
                checkMarks(id + L" " + text.key, *raw, latin);
            }
        }
    }
}

// The item in the menu of the notification icon opens the window of the settings, and whoever
// chose it looks for a window with that name. So the item is the title of the window with three
// dots, in English and in every language file. In English the word is "Settings". "Options" is
// what the menus of the Photo Manager and of the Crop Board are called.
TEST(ItemThatOpensTheSettingsIsNamedAsTheirWindow) {
    const auto english = [](std::wstring_view key) {
        for (const TextEntry& text : kTexts) {
            if (key == text.key) {
                return std::wstring(text.english);
            }
        }
        return std::wstring();
    };
    const wchar_t kItem[] = L"TrayMenu.MnOptions.Caption";
    const wchar_t kTitle[] = L"OptionsWnd.Form.Caption";
    CHECK(english(kItem) == L"Settings...");
    CHECK(english(kTitle) == L"Settings");
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        const std::wstring* item = file.Find(L"Strings", kItem);
        const std::wstring* title = file.Find(L"Strings", kTitle);
        CHECK_FOR(item && title && *item == *title + L"...", id);
    }
}

// The last item in the menu of the notification icon ends the program. "Close" is what the
// menus of the windows call the item that closes a window, and the program goes on after
// that. So the item is "Exit" in English, and no language file has the word of the item
// that closes a window for it.
TEST(ItemThatEndsTheProgramIsNotNamedAsOneThatClosesAWindow) {
    const std::wstring_view kItem = L"TrayMenu.MnClose.Caption";
    const wchar_t kCloseWindow[] = L"HelpBrowser.MnFileClose.Caption";
    int items = 0;
    for (const TextEntry& text : kTexts) {
        if (kItem == text.key) {
            CHECK(std::wstring_view(text.english) == L"Exit");
            ++items;
        }
    }
    CHECK(items == 1);
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        const std::wstring* item = file.Find(L"Strings", kItem);
        const std::wstring* closeWindow = file.Find(L"Strings", kCloseWindow);
        CHECK_FOR(item && closeWindow && NameInTheHelp(*item) != NameInTheHelp(*closeWindow), id);
    }
}

TEST(BuiltInLanguagesHaveNoUnknownTexts) {
    std::set<std::wstring> known;
    for (const TextEntry& text : kTexts) {
        known.insert(test::Lowercase(text.key));
    }
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        std::set<std::wstring> seen;
        for (const std::wstring& key : file.KeyNames(L"Strings")) {
            CHECK_FOR(known.contains(test::Lowercase(key)), id + L" " + key);
            CHECK_FOR(seen.insert(test::Lowercase(key)).second, id + L" " + key);
        }
    }
}

// A new profile starts in the language of Windows only if the file of that language says
// which languages of Windows it is for. English is the one without a file.
TEST(BuiltInLanguagesNameTheirLanguagesOfWindows) {
    const test::ScratchFolder folder;
    const app::LanguageCatalog catalog(folder.path());
    std::set<std::wstring> taken{L"en"};
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        const std::vector<std::wstring> locales = core::LanguageLocales(file);
        CHECK_FOR(!locales.empty(), id);
        for (const std::wstring& locale : locales) {
            const std::wstring what = id + L" for " + locale;
            CHECK_FOR(IsValidLocaleName(locale.c_str()), what);
            // No two languages are for the same one of Windows.
            CHECK_FOR(taken.insert(test::Lowercase(locale)).second, what);
            CHECK_FOR(test::Lowercase(catalog.ForLocales({locale})) == id, what);
        }
    }
}

// A language names a font if the font of a Windows in another language does not do for it.
// Pictures of the windows showed that for Japanese and Chinese. Korean looked right without
// one, but a Japanese caption in its Photo Manager was not smoothed. A name with a slip in it
// would do nothing, and nothing would say so.
TEST(BuiltInLanguagesNameTheFontsThatTheyNeed) {
    const std::map<std::wstring, std::wstring, std::less<>> fonts = {
        {L"chinese_simplified", L"Microsoft YaHei UI"},
        {L"japanese", L"Yu Gothic UI"},
        {L"korean", L"Malgun Gothic"},
    };
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        const auto named = fonts.find(id);
        const std::wstring expected = named == fonts.end() ? std::wstring() : named->second;
        const std::wstring font = core::LanguageFont(file);
        CHECK_FOR(font == expected, id + L" names \"" + font + L"\"");
    }
}

// French has a space before a colon, a question mark and the like, and inside its quotation
// marks. It has to be the one that keeps the two on one line. An editor can make a plain
// space of it, and the two look the same.
TEST(FrenchKeepsItsPunctuationWithItsWord) {
    constexpr wchar_t kOpeningQuote = 0x00AB;
    constexpr wchar_t kClosingQuote = 0x00BB;
    const std::wstring after = std::wstring(L":;?!") + kClosingQuote;
    const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(L"french.ini"));
    int spaces = 0;
    for (const TextEntry& text : kTexts) {
        const std::wstring* raw = file.Find(L"Strings", text.key);
        if (!raw) {
            continue;
        }
        for (size_t i = 0; i < raw->size(); ++i) {
            const wchar_t sign = (*raw)[i];
            if (after.find(sign) != std::wstring::npos) {
                CHECK_FOR(i > 0 && (*raw)[i - 1] == kNoBreakSpace, text.key);
                ++spaces;
            } else if (sign == kOpeningQuote) {
                CHECK_FOR(i + 1 < raw->size() && (*raw)[i + 1] == kNoBreakSpace, text.key);
                ++spaces;
            }
        }
    }
    CHECK(spaces > 0);
}

// "42.7%" is "42,7 %" in German. Windows knows the decimal sign of every language, and the help
// has a space before the percent sign in the languages that want one there: the one that keeps
// the two on one line.
TEST(ZoomIsWrittenAsTheHelpAndWindowsWriteIt) {
    constexpr wchar_t kKey[] = L"CropBoard.LblStatusZoom.Caption";
    const auto check = [](std::wstring_view format, const std::wstring& locale,
                          const std::wstring& pageName) {
        const std::wstring page = ReadableHelpPage(pageName);
        const bool spaced = page.find(L"100 %") != std::wstring::npos;
        CHECK_FOR(spaced != (page.find(L"100%") != std::wstring::npos), pageName);
        wchar_t decimal[8]{};
        CHECK_FOR(GetLocaleInfoEx(locale.c_str(), LOCALE_SDECIMAL | LOCALE_NOUSEROVERRIDE, decimal,
                                  static_cast<int>(std::size(decimal))) > 0,
                  locale);
        std::wstring expected = std::wstring(L"42") + decimal + L"7";
        if (spaced) {
            expected += kNoBreakSpace;
        }
        const int whole = 42;
        const int tenth = 7;
        CHECK_FOR(std::vformat(format, std::make_wformat_args(whole, tenth)) == expected + L"%",
                  locale);
    };

    std::wstring_view english;
    for (const TextEntry& text : kTexts) {
        if (std::wstring_view(text.key) == kKey) {
            english = text.english;
        }
    }
    CHECK(!english.empty());
    if (english.empty()) {
        return;
    }
    check(english, L"en-US", kEnglishPage);
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        const std::wstring* raw = file.Find(L"Strings", kKey);
        const std::wstring* page = file.Find(L"Strings", L"HelpBrowser.Page");
        const std::vector<std::wstring> locales = core::LanguageLocales(file);
        CHECK_FOR(raw && page && !locales.empty(), id);
        if (raw && page && !locales.empty()) {
            check(core::ResolveTranslation(*raw, english), locales.front(), *page);
        }
    }
}

TEST(EveryLanguageHasAHelpPage) {
    const test::ScratchFolder folder;
    const EnglishAfterwards restore;
    const app::LanguageCatalog catalog(folder.path());
    std::set<std::wstring> used;
    for (const auto& language : catalog.List()) {
        catalog.Activate(language.id);
        const std::wstring page = test::Lowercase(ui::strings::kHelpPage.str());
        CHECK_FOR(page.ends_with(L".htm") && win::FindContent(page).has_value(), language.name);
        used.insert(page);
    }
    // And no built-in page is left without its language.
    const std::vector<std::wstring> pages = test::BuiltInNamesEndingWith(L".htm");
    CHECK((used == std::set<std::wstring>(pages.begin(), pages.end())));
}

// The browser of the help chooses the letters of a page by the language that the page says it
// is in: a Chinese character has another shape in a Japanese font. And a language file that
// names the page of another language would show the help in that one.
TEST(HelpPagesSayWhichLanguageTheyAreIn) {
    constexpr std::wstring_view kStart = L"<html lang=\"";
    const auto languageOf = [kStart](const std::wstring& page) {
        const std::vector<std::wstring> said = Between(test::BuiltInText(page), kStart, L"\"");
        return said.size() == 1 ? test::Lowercase(said[0]) : std::wstring();
    };
    CHECK(languageOf(kEnglishPage) == L"en");
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        const std::wstring* page = file.Find(L"Strings", L"HelpBrowser.Page");
        CHECK_FOR(page != nullptr, id);
        if (!page) {
            continue;
        }
        const std::wstring said = languageOf(*page);
        bool isItsOwn = false;
        for (const std::wstring& locale : core::LanguageLocales(file)) {
            isItsOwn = isItsOwn || test::Lowercase(locale) == said;
        }
        CHECK_FOR(isItsOwn, id + L" shows " + *page + L", which is in \"" + said + L"\"");
    }
}

// The help names a menu, an item, a button or an option in the words of the interface, or
// its reader looks for something that is not there. The English page marks these names, and
// each page has to have them as its language file does. Where a text has one form in a menu
// and another in the Settings window, either will do.
TEST(HelpPagesCallTheInterfaceWhatTheirLanguagesDo) {
    struct Name {
        std::wstring english;
        std::vector<const wchar_t*> keys;
    };
    std::vector<Name> names;
    for (const std::wstring& quoted : NamesQuotedInTheEnglishHelp()) {
        Name name{quoted, {}};
        for (const TextEntry& text : kTexts) {
            if (NameInTheHelp(text.english) == quoted) {
                name.keys.push_back(text.key);
            }
        }
        // "smart" and the names of two folders are in quotation marks too.
        if (!name.keys.empty()) {
            names.push_back(std::move(name));
        }
    }
    CHECK(names.size() > 60);

    const std::wstring englishPage = ReadableHelpPage(kEnglishPage);
    for (const Name& name : names) {
        CHECK_FOR(englishPage.find(name.english) != std::wstring::npos, name.english);
    }
    for (const std::wstring& id : BuiltInLanguages()) {
        const core::IniDocument file = core::IniDocument::Parse(test::BuiltInText(id + L".ini"));
        const std::wstring* pageName = file.Find(L"Strings", L"HelpBrowser.Page");
        CHECK_FOR(pageName != nullptr, id);
        if (!pageName) {
            continue;
        }
        const std::wstring page = ReadableHelpPage(*pageName);
        CHECK_FOR(!page.empty(), id);
        for (const Name& name : names) {
            bool isThere = false;
            for (const wchar_t* key : name.keys) {
                const std::wstring* raw = file.Find(L"Strings", key);
                const std::wstring translated = raw ? NameInTheHelp(*raw) : std::wstring();
                isThere =
                    isThere || (!translated.empty() && page.find(translated) != std::wstring::npos);
            }
            CHECK_FOR(isThere, id + L": " + name.english);
        }
    }
}

// The test above passes over a name that is no text of the interface, so it did not notice
// that the English page had an option as "Allow dropping photos to desktop", which no menu
// has. Whatever the English page quotes is therefore a text of the interface, or one of the
// few other things that it has in quotation marks or in bold.
TEST(EnglishHelpQuotesTheInterfaceAndLittleElse) {
    const std::set<std::wstring> others = {
        L"all",   // in bold, in the warning about a profile that is restored
        L"Data",  // three folders
        L"images",
        L"languages",
        L"Shuffling photos",  // a topic
        L"smart",
        L"smart autorun",
    };
    int texts = 0;
    for (const std::wstring& quoted : NamesQuotedInTheEnglishHelp()) {
        bool isText = false;
        for (const TextEntry& text : kTexts) {
            isText = isText || NameInTheHelp(text.english) == quoted;
        }
        CHECK_FOR(isText || others.contains(quoted), quoted);
        texts += isText ? 1 : 0;
    }
    CHECK(texts > 60);
}
