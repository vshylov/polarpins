// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/ini_document.hpp"

namespace polarpins::core {

// The language's own name from its file, or the fallback if the file has none.
std::wstring LanguageName(const IniDocument& file, std::wstring_view fallback);

// The family of the font that the file asks for under `[Main] Font=`, or
// nothing. A language asks for one when its letters look poor in the font of a
// Windows in another language, as Japanese does in that of an English one. A
// name that no font can have, being longer than the 31 characters of a family,
// is nothing as well.
std::wstring LanguageFont(const IniDocument& file);

// The languages of Windows that the file is a translation for, from `[Main]
// Locale=`: their names as Windows has them, such as `pt-BR`, or only the
// beginning of one, such as `pt` for Portuguese wherever it is spoken. Several
// names are separated by commas.
std::vector<std::wstring> LanguageLocales(const IniDocument& file);

// The names in a list as Windows gives one: each name ends with a zero, and an
// empty name ends the list. A list that is cut short is read to its end, and
// nothing beyond it.
std::vector<std::wstring> ZeroEndedNames(std::wstring_view list);

// A language that the program has, and the languages of Windows it is for.
struct LanguageOffer {
    std::wstring id;
    std::vector<std::wstring> locales;
};

// The language for someone who has not chosen one: that of the first language
// in the list, which is in the order of the user's liking, that anything is
// offered for. A name such as `zh-Hans-CN` is looked for as it is, then as
// `zh-Hans` and as `zh`. English, which has no file, is offered for `en` after
// everything else. It has an empty id, which is also the answer if nothing in
// the list is offered.
std::wstring LanguageForLocales(std::span<const std::wstring> preferred,
                                std::span<const LanguageOffer> offers);

// The number of {} placeholders. Doubled braces are literal braces.
int CountPlaceholders(std::wstring_view format);

// Turns a translated string into the program's format: %s, %d and %i become {}.
// An empty translation, or one with a different number of placeholders than
// the English text, gives the English text, so a bad file cannot break formatting.
std::wstring ResolveTranslation(std::wstring_view raw, std::wstring_view english);

}  // namespace polarpins::core
