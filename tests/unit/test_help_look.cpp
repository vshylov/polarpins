// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <string>

#include "core/help_look.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// The scroll bar of the browser that the pages were laid out for.
constexpr float kBar = 15;
constexpr double kExact = 0.0001;

HelpBlock Block(HelpBlockKind kind, int number = 0, bool lastOfList = false) {
    HelpBlock block;
    block.kind = kind;
    block.number = number;
    block.lastOfList = lastOfList;
    return block;
}

HelpBlock Picture(HelpGround ground, int width) {
    HelpBlock block = Block(HelpBlockKind::Picture);
    block.ground = ground;
    block.pictureWidth = width;
    return block;
}

}  // namespace

TEST(HelpLookChangesWhereTheStyleSheetDoes) {
    // At 300, 520 and 760 px of the pane, its scroll bar counted in.
    const HelpLook tiny = HelpLookFor(300, kBar);
    CHECK(tiny.tiny && !tiny.wide);
    CHECK(!HelpLookFor(301, kBar).tiny);

    const HelpLook narrow = HelpLookFor(520, kBar);
    CHECK(!narrow.tiny && !narrow.wide);
    CHECK_NEAR(narrow.side, 16, kExact);
    CHECK_NEAR(narrow.column, 0, kExact);
    CHECK_NEAR(narrow.columnWidth, 505, kExact);
    CHECK_NEAR(narrow.titleSize, 26, kExact);
    CHECK_NEAR(narrow.titleLine, 30, kExact);
    CHECK_NEAR(narrow.headingSize, 22, kExact);
    CHECK_NEAR(narrow.headingLine, 28, kExact);
    CHECK_NEAR(narrow.figureSide, 12, kExact);
    CHECK_NEAR(narrow.figureTop, 16, kExact);
    CHECK_NEAR(narrow.body, 14, kExact);

    const HelpLook middle = HelpLookFor(521, kBar);
    CHECK_NEAR(middle.side, 28, kExact);
    CHECK_NEAR(middle.titleSize, 30, kExact);
    CHECK_NEAR(middle.titleLine, 34, kExact);
    CHECK_NEAR(middle.headingSize, 24, kExact);
    CHECK_NEAR(middle.headingLine, 30, kExact);
    CHECK_NEAR(middle.figureSide, 16, kExact);
    CHECK_NEAR(middle.figureTop, 22, kExact);
    CHECK_NEAR(middle.coverTop, 20, kExact);
    CHECK_NEAR(middle.coverBottom, 22, kExact);
    CHECK(!HelpLookFor(759, kBar).wide);
}

TEST(HelpLookPutsTheSheetInTheMiddleOfAWidePane) {
    // From 760 px on the text is a sheet of 800 px. A pane with less room shows 24 px of the
    // desktop at each side of it.
    const HelpLook least = HelpLookFor(760, kBar);
    CHECK(least.wide);
    CHECK_NEAR(least.side, 38, kExact);  // 5% of the pane
    CHECK_NEAR(least.columnWidth, 697, kExact);
    CHECK_NEAR(least.column, 24, kExact);
    CHECK_NEAR(least.body, 15, kExact);
    CHECK_NEAR(least.titleSize, 36, kExact);
    CHECK_NEAR(least.titleLine, 40, kExact);
    CHECK_NEAR(least.coverTop, 30, kExact);
    CHECK_NEAR(least.coverBottom, 26, kExact);

    const HelpLook usual = HelpLookFor(1000, kBar);
    CHECK_NEAR(usual.side, 48, kExact);
    CHECK_NEAR(usual.columnWidth, 800, kExact);
    CHECK_NEAR(usual.column, 92.5, kExact);

    const HelpLook widest = HelpLookFor(2000, kBar);
    CHECK_NEAR(widest.side, 48, kExact);
    CHECK_NEAR(widest.columnWidth, 800, kExact);
    CHECK_NEAR(widest.column, 592.5, kExact);
    // A pane without a bar has its whole width for the page.
    CHECK_NEAR(HelpLookFor(1000, 0).column, 100, kExact);
    CHECK_NEAR(HelpLookFor(10, kBar).columnWidth, 0, kExact);
}

TEST(HelpLinesAreAsHighAsTheBrowserHasThem) {
    // 14 px times 1.55 is 21.7 px, and the browser has 21.6875: it counts in 64ths and drops
    // the rest. Over the 450 lines of a page the difference was 5 px.
    CHECK_NEAR(InLayoutUnits(21.7f), 21.6875, kExact);
    CHECK_NEAR(InLayoutUnits(23.25f), 23.25, kExact);
    CHECK_NEAR(HelpLookFor(700, kBar).bodyLine, 21.6875, kExact);
    CHECK_NEAR(HelpLookFor(1000, kBar).bodyLine, 23.25, kExact);
}

TEST(HelpLettersAreThoseOfTheStyleSheet) {
    const HelpLook wide = HelpLookFor(1000, kBar);
    const HelpLook narrow = HelpLookFor(440, kBar);
    struct Case {
        HelpBlockKind kind;
        const HelpLook* look;
        HelpFace face;
        float size;
        float line;
        bool semibold;
    };
    const Case cases[] = {
        {HelpBlockKind::Eyebrow, &wide, HelpFace::Interface, 11, 11, true},
        {HelpBlockKind::Title, &wide, HelpFace::Banner, 36, 40, true},
        {HelpBlockKind::Title, &narrow, HelpFace::Banner, 26, 30, true},
        {HelpBlockKind::Heading, &wide, HelpFace::Heading, 24, 30, true},
        {HelpBlockKind::Heading, &narrow, HelpFace::Heading, 22, 28, true},
        {HelpBlockKind::Subheading, &narrow, HelpFace::Heading, 18, 24, true},
        {HelpBlockKind::Paragraph, &wide, HelpFace::Text, 15, 23.25f, false},
        {HelpBlockKind::Paragraph, &narrow, HelpFace::Text, 14, 21.6875f, false},
        {HelpBlockKind::Note, &wide, HelpFace::Text, 15, 23.25f, false},
        {HelpBlockKind::Item, &wide, HelpFace::Text, 15, 23.25f, false},
        {HelpBlockKind::Option, &narrow, HelpFace::Text, 14, 21.6875f, false},
    };
    for (const Case& one : cases) {
        const HelpLetters letters = HelpLettersOf(one.kind, *one.look);
        const std::wstring what = std::to_wstring(static_cast<int>(one.kind));
        CHECK_FOR(letters.face == one.face && letters.semibold == one.semibold, what);
        CHECK_NEAR(letters.size, one.size, kExact);
        CHECK_NEAR(letters.line, one.line, kExact);
    }
    // A key is 0.86 of its text, with a frame and half its own height of room at each side.
    CHECK_NEAR(HelpKeySize(15), 12.9, kExact);
    CHECK_NEAR(HelpKeyRoom(12.9f), 7.45, kExact);
    // The version is half as large as the name before it.
    CHECK_NEAR(HelpQuietSize(36), 18, kExact);
}

TEST(HelpFramesGiveEveryKindOfBlockItsRoom) {
    const HelpLook look = HelpLookFor(1000, kBar);
    struct Case {
        HelpBlock block;
        bool first;  // of the sheet
        HelpFrame frame;
    };
    const Case cases[] = {
        // above, below, text left, right, top, bottom, least, rule
        {Block(HelpBlockKind::Heading), true, {0, 12, 0, 0, 24, 0, 0, 0}},
        {Block(HelpBlockKind::Heading), false, {36, 12, 0, 0, 27, 0, 0, 1}},
        {Block(HelpBlockKind::Subheading), false, {28, 8, 0, 0, 0, 0, 0, 0}},
        {Block(HelpBlockKind::Paragraph), false, {0, 12, 0, 0, 0, 0, 0, 0}},
        {Block(HelpBlockKind::Note), false, {14, 16, 43, 15, 11, 11, 0, 0}},
        {Block(HelpBlockKind::Warning), false, {14, 16, 43, 15, 11, 11, 0, 0}},
        {Block(HelpBlockKind::Item, 1), false, {4, 4, 24, 0, 0, 0, 0, 0}},
        {Block(HelpBlockKind::Item, 2, true), false, {4, 12, 24, 0, 0, 0, 0, 0}},
        {Block(HelpBlockKind::Feature, 1), false, {0, 0, 20, 0, 3, 3, 0, 0}},
        {Block(HelpBlockKind::Feature, 2, true), false, {0, 12, 20, 0, 3, 3, 0, 0}},
        {Block(HelpBlockKind::Step, 1), false, {4, 12, 40, 0, 0, 0, 26, 0}},
        {Block(HelpBlockKind::Step, 2), false, {0, 12, 40, 0, 0, 0, 26, 0}},
        {Block(HelpBlockKind::Step, 3, true), false, {0, 14, 40, 0, 0, 0, 26, 0}},
        {Block(HelpBlockKind::Option, 1), false, {12, 0, 17, 17, 11, 10, 0, 0}},
        {Block(HelpBlockKind::Option, 2), false, {0, 0, 17, 17, 11, 10, 0, 0}},
        {Block(HelpBlockKind::Option, 3, true), false, {0, 20, 17, 17, 11, 11, 0, 0}},
        {Block(HelpBlockKind::Picture), false, {16, 20, 0, 0, 0, 0, 0, 0}},
    };
    for (const Case& one : cases) {
        const HelpFrame frame = HelpFrameOf(one.block, look, one.first);
        const std::wstring what = std::to_wstring(static_cast<int>(one.block.kind)) + L" " +
                                  std::to_wstring(one.block.number);
        const bool same =
            frame.above == one.frame.above && frame.below == one.frame.below &&
            frame.textLeft == one.frame.textLeft && frame.textRight == one.frame.textRight &&
            frame.textTop == one.frame.textTop && frame.textBottom == one.frame.textBottom &&
            frame.least == one.frame.least && frame.rule == one.frame.rule;
        CHECK_FOR(same, what);
    }
}

TEST(HelpFigureShowsAPictureAsItWasMadeWhereTheColumnHasRoom) {
    // The menu of the icon in a sheet of 800 px, as the browser had it: the picture 227 px wide,
    // 238.5 px from the left edge of the text, in a box of 305 px without room below.
    const HelpLook wide = HelpLookFor(1000, kBar);
    const HelpFigure menu = HelpFigureOf(Picture(HelpGround::Taskbar, 227), wide, 704, 454, 562);
    CHECK_NEAR(menu.width, 227, kExact);
    CHECK_NEAR(menu.pictureHeight, 281, kExact);
    CHECK_NEAR(menu.left, 238.5, kExact);
    CHECK_NEAR(menu.top, 23, kExact);
    CHECK_NEAR(menu.height, 305, kExact);
    // On the sky the same picture has room below it as above.
    CHECK_NEAR(HelpFigureOf(Picture(HelpGround::Sky, 227), wide, 704, 454, 562).height, 327,
               kExact);
    CHECK_NEAR(HelpFigureOf(Picture(HelpGround::Desktop, 227), wide, 704, 454, 562).height, 327,
               kExact);
    // A piece of a window has 16 px all around.
    const HelpFigure piece = HelpFigureOf(Picture(HelpGround::Plain, 360), wide, 704, 720, 332);
    CHECK_NEAR(piece.top, 17, kExact);
    CHECK_NEAR(piece.left, 17 + (704 - 34 - 360) / 2.0, kExact);
    CHECK_NEAR(piece.height, 2 + 16 + 166 + 16, kExact);
}

TEST(HelpFigureMakesAPictureSmallerInANarrowColumn) {
    // The four photos in a pane of 440 px, as the browser had them: a box of 206.8 px.
    const HelpLook narrow = HelpLookFor(440, kBar);
    const HelpFigure photos =
        HelpFigureOf(Picture(HelpGround::Desktop, 669), narrow, 393, 1338, 630);
    CHECK_NEAR(photos.width, 367, kExact);
    CHECK_NEAR(photos.pictureHeight, 367 * 630.0 / 1338, 0.001);
    CHECK_NEAR(photos.left, 13, kExact);
    CHECK_NEAR(photos.top, 17, kExact);
    CHECK_NEAR(photos.height, 206.8, 0.01);

    // In the narrowest panes the taskbar under the picture is not drawn on, and the picture
    // has room below it again.
    const HelpLook tiny = HelpLookFor(280, kBar);
    const HelpFigure menu = HelpFigureOf(Picture(HelpGround::Taskbar, 100), tiny, 233, 200, 100);
    CHECK_NEAR(menu.height, 2 + 16 + 50 + 16, kExact);

    // A picture that could not be read keeps a place, and a column without room has none.
    CHECK_NEAR(HelpFigureOf(Picture(HelpGround::Sky, 200), narrow, 393, 0, 0).pictureHeight, 120,
               kExact);
    const HelpFigure none = HelpFigureOf(Picture(HelpGround::Sky, 200), narrow, 10, 400, 300);
    CHECK_NEAR(none.width, 0, kExact);
    CHECK_NEAR(none.pictureHeight, 0, kExact);
}

TEST(HelpFigureOfAPictureThatTheProgramDrawsIsAsLargeAsThePictureCameOut) {
    // The block says 227 px, as its page expects the picture, and the picture is 260 by 300:
    // its figure goes by the picture.
    const HelpLook wide = HelpLookFor(1000, kBar);
    const HelpFigure drawn =
        HelpFigureOfSize(Picture(HelpGround::Sky, 227), wide, 704, 260.0f, 300.0f);
    CHECK_NEAR(drawn.width, 260, kExact);
    CHECK_NEAR(drawn.pictureHeight, 300, kExact);
    CHECK_NEAR(drawn.left, 1 + wide.figureSide + (704 - 2 - 2 * wide.figureSide - 260) / 2, kExact);
    // Where the column has less room, it is made smaller and keeps its shape.
    const HelpLook narrow = HelpLookFor(440, kBar);
    const HelpFigure smaller =
        HelpFigureOfSize(Picture(HelpGround::Desktop, 669), narrow, 393, 734.0f, 367.0f);
    CHECK_NEAR(smaller.width, 367, kExact);
    CHECK_NEAR(smaller.pictureHeight, 183.5, kExact);
    // A picture without a size has no place, and none below zero.
    CHECK_NEAR(
        HelpFigureOfSize(Picture(HelpGround::Sky, 227), wide, 704, 0.0f, 50.0f).pictureHeight, 0,
        kExact);
    CHECK_NEAR(HelpFigureOfSize(Picture(HelpGround::Sky, 227), wide, 704, -5.0f, -5.0f).width, 0,
               kExact);
    // The figure of a file is that of its width on the page and its own shape.
    const HelpFigure file = HelpFigureOf(Picture(HelpGround::Sky, 227), wide, 704, 454, 562);
    const HelpFigure same =
        HelpFigureOfSize(Picture(HelpGround::Sky, 1), wide, 704, 227.0f, 281.0f);
    CHECK_NEAR(file.width, same.width, kExact);
    CHECK_NEAR(file.height, same.height, kExact);
}
