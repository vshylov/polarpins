// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <optional>
#include <string>
#include <vector>

#include "core/help_page.hpp"
#include "core/help_reading.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

HelpBlock Block(HelpBlockKind kind, const wchar_t* text) {
    HelpBlock block;
    block.kind = kind;
    block.text = text;
    return block;
}

// A heading, a paragraph with a bold word and a link, and a picture.
HelpPage Page() {
    HelpPage page;
    page.blocks = {
        Block(HelpBlockKind::Heading, L"About"),                 // 0 to 5
        Block(HelpBlockKind::Paragraph, L"One two  see Three"),  // 6 to 24
        Block(HelpBlockKind::Picture, L""),                      // 25 to 35
    };
    page.blocks[1].strong = {{4, 3}};               // "two"
    page.blocks[1].links = {{{13, 5}, L"#three"}};  // "Three"
    page.blocks[2].description = L"Two photos";
    return page;
}

// Every place of a unit, from the beginning to the end.
std::vector<size_t> PlacesOf(const HelpReading& reading, HelpTextUnit unit) {
    std::vector<size_t> places{0};
    while (places.back() < reading.size()) {
        places.push_back(reading.NextPlace(places.back(), unit));
    }
    return places;
}

}  // namespace

TEST(HelpReadingHasTheTextOfEveryBlockAsAParagraph) {
    const HelpReading reading(Page());
    // A picture is what it shows.
    CHECK(reading.text() == L"About\nOne two  see Three\nTwo photos");
    CHECK(reading.StartOf(0) == 0 && reading.EndOf(0) == 5);
    CHECK(reading.StartOf(1) == 6 && reading.EndOf(1) == 24);
    CHECK(reading.StartOf(2) == 25 && reading.EndOf(2) == 35);
    // The line end after a block belongs to it.
    CHECK(reading.BlockAt(0) == 0 && reading.BlockAt(5) == 0);
    CHECK(reading.BlockAt(6) == 1 && reading.BlockAt(24) == 1);
    CHECK(reading.BlockAt(25) == 2 && reading.BlockAt(35) == 2 && reading.BlockAt(99) == 2);
    CHECK(reading.StartOf(7) == reading.size());
}

TEST(HelpReadingMovesByTheUnitsOfAScreenReader) {
    const HelpReading reading(Page());
    CHECK(PlacesOf(reading, HelpTextUnit::Paragraph) == (std::vector<size_t>{0, 6, 25, 35}));
    // Without the lines of a layout, a block is one line.
    CHECK(PlacesOf(reading, HelpTextUnit::Line) == (std::vector<size_t>{0, 6, 25, 35}));
    // A word begins after a space or a line end, and takes the spaces after it.
    CHECK(PlacesOf(reading, HelpTextUnit::Word) ==
          (std::vector<size_t>{0, 6, 10, 15, 19, 25, 29, 35}));
    // The look changes at the bold word, at the link, and with every block.
    CHECK(PlacesOf(reading, HelpTextUnit::Format) ==
          (std::vector<size_t>{0, 6, 10, 13, 19, 24, 25, 35}));
    CHECK(PlacesOf(reading, HelpTextUnit::Document) == (std::vector<size_t>{0, 35}));
    CHECK(PlacesOf(reading, HelpTextUnit::Page) == (std::vector<size_t>{0, 35}));
    CHECK(PlacesOf(reading, HelpTextUnit::Character).size() == reading.size() + 1);

    // The place of a unit at or before a place, and the one before.
    CHECK(reading.UnitStart(12, HelpTextUnit::Word) == 10);
    CHECK(reading.UnitStart(10, HelpTextUnit::Word) == 10);
    CHECK(reading.UnitStart(12, HelpTextUnit::Paragraph) == 6);
    CHECK(reading.UnitStart(12, HelpTextUnit::Document) == 0);
    CHECK(reading.UnitStart(35, HelpTextUnit::Word) == 35);  // the end is a place of every unit
    CHECK(reading.PreviousPlace(12, HelpTextUnit::Word) == 10);
    CHECK(reading.PreviousPlace(10, HelpTextUnit::Word) == 6);
    CHECK(reading.PreviousPlace(35, HelpTextUnit::Paragraph) == 25);
    CHECK(reading.PreviousPlace(0, HelpTextUnit::Word) == 0);
}

TEST(HelpReadingMovesAsFarAsTheTextGoes) {
    const HelpReading reading(Page());
    size_t place = 12;
    CHECK(reading.Move(place, HelpTextUnit::Word, 2) == 2);
    CHECK(place == 19);
    CHECK(reading.Move(place, HelpTextUnit::Word, -3) == -3);
    CHECK(place == 6);
    // Fewer at an end of the text.
    CHECK(reading.Move(place, HelpTextUnit::Paragraph, 5) == 2);
    CHECK(place == 35);
    CHECK(reading.Move(place, HelpTextUnit::Document, -4) == -1);
    CHECK(place == 0);
    CHECK(reading.Move(place, HelpTextUnit::Character, 0) == 0);
    place = 99;  // past the text, which is its end
    CHECK(reading.Move(place, HelpTextUnit::Character, -1) == -1);
    CHECK(place == 34);
}

TEST(HelpReadingHasTheLinesOfTheLayout) {
    // The paragraph breaks after "two  ", and a line that the text does not have is nothing.
    const std::vector<std::vector<size_t>> lines = {{0}, {0, 9, 40}, {}};
    const HelpReading reading(Page(), lines);
    CHECK(PlacesOf(reading, HelpTextUnit::Line) == (std::vector<size_t>{0, 6, 15, 25, 35}));
    CHECK(reading.UnitStart(20, HelpTextUnit::Line) == 15);
    CHECK(reading.NextPlace(15, HelpTextUnit::Line) == 25);
    CHECK(reading.PreviousPlace(15, HelpTextUnit::Line) == 6);
}

TEST(HelpReadingSaysWhatALetterIs) {
    const HelpReading reading(Page());
    CHECK(reading.HeadingLevelAt(2) == 2);
    CHECK(reading.HeadingLevelAt(8) == 0);
    CHECK(!reading.StrongAt(9) && reading.StrongAt(10) && reading.StrongAt(12));
    CHECK(!reading.StrongAt(13));
    CHECK(reading.LinkAt(19) == 0u && reading.LinkAt(23) == 0u);
    CHECK(!reading.LinkAt(18).has_value() && !reading.LinkAt(24).has_value());
    // Past the text there is no letter.
    CHECK(!reading.StrongAt(35) && !reading.LinkAt(35).has_value());
}

TEST(HelpReadingKeepsALetterOfTwoHalvesWhole) {
    HelpPage page;
    // A letter that UTF-16 writes in two, as an emoji: no place is between its halves.
    page.blocks = {Block(HelpBlockKind::Paragraph, L"a\xD83D\xDE00z")};
    const HelpReading reading(page);
    CHECK(PlacesOf(reading, HelpTextUnit::Character) == (std::vector<size_t>{0, 1, 3, 4}));
    CHECK(reading.UnitStart(2, HelpTextUnit::Character) == 1);
}

TEST(HelpReadingOfAPageWithoutBlocksIsEmpty) {
    const HelpReading reading(HelpPage{});
    CHECK(reading.text().empty() && reading.size() == 0);
    size_t place = 0;
    CHECK(reading.Move(place, HelpTextUnit::Word, 3) == 0);
    CHECK(reading.NextPlace(0, HelpTextUnit::Line) == 0);
    CHECK(reading.HeadingLevelAt(0) == 0 && !reading.StrongAt(0));
    CHECK(reading.BlockAt(0) == 0 && reading.StartOf(0) == 0);
}
