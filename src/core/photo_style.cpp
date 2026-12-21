// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo_style.hpp"

#include <utility>

namespace polarpins::core {

void ResetStyleKeepingText(PhotoStyle& style, const PhotoStyle& defaults) {
    PhotoStyle reset = defaults;
    reset.text = std::move(style.text);
    reset.texturedBackground = style.texturedBackground;
    style = std::move(reset);
}

PhotoStyle WithoutCaption(PhotoStyle style) {
    style.text.clear();
    return style;
}

StyleSummary SummarizeStyles(std::span<const PhotoStyle> styles, const PhotoStyle& lead) {
    StyleSummary summary;
    summary.text = lead.text;
    summary.fontName = lead.font.name;
    summary.align = lead.textAlign;
    summary.fontSize = lead.font.size;
    summary.frameWidth = lead.frameWidth;
    summary.shadowWidth = lead.shadowWidth;
    summary.textColor = lead.textColor;
    summary.background = lead.background;
    summary.shadow = lead.shadow;

    for (const PhotoStyle& style : styles) {
        summary.sameText = summary.sameText && style.text == lead.text;
        summary.sameAlign = summary.sameAlign && style.textAlign == lead.textAlign;
        summary.sameFont = summary.sameFont && style.font.name == lead.font.name;
        summary.anyBold = summary.anyBold || style.font.bold;
        summary.anyItalic = summary.anyItalic || style.font.italic;
        summary.anyUnderline = summary.anyUnderline || style.font.underline;
    }
    return summary;
}

}  // namespace polarpins::core
