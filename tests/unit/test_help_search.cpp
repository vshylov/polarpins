// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <optional>
#include <string>
#include <vector>

#include "core/help_search.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

constexpr wchar_t kNoBreakSpace = 0x00A0;

}  // namespace

TEST(HelpSearchFindsEveryPlaceInTheOrderOfThePage) {
    const std::vector<std::wstring> texts = {L"a photo and a photo", L"nothing here", L"photos"};
    const std::vector<HelpMark> expected = {{0, {2, 5}}, {0, {14, 5}}, {2, {0, 5}}};
    CHECK(FindHelpWords(texts, L"photo") == expected);
    // Words with a space between them are found as they are written.
    const std::vector<HelpMark> two = {{0, {2, 9}}};
    CHECK(FindHelpWords(texts, L"photo and") == two);
    CHECK(FindHelpWords(texts, L"camera").empty());
    CHECK(FindHelpWords({}, L"photo").empty());
}

TEST(HelpSearchBeginsAPlaceWhereTheOneBeforeHasEnded) {
    const std::vector<std::wstring> texts = {L"aaaaa"};
    const std::vector<HelpMark> expected = {{0, {0, 2}}, {0, {2, 2}}};
    CHECK(FindHelpWords(texts, L"aa") == expected);
}

TEST(HelpSearchComparesTheLettersAsTheyAreGiven) {
    const std::vector<std::wstring> texts = {L"Photo Manager"};
    CHECK(FindHelpWords(texts, L"photo").empty());
    CHECK(FindHelpWords(texts, L"Photo").size() == 1);
    // The window gives both in small letters, and finds the word in either case.
    const std::vector<std::wstring> small = {L"photo manager"};
    CHECK(FindHelpWords(small, L"photo").size() == 1);
}

TEST(HelpSearchFindsNothingForNoWords) {
    const std::vector<std::wstring> texts = {L"one two  three", L" "};
    CHECK(FindHelpWords(texts, L"").empty());
    CHECK(FindHelpWords(texts, L" ").empty());
    CHECK(FindHelpWords(texts, L"  \t ").empty());
    CHECK(FindHelpWords(texts, std::wstring(2, kNoBreakSpace)).empty());
    // A space beside a letter is a part of the words.
    const std::vector<HelpMark> beforeEachT = {{0, {3, 2}}, {0, {8, 2}}};
    CHECK(FindHelpWords(texts, L" t") == beforeEachT);
    const std::vector<HelpMark> beforeTwo = {{0, {3, 3}}};
    CHECK(FindHelpWords(texts, L" tw") == beforeTwo);
}

TEST(HelpSearchGoesFromMarkToMarkAndAround) {
    CHECK(NextHelpMark(3, std::nullopt, false) == size_t{0});
    CHECK(NextHelpMark(3, 0, false) == size_t{1});
    CHECK(NextHelpMark(3, 1, false) == size_t{2});
    CHECK(NextHelpMark(3, 2, false) == size_t{0});
    CHECK(NextHelpMark(3, std::nullopt, true) == size_t{2});
    CHECK(NextHelpMark(3, 2, true) == size_t{1});
    CHECK(NextHelpMark(3, 0, true) == size_t{2});
    CHECK(NextHelpMark(1, 0, false) == size_t{0});
    CHECK(NextHelpMark(1, 0, true) == size_t{0});
    // A mark that is no more is no mark.
    CHECK(NextHelpMark(3, 7, false) == size_t{0});
    CHECK(NextHelpMark(3, 7, true) == size_t{2});
    CHECK(!NextHelpMark(0, std::nullopt, false).has_value());
    CHECK(!NextHelpMark(0, 0, true).has_value());
}
