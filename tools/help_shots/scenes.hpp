// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include "core/pixel_buffer.hpp"
#include "stage.hpp"
#include "ui/strings.hpp"

namespace polarpins::shots {

// What the scenes are made with. The text in them is in the current language
// of the interface.
struct Studio {
    const Stage& stage;
    std::filesystem::path photos;  // the folder of the photos shown
    std::wstring language;         // the id of the current one
    std::vector<ui::strings::LanguageChoice> languages;
};

// A picture of the help.
struct Scene {
    const wchar_t* name;  // of its file, without the language and the extension
    bool hasText;         // text of the interface, so each language has its own picture
    core::PixelBuffer (*draw)(const Studio& studio);
};

std::span<const Scene> Scenes();

}  // namespace polarpins::shots
