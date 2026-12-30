// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/help_look.hpp"

#include <algorithm>
#include <cmath>

namespace polarpins::core {

float InLayoutUnits(float value) {
    return std::floor(value * 64) / 64;
}

HelpLook HelpLookFor(float pane, float bar) {
    const float content = std::max(pane - bar, 0.0f);
    HelpLook look;
    look.wide = pane >= 760;
    look.tiny = pane <= 300;
    look.columnWidth = content;
    if (look.wide) {
        // A sheet of 800 px, or with 24 px of the desktop at each side where the pane has less.
        look.side = std::min(48.0f, pane * 0.05f);
        look.columnWidth = std::min(800.0f, content - 48);
        look.column = (content - look.columnWidth) / 2;
        look.coverTop = 30;
        look.coverBottom = 26;
        look.body = 15;
        look.titleSize = 36;
        look.titleLine = 40;
    } else if (pane <= 520) {
        look.side = 16;
        look.titleSize = 26;
        look.titleLine = 30;
        look.headingSize = 22;
        look.headingLine = 28;
        look.figureSide = 12;
        look.figureTop = 16;
    }
    look.bodyLine = InLayoutUnits(look.body * 1.55f);
    return look;
}

HelpLetters HelpLettersOf(HelpBlockKind kind, const HelpLook& look) {
    switch (kind) {
        case HelpBlockKind::Eyebrow:
            return {HelpFace::Interface, 11, 11, true};
        case HelpBlockKind::Title:
            return {HelpFace::Banner, look.titleSize, look.titleLine, true};
        case HelpBlockKind::Heading:
            return {HelpFace::Heading, look.headingSize, look.headingLine, true};
        case HelpBlockKind::Subheading:
            return {HelpFace::Heading, 18, 24, true};
        default:
            return {HelpFace::Text, look.body, look.bodyLine, false};
    }
}

float HelpKeySize(float textSize) {
    return textSize * 0.86f;
}

float HelpKeyRoom(float keySize) {
    // The frame of one pixel, and half the height of the letters inside it.
    return 1 + keySize * 0.5f;
}

float HelpQuietSize(float titleSize) {
    return titleSize * 0.5f;
}

HelpFrame HelpFrameOf(const HelpBlock& block, const HelpLook&, bool firstOfSheet) {
    HelpFrame frame;
    frame.below = 12;
    switch (block.kind) {
        case HelpBlockKind::Heading:
            // A line above the heading parts it from the topic before. The first has none.
            frame.above = firstOfSheet ? 0.0f : 36.0f;
            frame.rule = firstOfSheet ? 0.0f : 1.0f;
            frame.textTop = frame.rule + (firstOfSheet ? 24.0f : 26.0f);
            break;
        case HelpBlockKind::Subheading:
            frame.above = 28;
            frame.below = 8;
            break;
        case HelpBlockKind::Note:
        case HelpBlockKind::Warning:
            frame.above = 14;
            frame.below = 16;
            frame.textLeft = 43;  // the round mark stands before the text
            frame.textRight = 15;
            frame.textTop = 11;
            frame.textBottom = 11;
            break;
        case HelpBlockKind::Item:
            frame.above = 4;
            frame.below = block.lastOfList ? 12.0f : 4.0f;
            frame.textLeft = 24;
            break;
        case HelpBlockKind::Feature:
            frame.below = block.lastOfList ? 12.0f : 0.0f;
            frame.textLeft = 20;
            frame.textTop = 3;
            frame.textBottom = 3;
            break;
        case HelpBlockKind::Step:
            frame.above = block.number == 1 ? 4.0f : 0.0f;
            frame.below = block.lastOfList ? 14.0f : 12.0f;
            frame.textLeft = 40;
            frame.least = 26;  // the pin with the number
            break;
        case HelpBlockKind::Option:
            // The rows of a list have one frame, and a line between them: one pixel above each.
            frame.above = block.number == 1 ? 12.0f : 0.0f;
            frame.below = block.lastOfList ? 20.0f : 0.0f;
            frame.textLeft = 17;
            frame.textRight = 17;
            frame.textTop = 11;
            frame.textBottom = block.lastOfList ? 11.0f : 10.0f;
            break;
        case HelpBlockKind::Picture:
            frame.above = 16;
            frame.below = 20;
            break;
        default:
            break;
    }
    return frame;
}

HelpFigure HelpFigureOf(const HelpBlock& block, const HelpLook& look, float column, int pixels,
                        int pixelRows) {
    const auto width = static_cast<float>(std::max(block.pictureWidth, 0));
    return HelpFigureOfSize(block, look, column, width,
                            pixels > 0 && pixelRows > 0
                                ? width * static_cast<float>(pixelRows) / static_cast<float>(pixels)
                                : width * 0.6f);
}

HelpFigure HelpFigureOfSize(const HelpBlock& block, const HelpLook& look, float column, float width,
                            float height) {
    float side = look.figureSide;
    float top = look.figureTop;
    float bottom = look.figureTop;
    if (block.ground == HelpGround::Plain) {
        side = 16;
        top = 16;
        bottom = 16;
    } else if (block.ground == HelpGround::Taskbar && !look.tiny) {
        // The picture ends with a piece of the taskbar, which goes on to both sides under it.
        bottom = 0;
    }
    // The box has a frame of one pixel, which shows with a contrast theme.
    const float room = std::max(column - 2 - 2 * side, 0.0f);
    HelpFigure figure;
    width = std::max(width, 0.0f);
    figure.width = std::min(width, room);
    figure.pictureHeight = width > 0 ? figure.width * std::max(height, 0.0f) / width : 0.0f;
    figure.left = 1 + side + (room - figure.width) / 2;
    figure.top = 1 + top;
    figure.height = 2 + top + figure.pictureHeight + bottom;
    return figure;
}

}  // namespace polarpins::core
