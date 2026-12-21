// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace polarpins::core {

// Whether two names are the same if the case of the letters A to Z does not count.
bool EqualsIgnoreCase(std::wstring_view a, std::wstring_view b);

// An INI file in memory. In the names of sections and keys the case of the
// letters A to Z does not count, and the order of sections and keys is
// preserved.
class IniDocument {
public:
    static IniDocument Parse(std::wstring_view text);
    std::wstring Serialize() const;

    std::vector<std::wstring> SectionNames() const;
    bool HasSection(std::wstring_view section) const;
    // The keys of the section in file order, none if it does not exist.
    std::vector<std::wstring> KeyNames(std::wstring_view section) const;

    // Returns nullptr if the key does not exist.
    const std::wstring* Find(std::wstring_view section, std::wstring_view key) const;

    // Line breaks in the value are replaced with spaces.
    void Set(std::wstring_view section, std::wstring_view key, std::wstring_view value);

private:
    struct Entry {
        std::wstring key;
        std::wstring value;
    };
    struct Section {
        std::wstring name;
        std::vector<Entry> entries;
    };

    // The number of a section is its place in sections_.
    std::optional<std::size_t> FindSection(std::wstring_view name) const;
    std::size_t GetOrAddSection(std::wstring_view name);
    // Where the key is in the entries of the section, their number if it is
    // not there.
    std::size_t PlaceOfKey(std::size_t section, std::wstring_view key) const;
    void SetIn(std::size_t section, std::wstring_view key, std::wstring_view value);

    std::vector<Section> sections_;
    // Where each section is in sections_, by its name in lower case. The list
    // of photos has a section for each photo, and a key of each is looked up
    // or set: searching all of them each time made saving 1000 photos take a
    // quarter of a second, on the thread that the desktop waits for.
    std::unordered_map<std::wstring, std::size_t> sectionIndex_;
    // Where the keys of the long sections are in their entries, by the number
    // of the section and the name of the key in lower case. A section is long
    // once it has more keys than a search is quick for: those of a photo and
    // of the options are short and cost nothing here, the texts of a language
    // file are long, and a file of someone else can have any number of keys.
    // It is a tree, which takes no longer for names that were chosen to make
    // it slow.
    std::map<std::pair<std::size_t, std::wstring>, std::size_t> keyIndex_;
};

}  // namespace polarpins::core
