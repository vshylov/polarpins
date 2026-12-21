// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/help_access.hpp"
#include "core/help_page.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

HelpBlock Block(HelpBlockKind kind, const wchar_t* text, bool lastOfList = false) {
    HelpBlock block;
    block.kind = kind;
    block.text = text;
    block.lastOfList = lastOfList;
    return block;
}

// A page with a block of every kind: its cover, a topic with a link, a list, the steps of
// something, a picture, a note and the options of a window.
HelpPage Page() {
    HelpPage page;
    page.blocks = {
        Block(HelpBlockKind::Eyebrow, L"Help"),                            // 0
        Block(HelpBlockKind::Title, L"Polar Pins"),                        // 1
        Block(HelpBlockKind::Heading, L"About the program"),               // 2
        Block(HelpBlockKind::Paragraph, L"See System requirements now."),  // 3
        Block(HelpBlockKind::Item, L"One"),                                // 4
        Block(HelpBlockKind::Item, L"Two", true),                          // 5
        Block(HelpBlockKind::Step, L"First"),                              // 6
        Block(HelpBlockKind::Step, L"Second"),                             // 7
        Block(HelpBlockKind::Step, L"Third", true),                        // 8
        Block(HelpBlockKind::Picture, L""),                                // 9
        Block(HelpBlockKind::Note, L"Mind this."),                         // 10
        Block(HelpBlockKind::Subheading, L"Options"),                      // 11
        Block(HelpBlockKind::Option, L"Size: how large it is", true),      // 12
    };
    page.blocks[2].anchor = L"about";
    page.blocks[3].links = {{{4, 19}, L"#requirements"}};
    page.blocks[9].description = L"Four photos on the desktop";
    page.blocks[12].links = {{{0, 4}, L"#size"}, {{6, 3}, L"https://example.com"}};
    return page;
}

std::vector<std::wstring> NamesOf(const std::vector<HelpAccessNode>& nodes,
                                  const std::vector<size_t>& which) {
    std::vector<std::wstring> names;
    for (const size_t node : which) {
        names.push_back(nodes[node].name);
    }
    return names;
}

}  // namespace

TEST(HelpAccessTreeHasThePageFirstAndItsBlocksInTheirOrder) {
    const HelpPage page = Page();
    const std::vector<HelpAccessNode> nodes = HelpAccessTree(page);
    REQUIRE(!nodes.empty());
    const HelpAccessNode& document = nodes[0];
    CHECK(document.kind == HelpAccessKind::Document);
    CHECK(document.name == L"Polar Pins");
    CHECK(!document.block.has_value());
    // The lists stand in the page where their items are, and their items in them.
    CHECK(NamesOf(nodes, document.children) ==
          (std::vector<std::wstring>{L"Help", L"Polar Pins", L"About the program",
                                     L"See System requirements now.", L"", L"",
                                     L"Four photos on "
                                     L"the desktop",
                                     L"Mind this.", L"Options", L""}));

    // The name of the program is the heading of the first level, a topic of the second.
    const auto levelOf = [&nodes](size_t block) {
        const std::optional<size_t> node = FindHelpAccessNode(nodes, block);
        REQUIRE(node.has_value());
        return std::pair{nodes[*node].kind, nodes[*node].level};
    };
    CHECK((levelOf(0) == std::pair{HelpAccessKind::Text, 0}));
    CHECK((levelOf(1) == std::pair{HelpAccessKind::Heading, 1}));
    CHECK((levelOf(2) == std::pair{HelpAccessKind::Heading, 2}));
    CHECK((levelOf(11) == std::pair{HelpAccessKind::Heading, 3}));
    CHECK((levelOf(3) == std::pair{HelpAccessKind::Text, 0}));
    CHECK((levelOf(10) == std::pair{HelpAccessKind::Text, 0}));
    CHECK(nodes[*FindHelpAccessNode(nodes, 2)].anchor == L"about");
}

TEST(HelpAccessTreeHoldsTheItemsOfAListInTheList) {
    const std::vector<HelpAccessNode> nodes = HelpAccessTree(Page());
    std::vector<size_t> lists;
    for (size_t node = 0; node < nodes.size(); ++node) {
        if (nodes[node].kind == HelpAccessKind::List) {
            lists.push_back(node);
        }
    }
    // A list ends with its last item, and the list after it is another one.
    REQUIRE(lists.size() == 3);
    CHECK(NamesOf(nodes, nodes[lists[0]].children) == (std::vector<std::wstring>{L"One", L"Two"}));
    CHECK(NamesOf(nodes, nodes[lists[1]].children) ==
          (std::vector<std::wstring>{L"First", L"Second", L"Third"}));
    CHECK(NamesOf(nodes, nodes[lists[2]].children) ==
          (std::vector<std::wstring>{L"Size: how large it is"}));
    // Two lists of one kind, one right after the other.
    HelpPage twice;
    twice.blocks = {Block(HelpBlockKind::Item, L"A"), Block(HelpBlockKind::Item, L"B", true),
                    Block(HelpBlockKind::Item, L"C", true)};
    const std::vector<HelpAccessNode> two = HelpAccessTree(twice);
    REQUIRE(two[0].children.size() == 2);
    CHECK(NamesOf(two, two[two[0].children[0]].children) ==
          (std::vector<std::wstring>{L"A", L"B"}));
    CHECK(NamesOf(two, two[two[0].children[1]].children) == (std::vector<std::wstring>{L"C"}));
    for (const size_t list : lists) {
        CHECK(nodes[list].parent == 0 && !nodes[list].block.has_value());
        int position = 0;
        for (const size_t item : nodes[list].children) {
            CHECK(nodes[item].kind == HelpAccessKind::ListItem);
            CHECK(nodes[item].parent == list);
            CHECK(nodes[item].position == ++position);
            CHECK(nodes[item].count == static_cast<int>(nodes[list].children.size()));
        }
    }
}

TEST(HelpAccessTreeHoldsTheLinksOfABlockInTheBlock) {
    const std::vector<HelpAccessNode> nodes = HelpAccessTree(Page());
    const size_t paragraph = FindHelpAccessNode(nodes, 3).value();
    REQUIRE(nodes[paragraph].children.size() == 1);
    const HelpAccessNode& link = nodes[nodes[paragraph].children[0]];
    CHECK(link.kind == HelpAccessKind::Link);
    CHECK(link.name == L"System requirements");
    CHECK(link.block == 3u && link.link == 0u);
    CHECK(link.parent == paragraph);
    CHECK(FindHelpAccessNode(nodes, 3, 0) == nodes[paragraph].children[0]);

    // In a list item, and more than one.
    const size_t option = FindHelpAccessNode(nodes, 12).value();
    CHECK(NamesOf(nodes, nodes[option].children) == (std::vector<std::wstring>{L"Size", L"how"}));
    CHECK(FindHelpAccessNode(nodes, 12, 1) == nodes[option].children[1]);
    // What the page does not have.
    CHECK(!FindHelpAccessNode(nodes, 12, 2).has_value());
    CHECK(!FindHelpAccessNode(nodes, 40).has_value());
}

TEST(HelpAccessTreeNamesAPictureByWhatItShows) {
    const std::vector<HelpAccessNode> nodes = HelpAccessTree(Page());
    const HelpAccessNode& picture = nodes[FindHelpAccessNode(nodes, 9).value()];
    CHECK(picture.kind == HelpAccessKind::Picture);
    CHECK(picture.name == L"Four photos on the desktop");
    CHECK(picture.children.empty());
}

TEST(HelpAccessTreeHasEveryPartOnceUnderItsParent) {
    const std::vector<HelpAccessNode> nodes = HelpAccessTree(Page());
    std::vector<int> held(nodes.size(), 0);
    for (size_t node = 0; node < nodes.size(); ++node) {
        for (const size_t child : nodes[node].children) {
            REQUIRE(child > node && child < nodes.size());
            CHECK(nodes[child].parent == node);
            ++held[child];
        }
    }
    CHECK(held[0] == 0);
    for (size_t node = 1; node < nodes.size(); ++node) {
        CHECK(held[node] == 1);
    }
}

TEST(HelpAccessTreeOfAPageWithoutBlocksIsThePage) {
    const std::vector<HelpAccessNode> nodes = HelpAccessTree(HelpPage{});
    REQUIRE(nodes.size() == 1);
    CHECK(nodes[0].kind == HelpAccessKind::Document);
    CHECK(nodes[0].name.empty() && nodes[0].children.empty());
    CHECK(!FindHelpAccessNode(nodes, 0).has_value());

    // A link that would end after its text is cut at the end of the text.
    HelpPage page;
    page.blocks = {Block(HelpBlockKind::Paragraph, L"Short")};
    page.blocks[0].links = {{{3, 10}, L"#x"}, {{9, 2}, L"#y"}};
    const std::vector<HelpAccessNode> cut = HelpAccessTree(page);
    CHECK(NamesOf(cut, cut[FindHelpAccessNode(cut, 0).value()].children) ==
          (std::vector<std::wstring>{L"rt", L""}));
}
