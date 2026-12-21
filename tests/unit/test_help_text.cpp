// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <string>
#include <string_view>

#include "core/help_text.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// The marks, by their numbers: a source file has no letters but those of English.
const std::wstring kJoiner(1, static_cast<wchar_t>(0x2060));
const std::wstring kBreak(1, static_cast<wchar_t>(0x200B));
const std::wstring kNoBreakSpace(1, static_cast<wchar_t>(0x00A0));
const std::wstring kOpeningQuote(1, static_cast<wchar_t>(0x201C));
const std::wstring kClosingQuote(1, static_cast<wchar_t>(0x201D));

HelpBlock Text(std::wstring_view text) {
    HelpBlock block;
    block.text = text;
    return block;
}

// A block whose text has a key from `start` on, `length` letters long.
HelpBlock WithKey(std::wstring_view text, size_t start, size_t length) {
    HelpBlock block = Text(text);
    block.keys.push_back({start, length});
    return block;
}

// What the layout shows for a part of the text of the block.
std::wstring ShownPart(const HelpLayoutText& layout, HelpRange range) {
    const HelpRange shown = layout.Shown(range);
    return layout.text.substr(shown.start, shown.length);
}

}  // namespace

TEST(HelpTextWithoutAnythingSpecialStaysAsItIs) {
    const HelpLayoutText layout = HelpTextForLayout(Text(L"Drag them, turn them: 1 + 2."));
    CHECK(layout.text == L"Drag them, turn them: 1 + 2.");
    REQUIRE(layout.places.size() == layout.text.size() + 1);
    for (size_t i = 0; i < layout.places.size(); ++i) {
        CHECK_FOR(layout.places[i] == i, std::to_wstring(i));
    }
    CHECK((layout.Shown({5, 4}) == HelpRange{5, 4}));

    const HelpLayoutText empty = HelpTextForLayout(Text(L""));
    CHECK(empty.text.empty());
    CHECK((empty.Shown({0, 3}) == HelpRange{0, 0}));
    CHECK((HelpLayoutText{}.Shown({1, 2}) == HelpRange{0, 0}));
}

TEST(HelpKeysOfOnePressStayOnOneLine) {
    // A line could break after the plus. Inside a word it cannot, so nothing is put there.
    const HelpLayoutText layout = HelpTextForLayout(WithKey(L"Press Ctrl+V now", 6, 6));
    CHECK(layout.text == L"Press Ctrl" + kJoiner + L"+" + kJoiner + L"V now");
    CHECK(ShownPart(layout, {6, 6}) == L"Ctrl" + kJoiner + L"+" + kJoiner + L"V");
    // What comes after the key is found behind the marks.
    CHECK(ShownPart(layout, {13, 3}) == L"now");
    CHECK(ShownPart(layout, {0, 5}) == L"Press");

    // A key of two words: its space must not end a line either.
    const HelpLayoutText words = HelpTextForLayout(WithKey(L"the Up arrow key", 4, 8));
    CHECK(words.text == L"the Up" + kJoiner + kNoBreakSpace + kJoiner + L"arrow key");
    // The spaces around a key are no part of it, and break as ever.
    CHECK(words.text[3] == L' ' && words.text.ends_with(L" key"));

    // Two keys side by side are two: a line may break between them.
    HelpBlock two = WithKey(L"+-", 0, 1);
    two.keys.push_back({1, 1});
    CHECK(HelpTextForLayout(two).text == L"+-");
}

TEST(HelpKeysInLettersThatBreakAnywhereStayOnOneLine) {
    // Between two letters of Japanese or Chinese a line may always break.
    const std::wstring key = {static_cast<wchar_t>(0x4E0A), static_cast<wchar_t>(0x65B9),
                              static_cast<wchar_t>(0x5411)};
    const HelpLayoutText layout = HelpTextForLayout(WithKey(key, 0, 3));
    CHECK(layout.text == key.substr(0, 1) + kJoiner + key.substr(1, 1) + kJoiner + key.substr(2));
    CHECK((layout.Shown({0, 3}) == HelpRange{0, 5}));
    CHECK((layout.Shown({1, 1}) == HelpRange{2, 1}));
}

TEST(HelpAddressesDoNotBreakAfterASlash) {
    const HelpLayoutText layout =
        HelpTextForLayout(Text(L"See gnu.org/licenses/gpl-3.0.html or a / b, and/or c/"));
    CHECK(layout.text == L"See gnu.org/" + kJoiner + L"licenses/" + kJoiner +
                             L"gpl-3.0.html or a / b, and/" + kJoiner + L"or c/");
    // A link that ends with a slash ends there, without the mark that follows it.
    HelpBlock link = Text(L"p.example.com/page");
    CHECK(ShownPart(HelpTextForLayout(link), {0, 14}) == L"p.example.com/");
}

TEST(HelpLinesMayBreakBetweenAQuotationAndABracket) {
    // As in a name of a menu that is followed by its keys. The mark stands before the space,
    // which so still hangs at the end of its line.
    const std::wstring text =
        kOpeningQuote + L"Copy" + kClosingQuote + L" (Ctrl+C) and \"Paste\" [Ctrl+V]";
    const HelpLayoutText layout = HelpTextForLayout(Text(text));
    CHECK(layout.text == kOpeningQuote + L"Copy" + kClosingQuote + kBreak +
                             L" (Ctrl+C) and \"Paste\"" + kBreak + L" [Ctrl+V]");
    // The space is still where its place says.
    CHECK(layout.text[layout.places[6]] == L' ');

    // Not after a mark that opens a quotation, not before a word, and not without a space.
    for (const std::wstring& same : {kOpeningQuote + L" (a)", kClosingQuote + L" and",
                                     kClosingQuote + L"(a)", std::wstring(L"word (a)")}) {
        CHECK_FOR(HelpTextForLayout(Text(same)).text == same, same);
    }
}

TEST(HelpPartsOfATextAreFoundInWhatIsLaidOut) {
    // A link behind a key and behind a quotation: both have marks before them.
    HelpBlock block = WithKey(kClosingQuote + L" (Ctrl+O) opens the Photo Manager", 3, 6);
    block.links.push_back({{21, 13}, L"#photomanager"});
    const HelpLayoutText layout = HelpTextForLayout(block);
    CHECK(ShownPart(layout, block.links[0].range) == L"Photo Manager");
    CHECK(ShownPart(layout, block.keys[0]) == L"Ctrl" + kJoiner + L"+" + kJoiner + L"O");
    // Parts that reach beyond the text, or begin behind it, end with it.
    CHECK(ShownPart(layout, {28, 100}) == L"anager");
    CHECK((layout.Shown({500, 3}) == HelpRange{layout.text.size(), 0}));

    // A key that is longer than the text, as no reader gives it, reaches to its end.
    CHECK(HelpTextForLayout(WithKey(L"a+b", 1, 50)).text == L"a+" + kJoiner + L"b");
    CHECK(HelpTextForLayout(WithKey(L"a+b", 9, 2)).text == L"a+b");
}
