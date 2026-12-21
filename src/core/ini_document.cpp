// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/ini_document.hpp"

#include <algorithm>
#include <cwctype>

namespace polarpins::core {
namespace {

// A section with no more keys than this is searched for a key, a longer one
// has them in the index. A photo has 26 keys. Measured in 2026-12 with names
// of one length, which take the longest to tell apart: up to about 30 keys
// the search finds a key as quickly as the index, and a section is parsed
// quicker with it up to about 80.
constexpr std::size_t kMostKeysSearched = 32;

std::wstring_view Trim(std::wstring_view text) {
    while (!text.empty() && std::iswspace(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && std::iswspace(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

// A to Z in lower case, and every other character as it is: only these letters
// have no case in a name. towlower gave the same, since the program never calls
// setlocale, but it took half the time of saving and reading a list of photos.
constexpr wchar_t Lower(wchar_t c) {
    return c >= L'A' && c <= L'Z' ? static_cast<wchar_t>(c + (L'a' - L'A')) : c;
}

// Two names are the same section, or the same key of a section, if these are
// equal.
std::wstring LookupName(std::wstring_view name) {
    std::wstring lookup(name);
    std::ranges::transform(lookup, lookup.begin(), Lower);
    return lookup;
}

}  // namespace

// The lookup names are equal then, and this makes none.
bool EqualsIgnoreCase(std::wstring_view a, std::wstring_view b) {
    return std::ranges::equal(a, b,
                              [](wchar_t x, wchar_t y) { return x == y || Lower(x) == Lower(y); });
}

IniDocument IniDocument::Parse(std::wstring_view text) {
    IniDocument document;
    std::optional<std::size_t> current;

    while (!text.empty()) {
        const size_t lineEnd = text.find(L'\n');
        const std::wstring_view rawLine = text.substr(0, lineEnd);
        text.remove_prefix(lineEnd == std::wstring_view::npos ? text.size() : lineEnd + 1);

        const std::wstring_view line = Trim(rawLine);
        if (line.empty() || line.front() == L';') {
            continue;
        }
        if (line.front() == L'[' && line.back() == L']') {
            current = document.GetOrAddSection(Trim(line.substr(1, line.size() - 2)));
            continue;
        }
        const size_t separator = line.find(L'=');
        if (current.has_value() && separator != std::wstring_view::npos) {
            document.SetIn(*current, Trim(line.substr(0, separator)),
                           Trim(line.substr(separator + 1)));
        }
    }
    return document;
}

std::wstring IniDocument::Serialize() const {
    std::wstring text;
    for (const Section& section : sections_) {
        text += L'[';
        text += section.name;
        text += L"]\r\n";
        for (const Entry& entry : section.entries) {
            text += entry.key;
            text += L'=';
            text += entry.value;
            text += L"\r\n";
        }
    }
    return text;
}

std::vector<std::wstring> IniDocument::SectionNames() const {
    std::vector<std::wstring> names;
    names.reserve(sections_.size());
    for (const Section& section : sections_) {
        names.push_back(section.name);
    }
    return names;
}

std::vector<std::wstring> IniDocument::KeyNames(std::wstring_view section) const {
    std::vector<std::wstring> names;
    if (const std::optional<std::size_t> found = FindSection(section); found.has_value()) {
        const std::vector<Entry>& entries = sections_[*found].entries;
        names.reserve(entries.size());
        for (const Entry& entry : entries) {
            names.push_back(entry.key);
        }
    }
    return names;
}

bool IniDocument::HasSection(std::wstring_view section) const {
    return FindSection(section).has_value();
}

std::optional<std::size_t> IniDocument::FindSection(std::wstring_view name) const {
    const auto found = sectionIndex_.find(LookupName(name));
    return found == sectionIndex_.end() ? std::nullopt : std::optional(found->second);
}

std::size_t IniDocument::GetOrAddSection(std::wstring_view name) {
    const auto [found, added] = sectionIndex_.try_emplace(LookupName(name), sections_.size());
    if (added) {
        sections_.push_back({std::wstring(name), {}});
    }
    return found->second;
}

std::size_t IniDocument::PlaceOfKey(std::size_t section, std::wstring_view key) const {
    const std::vector<Entry>& entries = sections_[section].entries;
    if (entries.size() <= kMostKeysSearched) {
        const auto it = std::ranges::find_if(
            entries, [key](const Entry& entry) { return EqualsIgnoreCase(entry.key, key); });
        return static_cast<std::size_t>(it - entries.begin());
    }
    const auto found = keyIndex_.find(std::pair(section, LookupName(key)));
    return found == keyIndex_.end() ? entries.size() : found->second;
}

const std::wstring* IniDocument::Find(std::wstring_view section, std::wstring_view key) const {
    const std::optional<std::size_t> found = FindSection(section);
    if (!found.has_value()) {
        return nullptr;
    }
    const std::vector<Entry>& entries = sections_[*found].entries;
    const std::size_t place = PlaceOfKey(*found, key);
    return place < entries.size() ? &entries[place].value : nullptr;
}

void IniDocument::Set(std::wstring_view section, std::wstring_view key, std::wstring_view value) {
    SetIn(GetOrAddSection(section), key, value);
}

void IniDocument::SetIn(std::size_t section, std::wstring_view key, std::wstring_view value) {
    std::wstring clean(value);
    std::ranges::replace_if(clean, [](wchar_t c) { return c == L'\r' || c == L'\n'; }, L' ');

    std::vector<Entry>& entries = sections_[section].entries;
    const std::size_t place = PlaceOfKey(section, key);
    if (place < entries.size()) {
        entries[place].value = std::move(clean);
        return;
    }
    entries.emplace_back(std::wstring(key), std::move(clean));
    if (entries.size() > kMostKeysSearched) {
        // The section has just become a long one, and then none of its keys
        // is in the index yet, or it has been one, and then only this key.
        const std::size_t first = entries.size() == kMostKeysSearched + 1 ? 0 : place;
        for (std::size_t i = first; i < entries.size(); ++i) {
            keyIndex_.try_emplace(std::pair(section, LookupName(entries[i].key)), i);
        }
    }
}

}  // namespace polarpins::core
