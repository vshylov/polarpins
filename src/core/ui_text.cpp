// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/ui_text.hpp"

#include <algorithm>
#include <format>

namespace polarpins::core {
namespace {

constexpr char32_t kZeroWidthJoiner = 0x200D;

bool IsHighSurrogate(wchar_t unit) {
    return unit >= 0xD800 && unit <= 0xDBFF;
}

bool IsLowSurrogate(wchar_t unit) {
    return unit >= 0xDC00 && unit <= 0xDFFF;
}

// A mark over a letter, a selector of how the sign before looks, a skin tone or
// a tag, as the flags of England and Scotland have. They belong to the sign before.
bool BelongsToThePrevious(char32_t point) {
    return (point >= 0x0300 && point <= 0x036F) || (point >= 0x1AB0 && point <= 0x1AFF) ||
           (point >= 0x1DC0 && point <= 0x1DFF) ||
           (point >= 0x20D0 && point <= 0x20FF) ||  // marks of symbols, the keycap among them
           (point >= 0xFE00 && point <= 0xFE0F) || (point >= 0xFE20 && point <= 0xFE2F) ||
           point == kZeroWidthJoiner || (point >= 0x1F3FB && point <= 0x1F3FF) ||
           (point >= 0xE0020 && point <= 0xE007F) || (point >= 0xE0100 && point <= 0xE01EF);
}

bool IsRegionalIndicator(char32_t point) {
    return point >= 0x1F1E6 && point <= 0x1F1FF;
}

}  // namespace

std::size_t CutBetweenSigns(std::wstring_view text, std::size_t count) {
    if (count >= text.size()) {
        return text.size();
    }
    std::size_t cut = 0;
    bool joined = false;  // the sign before ended with a joiner
    int regionalRun = 0;  // letters of flags in a row: every two are a flag
    for (std::size_t i = 0; i <= count;) {
        char32_t point = text[i];
        std::size_t units = 1;
        if (IsHighSurrogate(text[i]) && i + 1 < text.size() && IsLowSurrogate(text[i + 1])) {
            point = 0x10000 + ((static_cast<char32_t>(text[i]) - 0xD800) << 10) +
                    (static_cast<char32_t>(text[i + 1]) - 0xDC00);
            units = 2;
        }
        const bool regional = IsRegionalIndicator(point);
        if (!joined && !BelongsToThePrevious(point) && !(regional && regionalRun % 2 == 1)) {
            cut = i;
        }
        regionalRun = regional ? regionalRun + 1 : 0;
        joined = point == kZeroWidthJoiner;
        i += units;
    }
    return cut;
}

std::wstring ErrorListText(std::span<const std::wstring> errors, size_t maxShown,
                           std::wstring_view moreFormat) {
    std::wstring text;
    const size_t shown = std::min(errors.size(), maxShown);
    for (size_t i = 0; i < shown; ++i) {
        text += errors[i] + L"\n";
    }
    if (errors.size() > shown) {
        const size_t more = errors.size() - shown;
        text += std::vformat(moreFormat, std::make_wformat_args(more));
    }
    return text;
}

std::wstring FitCaption(const std::wstring& caption, int width, const TextMeasure& measure) {
    if (caption.empty() || measure.width(caption) <= width) {
        return caption;
    }
    const int room = std::max(width - measure.width(kEllipsis), 0);
    const int fitting =
        std::clamp(measure.fittingCount(caption, room), 0, static_cast<int>(caption.size()));
    std::wstring fitted = caption.substr(0, CutBetweenSigns(caption, static_cast<size_t>(fitting)));
    while (!fitted.empty() && fitted.back() == L' ') {
        fitted.pop_back();
    }
    return fitted + kEllipsis;
}

bool StandsLetterByLetter(std::wstring_view text) {
    return std::ranges::all_of(text, [](wchar_t sign) {
        return (sign >= 0x0020 &&
                sign <= 0x007E) ||  // Basic Latin
                                    // Latin-1 Supplement to Latin Extended-B, without the soft
                                    // hyphen, which shows only where a line is broken
               (sign >= 0x00A0 && sign <= 0x024F && sign != 0x00AD) ||
               (sign >= 0x0370 && sign <= 0x03FF) ||  // Greek
               (sign >= 0x0400 && sign <= 0x0482) ||  // Cyrillic, up to its marks
               (sign >= 0x048A && sign <= 0x052F);    // and after them
    });
}

int BaselineForWholeLetters(int top, int height, int preferred, LetterReach letters) {
    const int span = letters.above + letters.below;
    if (span > height) {
        return top + (height - span) / 2 + letters.above;
    }
    // From letters that begin on the top row to letters that end on the last.
    return std::clamp(preferred, top + letters.above, top + height - letters.below);
}

}  // namespace polarpins::core
