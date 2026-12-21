// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_text.hpp"

#include <algorithm>

namespace polarpins::core {
namespace {

constexpr wchar_t kNoBreakSpace = 0x00A0;
constexpr wchar_t kWordJoiner = 0x2060;      // no line breaks here
constexpr wchar_t kZeroWidthSpace = 0x200B;  // a line may break here

// A letter or a digit of a word that no line breaks inside anyway.
bool IsOfLatinWord(wchar_t letter) {
    return (letter >= L'a' && letter <= L'z') || (letter >= L'A' && letter <= L'Z') ||
           (letter >= L'0' && letter <= L'9');
}

// What an address or a path can go on with after a slash.
bool BeginsWord(wchar_t letter) {
    return IsOfLatinWord(letter) || letter >= 0x00C0;
}

// The marks that end a quotation: the double and the single one, both angle marks, and the
// straight ones, which the browser takes for the end as well.
bool IsClosingQuote(wchar_t letter) {
    return letter == 0x201D || letter == 0x2019 || letter == 0x00BB || letter == 0x203A ||
           letter == L'"' || letter == L'\'';
}

}  // namespace

HelpRange HelpLayoutText::Shown(HelpRange range) const {
    if (places.empty()) {
        return {};
    }
    const size_t last = places.size() - 1;  // where the end of the text is
    const size_t start = std::min(range.start, last);
    const size_t length = std::min(range.length, last - start);
    if (length == 0) {
        return {places[start], 0};
    }
    // Up to the last letter of the part: a mark after it is no part of it.
    return {places[start], places[start + length - 1] + 1 - places[start]};
}

HelpLayoutText HelpTextForLayout(const HelpBlock& block) {
    const std::wstring& source = block.text;
    const size_t count = source.size();
    // Which key every letter belongs to, or none.
    constexpr size_t kNoKey = static_cast<size_t>(-1);
    std::vector<size_t> key(count, kNoKey);
    for (size_t i = 0; i < block.keys.size(); ++i) {
        const size_t start = std::min(block.keys[i].start, count);
        const size_t end = start + std::min(block.keys[i].length, count - start);
        std::fill(key.begin() + static_cast<ptrdiff_t>(start),
                  key.begin() + static_cast<ptrdiff_t>(end), i);
    }

    HelpLayoutText result;
    result.text.reserve(count + count / 8);
    result.places.resize(count + 1);
    for (size_t i = 0; i < count; ++i) {
        const wchar_t letter = source[i];
        const bool inKey = key[i] != kNoKey;
        const wchar_t next = i + 1 < count ? source[i + 1] : L'\0';
        // Before the space, which then still hangs at the end of its line: a space that is
        // followed by a space of no width takes room there.
        if (letter == L' ' && !inKey && i > 0 && IsClosingQuote(source[i - 1]) &&
            (next == L'(' || next == L'[')) {
            result.text += kZeroWidthSpace;
        }
        result.places[i] = result.text.size();
        result.text += inKey && letter == L' ' ? kNoBreakSpace : letter;
        if (i + 1 == count) {
            break;
        }
        // Inside a key a line could break at any sign, and between any two letters of Chinese
        // or Japanese.
        const bool joinsKey =
            inKey && key[i + 1] == key[i] && !(IsOfLatinWord(letter) && IsOfLatinWord(next));
        if (joinsKey || (letter == L'/' && BeginsWord(next))) {
            result.text += kWordJoiner;
        }
    }
    result.places[count] = result.text.size();
    return result;
}

}  // namespace polarpins::core
