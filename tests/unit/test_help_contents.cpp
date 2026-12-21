// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <string>
#include <string_view>

#include "core/help_contents.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

TEST(HelpContentsKeepNesting) {
    const auto topics = ParseHelpContents(
        L"<html>\r\n<!--\r\n%APPNAME%=home\r\n About=about\r\n  Features=features\r\n"
        L"   Deep=deep\r\n  Second=second\r\n Next=next\r\n\r\n-->\r\n<!-- other=x -->");
    CHECK(topics.size() == 6);
    CHECK(topics[0].title == L"%APPNAME%" && topics[0].anchor == L"home" && topics[0].parent == -1);
    CHECK(topics[1].anchor == L"about" && topics[1].parent == 0);
    CHECK(topics[2].anchor == L"features" && topics[2].parent == 1);
    CHECK(topics[3].anchor == L"deep" && topics[3].parent == 2);
    CHECK(topics[4].anchor == L"second" && topics[4].parent == 1);
    CHECK(topics[5].anchor == L"next" && topics[5].parent == 0);
}

TEST(HelpContentsSurviveBrokenPages) {
    CHECK(ParseHelpContents(L"<html></html>").empty());
    CHECK(ParseHelpContents(L"<!-- never closed").empty());
    CHECK(ParseHelpContents(L"<!--\nno equals sign\n-->").empty());
}

TEST(OnlyHttpsSitesOpenInTheBrowser) {
    CHECK(IsWebLink(L"https://example.com/"));
    CHECK(IsWebLink(L"https://example.com/page?a=1#part"));
    for (const wchar_t* url :
         {L"", L"https:", L"http://example.com/", L"file:///C:/Windows/notepad.exe",
          L"C:\\Windows\\notepad.exe", L"\\\\server\\share", L"mailto:someone@example.com",
          L"ms-settings:", L"javascript:alert(1)", L"data:text/html,https://example.com/",
          L"about:blank", L" https://example.com/"}) {
        CHECK(!IsWebLink(url));
    }
}

TEST(HelpFilesAreNamedWithoutTheirFolder) {
    CHECK(HelpFileName(L"img/screenshots/photo_wnds.jxr") == L"photo_wnds.jxr");
    CHECK(HelpFileName(L"logo.png") == L"logo.png");
    CHECK(HelpFileName(L"img/").empty());
    CHECK(HelpFileName(L"").empty());
}
