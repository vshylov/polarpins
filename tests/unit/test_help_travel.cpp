// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include "core/help_travel.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// Three blocks with room above the first and between them, as a page has them.
std::vector<HelpSpan> Blocks() {
    return {{20, 40}, {80, 100}, {200, 10}};
}

// The same blocks in a narrower pane: each is twice as high, and lower down.
std::vector<HelpSpan> NarrowBlocks() {
    return {{20, 80}, {120, 200}, {360, 20}};
}

HelpStop StopAt(size_t block, const wchar_t* topic) {
    return {{block, 0.25f}, topic};
}

// A page whose blocks have this many links each.
HelpPage PageWithLinks(std::initializer_list<size_t> links) {
    HelpPage page;
    for (const size_t count : links) {
        HelpBlock block;
        block.text = L"text";
        for (size_t i = 0; i < count; ++i) {
            block.links.push_back({{i, 1}, L"#topic"});
        }
        page.blocks.push_back(block);
    }
    return page;
}

}  // namespace

TEST(HelpPlaceIsTheBlockAtTheTopOfThePaneAndHowMuchOfItIsAbove) {
    const std::vector<HelpSpan> blocks = Blocks();
    CHECK(HelpPlaceAt(blocks, 20) == (HelpPlace{0, 0.0f}));
    CHECK(HelpPlaceAt(blocks, 40) == (HelpPlace{0, 0.5f}));
    CHECK(HelpPlaceAt(blocks, 80) == (HelpPlace{1, 0.0f}));
    CHECK(HelpPlaceAt(blocks, 130) == (HelpPlace{1, 0.5f}));
    CHECK(HelpPlaceAt(blocks, 200) == (HelpPlace{2, 0.0f}));
    // Above the first block the part is below zero: of the room above that block. Between two
    // blocks it is above one, and so it is below the last one.
    CHECK(HelpPlaceAt(blocks, 0) == (HelpPlace{0, -1.0f}));
    CHECK(HelpPlaceAt(blocks, 15) == (HelpPlace{0, -0.25f}));
    CHECK(HelpPlaceAt(blocks, 70) == (HelpPlace{0, 1.25f}));
    CHECK(HelpPlaceAt(blocks, 300) == (HelpPlace{2, 10.0f}));
    CHECK(HelpPlaceAt({}, 300) == HelpPlace{});
}

TEST(HelpPlaceLeadsBackToWhereThePaneBegan) {
    const std::vector<HelpSpan> blocks = Blocks();
    for (const float top : {0.0f, 20.0f, 33.5f, 70.0f, 80.0f, 179.9f, 200.0f, 205.0f, 400.0f}) {
        CHECK_NEAR(HelpTopOf(blocks, HelpPlaceAt(blocks, top)), top, 0.001f);
    }
}

TEST(HelpPlaceHoldsWhenThePageIsLaidOutAgain) {
    const std::vector<HelpSpan> blocks = Blocks();
    const std::vector<HelpSpan> narrow = NarrowBlocks();
    // Half of the first block is above the pane, and so it is in the other layout.
    CHECK_NEAR(HelpTopOf(narrow, HelpPlaceAt(blocks, 40)), 60.0f, 0.001f);
    CHECK_NEAR(HelpTopOf(narrow, HelpPlaceAt(blocks, 130)), 220.0f, 0.001f);
    CHECK_NEAR(HelpTopOf(narrow, HelpPlaceAt(blocks, 200)), 360.0f, 0.001f);
    // A place that the page does not have is its last block, and nothing has no places.
    CHECK_NEAR(HelpTopOf(blocks, {7, 0.5f}), 200.0f, 0.001f);
    CHECK_NEAR(HelpTopOf({}, {1, 0.5f}), 0.0f, 0.001f);
}

// A wide pane has more room above the first block than a narrow one, and the first block may
// be as high in both. Counted in the height of that block, the top of the page was 10 px below
// it after the pane had got wider, and the pane opened there when it had been laid out before
// it had its width.
TEST(HelpPlaceAboveTheFirstBlockHoldsWhenTheRoomThereChanges) {
    const std::vector<HelpSpan> narrow = {{20, 11}, {50, 30}};
    const std::vector<HelpSpan> wide = {{30, 11}, {60, 30}};
    CHECK_NEAR(HelpTopOf(wide, HelpPlaceAt(narrow, 0)), 0.0f, 0.001f);
    CHECK_NEAR(HelpTopOf(narrow, HelpPlaceAt(wide, 0)), 0.0f, 0.001f);
    CHECK_NEAR(HelpTopOf(wide, HelpPlaceAt(narrow, 10)), 15.0f, 0.001f);
    CHECK_NEAR(HelpTopOf(wide, HelpPlaceAt(narrow, 20)), 30.0f, 0.001f);
    // A first block at the top of the page has nothing above it.
    const std::vector<HelpSpan> atTheTop = {{0, 10}};
    CHECK(HelpPlaceAt(atTheTop, 0) == (HelpPlace{0, 0.0f}));
    CHECK_NEAR(HelpTopOf(atTheTop, HelpPlaceAt(narrow, 0)), 0.0f, 0.001f);
}

TEST(HelpPlaceOfABlockWithoutAHeightIsCountedInPixels) {
    const std::vector<HelpSpan> flat = {{10, 0}};
    const HelpPlace place = HelpPlaceAt(flat, 15);
    CHECK(place == (HelpPlace{0, 5.0f}));
    CHECK_NEAR(HelpTopOf(flat, place), 15.0f, 0.001f);
}

TEST(HelpHistoryLeadsBackAndForwardAsABrowserDoes) {
    const HelpStop first = StopAt(1, L"home");
    const HelpStop second = StopAt(5, L"photos");
    const HelpStop third = StopAt(9, L"cropboard");
    HelpHistory history;
    CHECK(!history.CanGoBack() && !history.CanGoForward());
    CHECK(!history.Back(first).has_value() && !history.Forward(first).has_value());
    // Asking where there is no way leaves no stop behind.
    CHECK(!history.CanGoBack() && !history.CanGoForward());

    history.Leave(first);   // for the second
    history.Leave(second);  // for the third
    CHECK(history.CanGoBack() && !history.CanGoForward());
    CHECK(history.Back(third) == second);
    CHECK(history.CanGoBack() && history.CanGoForward());
    CHECK(history.Back(second) == first);
    CHECK(!history.CanGoBack() && history.CanGoForward());
    CHECK(history.Forward(first) == second);
    CHECK(history.Forward(second) == third);
    CHECK(history.CanGoBack() && !history.CanGoForward());

    // The reader comes back to a stop as they left it, not as it was when they first came.
    const HelpStop scrolled = StopAt(6, L"photos");
    CHECK(history.Back(third) == second);
    CHECK(history.Back(scrolled) == first);
    CHECK(history.Forward(first) == scrolled);

    // A new topic from the middle of the way: what lay ahead is forgotten.
    const HelpStop other = StopAt(20, L"options");
    history.Leave(scrolled);
    CHECK(!history.CanGoForward());
    CHECK(history.Back(other) == scrolled);
    CHECK(history.Back(scrolled) == first);
    CHECK(history.Forward(first) == scrolled);
    CHECK(history.Forward(scrolled) == other);
}

TEST(HelpHistoryForgetsItsOldestStopsWhenTheWayGetsLong) {
    constexpr size_t kLeft = 500;
    HelpHistory history;
    for (size_t i = 0; i < kLeft; ++i) {
        history.Leave(StopAt(i, L"topic"));
    }
    size_t steps = 0;
    std::optional<HelpStop> last;
    HelpStop here = StopAt(kLeft, L"topic");
    while (const std::optional<HelpStop> stop = history.Back(here)) {
        here = *stop;
        last = stop;
        ++steps;
        REQUIRE(steps <= kLeft);
    }
    // Some hundred stops are kept, the newest ones.
    CHECK(steps >= 100 && steps < kLeft);
    REQUIRE(last.has_value());
    CHECK(last->place.block == kLeft - steps);
    // The way forward is as long, and no longer.
    size_t forward = 0;
    while (const std::optional<HelpStop> stop = history.Forward(here)) {
        here = *stop;
        ++forward;
        REQUIRE(forward <= kLeft);
    }
    CHECK(forward == steps);
    CHECK(here.place.block == kLeft);
}

TEST(KeyboardGoesThroughTheLinksOfAPageAndAround) {
    const HelpPage page = PageWithLinks({0, 2, 0, 1});
    const HelpLinkPlace first{1, 0};
    const HelpLinkPlace second{1, 1};
    const HelpLinkPlace third{3, 0};
    CHECK(NextHelpLink(page, first, 0, false) == second);
    CHECK(NextHelpLink(page, second, 0, false) == third);
    CHECK(NextHelpLink(page, third, 0, false) == first);
    CHECK(NextHelpLink(page, third, 0, true) == second);
    CHECK(NextHelpLink(page, second, 0, true) == first);
    CHECK(NextHelpLink(page, first, 0, true) == third);
    // With the keyboard on a link, where the page is does not count.
    CHECK(NextHelpLink(page, first, 3, false) == second);
}

TEST(KeyboardStartsWithTheLinksWhereThePageIs) {
    const HelpPage page = PageWithLinks({0, 2, 0, 1});
    const HelpLinkPlace first{1, 0};
    const HelpLinkPlace second{1, 1};
    const HelpLinkPlace third{3, 0};
    // Forward it is the first link in the block or after it, and around from the end.
    CHECK(NextHelpLink(page, std::nullopt, 0, false) == first);
    CHECK(NextHelpLink(page, std::nullopt, 1, false) == first);
    CHECK(NextHelpLink(page, std::nullopt, 2, false) == third);
    CHECK(NextHelpLink(page, std::nullopt, 3, false) == third);
    CHECK(NextHelpLink(page, std::nullopt, 4, false) == first);
    // Backward it is the last link before the block, and around from the beginning.
    CHECK(NextHelpLink(page, std::nullopt, 4, true) == third);
    CHECK(NextHelpLink(page, std::nullopt, 3, true) == second);
    CHECK(NextHelpLink(page, std::nullopt, 2, true) == second);
    CHECK(NextHelpLink(page, std::nullopt, 1, true) == third);
    CHECK(NextHelpLink(page, std::nullopt, 0, true) == third);
    // A link that the page does not have is no link.
    CHECK(NextHelpLink(page, HelpLinkPlace{1, 9}, 2, false) == third);
    CHECK(NextHelpLink(page, HelpLinkPlace{9, 0}, 2, true) == second);
}

TEST(KeyboardFindsNoLinkOnAPageWithoutLinks) {
    CHECK(!NextHelpLink(PageWithLinks({0, 0}), std::nullopt, 0, false).has_value());
    CHECK(!NextHelpLink(PageWithLinks({0, 0}), HelpLinkPlace{0, 0}, 0, true).has_value());
    CHECK(!NextHelpLink(HelpPage{}, std::nullopt, 0, false).has_value());
    // One link is the next one of itself.
    const HelpPage one = PageWithLinks({1});
    CHECK(NextHelpLink(one, HelpLinkPlace{0, 0}, 0, false) == (HelpLinkPlace{0, 0}));
    CHECK(NextHelpLink(one, HelpLinkPlace{0, 0}, 0, true) == (HelpLinkPlace{0, 0}));
}
