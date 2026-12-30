// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace polarpins::core {

// A page of the help as the program can draw it by itself: blocks of text, one under the other,
// and pictures. The pages are written in a small part of HTML, and this is all of it. A page with
// anything else would be shown without that, so the tests allow no page of the program a problem.

enum class HelpBlockKind {
    Eyebrow,     // the small line above the name of the program
    Title,       // the name of the program
    Heading,     // of a topic
    Subheading,  // of a topic inside another one
    Paragraph,
    Note,     // something to keep in mind
    Warning,  // something that cannot be undone
    Item,     // of a list
    Feature,  // of the list of what the program can do
    Step,     // of a list that counts its items
    Option,   // a row of the options of a window
    Picture,
};

// What a picture of the program stands on.
enum class HelpGround {
    Sky,      // the night sky of the wallpaper
    Desktop,  // the whole wallpaper, as photos lie on the desktop
    Taskbar,  // the sky, and the taskbar that the picture ends with
    Plain,    // the color of the taskbar: a piece of a window is not on the desktop
};

// A part of the text of a block: where it begins, and how many letters it has.
struct HelpRange {
    size_t start = 0;
    size_t length = 0;

    bool operator==(const HelpRange&) const = default;
};

struct HelpLink {
    HelpRange range;
    std::wstring target;  // "#" and the anchor of a topic, or an address on the web

    bool operator==(const HelpLink&) const = default;
};

struct HelpBlock {
    HelpBlockKind kind = HelpBlockKind::Paragraph;
    std::wstring anchor;  // of a heading that a topic opens at
    std::wstring text;    // runs of spaces and line ends are one space
    // Each in the order of the text. A part can lie in another one, as a link in bold letters.
    std::vector<HelpRange> strong;
    std::vector<HelpRange> keys;  // what to press: "Ctrl+V" is one key
    std::vector<HelpLink> links;
    // Of the title: the version after the name of the program, in smaller letters.
    std::vector<HelpRange> quiet;
    int number = 0;           // of an item, a feature, a step or an option in its list, from 1
    bool lastOfList = false;  // its list ends with it

    // Of a picture.
    std::wstring picture;      // the file, as the page names it, or "scene:" and a name
    std::wstring description;  // what it shows, for whoever cannot see it
    // In logical pixels. A file is shown this wide, and has more pixels of its own. A picture
    // that the program draws is as large as it comes out: the page says how large that is
    // about, for its place until it is drawn.
    int pictureWidth = 0;
    int pictureHeight = 0;  // of a picture that the program draws, 0 for a file
    HelpGround ground = HelpGround::Sky;
};

// The name of a picture that the program draws itself when the page shows it, as a window of
// it looks then (ui/help_scenes.hpp): what a page has after "scene:" where it names a picture.
// Empty for a picture that is a file.
std::wstring_view HelpSceneOf(std::wstring_view picture);

struct HelpPage {
    std::wstring language;  // as the page names it, such as "pt-BR"
    std::vector<HelpBlock> blocks;
    // What the page has and the reader does not know, each with its line. The rest is read.
    std::vector<std::wstring> problems;
};

// Reads a page of the help. The pages are built into the program, so this is not one of the
// readers of files from elsewhere. Still, no text makes it fail.
HelpPage ReadHelpPage(std::wstring_view html);

}  // namespace polarpins::core
