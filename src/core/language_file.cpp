// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/language_file.hpp"

#include <algorithm>
#include <memory>

namespace polarpins::core {
namespace {

std::wstring ToFormatString(std::wstring_view raw) {
    std::wstring result;
    result.reserve(raw.size() + 4);
    size_t i = 0;
    while (i < raw.size()) {
        const wchar_t c = raw[i];
        const wchar_t next = i + 1 < raw.size() ? raw[i + 1] : L'\0';
        if (c == L'{' || c == L'}') {
            result += c;
            result += c;
        } else if (c == L'%' && (next == L's' || next == L'd' || next == L'i')) {
            result += L"{}";
            ++i;  // the letter goes with the percent sign
        } else if (c == L'%' && next == L'%') {
            result += L'%';
            ++i;
        } else {
            result += c;
        }
        ++i;
    }
    return result;
}

// Language files keep a line break in a value as the two characters \n.
std::wstring ExpandLineBreaks(std::wstring_view raw) {
    std::wstring result;
    result.reserve(raw.size());
    size_t i = 0;
    while (i < raw.size()) {
        if (raw.substr(i, 2) == L"\\n") {
            result += L'\n';
            i += 2;
        } else {
            result += raw[i];
            ++i;
        }
    }
    return result;
}

std::wstring_view Trimmed(std::wstring_view text) {
    constexpr std::wstring_view kBlanks = L" \t";
    const size_t first = text.find_first_not_of(kBlanks);
    if (first == std::wstring_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kBlanks) - first + 1);
}

// The names of languages have only Latin letters, digits and hyphens, and
// Windows writes them now as `pt-BR` and now as `pt-br`.
bool SameName(std::wstring_view a, std::wstring_view b) {
    const auto lower = [](wchar_t c) {
        return c >= L'A' && c <= L'Z' ? static_cast<wchar_t>(c - L'A' + L'a') : c;
    };
    return std::ranges::equal(a, b, {}, lower, lower);
}

// The first of the offers that is for this language of Windows, or nothing.
const LanguageOffer* OfferFor(std::wstring_view name, std::span<const LanguageOffer> offers) {
    const auto found = std::ranges::find_if(offers, [name](const LanguageOffer& offer) {
        return std::ranges::any_of(
            offer.locales, [name](const std::wstring& locale) { return SameName(locale, name); });
    });
    return found == offers.end() ? nullptr : std::to_address(found);
}

}  // namespace

std::wstring LanguageName(const IniDocument& file, std::wstring_view fallback) {
    const std::wstring* name = file.Find(L"Main", L"Name");
    return name && !name->empty() ? *name : std::wstring(fallback);
}

std::wstring LanguageFont(const IniDocument& file) {
    constexpr size_t kLongestFamily = 31;  // LF_FACESIZE of Windows, less the end of the text
    const std::wstring* font = file.Find(L"Main", L"Font");
    return font && font->size() <= kLongestFamily ? *font : std::wstring();
}

std::vector<std::wstring> LanguageLocales(const IniDocument& file) {
    std::vector<std::wstring> locales;
    const std::wstring* listed = file.Find(L"Main", L"Locale");
    std::wstring_view rest = listed ? std::wstring_view(*listed) : std::wstring_view();
    while (!rest.empty()) {
        const size_t comma = std::min(rest.find(L','), rest.size());
        std::wstring name(Trimmed(rest.substr(0, comma)));
        // Some write `pt_BR`, as other systems do.
        std::ranges::replace(name, L'_', L'-');
        if (!name.empty()) {
            locales.push_back(std::move(name));
        }
        rest.remove_prefix(std::min(comma + 1, rest.size()));
    }
    return locales;
}

std::vector<std::wstring> ZeroEndedNames(std::wstring_view list) {
    std::vector<std::wstring> names;
    while (!list.empty() && list.front() != L'\0') {
        const std::wstring_view name = list.substr(0, list.find(L'\0'));
        names.emplace_back(name);
        list.remove_prefix(std::min(name.size() + 1, list.size()));
    }
    return names;
}

std::wstring LanguageForLocales(std::span<const std::wstring> preferred,
                                std::span<const LanguageOffer> offers) {
    for (std::wstring_view name : preferred) {
        while (!name.empty()) {
            if (const LanguageOffer* offer = OfferFor(name, offers)) {
                return offer->id;
            }
            if (SameName(name, L"en")) {
                return {};
            }
            // Without its last part, or nothing if it has only one.
            const size_t hyphen = name.rfind(L'-');
            name = name.substr(0, hyphen == std::wstring_view::npos ? 0 : hyphen);
        }
    }
    return {};
}

int CountPlaceholders(std::wstring_view format) {
    int count = 0;
    size_t i = 0;
    while (i + 1 < format.size()) {
        const std::wstring_view pair = format.substr(i, 2);
        if (pair == L"{}") {
            ++count;
        }
        // An opening brace goes with the character after it, which closes or
        // doubles it, and a doubled closing brace goes as one.
        const bool together = pair[0] == L'{' || pair == L"}}";
        i += together ? 2 : 1;
    }
    return count;
}

std::wstring ResolveTranslation(std::wstring_view raw, std::wstring_view english) {
    if (raw.empty()) {
        return std::wstring(english);
    }
    std::wstring text = ExpandLineBreaks(raw);
    const int wanted = CountPlaceholders(english);
    if (wanted == 0) {
        return text;
    }
    std::wstring format = ToFormatString(text);
    return CountPlaceholders(format) == wanted ? format : std::wstring(english);
}

}  // namespace polarpins::core
