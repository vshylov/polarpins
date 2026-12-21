// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <vector>

#include "core/font_families.hpp"

namespace polarpins::win {

// The faces of the installed fonts that a caption can be set in: those with
// TrueType outlines, which are all that the renderer draws, without the fonts
// of symbols and the ones for vertical text. GDI says which faces there are,
// by what names and with which weight it finds each, and DirectWrite which
// design and weight each of them is. A face that DirectWrite does not know is
// a design by itself. Each face is there once.
//
// The properties of a photo call this on the thread of the windows whenever
// they open, so it must not take longer with more fonts than their number
// asks for: no font is opened for it.
std::vector<core::FontFace> ListFontFaces();

}  // namespace polarpins::win
