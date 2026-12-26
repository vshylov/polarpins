// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "core/pixel_buffer.hpp"

namespace polarpins::core {

// Where Windows 11 puts what it draws of a window and of a menu, in pixels. The program draws
// both itself in the pictures of its help, as no window is shown for them
// (ui/window_picture.hpp): Windows draws the title bar of a window only on the screen, and a
// menu only while it is open. The numbers were measured on windows and menus of Windows 11 at
// the display scales that it offers, from 100% to 300%: they follow no rule that would give
// them all. A scale in between takes those of the nearest one, made larger or smaller with it.

// What a title bar has. All places are in the bar, whose left edge is that of the window as
// it is seen.
struct TitleBarLook {
    int iconLeft = 0;
    int iconSize = 0;
    // Where the title begins: the column of pixels in which the strokes of its first letter
    // begin, whatever room that letter has before them. The first column may be all but
    // empty: of "Crop Board" at 175% it has a twentieth of a stroke, and a picture shows the
    // title a pixel later.
    int textLeft = 0;
    int textBaseline = 0;  // the line that its letters stand on, below the top of the bar
    int textSize = 0;      // of its font
    // The symbols of the buttons: squares of this side, their top this far below the top of
    // the bar, and the left side of each this far from the right edge of the bar. A window
    // that has only the button to close it has that symbol nearer to the edge.
    int symbolSize = 0;
    int symbolTop = 0;
    int closeFromRight = 0;
    int maximizeFromRight = 0;
    int minimizeFromRight = 0;
    int closeAloneFromRight = 0;
    // The line of the symbol to minimize: this far below the top of its square.
    int minimizeLine = 0;
    // With a contrast theme the buttons are boxes on the bar, two pixels apart. The one at the
    // edge reaches under the border of the window, so it is wider than its button.
    int closeBox = 0;
    int maximizeBox = 0;
    int minimizeBox = 0;
    int closeAloneBox = 0;
    int boxSymbolWidth = 0;
    int boxSymbolHeight = 0;
    // The symbols in the boxes have their top this far below the top of the bar, and the one
    // of a window that has no other button its left side this far from the right edge: the
    // middle of a box gives neither at every scale.
    int boxSymbolTop = 0;
    int closeAloneBoxSymbolFromRight = 0;
};

TitleBarLook TitleBarLookFor(unsigned dpi);

// How thick the line is that Windows draws around a window and a menu.
int FrameLineFor(unsigned dpi);

// The buttons that a title bar has.
enum class TitleButtons { None, Close, All };

// A button of a title bar: its symbol, and its box, which only a contrast theme shows.
struct TitleButton {
    PixelRect symbol;
    PixelRect box;
};

// The parts of a title bar of this size.
struct TitleBarParts {
    PixelRect icon;
    int textLeft = 0;
    int textRight = 0;  // the title ends before the buttons
    int textBaseline = 0;
    TitleButton close;
    TitleButton maximize;
    TitleButton minimize;
};

// `border` is how wide the frame of the window is at its sides, of which Windows shows only
// the line.
TitleBarParts LayOutTitleBar(int width, int height, unsigned dpi, int border, TitleButtons buttons,
                             bool contrast);

// The symbols of the buttons, which are drawings of a few strokes. Windows has them in four
// sizes, of 10, 12, 15 and 20 pixels, and larger scales show the largest.
enum class TitleSymbol { Close, Maximize, Minimize };

// How much of every pixel of a square of this side the symbol covers, from 0 to 255, row after
// row: a cross from corner to corner, the outline of the square with round corners, or a line
// across it `minimizeLine` below its top. The strokes are a tenth of the side thick. Empty for
// a side below one.
std::vector<std::uint8_t> TitleSymbolMask(TitleSymbol symbol, int side, int minimizeLine);

// What a menu has.
struct MenuLook {
    int frame = 0;  // around the items
    int itemHeight = 0;
    int separatorHeight = 0;
    int separatorLine = 0;   // below the top of the separator
    int highlightInset = 0;  // of the item under the pointer, from the edges of the menu
    int separatorInset = 0;
    int textLeft = 0;   // where the texts begin
    int textRight = 0;  // the room after the widest of them
};

MenuLook MenuLookFor(unsigned dpi, bool contrast);

// An item of a menu as it is laid out: all of it, and what is marked of it under the pointer.
struct MenuItemPlace {
    PixelRect item;
    PixelRect highlight;
    PixelRect line;  // of a separator, empty for a command
    int textLeft = 0;
};

struct MenuParts {
    int width = 0;
    int height = 0;
    std::vector<MenuItemPlace> items;
};

// Lays a menu out. An item is given by the width of its text in the font of the menu, and a
// separator by a width below zero.
MenuParts LayOutMenu(std::span<const int> textWidths, const MenuLook& look);

}  // namespace polarpins::core
