// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <format>
#include <string>
#include <vector>

#include "core/ini_document.hpp"
#include "core/language_file.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(PlaceholdersAreCounted) {
    CHECK(CountPlaceholders(L"plain") == 0);
    CHECK(CountPlaceholders(L"{} of {}") == 2);
    CHECK(CountPlaceholders(L"{{not}} {}") == 1);
    CHECK(CountPlaceholders(L"{{}}") == 0);
}

TEST(TranslationConvertsPrintfPlaceholders) {
    CHECK(ResolveTranslation(L"Фото: %i", L"Photos: {}") == L"Фото: {}");
    CHECK(ResolveTranslation(L"%d из %d", L"{} of {}") == L"{} из {}");
    CHECK(ResolveTranslation(L"«%s»", L"“{}”") == L"«{}»");
    CHECK(ResolveTranslation(L"100%% %s", L"{}") == L"100% {}");
}

TEST(TranslationResultCanBeFormatted) {
    const std::wstring format = ResolveTranslation(L"{%i} 50%%", L"{}");
    const int value = 7;
    CHECK(std::vformat(format, std::make_wformat_args(value)) == L"{7} 50%");
}

TEST(BadTranslationFallsBackToEnglish) {
    CHECK(ResolveTranslation(L"", L"Photos: {}") == L"Photos: {}");
    CHECK(ResolveTranslation(L"Фотографии", L"Photos: {}") == L"Photos: {}");
    CHECK(ResolveTranslation(L"%i %i", L"Photos: {}") == L"Photos: {}");
    CHECK(ResolveTranslation(L"{}", L"Photos: {}") == L"Photos: {}");
}

TEST(TextWithoutPlaceholdersStaysVerbatim) {
    CHECK(ResolveTranslation(L"50% {готово}", L"Done") == L"50% {готово}");
}

TEST(TranslationExpandsLineBreaks) {
    CHECK(ResolveTranslation(L"Папка:\\n%s", L"Folder:\n{}") == L"Папка:\n{}");
}

TEST(LanguageNameComesFromTheFile) {
    const IniDocument file =
        IniDocument::Parse(L"[Main]\r\nName=Русский\r\n[Strings]\r\nA.B=C\r\n");
    CHECK(LanguageName(file, L"russian") == L"Русский");
    CHECK(*file.Find(L"Strings", L"A.B") == L"C");
    CHECK(LanguageName(IniDocument::Parse(L"[Strings]\r\nA=B\r\n"), L"russian") == L"russian");
}

TEST(LanguageFontComesFromTheFile) {
    const IniDocument file =
        IniDocument::Parse(L"[Main]\r\nName=日本語\r\nFont=Yu Gothic UI\r\n[Strings]\r\nA.B=C\r\n");
    CHECK(LanguageFont(file) == L"Yu Gothic UI");
    // Most languages are well served by the font of any Windows and name none.
    CHECK(LanguageFont(IniDocument::Parse(L"[Main]\r\nName=Русский\r\n")).empty());
    CHECK(LanguageFont(IniDocument::Parse(L"[Main]\r\nFont=\r\n")).empty());
    CHECK(LanguageFont(IniDocument::Parse(L"[Strings]\r\nFont=Arial\r\n")).empty());
    // The name of a family has 31 characters at most.
    const std::wstring longest(31, L'a');
    CHECK(LanguageFont(IniDocument::Parse(L"[Main]\r\nFont=" + longest)) == longest);
    CHECK(LanguageFont(IniDocument::Parse(L"[Main]\r\nFont=" + longest + L"a")).empty());
}

TEST(LanguageNamesTheLanguagesOfWindowsItIsFor) {
    const auto localesOf = [](const wchar_t* main) {
        return LanguageLocales(IniDocument::Parse(std::wstring(L"[Main]\r\n") + main + L"\r\n"));
    };
    using Locales = std::vector<std::wstring>;
    CHECK(localesOf(L"Locale=ru") == Locales{L"ru"});
    CHECK((localesOf(L"Locale=pt-PT, pt") == Locales{L"pt-PT", L"pt"}));
    // As a translator may write them.
    CHECK(
        (localesOf(L"Locale= zh-CN ,zh_SG,,zh-Hans ,") == Locales{L"zh-CN", L"zh-SG", L"zh-Hans"}));
    CHECK(localesOf(L"Name=Русский").empty());
    CHECK(localesOf(L"Locale=").empty());
    CHECK(LanguageLocales(IniDocument::Parse(L"[Strings]\r\nLocale=ru\r\n")).empty());
}

TEST(ListOfWindowsIsReadToItsEndAndNoFurther) {
    using namespace std::string_view_literals;
    using Names = std::vector<std::wstring>;
    const Names two = {L"pt-BR", L"en-US"};
    CHECK(ZeroEndedNames(L"pt-BR\0en-US\0\0"sv) == two);
    CHECK(ZeroEndedNames(L"uk-UA\0\0"sv) == Names{L"uk-UA"});
    // An empty name ends the list, whatever is after it.
    CHECK(ZeroEndedNames(L"pt-BR\0en-US\0\0ja-JP\0"sv) == two);
    // A list without its end, as Windows should never give one.
    CHECK(ZeroEndedNames(L"pt-BR\0en-US\0"sv) == two);
    CHECK(ZeroEndedNames(L"pt-BR\0en-US"sv) == two);
    CHECK(ZeroEndedNames(L""sv).empty());
    CHECK(ZeroEndedNames(L"\0\0"sv).empty());
    CHECK(ZeroEndedNames(L"\0pt-BR\0"sv).empty());
}

namespace {

// The languages that the program is to get, with both kinds of Portuguese.
std::vector<LanguageOffer> Offers() {
    return {{L"brazilian", {L"pt-BR"}},
            {L"chinese", {L"zh-CN", L"zh-SG", L"zh-Hans"}},
            {L"german", {L"de"}},
            {L"portuguese", {L"pt-PT", L"pt"}},
            {L"russian", {L"ru"}}};
}

std::wstring LanguageFor(const std::vector<std::wstring>& preferred,
                         const std::vector<LanguageOffer>& offers = Offers()) {
    return LanguageForLocales(preferred, offers);
}

}  // namespace

TEST(LanguageOfWindowsGivesTheLanguageOfTheProgram) {
    CHECK(LanguageFor({L"ru-RU"}) == L"russian");
    CHECK(LanguageFor({L"ru"}) == L"russian");
    CHECK(LanguageFor({L"RU-ru"}) == L"russian");
    CHECK(LanguageFor({L"de-AT"}) == L"german");
    // A language that the program does not have leaves it in English.
    CHECK(LanguageFor({L"fr-FR"}).empty());
    CHECK(LanguageFor({}).empty());
    CHECK(LanguageFor({L""}).empty());
    CHECK(LanguageFor({L"ru-RU"}, {}).empty());
    // Only whole parts of a name count.
    CHECK(LanguageFor({L"rup"}).empty());
    CHECK(LanguageFor({L"r"}).empty());
}

TEST(CountryDecidesBetweenTwoKindsOfALanguage) {
    CHECK(LanguageFor({L"pt-BR"}) == L"brazilian");
    CHECK(LanguageFor({L"pt-PT"}) == L"portuguese");
    // Every other country gets the kind that is offered for the language alone.
    CHECK(LanguageFor({L"pt-AO"}) == L"portuguese");
    CHECK(LanguageFor({L"pt"}) == L"portuguese");
    // A name loses its last part until something is offered for the rest.
    CHECK(LanguageFor({L"zh-CN"}) == L"chinese");
    CHECK(LanguageFor({L"zh-Hans-CN"}) == L"chinese");
    CHECK(LanguageFor({L"zh-Hans"}) == L"chinese");
    // Nothing is offered for Chinese alone, so the other script stays in English.
    CHECK(LanguageFor({L"zh-TW"}).empty());
    CHECK(LanguageFor({L"zh-Hant-HK"}).empty());
}

TEST(LanguagesOfWindowsAreTriedInTheOrderOfTheUser) {
    CHECK(LanguageFor({L"fr-FR", L"ru-RU", L"de-DE"}) == L"russian");
    CHECK(LanguageFor({L"zh-TW", L"de-DE"}) == L"german");
    // English is a language of the program too, though it has no file: who has it before
    // Russian gets it.
    CHECK(LanguageFor({L"en-US", L"ru-RU"}).empty());
    CHECK(LanguageFor({L"fr-FR", L"en-GB", L"ru-RU"}).empty());
    CHECK(LanguageFor({L"ru-RU", L"en-US"}) == L"russian");
}

TEST(FileCanOfferAKindOfEnglish) {
    std::vector<LanguageOffer> offers = Offers();
    offers.push_back({L"british", {L"en-GB"}});
    CHECK(LanguageFor({L"en-GB", L"ru-RU"}, offers) == L"british");
    CHECK(LanguageFor({L"en-US", L"ru-RU"}, offers).empty());
    CHECK(LanguageFor({L"en-AU"}, offers).empty());
    // Of two files for one language, the first one counts.
    offers.insert(offers.begin(), {L"another", {L"ru"}});
    CHECK(LanguageFor({L"ru-RU"}, offers) == L"another");
}
