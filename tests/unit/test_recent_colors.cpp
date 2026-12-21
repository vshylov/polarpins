// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/recent_colors.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

constexpr Color kBlack{255, 0, 0, 0};
constexpr Color kWhite{255, 255, 255, 255};
constexpr Color kBlue{255, 43, 108, 196};
constexpr Color kRose{255, 200, 90, 120};

}  // namespace

TEST(RecentColorsPutTheLatestFirst) {
    std::vector<Color> recent;
    RememberColor(recent, kBlue);
    RememberColor(recent, kRose);
    CHECK((recent == std::vector<Color>{kRose, kBlue}));
    // A color chosen again moves to the front and is not kept twice.
    RememberColor(recent, kBlue);
    CHECK((recent == std::vector<Color>{kBlue, kRose}));
    RememberColor(recent, kBlue);
    CHECK(recent.size() == 2);
    // Opacity does not make another color.
    RememberColor(recent, {40, 200, 90, 120});
    CHECK((recent == std::vector<Color>{kRose, kBlue}));
}

TEST(RecentColorsForgetTheOldest) {
    std::vector<Color> recent;
    for (int i = 0; i < 20; ++i) {
        RememberColor(recent, {255, static_cast<std::uint8_t>(i), 0, 0});
    }
    CHECK(recent.size() == kQuickColorCount);
    CHECK((recent.front() == Color{255, 19, 0, 0}));
    CHECK((recent.back() == Color{255, 12, 0, 0}));
}

TEST(QuickColorsAreTheRecentOnesThenStockOnes) {
    // With nothing chosen yet there is still a full row to pick from.
    const std::vector<Color> stock = QuickColors({});
    CHECK(stock.size() == kQuickColorCount);
    CHECK(stock[0] == kBlack && stock[1] == kWhite);
    for (size_t i = 0; i < stock.size(); ++i) {
        for (size_t j = i + 1; j < stock.size(); ++j) {
            CHECK(stock[i] != stock[j]);
        }
    }

    // The recent ones come first, and a stock color among them is not repeated.
    const std::vector<Color> recent{kRose, kWhite};
    const std::vector<Color> mixed = QuickColors(recent);
    CHECK(mixed.size() == kQuickColorCount);
    CHECK(mixed[0] == kRose && mixed[1] == kWhite && mixed[2] == kBlack);
    CHECK(std::ranges::count(mixed, kWhite) == 1);

    // A full list of recent colors leaves no room for stock ones.
    std::vector<Color> full;
    for (int i = 0; i < 12; ++i) {
        full.push_back({255, 9, static_cast<std::uint8_t>(i), 9});
    }
    const std::vector<Color> onlyRecent = QuickColors(full);
    CHECK(onlyRecent.size() == kQuickColorCount);
    CHECK(std::equal(onlyRecent.begin(), onlyRecent.end(), full.begin()));
}

TEST(ColorListSurvivesTheOptionsFile) {
    const std::vector<Color> colors{kBlue, kBlack, kRose};
    CHECK(FormatColorList(colors) == L"2B6CC4 000000 C85A78");
    CHECK(ParseColorList(FormatColorList(colors)) == colors);
    CHECK(FormatColorList({}).empty());
    CHECK(ParseColorList(L"").empty());
    CHECK(ParseColorList(L"   ").empty());
}

TEST(ColorListSkipsWhatItCannotRead) {
    // Other separators, a '#', damage and repeats.
    CHECK((ParseColorList(L" 2b6cc4, #000000;nonsense\tFFF 12345 2B6CC4 C85A78 ") ==
           std::vector<Color>{kBlue, kBlack, kRose}));
    // No more than the chooser shows.
    std::wstring many;
    for (int i = 0; i < 30; ++i) {
        const Color color{255, 0, static_cast<std::uint8_t>(i), 0};
        many += ColorToHex(color) + L" ";
    }
    CHECK(ParseColorList(many).size() == kQuickColorCount);
}
