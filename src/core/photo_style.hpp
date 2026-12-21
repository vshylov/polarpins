// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <span>
#include <string>

#include "core/photo.hpp"

namespace polarpins::core {

inline constexpr int kMinFontSize = 7;
inline constexpr int kMinFrameWidth = 0;
inline constexpr int kMaxFrameWidth = 10;
inline constexpr int kMinShadowWidth = 1;
inline constexpr int kMaxShadowWidth = 10;

// Gives a photo the default look: the one that the user has set for new photos,
// or the built-in one. The caption belongs to the photo and is kept, and the
// texture of the frame is a setting of the program, so it stays too.
void ResetStyleKeepingText(PhotoStyle& style, const PhotoStyle& defaults);

// The look alone, as the default style has it and as a new photo takes it
// from another one: without a caption.
PhotoStyle WithoutCaption(PhotoStyle style);

// What the properties window shows for one or several photos.
struct StyleSummary {
    bool sameText = true;
    bool sameAlign = true;
    bool sameFont = true;
    bool anyBold = false;
    bool anyItalic = false;
    bool anyUnderline = false;
    // Values of the lead photo.
    std::wstring text;
    std::wstring fontName;
    TextAlign align = TextAlign::Center;
    int fontSize = 0;
    int frameWidth = 0;
    int shadowWidth = 0;
    Color textColor;
    Color background;
    Color shadow;
};

StyleSummary SummarizeStyles(std::span<const PhotoStyle> styles, const PhotoStyle& lead);

}  // namespace polarpins::core
