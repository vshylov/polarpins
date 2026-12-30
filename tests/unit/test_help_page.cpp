// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <chrono>
#include <string>
#include <string_view>
#include <vector>

#include "core/help_page.hpp"
#include "test_framework.hpp"
#include "time_by_length.hpp"

using namespace polarpins::core;
using polarpins::test::TakesNoLongerThanItsLength;

namespace {

// The line of the first block that Page() gets, and where its blocks begin among those of the
// page: the cover has two.
constexpr int kFirstLine = 14;
constexpr size_t kFirstBlock = 2;

// A page as those of the help are, with the given blocks on its sheet.
std::wstring Page(std::wstring_view sheet) {
    return std::wstring(
               L"<!DOCTYPE html>\n"
               L"<html lang=\"en\">\n"
               L"<!--\n"
               L"Polar Pins=home\n"
               L"-->\n"
               L"<head>\n"
               L"<title>Polar Pins</title>\n"
               L"</head>\n"
               L"<body>\n"
               L"<header class=\"cover\">\n"
               L"<p class=\"eyebrow\">Help</p><h1 id=\"home\">Polar Pins</h1>\n"
               L"</header>\n"
               L"<main class=\"sheet\">\n") +
           std::wstring(sheet) + L"\n</main>\n</body>\n</html>\n";
}

// A page that begins like one of the help and ends where the text does.
std::wstring Beginning(std::wstring_view rest) {
    return L"<html lang=\"en\"><body><main class=\"sheet\">" + std::wstring(rest);
}

// Whether the page has a problem on the line that has the word in it.
bool Names(const HelpPage& page, int line, std::wstring_view word) {
    const std::wstring start = L"line " + std::to_wstring(line) + L":";
    return std::ranges::any_of(page.problems, [&](const std::wstring& problem) {
        return problem.starts_with(start) && problem.find(word) != std::wstring::npos;
    });
}

bool NamesAnywhere(const HelpPage& page, std::wstring_view word) {
    return std::ranges::any_of(page.problems, [word](const std::wstring& problem) {
        return problem.find(word) != std::wstring::npos;
    });
}

void CheckNoProblems(const HelpPage& page) {
    for (const std::wstring& problem : page.problems) {
        CHECK_FOR(false, problem);
    }
}

std::chrono::steady_clock::duration TimeToRead(int paragraphs) {
    // A problem on every other line: its line must not be counted from the top of the page.
    std::wstring sheet;
    for (int i = 0; i < paragraphs; ++i) {
        sheet +=
            L"<p>See <a href=\"#topic\">the <strong>topic</strong></a> &amp; press "
            L"<kbd>F1</kbd>.</p>\n<table>\n";
    }
    const std::wstring text = Page(sheet);
    const auto start = std::chrono::steady_clock::now();
    const HelpPage page = ReadHelpPage(text);
    const auto taken = std::chrono::steady_clock::now() - start;
    CHECK(page.blocks.size() == kFirstBlock + static_cast<size_t>(paragraphs));
    CHECK(page.problems.size() == static_cast<size_t>(paragraphs));
    return taken;
}

}  // namespace

TEST(HelpPageHasItsBlocksInTheirOrder) {
    const HelpPage page = ReadHelpPage(
        Page(L"<h2 id=\"photos\">Photos</h2>\n"
             L"<figure class=\"photo\"><img src=\"img/screenshots/photos.webp\" width=\"669\" "
             L"alt=\"Four photos\" /></figure>\n"
             L"<p>Text.</p>\n"
             L"<h3 id=\"photos-adding\">Adding</h3>\n"
             L"<ul>\n<li>One</li>\n<li>Two</li>\n</ul>\n"
             L"<ul class=\"features\">\n<li>Fast</li>\n</ul>\n"
             L"<ol class=\"steps\">\n<li>First</li>\n<li>Then</li>\n<li>Last</li>\n</ol>\n"
             L"<ul class=\"optlist\">\n<li>Frame</li>\n<li>Shadow</li>\n</ul>\n"
             L"<p class=\"note\">Keep it in mind.</p>\n"
             L"<p class=\"note warn\">It cannot be undone.</p>"));
    CheckNoProblems(page);
    CHECK(page.language == L"en");

    using enum HelpBlockKind;
    const std::vector<HelpBlockKind> kinds = {
        Eyebrow, Title, Heading, Picture, Paragraph, Subheading, Item, Item,
        Feature, Step,  Step,    Step,    Option,    Option,     Note, Warning};
    REQUIRE(page.blocks.size() == kinds.size());
    for (size_t i = 0; i < kinds.size(); ++i) {
        CHECK_FOR(page.blocks[i].kind == kinds[i], std::to_wstring(i));
    }
    CHECK(page.blocks[0].text == L"Help");
    CHECK(page.blocks[1].text == L"Polar Pins" && page.blocks[1].anchor == L"home");
    CHECK(page.blocks[2].text == L"Photos" && page.blocks[2].anchor == L"photos");
    CHECK(page.blocks[4].text == L"Text." && page.blocks[4].anchor.empty());
    CHECK(page.blocks[5].anchor == L"photos-adding");

    // Every list counts its own items, and knows its last one.
    const int numbers[] = {0, 0, 0, 0, 0, 0, 1, 2, 1, 1, 2, 3, 1, 2, 0, 0, 0};
    const bool last[] = {false, false, false, false, false, false, false, true, true,
                         false, false, true,  false, true,  false, false, false};
    for (size_t i = 0; i < kinds.size(); ++i) {
        CHECK_FOR(page.blocks[i].number == numbers[i], std::to_wstring(i));
        CHECK_FOR(page.blocks[i].lastOfList == last[i], std::to_wstring(i));
    }
    CHECK(page.blocks[11].text == L"Last");
    CHECK(page.blocks[13].text == L"Shadow");
}

TEST(HelpPageMakesOneSpaceOfSpacesAndLineEnds) {
    const std::wstring noBreak(1, static_cast<wchar_t>(0xA0));
    const HelpPage page = ReadHelpPage(Page(L"<p>\n  One\r\n\t two&nbsp;three  \n</p>\n<p>a" +
                                            noBreak + L" " + noBreak + L"b</p>"));
    CheckNoProblems(page);
    REQUIRE(page.blocks.size() == kFirstBlock + 2);
    CHECK(page.blocks[kFirstBlock].text == L"One two" + noBreak + L"three");
    // A space that does not break is a letter of the text, also as the page has it itself.
    CHECK(page.blocks[kFirstBlock + 1].text == L"a" + noBreak + L" " + noBreak + L"b");
}

TEST(HelpPageKnowsTheKeysLinksAndBoldWordsOfAText) {
    const HelpPage page = ReadHelpPage(Page(
        L"<p>Press <kbd>Ctrl+V</kbd> or see <a href=\"#photos\"><strong>photos</strong></a> &gt; "
        L"<a href=\"https://example.com/?a=1&amp;b=2\">site</a>.</p>"));
    CheckNoProblems(page);
    REQUIRE(page.blocks.size() == kFirstBlock + 1);
    const HelpBlock& block = page.blocks[kFirstBlock];
    CHECK(block.text == L"Press Ctrl+V or see photos > site.");
    CHECK((block.keys == std::vector<HelpRange>{{6, 6}}));
    CHECK((block.strong == std::vector<HelpRange>{{20, 6}}));
    CHECK((block.links == std::vector<HelpLink>{{{20, 6}, L"#photos"},
                                                {{29, 4}, L"https://example.com/?a=1&b=2"}}));
}

TEST(HelpPagePartsAreInTheOrderOfTheTextAndEndWithIt) {
    // The link ends after the bold word inside it, and stands before it all the same. The space
    // before the end of the paragraph is no part of the text, and so none of the key.
    const HelpPage page = ReadHelpPage(
        Page(L"<p><a href=\"#a\">see <strong>this</strong></a> and <strong>that</strong> "
             L"<kbd>F1 </kbd> </p>"));
    CheckNoProblems(page);
    REQUIRE(page.blocks.size() == kFirstBlock + 1);
    const HelpBlock& block = page.blocks[kFirstBlock];
    CHECK(block.text == L"see this and that F1");
    CHECK((block.links == std::vector<HelpLink>{{{0, 8}, L"#a"}}));
    CHECK((block.strong == std::vector<HelpRange>{{4, 4}, {13, 4}}));
    CHECK((block.keys == std::vector<HelpRange>{{18, 2}}));
}

TEST(HelpPageKnowsTheVersionBesideTheNameOfTheProgram) {
    const HelpPage page = ReadHelpPage(
        L"<html lang=\"en\"><body><header class=\"cover\">"
        L"<h1 id=\"home\">Polar Pins <small>v 1.2.3 </small></h1></header></body>");
    CheckNoProblems(page);
    REQUIRE(page.blocks.size() == 1);
    CHECK(page.blocks[0].text == L"Polar Pins v 1.2.3");
    // It ends with the text: the space at the end is no part of it.
    CHECK((page.blocks[0].quiet == std::vector<HelpRange>{{11, 7}}));
    const HelpPage bare = ReadHelpPage(
        L"<html lang=\"en\"><body><header class=\"cover\">"
        L"<h1 id=\"home\">Polar Pins<small> </small></h1></header></body>");
    REQUIRE(bare.blocks.size() == 1);
    CHECK(bare.blocks[0].text == L"Polar Pins" && bare.blocks[0].quiet.empty());
}

TEST(HelpPagePutsEveryPictureOnItsGround) {
    const HelpPage page = ReadHelpPage(
        Page(L"<figure><img src=\"img/screenshots/menu.webp\" width=\"203\" "
             L"alt=\"The item &quot;Add&quot;\" /></figure>\n"
             L"<figure class=\"photo\"><img src=\"b.webp\" width=\"1\" alt=\"B\" /></figure>\n"
             L"<figure class=\"taskbar\"><img src=\"c.webp\" width=\"2\" alt=\"C\" /></figure>\n"
             L"<figure class=\"piece\"><img src=\"d.webp\" width=\"3\" alt=\"D\" /></figure>"));
    CheckNoProblems(page);
    REQUIRE(page.blocks.size() == kFirstBlock + 4);
    const HelpBlock& menu = page.blocks[kFirstBlock];
    CHECK(menu.kind == HelpBlockKind::Picture);
    CHECK(menu.picture == L"img/screenshots/menu.webp");
    CHECK(menu.pictureWidth == 203);
    CHECK(menu.description == L"The item \"Add\"");
    CHECK(menu.text.empty());
    const HelpGround grounds[] = {HelpGround::Sky, HelpGround::Desktop, HelpGround::Taskbar,
                                  HelpGround::Plain};
    for (size_t i = 0; i < 4; ++i) {
        CHECK_FOR(page.blocks[kFirstBlock + i].ground == grounds[i], std::to_wstring(i));
    }
}

TEST(HelpPageNamesThePicturesThatTheProgramDraws) {
    const HelpPage page = ReadHelpPage(
        Page(L"<figure class=\"photo\"><img src=\"scene:photo_wnds\" width=\"669\" "
             L"height=\"315\" alt=\"Photos\" /></figure>\n"
             L"<figure><img src=\"img/menu.png\" width=\"203\" alt=\"A menu\" /></figure>"));
    CheckNoProblems(page);
    REQUIRE(page.blocks.size() == kFirstBlock + 2);
    const HelpBlock& drawn = page.blocks[kFirstBlock];
    CHECK(drawn.picture == L"scene:photo_wnds");
    CHECK(HelpSceneOf(drawn.picture) == L"photo_wnds");
    CHECK(drawn.pictureWidth == 669 && drawn.pictureHeight == 315);
    // A file has the height of its own shape, and none on the page.
    const HelpBlock& file = page.blocks[kFirstBlock + 1];
    CHECK(HelpSceneOf(file.picture).empty());
    CHECK(file.pictureWidth == 203 && file.pictureHeight == 0);

    CHECK(HelpSceneOf(L"scene:").empty());
    CHECK(HelpSceneOf(L"").empty());
    CHECK(HelpSceneOf(L"a/scene:b.png").empty());
}

TEST(HelpPageWantsTheSizeOfAPictureThatTheProgramDraws) {
    // Without it the picture would have no place on the page until it is drawn.
    for (const wchar_t* tag :
         {L"<img src=\"scene:a\" width=\"10\" alt=\"A\" />",
          L"<img src=\"scene:a\" width=\"10\" height=\"0\" alt=\"A\" />",
          L"<img src=\"scene:a\" width=\"10\" height=\"tall\" alt=\"A\" />",
          L"<img src=\"scene:a\" width=\"10\" height=\"123456\" alt=\"A\" />"}) {
        const HelpPage page = ReadHelpPage(Page(std::wstring(L"<figure>") + tag + L"</figure>"));
        CHECK_FOR(page.problems.size() == 1, tag);
        // The picture is read all the same.
        CHECK_FOR(page.blocks.size() == kFirstBlock + 1, tag);
    }
}

TEST(HelpPageSaysWhatItDoesNotKnowAndReadsOn) {
    struct Case {
        const wchar_t* sheet;
        const wchar_t* word;  // of the problem
    };
    const Case cases[] = {
        {L"<table></table>", L"<table> is not a tag"},
        {L"<p class=\"fancy\">Text</p>", L"\"fancy\""},
        {L"<p style=\"color: red\">Text</p>", L"\"style\""},
        {L"<h2 id=\"a\" class=\"big\">Text</h2>", L"\"class\""},
        {L"<p id=one>Text</p>", L"in quotes"},
        {L"Text of no block", L"text outside a block"},
        {L"<p>One<p>Two</p>", L"<p> is not closed before <p>"},
        {L"<p><strong>Bold</p>", L"<strong> is not closed"},
        {L"<p>Bold</strong></p>", L"</strong> closes nothing"},
        {L"<p>Fish &copy; chips</p>", L"&amp;"},
        {L"<p>1 < 2</p>", L"&lt;"},
        {L"<p><a>Nowhere</a></p>", L"\"href\""},
        {L"<p><kbd></kbd>Text</p>", L"<kbd> has nothing in it"},
        {L"<p><a href=\"#a\">One <a href=\"#b\">two</a></a></p>", L"<a> inside <a>"},
        {L"<p></p>", L"<p> has no text"},
        {L"<pre>Text</pre>", L"<pre> is not a tag"},
        {L"<img src=\"a.webp\" width=\"10\" alt=\"A\" />", L"<img> outside a <figure>"},
        {L"<figure></figure>", L"<figure> has no picture"},
        {L"<figure><img src=\"a.webp\" alt=\"A\" /></figure>", L"\"width\""},
        {L"<figure><img src=\"a.webp\" width=\"wide\" alt=\"A\" /></figure>", L"\"width\""},
        {L"<figure><img src=\"a.webp\" width=\"1234567890\" alt=\"A\" /></figure>", L"\"width\""},
        {L"<figure><img src=\"a.webp\" width=\"10\" /></figure>", L"\"alt\""},
        {L"<figure><img width=\"10\" alt=\"A\" /></figure>", L"\"src\""},
        {L"<figure class=\"hero\"><img src=\"a.webp\" width=\"10\" alt=\"A\" /></figure>",
         L"\"hero\""},
        {L"<figure><img src=\"a.webp\" width=\"1\" alt=\"A\" /><img src=\"b.webp\" width=\"1\" "
         L"alt=\"B\" /></figure>",
         L"a second picture"},
        {L"<figure><p>Text</p></figure>", L"<p> inside a <figure>"},
        {L"</figure>", L"</figure> closes nothing"},
        {L"<li>Item</li>", L"<li> outside a list"},
        {L"<ul></ul>", L"<ul> has no items"},
        {L"<ul class=\"steps\"><li>Item</li></ul>", L"\"steps\""},
        {L"<ol><li>Item</li></ol>", L"<ol> with the class"},
        {L"<ul><li>One</li><ul><li>Two</li></ul></ul>", L"a list inside a list"},
        {L"<ul><p>Text</p></ul>", L"<p> inside a list and outside its items"},
        {L"<ul><li>One</li><figure><img src=\"a.webp\" width=\"1\" alt=\"A\" /></figure></ul>",
         L"a <figure> inside a list"},
        {L"</ul>", L"</ul> closes nothing"},
        {L"<strong>Bold</strong>", L"<strong> outside a block"},
        {L"<p>In <small>small</small> letters</p>", L"<small> belongs in the <h1>"},
        {L"</p>", L"</p> closes nothing"},
        {L"<p>Text</p></img>", L"</img> closes nothing"},
        {L"<h1 id=\"second\">Name</h1>", L"<h1> belongs on the cover"},
        {L"<p class=\"eyebrow\">Help</p>", L"<p> belongs on the cover"},
        {L"<header class=\"cover\"></header>", L"<header> inside the cover or the sheet"},
    };
    const std::wstring nextLine = L"line " + std::to_wstring(kFirstLine + 1) + L":";
    for (const Case& one : cases) {
        const HelpPage page = ReadHelpPage(Page(std::wstring(one.sheet) + L"\n<p>After</p>"));
        CHECK_FOR(Names(page, kFirstLine, one.word), one.sheet);
        // What comes after the problem is read, and nothing is said against it.
        CHECK_FOR(!page.blocks.empty() && page.blocks.back().text == L"After", one.sheet);
        CHECK_FOR(std::ranges::none_of(page.problems,
                                       [&nextLine](const std::wstring& problem) {
                                           return problem.starts_with(nextLine);
                                       }),
                  one.sheet);
    }
}

TEST(HelpPageKeepsTheCoverAndTheSheetApart) {
    const HelpPage onCover =
        ReadHelpPage(L"<html lang=\"en\"><body><header class=\"cover\"><p>Text</p></header>");
    CHECK(NamesAnywhere(onCover, L"<p> belongs on the sheet"));
    const HelpPage outside = ReadHelpPage(L"<html lang=\"en\"><body><p>Text</p>");
    CHECK(NamesAnywhere(outside, L"<p> is neither on the cover nor on the sheet"));
    CHECK(outside.blocks.size() == 1);
    const HelpPage named = ReadHelpPage(L"<html lang=\"en\"><body><header class=\"top\">");
    CHECK(NamesAnywhere(named, L"<header> with the class \"top\""));
    const HelpPage closed = ReadHelpPage(L"<html lang=\"en\"><body></header></main>");
    CHECK(NamesAnywhere(closed, L"</header> closes nothing"));
    CHECK(NamesAnywhere(closed, L"</main> closes nothing"));
}

TEST(HelpPageSurvivesPagesThatEndTooEarly) {
    const HelpPage empty = ReadHelpPage(L"");
    CHECK(NamesAnywhere(empty, L"no <body>") && NamesAnywhere(empty, L"its language"));
    CHECK(empty.blocks.empty());
    CHECK(NamesAnywhere(ReadHelpPage(L"<html><body>"), L"its language"));
    CHECK(NamesAnywhere(ReadHelpPage(L"<html lang=\"en"), L"does not end"));
    CHECK(NamesAnywhere(ReadHelpPage(L"<html lang=\"en\" dir=\"ltr\"><body>"), L"\"dir\""));
    CHECK(NamesAnywhere(ReadHelpPage(L"<html lang=\"en\"><body class=\"dark\">"), L"\"class\""));
    CHECK(NamesAnywhere(ReadHelpPage(Beginning(L"<!-- no end")), L"a comment does not end"));
    CHECK(NamesAnywhere(ReadHelpPage(Beginning(L"<p class")), L"<p> does not end"));
    CHECK(NamesAnywhere(ReadHelpPage(Beginning(L"<p class=\"note")),
                        L"the value of \"class\" in <p> does not end"));
    CHECK(NamesAnywhere(ReadHelpPage(Beginning(L"<figure>")), L"<figure> is not closed"));

    const HelpPage text = ReadHelpPage(Beginning(L"<p>Open <strong>bold"));
    CHECK(NamesAnywhere(text, L"<p> is not closed before the end of the page"));
    REQUIRE(text.blocks.size() == 1);
    CHECK(text.blocks[0].text == L"Open bold");
    CHECK(text.blocks[0].strong.empty());

    // A list that does not end still has a last item.
    const HelpPage list = ReadHelpPage(Beginning(L"<ul><li>One</li><li>Two</li>"));
    CHECK(NamesAnywhere(list, L"<ul> is not closed"));
    REQUIRE(list.blocks.size() == 2);
    CHECK(!list.blocks[0].lastOfList && list.blocks[1].lastOfList);
}

TEST(HelpPageNamesTheLineOfAProblem) {
    // With the line ends of Windows as well. A text has the line of its first letter, not the
    // one where the tag before it ends.
    for (const std::wstring end : {L"\n", L"\r\n"}) {
        const HelpPage page =
            ReadHelpPage(L"<html lang=\"en\">" + end + L"<body>" + end + L"<main class=\"sheet\">" +
                         end + L"<p>Fine</p>" + end + end + L"Stray" + end + L"<table>" + end);
        CHECK_FOR(page.problems.size() == 2, end == L"\n" ? L"LF" : L"CRLF");
        CHECK(Names(page, 6, L"text outside a block"));
        CHECK(Names(page, 7, L"<table>"));
    }
}

TEST(LongHelpPageTakesNoLongerThanItsLength) {
    CHECK(TakesNoLongerThanItsLength(TimeToRead, 2000));
}
