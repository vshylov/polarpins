// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <chrono>
#include <format>
#include <string>
#include <string_view>
#include <vector>

#include "core/ini_document.hpp"
#include "test_framework.hpp"
#include "time_by_length.hpp"

using namespace polarpins::core;
using namespace polarpins::test;

TEST(IniParsesSectionsAndKeys) {
    const IniDocument ini =
        IniDocument::Parse(L"\r\n[One]\r\nA=1\r\nB = two words \r\n; note\r\n[Two]\nC=x=y\n");
    CHECK((ini.SectionNames() == std::vector<std::wstring>{L"One", L"Two"}));
    CHECK(*ini.Find(L"One", L"A") == L"1");
    CHECK(*ini.Find(L"One", L"B") == L"two words");
    CHECK(*ini.Find(L"Two", L"C") == L"x=y");
    CHECK(ini.Find(L"One", L"C") == nullptr);
    CHECK(ini.Find(L"Three", L"A") == nullptr);
    CHECK((ini.KeyNames(L"one") == std::vector<std::wstring>{L"A", L"B"}));
    CHECK(ini.KeyNames(L"Three").empty());
}

TEST(IniIsCaseInsensitive) {
    const IniDocument ini = IniDocument::Parse(L"[Photos]\nLocked=1\n");
    CHECK(*ini.Find(L"PHOTOS", L"locked") == L"1");
}

TEST(IniSectionThatComesAgainIsTheSameOne) {
    IniDocument ini = IniDocument::Parse(L"[Photos]\nA=1\n[Program]\nB=2\n[PHOTOS]\nC=3\nA=4\n");
    CHECK((ini.SectionNames() == std::vector<std::wstring>{L"Photos", L"Program"}));
    CHECK((ini.KeyNames(L"photos") == std::vector<std::wstring>{L"A", L"C"}));
    CHECK(*ini.Find(L"Photos", L"A") == L"4");
    ini.Set(L"program", L"D", L"5");
    ini.Set(L"Third", L"E", L"6");
    CHECK((ini.SectionNames() == std::vector<std::wstring>{L"Photos", L"Program", L"Third"}));
    CHECK(ini.Serialize() ==
          L"[Photos]\r\nA=4\r\nC=3\r\n[Program]\r\nB=2\r\nD=5\r\n[Third]\r\nE=6\r\n");
    // A copy finds its own sections.
    IniDocument copy = ini;
    copy.Set(L"THIRD", L"E", L"7");
    CHECK(*copy.Find(L"third", L"e") == L"7" && *ini.Find(L"Third", L"E") == L"6");
    CHECK(!ini.HasSection(L"Fourth") && ini.Find(L"Fourth", L"A") == nullptr);
}

namespace {

// How long a section of so many keys takes to read and to give each of them,
// the shortest of three times.
std::chrono::steady_clock::duration TimeToReadAndFind(int keys) {
    std::wstring text = L"[Strings]\r\n";
    std::vector<std::wstring> names;
    for (int i = 0; i < keys; ++i) {
        names.push_back(std::format(L"Main.Text.{}", i));
        text += names.back() + L"=A text\r\n";
    }
    auto shortest = std::chrono::steady_clock::duration::max();
    for (int run = 0; run < 3; ++run) {
        const auto started = std::chrono::steady_clock::now();
        const IniDocument ini = IniDocument::Parse(text);
        size_t found = 0;
        for (const std::wstring& name : names) {
            found += ini.Find(L"Strings", name) ? 1 : 0;
        }
        shortest = std::min(shortest, std::chrono::steady_clock::now() - started);
        CHECK(found == names.size());
    }
    return shortest;
}

}  // namespace

// A language file has all its texts in one section, and anyone can put such a
// file into a profile or a backup. It is read on the thread that the desktop
// waits for. When each key was looked for among all the others of its section,
// 64 000 keys in a file of 2 MB took two minutes in Release.
TEST(LongSectionTakesNoLongerThanItsLength) {
    CHECK(TakesNoLongerThanItsLength(TimeToReadAndFind, 1000));
}

namespace {

// The value of the key, or a text that no test sets if the key is not there.
std::wstring ValueOf(const IniDocument& ini, std::wstring_view section, std::wstring_view key) {
    const std::wstring* value = ini.Find(section, key);
    return value ? *value : L"(no such key)";
}

}  // namespace

// A section is searched for a key while it has few of them, and has an index
// of them once it has many. To those who use it, it is the same section at
// every length.
TEST(IniSectionOfAnyLengthHasEveryKeyOnce) {
    for (int keys = 1; keys <= 80; ++keys) {
        const std::wstring length = std::format(L"{} keys", keys);
        IniDocument ini;
        std::vector<std::wstring> names;
        for (int i = 0; i < keys; ++i) {
            names.push_back(std::format(L"Key{}", i));
            ini.Set(L"Long", names.back(), std::to_wstring(i));
            // Another section has keys with the same names, and they are its own.
            ini.Set(L"Other", names.back(), L"other");
        }
        bool found = true;
        for (int i = 0; i < keys; ++i) {
            found = found &&
                    ValueOf(ini, L"LONG", std::format(L"KEY{}", i)) == std::to_wstring(i) &&
                    ValueOf(ini, L"other", std::format(L"key{}", i)) == L"other";
        }
        CHECK_FOR(found, length);
        CHECK_FOR(ini.KeyNames(L"long") == names && ini.KeyNames(L"Other") == names, length);
        CHECK_FOR(ini.Find(L"Long", std::format(L"Key{}", keys)) == nullptr, length);
        CHECK_FOR(ini.Find(L"Long", L"Key") == nullptr, length);
        CHECK_FOR(ini.Find(L"Third", L"Key0") == nullptr, length);

        // A key that is set again keeps its place and its name, in whatever
        // case it comes, and takes the new value.
        for (int i = 0; i < keys; i += 7) {
            ini.Set(L"long", std::format(L"KEY{}", i), L"again");
        }
        ini.Set(L"Long", names.back(), L"last");
        bool replaced = ini.KeyNames(L"Long") == names;
        for (int i = 0; i < keys; ++i) {
            const std::wstring wanted = i == keys - 1 ? L"last"
                                        : i % 7 == 0  ? L"again"
                                                      : std::to_wstring(i);
            replaced = replaced && ValueOf(ini, L"Long", names[static_cast<size_t>(i)]) == wanted;
        }
        CHECK_FOR(replaced, length);

        // A copy has its own keys, and what is saved is read as the same.
        IniDocument copy = ini;
        copy.Set(L"Long", L"key0", L"of the copy");
        copy.Set(L"Long", L"One more", L"1");
        CHECK_FOR(ValueOf(copy, L"Long", L"Key0") == L"of the copy" &&
                      ValueOf(ini, L"Long", L"Key0") == (keys == 1 ? L"last" : L"again") &&
                      copy.Find(L"Long", L"one more") && !ini.Find(L"Long", L"one more"),
                  length);
        CHECK_FOR(IniDocument::Parse(ini.Serialize()).Serialize() == ini.Serialize(), length);
        CHECK_FOR(IniDocument::Parse(copy.Serialize()).Serialize() == copy.Serialize(), length);
    }
}

// In a file, a key can come again far below, and so can its section.
TEST(IniKeyThatComesAgainInALongSectionIsTheSameOne) {
    for (const int keys : {5, 40, 200}) {
        const std::wstring length = std::format(L"{} keys", keys);
        std::wstring text = L"[Strings]\r\n";
        std::vector<std::wstring> names;
        for (int i = 0; i < keys; ++i) {
            names.push_back(std::format(L"Key{}", i));
            text += names.back() + L"=first\r\n";
            if (i == keys / 2) {
                text += L"[Main]\r\nName=Test\r\n[STRINGS]\r\n";
            }
        }
        text += L"KEY3=second\r\n[Main]\r\nKey3=of Main\r\n[strings]\r\nkey0=third\r\n";
        const IniDocument ini = IniDocument::Parse(text);
        CHECK_FOR((ini.SectionNames() == std::vector<std::wstring>{L"Strings", L"Main"}), length);
        CHECK_FOR(ini.KeyNames(L"Strings") == names, length);
        CHECK_FOR((ini.KeyNames(L"Main") == std::vector<std::wstring>{L"Name", L"Key3"}), length);
        CHECK_FOR(ValueOf(ini, L"Strings", L"Key3") == L"second", length);
        CHECK_FOR(ValueOf(ini, L"Strings", L"Key0") == L"third", length);
        CHECK_FOR(ValueOf(ini, L"Strings", L"Key4") == L"first", length);
        CHECK_FOR(ValueOf(ini, L"Main", L"Key3") == L"of Main", length);
    }
}

namespace {

// What a document takes for one letter in two cases: the letters A to Z, and no others.
int WithoutCase(int character) {
    return character >= L'A' && character <= L'Z' ? character + (L'a' - L'A') : character;
}

std::wstring NameWith(int character) {
    std::wstring name = L"k";
    name += static_cast<wchar_t>(character);
    name += L'z';
    return name;
}

}  // namespace

// A name in Cyrillic, or one with an accent, is the same name only if it is written the same.
// Every character that a name can have is tried here, in the name of a section and in a key of
// a section that is long enough to have an index.
TEST(IniNamesIgnoreTheCaseOfTheLettersAToZAlone) {
    IniDocument ini;
    for (int character = 1; character <= 0xFFFF; ++character) {
        const std::wstring name = NameWith(character);
        ini.Set(L"Long", name, std::to_wstring(character));
        ini.Set(name, L"Key", std::to_wstring(character));
    }
    // The 26 small letters are the names that their capitals were before them.
    const size_t names = 0xFFFF - 26;
    CHECK_EQ(ini.KeyNames(L"Long").size(), names);
    CHECK_EQ(ini.SectionNames().size(), names + 1);
    int wrong = 0;
    int firstWrong = 0;
    for (int character = 1; character <= 0xFFFF; ++character) {
        const std::wstring name = NameWith(character);
        // The small letter came later, so the name has its value.
        const std::wstring wanted = std::to_wstring(WithoutCase(character));
        if (ValueOf(ini, L"Long", name) != wanted || ValueOf(ini, name, L"Key") != wanted) {
            firstWrong = wrong++ == 0 ? character : firstWrong;
        }
    }
    CHECK_FOR(wrong == 0,
              std::format(L"{} names, the first with the character {:#06x}", wrong, firstWrong));
}

// The same for a section that is searched, as that of a photo is: a key is found under another
// name only if the two differ by the case of letters from A to Z.
TEST(IniKeyOfAShortSectionIsFoundInAnotherCaseOfAToZAlone) {
    // In one alphabet or another, the two cases of a letter are so many places apart.
    constexpr int kApart[] = {1, 0x10, 0x1A, 0x20, 0x30, 0x50};
    int tried = 0;
    int wrong = 0;
    int firstWrong = 0;
    for (int character = 1; character <= 0xFFFF; ++character) {
        IniDocument ini;
        ini.Set(L"Short", NameWith(character), L"1");
        for (const int apart : kApart) {
            for (const int other : {character - apart, character + apart}) {
                if (other < 1 || other > 0xFFFF) {
                    continue;
                }
                ++tried;
                const bool same = WithoutCase(character) == WithoutCase(other);
                if ((ini.Find(L"Short", NameWith(other)) != nullptr) != same) {
                    firstWrong = wrong++ == 0 ? character : firstWrong;
                }
            }
        }
    }
    CHECK(tried > 700000);
    CHECK_FOR(wrong == 0,
              std::format(L"{} names, the first with the character {:#06x}", wrong, firstWrong));

    // Letters whose other case is somewhere else: y with two dots, the two letters i of
    // Turkish, the long s, the signs for kelvin and angstrom, the sign for micro, the sharp s.
    constexpr int kPairs[][2] = {{0x00FF, 0x0178}, {0x0130, 0x0069}, {0x0131, 0x0049},
                                 {0x017F, 0x0073}, {0x212A, 0x006B}, {0x212B, 0x00E5},
                                 {0x00B5, 0x039C}, {0x1E9E, 0x00DF}};
    for (const auto& pair : kPairs) {
        IniDocument ini;
        ini.Set(L"Short", NameWith(pair[0]), L"1");
        CHECK_FOR(ini.Find(L"Short", NameWith(pair[1])) == nullptr,
                  std::format(L"the characters {:#06x} and {:#06x}", pair[0], pair[1]));
        CHECK_FOR(ini.Find(L"Short", NameWith(pair[0])) != nullptr,
                  std::format(L"the character {:#06x}", pair[0]));
    }
}

TEST(IniRoundTrip) {
    IniDocument ini;
    ini.Set(L"S", L"Key", L"Значение");
    ini.Set(L"S", L"Key", L"Новое");
    ini.Set(L"T", L"Other", L"");
    const IniDocument parsed = IniDocument::Parse(ini.Serialize());
    CHECK(*parsed.Find(L"S", L"Key") == L"Новое");
    CHECK(parsed.Find(L"T", L"Other")->empty());
}

TEST(IniValueCannotBreakTheFile) {
    IniDocument ini;
    ini.Set(L"S", L"Key", L"line1\r\n[Evil]\nX=1");
    const IniDocument parsed = IniDocument::Parse(ini.Serialize());
    CHECK(!parsed.HasSection(L"Evil"));
}
