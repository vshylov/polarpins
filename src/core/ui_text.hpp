// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>
#include <functional>
#include <span>
#include <string>
#include <string_view>

namespace polarpins::core {

// Text that windows show, put together without measuring or drawing anything.

// The errors one per line: the first maxShown of them, and then, for the rest,
// moreFormat with their number in place of {}.
std::wstring ErrorListText(std::span<const std::wstring> errors, size_t maxShown,
                           std::wstring_view moreFormat);

// Sizes of text in pixels, in the font it is drawn with.
struct TextMeasure {
    std::function<int(std::wstring_view text)> width;
    // How many first characters of the text fit in the width.
    std::function<int(std::wstring_view text, int width)> fittingCount;
};

inline constexpr wchar_t kEllipsis[] = L"…";

// Where to cut the text so that at most count UTF-16 units are left of it and
// no sign that a reader sees as one is cut through: neither a character beyond
// the first 65536, which takes two units, nor an emoji from its selector, its
// skin tone or the parts that a joiner adds, nor a flag, which is two letters,
// nor a letter from its marks. Other scripts may join more than this knows.
std::size_t CutBetweenSigns(std::wstring_view text, std::size_t count);

// The caption whole if it fits the width, or else cut short between two signs
// with an ellipsis. Spaces before the ellipsis are dropped.
std::wstring FitCaption(const std::wstring& caption, int width, const TextMeasure& measure);

// Whether the text is written letter after letter, each as a font has it: Latin,
// Greek and Cyrillic letters, digits and the signs among them. Any other text
// may be of a script whose letters Windows has to join, reorder or put onto
// one another, as it has to with a mark that goes onto the letter before it.
bool StandsLetterByLetter(std::wstring_view text);

// How many rows of pixels the letters of a line take above their baseline, and
// from the baseline down: a letter that sits on it ends just above that row.
struct LetterReach {
    int above = 0;
    int below = 0;
};

// The row of the baseline for a line in the rows from top to top + height,
// which would stand at preferred. The line stays there if its letters are whole
// there, and moves only as far as they need to be whole. Letters higher than
// the rows are put in their middle.
int BaselineForWholeLetters(int top, int height, int preferred, LetterReach letters);

}  // namespace polarpins::core
