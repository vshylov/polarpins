// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/help_page.hpp"

namespace polarpins::core {

// How the help page looks, in numbers, for the code that lays the page out and draws it.
// Everything is in logical pixels. The numbers are those of the style sheet that the page had
// while a browser showed it, so the page is as the browser had it, to a fraction of a pixel:
// see decision 0084.

// The sizes that depend on the width of the pane.
struct HelpLook {
    bool wide = false;  // the text is a sheet in the middle of the desktop
    bool tiny = false;  // no room for the logo beside the name of the program
    float side = 28;    // the margin at both sides of the text
    float column = 0;   // where the cover and the sheet begin
    float columnWidth = 0;
    float coverTop = 20;  // the room of the cover above and below its lines
    float coverBottom = 22;
    float body = 14;     // the size of the letters of the text
    float bodyLine = 0;  // the height of a line of them
    float titleSize = 30;
    float titleLine = 34;
    float headingSize = 24;
    float headingLine = 30;
    float figureSide = 16;  // the room around a picture on its ground
    float figureTop = 22;
};

// `pane` is the width of the pane with its scroll bar, which is what the style sheet went by,
// and `bar` the width of that bar.
HelpLook HelpLookFor(float pane, float bar);

// The browser counts in 64ths of a pixel and drops the rest. A line of 14 px times 1.55 is
// 21.6875 px high for it, and with 21.7 px the end of the page would be 5 px lower.
float InLayoutUnits(float value);

// Which of the fonts of the page a text is written in.
enum class HelpFace {
    Text,
    Interface,  // a key, the small line of the cover, the version and the numbers of the steps
    Banner,     // the name of the program
    Heading,
};

struct HelpLetters {
    HelpFace face = HelpFace::Text;
    float size = 0;
    float line = 0;  // the height of a line
    bool semibold = false;
};

HelpLetters HelpLettersOf(HelpBlockKind kind, const HelpLook& look);

// A key is written smaller than the text around it, in a frame with this much room at each side
// of its letters.
float HelpKeySize(float textSize);
float HelpKeyRoom(float keySize);

// The version stands after the name of the program, on the same line, in smaller letters.
float HelpQuietSize(float titleSize);

// Where a block of the sheet stands among the others, and where its text is in its box.
struct HelpFrame {
    float above = 0;  // the room it asks for; of the rooms of two blocks that meet, the larger
    float below = 0;
    float textLeft = 0;    // from the left edge of the column
    float textRight = 0;   // from its right edge
    float textTop = 0;     // from the top of the box
    float textBottom = 0;  // of the box below the text
    float least = 0;       // the box is at least this high
    float rule = 0;        // the line above a heading that is not the first
};

HelpFrame HelpFrameOf(const HelpBlock& block, const HelpLook& look, bool firstOfSheet);

// The box of a picture and the picture in it.
struct HelpFigure {
    float height = 0;  // of the box
    float left = 0;    // of the picture, from the left edge of the column
    float top = 0;     // from the top of the box
    float width = 0;   // as large as the picture is shown
    float pictureHeight = 0;
};

// `column` is the width of the text, and the picture has `pixels` by `pixelRows` of its own.
// A picture that could not be read has none, and keeps a place of a usual shape.
HelpFigure HelpFigureOf(const HelpBlock& block, const HelpLook& look, float column, int pixels,
                        int pixelRows);

// The same for a picture that is `width` by `height` logical pixels where the column has the
// room for it, whatever width the block names: one that the program draws is as large as it
// comes out.
HelpFigure HelpFigureOfSize(const HelpBlock& block, const HelpLook& look, float column, float width,
                            float height);

}  // namespace polarpins::core
