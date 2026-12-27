// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <string>
#include <vector>

#include "core/font_families.hpp"

struct IDWriteLocalizedStrings;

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

// One of the names that DirectWrite keeps for a font: the English one, which
// is what the names of fonts are everywhere else in the program, or the first
// one of a font that has none. Nothing if DirectWrite does not give the name:
// a face whose family or style is not known stays as GDI lists it.
std::wstring FontNameIn(IDWriteLocalizedStrings* names);

}  // namespace polarpins::win
