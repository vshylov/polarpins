// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>

#include "core/ui_text.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// Every character is 10 pixels wide.
const TextMeasure kMonospace{
    [](std::wstring_view text) { return static_cast<int>(text.size()) * 10; },
    [](std::wstring_view text, int width) {
        return std::min(static_cast<int>(text.size()), width / 10);
    },
};

// A text from code points, so that the source says which ones it holds.
std::wstring Text(std::initializer_list<char32_t> points) {
    std::wstring text;
    for (char32_t point : points) {
        if (point >= 0x10000) {
            point -= 0x10000;
            text += static_cast<wchar_t>(0xD800 + (point >> 10));
            text += static_cast<wchar_t>(0xDC00 + (point & 0x3FF));
        } else {
            text += static_cast<wchar_t>(point);
        }
    }
    return text;
}

constexpr char32_t kGrinning = 0x1F600;
constexpr char32_t kHeart = 0x2764;
constexpr char32_t kColorSelector = 0xFE0F;
constexpr char32_t kJoiner = 0x200D;
constexpr char32_t kMan = 0x1F468;
constexpr char32_t kWoman = 0x1F469;
constexpr char32_t kThumbsUp = 0x1F44D;
constexpr char32_t kMediumSkin = 0x1F3FD;
constexpr char32_t kLetterU = 0x1F1FA;  // regional indicators: U and A make the flag of Ukraine
constexpr char32_t kLetterA = 0x1F1E6;
constexpr char32_t kAcute = 0x0301;

// Every place where the text may be cut, as CutBetweenSigns finds them.
std::vector<size_t> CutsIn(const std::wstring& text) {
    std::vector<size_t> cuts;
    for (size_t count = 0; count <= text.size(); ++count) {
        const size_t cut = CutBetweenSigns(text, count);
        CHECK(cut <= count);
        if (cuts.empty() || cuts.back() != cut) {
            cuts.push_back(cut);
        }
    }
    return cuts;
}

}  // namespace

TEST(TextIsCutBetweenLettersAnywhere) {
    CHECK(CutsIn(L"abc") == (std::vector<size_t>{0, 1, 2, 3}));
    CHECK(CutBetweenSigns(L"abc", 7) == 3);
    CHECK(CutBetweenSigns(L"", 0) == 0);
}

TEST(TextIsNotCutThroughAnEmojiOrAFlag) {
    // A face beyond the first 65536 code points takes two units.
    CHECK(CutsIn(Text({'a', kGrinning, 'b'})) == (std::vector<size_t>{0, 1, 3, 4}));
    // The selector asks for the color picture of the heart.
    CHECK(CutsIn(Text({'a', kHeart, kColorSelector, 'b'})) == (std::vector<size_t>{0, 1, 3, 4}));
    // A thumb with its skin tone.
    CHECK(CutsIn(Text({kThumbsUp, kMediumSkin, 'b'})) == (std::vector<size_t>{0, 4, 5}));
    // A man and a woman joined into a couple.
    CHECK(CutsIn(Text({'a', kMan, kJoiner, kWoman, 'b'})) == (std::vector<size_t>{0, 1, 6, 7}));
    // Two flags of two letters each.
    CHECK(CutsIn(Text({kLetterU, kLetterA, kLetterU, kLetterA})) == (std::vector<size_t>{0, 4, 8}));
    // A letter with a mark of its own.
    CHECK(CutsIn(Text({'e', kAcute, 'f'})) == (std::vector<size_t>{0, 2, 3}));
}

TEST(HalfOfAPairIsASignOfItsOwn) {
    // Not well-formed UTF-16, but a profile may hold it.
    CHECK(CutsIn(Text({0xD83D, 'a', 0xDE00})) == (std::vector<size_t>{0, 1, 2, 3}));
}

TEST(LongCaptionKeepsItsEmojiWholeOrLeavesThemOut) {
    // Six units of text: the room of five, less the ellipsis, would end inside the pair.
    const std::wstring caption = Text({'a', 'b', 'c', kGrinning, 'd'});
    CHECK(FitCaption(caption, 50, kMonospace) == std::wstring(L"abc") + kEllipsis);
    CHECK(FitCaption(caption, 59, kMonospace) == std::wstring(L"abc") + kEllipsis);
    CHECK(FitCaption(caption + L"e", 60, kMonospace) ==
          Text({'a', 'b', 'c', kGrinning}) + kEllipsis);
}

TEST(ErrorListShowsEveryErrorOnItsLine) {
    const std::vector<std::wstring> errors{L"a", L"b", L"c"};
    CHECK(ErrorListText(errors, 5, L"...and {} more.") == L"a\nb\nc\n");
    CHECK(ErrorListText({}, 5, L"...and {} more.").empty());
}

TEST(ErrorListCountsTheRest) {
    const std::vector<std::wstring> errors{L"1", L"2", L"3", L"4", L"5", L"6", L"7"};
    CHECK(ErrorListText(errors, 5, L"...and {} more.") == L"1\n2\n3\n4\n5\n...and 2 more.");
    CHECK(ErrorListText(std::span(errors).first(6), 5, L"+{}") == L"1\n2\n3\n4\n5\n+1");
}

TEST(CaptionThatFitsStaysWhole) {
    CHECK(FitCaption(L"Summer", 60, kMonospace) == L"Summer");
    CHECK(FitCaption(L"", 0, kMonospace).empty());
}

TEST(LongCaptionEndsWithAnEllipsis) {
    // The ellipsis takes the room of one character.
    CHECK(FitCaption(L"Summer", 59, kMonospace) == std::wstring(L"Summ") + kEllipsis);
}

TEST(SpacesBeforeTheEllipsisAreDropped) {
    CHECK(FitCaption(L"Lake  Baikal", 70, kMonospace) == std::wstring(L"Lake") + kEllipsis);
}

TEST(CaptionWithoutRoomIsJustAnEllipsis) {
    CHECK(FitCaption(L"Summer", 5, kMonospace) == kEllipsis);
    CHECK(FitCaption(L"   ", 20, kMonospace) == kEllipsis);
}

// Rows 10 to 27: letters that reach 11 rows above the baseline and 4 below.
TEST(LineWithWholeLettersStaysWhereItIs) {
    const LetterReach letters{11, 4};
    CHECK(BaselineForWholeLetters(10, 18, 23, letters) == 23);
    // Just whole, against the first row and against the last.
    CHECK(BaselineForWholeLetters(10, 18, 21, letters) == 21);
    CHECK(BaselineForWholeLetters(10, 18, 24, letters) == 24);
}

TEST(LineMovesOnlyAsFarAsItsLettersNeed) {
    const LetterReach letters{11, 4};
    // The tail of a g would end on row 29, past the last one.
    CHECK(BaselineForWholeLetters(10, 18, 26, letters) == 24);
    // The top of an H would begin on row 8.
    CHECK(BaselineForWholeLetters(10, 18, 19, letters) == 21);
}

TEST(LettersHigherThanTheRowsStandInTheirMiddle) {
    // 20 rows of letters in 18: one row is lost above them and one below.
    CHECK(BaselineForWholeLetters(10, 18, 30, {15, 5}) == 24);
    CHECK(BaselineForWholeLetters(10, 18, 0, {15, 5}) == 24);
    // Letters exactly as high as the rows fill them.
    CHECK(BaselineForWholeLetters(10, 18, 40, {14, 4}) == 24);
}

TEST(LatinGreekAndCyrillicStandLetterByLetter) {
    CHECK(StandsLetterByLetter(L"Segoe UI Variable Display"));
    CHECK(StandsLetterByLetter(L"Bahnschrift SemiCondensed (2.0)"));
    CHECK(StandsLetterByLetter(L""));
    // Letters with marks of their own, each of them one sign.
    CHECK(StandsLetterByLetter(Text({0x00C4, 0x0142, 0x017E, 0x01FA})));
    CHECK(StandsLetterByLetter(Text({0x0393, 0x03C1, 0x03AC, 0x03CE})));  // Greek
    CHECK(StandsLetterByLetter(Text({0x0428, 0x0440, 0x0438, 0x0444, 0x0442, ' ', 0x0491})));
    // The first and the last sign of every range.
    for (const char32_t point : {0x0020, 0x007E, 0x00A0, 0x00AC, 0x00AE, 0x024F, 0x0370, 0x03FF,
                                 0x0400, 0x0482, 0x048A, 0x052F}) {
        CHECK_FOR(StandsLetterByLetter(Text({'a', point, 'b'})), std::to_wstring(point));
    }
}

TEST(TextThatWindowsMayHaveToShapeDoesNotStandLetterByLetter) {
    CHECK(!StandsLetterByLetter(Text({'e', kAcute})));       // a mark onto the letter before
    CHECK(!StandsLetterByLetter(Text({0x0438, 0x0483})));    // and one of Cyrillic
    CHECK(!StandsLetterByLetter(Text({0x05D2, 0x05D5})));    // Hebrew, written from the right
    CHECK(!StandsLetterByLetter(Text({0x062E, 0x0637})));    // Arabic, whose letters join
    CHECK(!StandsLetterByLetter(Text({0x0E01, 0x0E33})));    // Thai
    CHECK(!StandsLetterByLetter(Text({0x6E38, 0x30B4})));    // not known to need it, but not tried
    CHECK(!StandsLetterByLetter(Text({'a', kGrinning})));    // two units for one sign
    CHECK(!StandsLetterByLetter(Text({'a', 0x00AD, 'b'})));  // shows only where a line is broken
    CHECK(!StandsLetterByLetter(Text({'a', 0x0009, 'b'})));  // a tab
    // One letter of another kind is enough.
    CHECK(!StandsLetterByLetter(Text({'S', 'e', 'g', 'o', 'e', ' ', 0x05D2})));
    // The signs next to every range.
    for (const char32_t point :
         {0x001F, 0x007F, 0x009F, 0x0250, 0x036F, 0x0483, 0x0489, 0x0530, 0x2026, 0xFFFD}) {
        CHECK_FOR(!StandsLetterByLetter(Text({'a', point, 'b'})), std::to_wstring(point));
    }
}
