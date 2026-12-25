// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cwchar>
#include <cwctype>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "built_in_files.hpp"
#include "core/help_contents.hpp"
#include "core/help_page.hpp"
#include "render/help_page_view.hpp"
#include "render/image_codec.hpp"
#include "test_framework.hpp"
#include "win/content.hpp"

using namespace polarpins;

namespace {

// The values of an attribute, such as every href="..." of the page.
std::vector<std::wstring> Values(std::wstring_view page, std::wstring_view start) {
    std::vector<std::wstring> values;
    for (size_t at = page.find(start); at != std::wstring_view::npos; at = page.find(start, at)) {
        at += start.size();
        const size_t end = page.find(L'"', at);
        if (end == std::wstring_view::npos) {
            break;
        }
        values.emplace_back(page.substr(at, end - at));
        at = end;
    }
    return values;
}

struct HelpPage {
    std::wstring name;
    std::wstring text;
    std::vector<core::HelpTopic> topics;
    std::set<std::wstring> anchors;
};

std::vector<HelpPage> HelpPages() {
    std::vector<HelpPage> pages;
    for (const std::wstring& name : test::BuiltInNamesEndingWith(L".htm")) {
        HelpPage page{name, test::BuiltInText(name), {}, {}};
        page.topics = core::ParseHelpContents(page.text);
        for (const std::wstring& anchor : Values(page.text, L" id=\"")) {
            CHECK_FOR(page.anchors.insert(anchor).second, name + L" #" + anchor);
        }
        pages.push_back(std::move(page));
    }
    return pages;
}

// The files that a page names: its pictures, and whatever else it would have a browser load.
std::vector<std::wstring> LocalFiles(const HelpPage& page) {
    std::vector<std::wstring> files = Values(page.text, L"src=\"");
    for (std::wstring& link : Values(page.text, L"href=\"")) {
        if (!link.starts_with(L"#") && !link.starts_with(L"http://") &&
            !link.starts_with(L"https://") && !link.starts_with(L"mailto:")) {
            files.push_back(std::move(link));
        }
    }
    return files;
}

struct HelpPicture {
    std::wstring name;   // of the built-in file, without its ending
    std::wstring file;   // the built-in file
    int shownWidth = 0;  // logical pixels, 0 if the page does not give it
};

// What a picture of the help is packed as: see tools/pack_help_pictures.py. Every Windows
// reads both, which it does not do for WebP files.
constexpr std::wstring_view kEndings[] = {L".png", L".jxr"};

bool IsPictureName(std::wstring_view file) {
    return std::ranges::any_of(kEndings,
                               [file](std::wstring_view ending) { return file.ends_with(ending); });
}

std::vector<HelpPicture> PicturesOf(const HelpPage& page) {
    std::vector<HelpPicture> pictures;
    for (size_t at = page.text.find(L"<img "); at != std::wstring::npos;
         at = page.text.find(L"<img ", at + 1)) {
        const std::wstring_view tag =
            std::wstring_view(page.text).substr(at, page.text.find(L'>', at) - at);
        const std::vector<std::wstring> files = Values(tag, L" src=\"");
        const std::vector<std::wstring> widths = Values(tag, L" width=\"");
        const bool isPicture = files.size() == 1 && IsPictureName(files[0]);
        CHECK_FOR(isPicture, page.name);
        if (!isPicture) {
            continue;
        }
        HelpPicture picture;
        picture.file = core::HelpFileName(files[0]);
        picture.name = picture.file.substr(0, picture.file.rfind(L'.'));
        if (widths.size() == 1) {
            picture.shownWidth = static_cast<int>(std::wcstol(widths[0].c_str(), nullptr, 10));
        }
        pictures.push_back(std::move(picture));
    }
    return pictures;
}

// The built-in picture of this name, whichever way it is packed.
std::optional<std::string_view> PictureFile(const std::wstring& name) {
    for (const std::wstring_view ending : kEndings) {
        if (const auto file = win::FindContent(name + std::wstring(ending))) {
            return file;
        }
    }
    return std::nullopt;
}

// The width of a built-in picture in its own pixels, as Windows reads it, or 0.
int PixelWidthOf(const std::wstring& name) {
    const render::ImageCodec codec;
    const auto bytes = PictureFile(name);
    int width = 0;
    int height = 0;
    return bytes && codec.SizeOfBytes(*bytes, width, height) ? width : 0;
}

// What the names of a page and of its own pictures end with, such as _ru.
std::wstring LanguageOf(const HelpPage& page) {
    constexpr std::wstring_view kStart = L"help";
    constexpr std::wstring_view kEnd = L".htm";
    CHECK_FOR(page.name.starts_with(kStart) && page.name.ends_with(kEnd), page.name);
    return page.name.substr(kStart.size(), page.name.size() - kStart.size() - kEnd.size());
}

}  // namespace

TEST(HelpContentsLeadToAnchors) {
    const std::vector<HelpPage> pages = HelpPages();
    CHECK(pages.size() >= 2);
    for (const HelpPage& page : pages) {
        CHECK_FOR(page.topics.size() > 10, page.name);
        for (const core::HelpTopic& topic : page.topics) {
            CHECK_FOR(page.anchors.contains(topic.anchor), page.name + L" #" + topic.anchor);
        }
    }
}

TEST(HelpTopicsOpenAtTheirHeadings) {
    // The page leaves some room above the heading that it opens at. An anchor on
    // anything else would not open at all: the program knows the anchors of headings.
    for (const HelpPage& page : HelpPages()) {
        for (const core::HelpTopic& topic : page.topics) {
            const std::wstring anchor = L" id=\"" + topic.anchor + L"\">";
            bool isHeading = false;
            for (const wchar_t* heading : {L"<h1", L"<h2", L"<h3", L"<h4"}) {
                isHeading = isHeading || page.text.find(heading + anchor) != std::wstring::npos;
            }
            CHECK_FOR(isHeading, page.name + L" #" + topic.anchor);
        }
    }
}

TEST(HelpLinksLeadToAnchors) {
    for (const HelpPage& page : HelpPages()) {
        for (const std::wstring& link : Values(page.text, L"href=\"#")) {
            CHECK_FOR(page.anchors.contains(link), page.name + L" #" + link);
        }
    }
}

TEST(HelpLinksToTheWebCanBeOpened) {
    for (const HelpPage& page : HelpPages()) {
        size_t webLinks = 0;
        for (const std::wstring& link : Values(page.text, L"<a href=\"")) {
            if (!link.starts_with(L"#")) {
                CHECK_FOR(core::IsWebLink(link), page.name + L" " + link);
                ++webLinks;
            }
        }
        // The license, the source code and the photo that the credits name.
        CHECK_FOR(webLinks >= 3, page.name);
    }
}

TEST(HelpPagesHaveTheSameTopics) {
    // The address of a topic is the same in every language.
    const std::vector<HelpPage> pages = HelpPages();
    const HelpPage* english = nullptr;
    for (const HelpPage& page : pages) {
        if (page.name == core::kHelpPageName) {
            english = &page;
        }
    }
    CHECK(english != nullptr);
    for (const HelpPage& page : pages) {
        if (!english || &page == english) {
            continue;
        }
        CHECK_FOR(page.topics.size() == english->topics.size(), page.name);
        for (size_t i = 0; i < page.topics.size() && i < english->topics.size(); ++i) {
            CHECK_FOR(page.topics[i].anchor == english->topics[i].anchor &&
                          page.topics[i].parent == english->topics[i].parent,
                      page.name + L" #" + page.topics[i].anchor);
        }
        CHECK_FOR(page.anchors == english->anchors, page.name);
    }
}

TEST(ProgramOpensTopicsThatExist) {
    for (const HelpPage& page : HelpPages()) {
        for (const wchar_t* anchor :
             {core::kHelpHome, core::kHelpAbout, core::kHelpPhotoManager, core::kHelpCropBoard}) {
            bool listed = false;
            for (const core::HelpTopic& topic : page.topics) {
                listed = listed || topic.anchor == anchor;
            }
            CHECK_FOR(listed, page.name + L" #" + anchor);
        }
    }
}

TEST(HelpFilesAreBuiltIn) {
    for (const HelpPage& page : HelpPages()) {
        const std::vector<std::wstring> files = LocalFiles(page);
        CHECK_FOR(files.size() > 5, page.name);
        for (const std::wstring& file : files) {
            // A page has pictures, and no other file of its own: the program would not read it.
            CHECK_FOR(IsPictureName(file), page.name + L" " + file);
            CHECK_FOR(win::FindContent(core::HelpFileName(file)).has_value(),
                      page.name + L" " + file);
        }
    }
}

TEST(GroundOfTheHelpIsBuiltIn) {
    // Without the two pictures the page stands on a plain color, which nobody would report.
    for (const wchar_t* file : {render::kHelpWallpaperFile, render::kHelpLogoFile}) {
        CHECK_FOR(win::FindContent(file).has_value(), file);
    }
}

TEST(EveryBuiltInHelpFileIsUsed) {
    // Each one makes the program larger, so a picture no page shows has no place in it.
    std::set<std::wstring, std::less<>> used = {render::kHelpWallpaperFile, render::kHelpLogoFile};
    for (const HelpPage& page : HelpPages()) {
        for (const std::wstring& file : LocalFiles(page)) {
            used.insert(test::Lowercase(std::wstring(core::HelpFileName(file))));
        }
    }
    for (const std::wstring_view ending : kEndings) {
        for (const std::wstring& name : test::BuiltInNamesEndingWith(ending)) {
            CHECK_FOR(used.contains(name), name);
        }
    }
    // What the help had for its browser. The program reads none of these.
    for (const wchar_t* ending : {L".webp", L".svg", L".css", L".js"}) {
        CHECK_FOR(test::BuiltInNamesEndingWith(ending).empty(), ending);
    }
}

TEST(WindowsReadsEveryPictureOfTheHelp) {
    // With the codecs that every Windows has. The tests run in Windows Sandbox, a Windows
    // without the programs of the Store, which read none of the WebP files that the help had
    // before. Each picture is decoded, so one that is cut short shows here as well.
    render::ImageCodec codec;
    constexpr int kSide = 16;
    size_t pictures = 0;
    for (const std::wstring_view ending : kEndings) {
        for (const std::wstring& name : test::BuiltInNamesEndingWith(ending)) {
            const auto bytes = win::FindContent(name);
            int width = 0;
            int height = 0;
            const bool sized = bytes && codec.SizeOfBytes(*bytes, width, height);
            CHECK_FOR(sized && width > 0 && height > 0, name);
            if (sized) {
                const core::PixelBuffer decoded = codec.DecodeBytes(*bytes, kSide, kSide);
                CHECK_FOR(decoded.width == kSide && decoded.height == kSide, name);
            }
            ++pictures;
        }
    }
    CHECK(pictures > 100);
}

TEST(HelpPicturesOfAPageAreSmall) {
    // Every language brings pictures of its own into the program. As they are
    // made, those of one page take 4 MB. tools/pack_help_pictures.py packs them into
    // about 0.7 MB, and a picture that has not gone through it shows here.
    constexpr size_t kLimit = 1024 * 1024;
    for (const HelpPage& page : HelpPages()) {
        std::set<std::wstring> counted;
        size_t bytes = 0;
        for (const HelpPicture& picture : PicturesOf(page)) {
            const auto file = PictureFile(picture.name);
            if (file && counted.insert(picture.name).second) {
                bytes += file->size();
            }
        }
        CHECK_FOR(bytes > 0 && bytes < kLimit, page.name);
    }
}

TEST(HelpPicturesWereMadeAtTheSameScale) {
    // The script that makes the pictures also sets their widths on the pages.
    // With some of them made at another scale, or only copied, they would not
    // match each other in size.
    int firstPixels = 0;
    int firstShown = 0;
    for (const HelpPage& page : HelpPages()) {
        const std::vector<HelpPicture> pictures = PicturesOf(page);
        CHECK_FOR(pictures.size() >= 12, page.name);
        for (const HelpPicture& picture : pictures) {
            const int pixels = PixelWidthOf(picture.name);
            if (firstPixels == 0) {
                firstPixels = pixels;
                firstShown = picture.shownWidth;
            }
            CHECK_FOR(picture.shownWidth > 0 && pixels >= picture.shownWidth,
                      page.name + L" " + picture.name);
            CHECK_FOR(pixels * firstShown == firstPixels * picture.shownWidth,
                      page.name + L" " + picture.name);
        }
    }
}

TEST(HelpPagesShowPicturesInTheirLanguage) {
    std::vector<std::wstring> english;
    for (const HelpPage& page : HelpPages()) {
        if (page.name == core::kHelpPageName) {
            for (const HelpPicture& picture : PicturesOf(page)) {
                english.push_back(picture.name);
            }
        }
    }
    CHECK(!english.empty());
    for (const HelpPage& page : HelpPages()) {
        const std::wstring language = LanguageOf(page);
        if (language.empty()) {
            continue;
        }
        const std::vector<HelpPicture> pictures = PicturesOf(page);
        CHECK_FOR(pictures.size() == english.size(), page.name);
        size_t translated = 0;
        for (size_t i = 0; i < pictures.size() && i < english.size(); ++i) {
            // The page's own picture if there is one, otherwise the English one.
            const std::wstring own = english[i] + language;
            const bool hasOwn = PictureFile(own).has_value();
            CHECK_FOR(pictures[i].name == (hasOwn ? own : english[i]),
                      page.name + L" " + pictures[i].name);
            translated += hasOwn;
        }
        CHECK_FOR(translated > 0, page.name);
    }
}

TEST(HelpPagesShowTheLicenseOfTheProgram) {
    // These are the Appropriate Legal Notices of the GPL. NOTICE.txt asks those who
    // change the program to keep them, so they have to be here.
    for (const HelpPage& page : HelpPages()) {
        const size_t start = page.text.find(L"<h3 id=\"license\">");
        CHECK_FOR(start != std::wstring::npos, page.name);
        if (start == std::wstring::npos) {
            continue;
        }
        const std::wstring shown =
            page.text.substr(start, page.text.find(L"<h3", start + 1) - start);
        for (const wchar_t* part :
             {L"2026 Vladimir Shylov</p>", L"GNU General Public License",
              L"href=\"https://www.gnu.org/licenses/gpl-3.0.html\"", L"LICENSE.txt", L"NOTICE.txt",
              L"href=\"https://github.com/vshylov/polarpins\""}) {
            CHECK_FOR(shown.find(part) != std::wstring::npos, page.name + L" " + part);
        }
    }
}

TEST(HelpPagesBeginWithTheMarkOfTheirEncoding) {
    // Without the mark of UTF-8 the program takes a page for one in the code page of
    // Windows: a translated page would have other letters, in its contents and in its text.
    const std::vector<std::wstring> pages = test::BuiltInNamesEndingWith(L".htm");
    CHECK(!pages.empty());
    for (const std::wstring& name : pages) {
        const auto bytes = win::FindContent(name);
        CHECK_FOR(bytes && bytes->starts_with("\xEF\xBB\xBF"), name);
    }
}

TEST(HelpPagesNameTheProgram) {
    // The help window puts the program's name in place of the mark.
    for (const HelpPage& page : HelpPages()) {
        CHECK_FOR(page.text.find(L"<title>%APPNAME%</title>") != std::wstring::npos, page.name);
        CHECK_FOR(!page.topics.empty() && page.topics[0].title == L"%APPNAME%", page.name);
    }
}

TEST(HelpPagesAreReadByTheProgramWithoutAProblem) {
    // A page may have only what core::ReadHelpPage knows. A help that draws its pages itself
    // would show a page without anything else, and the page would still look plausible.
    for (const HelpPage& page : HelpPages()) {
        const core::HelpPage read = core::ReadHelpPage(page.text);
        for (const std::wstring& problem : read.problems) {
            CHECK_FOR(false, page.name + L", " + problem);
        }
        CHECK_FOR(read.blocks.size() > 100, page.name);
        CHECK_FOR(!read.language.empty(), page.name);
    }
}

TEST(HelpTopicsAreTheHeadingsThatTheProgramReads) {
    // The contents and the reader of the page have to agree on where every topic is: the
    // headings of the page are the topics, in the order of the contents.
    for (const HelpPage& page : HelpPages()) {
        std::vector<std::wstring> headings;
        for (const core::HelpBlock& block : core::ReadHelpPage(page.text).blocks) {
            const bool isHeading = block.kind == core::HelpBlockKind::Title ||
                                   block.kind == core::HelpBlockKind::Heading ||
                                   block.kind == core::HelpBlockKind::Subheading;
            CHECK_FOR(isHeading == !block.anchor.empty(), page.name + L" " + block.text);
            if (isHeading) {
                headings.push_back(block.anchor);
            }
        }
        std::vector<std::wstring> topics;
        for (const core::HelpTopic& topic : page.topics) {
            topics.push_back(topic.anchor);
        }
        CHECK_FOR(headings == topics, page.name);
    }
}

TEST(HelpPagesHaveTheSameBlocksInEveryLanguage) {
    // A translated page differs from the English one in its words and its pictures, and in
    // nothing that the reader of the page makes of it: the same blocks in the same order, with
    // as many keys, bold words and links, which lead to the same topics and the same sites.
    const auto targetsOf = [](const core::HelpBlock& block) {
        constexpr std::wstring_view kWeb = L"https://";
        std::vector<std::wstring> targets;
        for (const core::HelpLink& link : block.links) {
            // A site may have the page in the language of the reader, as the one of the
            // license of the icons has: only the site has to be the same.
            const bool isWeb = link.target.starts_with(kWeb);
            targets.push_back(isWeb ? link.target.substr(0, link.target.find(L'/', kWeb.size()))
                                    : link.target);
        }
        // A sentence in another language may name them in another order.
        std::ranges::sort(targets);
        return targets;
    };
    const std::vector<HelpPage> pages = HelpPages();
    core::HelpPage english;
    for (const HelpPage& page : pages) {
        if (page.name == core::kHelpPageName) {
            english = core::ReadHelpPage(page.text);
        }
    }
    CHECK(!english.blocks.empty());
    for (const HelpPage& page : pages) {
        const core::HelpPage read = core::ReadHelpPage(page.text);
        CHECK_FOR(read.blocks.size() == english.blocks.size(), page.name);
        for (size_t i = 0; i < read.blocks.size() && i < english.blocks.size(); ++i) {
            const core::HelpBlock& block = read.blocks[i];
            const core::HelpBlock& same = english.blocks[i];
            const std::wstring where =
                page.name + L", block " + std::to_wstring(i) + L": " + same.text.substr(0, 40);
            CHECK_FOR(block.kind == same.kind && block.anchor == same.anchor, where);
            CHECK_FOR(block.number == same.number && block.lastOfList == same.lastOfList, where);
            CHECK_FOR(block.ground == same.ground, where);
            CHECK_FOR(block.keys.size() == same.keys.size(), where);
            CHECK_FOR(block.strong.size() == same.strong.size(), where);
            CHECK_FOR(targetsOf(block) == targetsOf(same), where);
        }
    }
}
