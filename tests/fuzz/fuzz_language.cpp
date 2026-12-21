// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A language file, which anyone can put into the profile: any bytes, decoded as the program
// decodes a text file. Every text of it that takes the place of one with placeholders can be
// formatted with as many values: std::vformat throws on a text that it cannot read, and the
// program does not catch that. Every key of the file is found with its own value, however many
// its section has. tools/fuzz.ps1 starts from the built-in language files.

#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/ini_document.hpp"
#include "core/language_file.hpp"
#include "fuzz_support.hpp"
#include "win/file_io.hpp"

using namespace polarpins;

namespace {

// A whole input as a translation only up to this length. Beyond it, formatting it in the place of
// each text would make every run slow.
constexpr size_t kMaxWholeTranslation = 512;

struct Text {
    const wchar_t* key;
    const wchar_t* english;
};

constexpr Text kTexts[] = {
#define POLARPINS_TEXT(name, key, english, shortcut) {key, english},
#include "ui/strings.inc"
#undef POLARPINS_TEXT
};

void CheckTranslation(std::wstring_view raw, const Text& text) {
    const int wanted = core::CountPlaceholders(text.english);
    const std::wstring translation = core::ResolveTranslation(raw, text.english);
    if (wanted == 0) {
        return;
    }
    if (core::CountPlaceholders(translation) != wanted) {
        fuzz::Fail("a translation has the placeholders of the English text");
    }
    // The program passes numbers and texts.
    const int number = 7;
    const std::wstring name = L"name";
    const double share = 0.5;
    try {
        static_cast<void>(std::vformat(translation, std::make_wformat_args(name, number, share)));
    } catch (const std::format_error&) {
        fuzz::Fail("a translation can be formatted");
    }
}

}  // namespace

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    fuzz::WriteSeedsIfAsked({
        fuzz::BytesOf(std::wstring_view(L"[Main]\r\nName=Test\r\nLocale=pt-BR, pt\r\n"
                                        L"Font=Yu Gothic UI\r\n[Strings]\r\n"
                                        L"Main.Error.OpenPhoto=%s 100%% {%d}\\n%i\r\n")),
        fuzz::BytesOf("[Strings]\nMain.Error=Erreur\n"),
    });
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, size_t size) {
    const std::wstring text =
        win::DecodeText(std::string_view(reinterpret_cast<const char*>(data), size));
    const core::IniDocument ini = core::IniDocument::Parse(text);
    fuzz::CheckEveryKeyIsFound(ini);
    core::LanguageName(ini, L"file name");
    core::LanguageFont(ini);
    const std::vector<core::LanguageOffer> offers{
        {L"this", core::LanguageLocales(ini)},
        {L"other", {L"pt-BR", L"pt"}},
    };
    core::LanguageForLocales(core::ZeroEndedNames(text), offers);

    for (const Text& entry : kTexts) {
        if (const std::wstring* raw = ini.Find(L"Strings", entry.key)) {
            CheckTranslation(*raw, entry);
        }
        // Any text at all in the place of those with placeholders.
        if (text.size() <= kMaxWholeTranslation && core::CountPlaceholders(entry.english) > 0) {
            CheckTranslation(text, entry);
        }
    }
    return 0;
}
