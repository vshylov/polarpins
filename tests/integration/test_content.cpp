// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <string_view>

#include "core/help_contents.hpp"
#include "test_framework.hpp"
#include "win/content.hpp"
#include "win/file_io.hpp"

using namespace polarpins;

TEST(BuiltInFilesAreFoundByName) {
    const auto page = win::FindContent(L"help.htm");
    CHECK(page.has_value() && page->find("<html") != std::string_view::npos);
    // Resource names are not case-sensitive.
    CHECK(win::FindContent(L"HELP.HTM") == page);
    const auto icon = win::FindContent(L"TOOL16_APPLY");
    CHECK(icon.has_value() && icon->starts_with("<svg"));
    const auto logo = win::FindContent(L"LOGO.PNG");
    CHECK(logo.has_value() && logo->starts_with("\x89PNG"));
}

TEST(UnknownBuiltInFilesAreNotFound) {
    CHECK(!win::FindContent(L"missing.htm").has_value());
    CHECK(!win::FindContent(L"").has_value());
    // Would otherwise be read as resource number 1.
    CHECK(!win::FindContent(L"#1").has_value());
}

TEST(BuiltInHelpHasItsContents) {
    const auto page = win::FindContent(L"help.htm");
    CHECK(page.has_value());
    const auto topics = core::ParseHelpContents(win::DecodeText(*page));
    CHECK(topics.size() > 5);
    for (const core::HelpTopic& topic : topics) {
        CHECK(!topic.anchor.empty());
    }
}

TEST(BuiltInHelpFilesAreFoundAsAPageNamesThem) {
    for (const wchar_t* file :
         {L"help.htm", L"img/screenshots/photo_wnds.jxr", L"img/screenshots/addphotos_menu.png",
          L"wallpaper.jxr", L"logo.png"}) {
        CHECK_FOR(win::FindContent(core::HelpFileName(file)).has_value(), file);
    }
}
