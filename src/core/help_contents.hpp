// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace polarpins::core {

// Anchors of the help page that the program opens directly.
inline constexpr wchar_t kHelpHome[] = L"home";
inline constexpr wchar_t kHelpAbout[] = L"about";
inline constexpr wchar_t kHelpPhotoManager[] = L"photomanager";
inline constexpr wchar_t kHelpCropBoard[] = L"cropboard";

struct HelpTopic {
    std::wstring title;
    std::wstring anchor;
    int parent = -1;  // index of the parent topic
};

// The table of contents is the page's first comment, one "Title=anchor" per
// line. Leading spaces give the nesting.
std::vector<HelpTopic> ParseHelpContents(std::wstring_view html);

// The page of the help in English, which every other page stands in for.
inline constexpr wchar_t kHelpPageName[] = L"help.htm";

// Whether a link of the help may open in the default browser: a site on the
// web, over HTTPS only. Files, mail and other programs stay out of reach.
bool IsWebLink(std::wstring_view url);

// The name under which the program has a file that a page names: a page names a picture with
// its folder, and the program has every file under its name alone.
std::wstring_view HelpFileName(std::wstring_view path);

}  // namespace polarpins::core
