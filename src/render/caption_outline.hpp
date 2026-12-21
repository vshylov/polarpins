// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "render/gdiplus.hpp"

namespace polarpins::render {

// The font of a caption as GDI+ chose it: an installed family by its GDI name,
// and the styles it asks of it. GDI may thicken or slant a face for them.
struct CaptionFont {
    std::wstring family;
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strikeout = false;
};

// A part of a caption that is filled with one color.
struct CaptionLayer {
    std::unique_ptr<Gdiplus::GraphicsPath> path;
    std::optional<core::Color> color;  // none: the color of the text
};

// The outlines of a caption on one line, laid out by DirectWrite: in its font,
// in the fonts of the system for what that font lacks, and with an emoji as the
// colored layers of its picture. Letters and their marks are composed first.
// The size is arbitrary, since the caption is fitted into its place. Empty if
// DirectWrite does not know the font.
std::vector<CaptionLayer> CaptionOutlines(const std::wstring& caption, const CaptionFont& font);

}  // namespace polarpins::render
