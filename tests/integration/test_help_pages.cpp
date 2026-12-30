// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cwchar>
#include <cwctype>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "built_in_files.hpp"
#include "core/help_contents.hpp"
#include "core/help_page.hpp"
#include "render/help_page_view.hpp"
#include "render/image_codec.hpp"
#include "test_framework.hpp"
#include "ui/help_scenes.hpp"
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

// A picture of a page: what the page names it by, the picture of the program that this is, and
// how large the page says it is, in logical pixels.
struct HelpPicture {
    std::wstring source;
    std::wstring scene;
    int width = 0;
    int height = 0;
};

std::vector<HelpPicture> PicturesOf(const HelpPage& page) {
    std::vector<HelpPicture> pictures;
    for (size_t at = page.text.find(L"<img "); at != std::wstring::npos;
         at = page.text.find(L"<img ", at + 1)) {
        const std::wstring_view tag =
            std::wstring_view(page.text).substr(at, page.text.find(L'>', at) - at);
        const std::vector<std::wstring> sources = Values(tag, L" src=\"");
        const std::vector<std::wstring> widths = Values(tag, L" width=\"");
        const std::vector<std::wstring> heights = Values(tag, L" height=\"");
        const bool whole = sources.size() == 1 && widths.size() == 1 && heights.size() == 1;
        CHECK_FOR(whole, page.name);
        if (!whole) {
            continue;
        }
        HelpPicture picture;
        picture.source = sources[0];
        picture.scene = core::HelpSceneOf(picture.source);
        picture.width = static_cast<int>(std::wcstol(widths[0].c_str(), nullptr, 10));
        picture.height = static_cast<int>(std::wcstol(heights[0].c_str(), nullptr, 10));
        pictures.push_back(std::move(picture));
    }
    return pictures;
}

// The pictures that the program has built in: the two that a page stands on, and the photos
// that it shows in the pictures of its windows. tools/make_help_ground.py makes the first,
// and tools/make_help_photos.py the others. Every Windows reads all three kinds.
constexpr std::wstring_view kEndings[] = {L".png", L".jxr", L".jpg"};
constexpr std::wstring_view kPhotos[] = {L"antelope.jpg", L"dog.jpg",       L"gourds.jpg",
                                         L"houses.jpg",   L"mona_lisa.jpg", L"road.jpg",
                                         L"sloth.jpg",    L"stairs.jpg"};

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

TEST(HelpPagesNameNoFileOfTheirOwn) {
    // A page has pictures, which the program draws when the page shows them, and no file of
    // its own: the program would not read it.
    for (const HelpPage& page : HelpPages()) {
        const std::vector<std::wstring> files = LocalFiles(page);
        CHECK_FOR(files.size() > 5, page.name);
        for (const std::wstring& file : files) {
            const std::wstring_view scene = core::HelpSceneOf(file);
            const bool drawn = std::ranges::any_of(
                ui::HelpScenes(), [scene](const ui::HelpScene& one) { return one.name == scene; });
            CHECK_FOR(drawn, page.name + L" " + file);
        }
    }
}

TEST(GroundOfTheHelpIsBuiltIn) {
    // Without the two pictures the page stands on a plain color, which nobody would report.
    for (const wchar_t* file : {render::kHelpWallpaperFile, render::kHelpLogoFile}) {
        CHECK_FOR(win::FindContent(file).has_value(), file);
    }
}

TEST(EveryBuiltInPictureOfTheHelpIsUsed) {
    // Each one makes the program larger, so a picture that it shows nowhere has no place in
    // it. The pictures of its windows are not among them: the program draws those.
    std::set<std::wstring, std::less<>> used = {render::kHelpWallpaperFile, render::kHelpLogoFile};
    for (const std::wstring_view photo : kPhotos) {
        CHECK_FOR(win::FindContent(photo).has_value(), photo);
        used.emplace(photo);
    }
    for (const std::wstring_view ending : kEndings) {
        for (const std::wstring& name : test::BuiltInNamesEndingWith(ending)) {
            CHECK_FOR(used.contains(name), name);
        }
    }
    // What the help had for its browser, and what it had before Windows read every picture.
    for (const wchar_t* ending : {L".webp", L".svg", L".css", L".js", L".jpeg", L".gif"}) {
        CHECK_FOR(test::BuiltInNamesEndingWith(ending).empty(), ending);
    }
}

TEST(WindowsReadsEveryPictureOfTheHelp) {
    // With the codecs that every Windows has. The tests run in Windows Sandbox, a Windows
    // without the programs of the Store, which read none of the WebP files that the help had
    // once. Each picture is decoded, so one that is cut short shows here as well.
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
    CHECK(pictures == std::size(kPhotos) + 2);
}

TEST(PhotosOfTheHelpAreSmall) {
    // tools/make_help_photos.py makes them from the photos as they came, which have 12 MB,
    // and a photo that has not gone through it shows here. A photo is as large as the program
    // shows it at the largest scale, and no larger.
    constexpr size_t kLimit = 1536 * 1024;
    constexpr int kLongestSide = 1500;
    render::ImageCodec codec;
    size_t bytes = 0;
    for (const std::wstring_view photo : kPhotos) {
        const auto file = win::FindContent(photo);
        int width = 0;
        int height = 0;
        if (file && codec.SizeOfBytes(*file, width, height)) {
            bytes += file->size();
            CHECK_FOR(std::max(width, height) <= kLongestSide, photo);
        }
    }
    CHECK(bytes > 0 && bytes < kLimit);
}

TEST(HelpPagesShowEveryPictureOfTheProgramInItsOrder) {
    // A page of another language shows the same pictures: the program draws them in the
    // language that it has, so none of them belongs to a page.
    const std::span<const ui::HelpScene> scenes = ui::HelpScenes();
    for (const HelpPage& page : HelpPages()) {
        const std::vector<HelpPicture> pictures = PicturesOf(page);
        CHECK_FOR(pictures.size() == scenes.size(), page.name);
        for (size_t i = 0; i < pictures.size() && i < scenes.size(); ++i) {
            CHECK_FOR(pictures[i].scene == scenes[i].name, page.name + L" " + pictures[i].source);
        }
    }
}

TEST(HelpPagesSayHowLargeTheirPicturesAre) {
    // A picture has its place on the page before it is drawn, by what the page says of its
    // size. tools/make_screenshots.ps1 writes the sizes into the pages. A picture without
    // texts is the same in every language, and so is its size.
    std::vector<HelpPicture> english;
    for (const HelpPage& page : HelpPages()) {
        if (page.name == core::kHelpPageName) {
            english = PicturesOf(page);
        }
    }
    REQUIRE(!english.empty());
    const std::span<const ui::HelpScene> scenes = ui::HelpScenes();
    for (const HelpPage& page : HelpPages()) {
        const std::vector<HelpPicture> pictures = PicturesOf(page);
        for (size_t i = 0; i < pictures.size() && i < english.size() && i < scenes.size(); ++i) {
            const HelpPicture& picture = pictures[i];
            const std::wstring what = page.name + L" " + picture.source;
            CHECK_FOR(picture.width >= 100 && picture.width <= 800, what);
            CHECK_FOR(picture.height >= 100 && picture.height <= 900, what);
            if (!scenes[i].hasText) {
                CHECK_FOR(picture.width == english[i].width && picture.height == english[i].height,
                          what);
            }
        }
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

TEST(HelpPagesSayWhereToWriteToTheAuthor) {
    // A translation that lost the address would still have the blocks of the English page, and
    // its link would still lead to the same site.
    for (const HelpPage& page : HelpPages()) {
        const size_t start = page.text.find(L"<h3 id=\"feedback\">");
        CHECK_FOR(start != std::wstring::npos, page.name);
        if (start == std::wstring::npos) {
            continue;
        }
        const std::wstring shown =
            page.text.substr(start, page.text.find(L"<h3", start + 1) - start);
        for (const wchar_t* part :
             {L"support@polarpins.com",
              L"href=\"https://github.com/vshylov/polarpins/issues/new/choose\""}) {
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

// The help window puts the version of the program where a page has the mark for it: beside the
// name at its top, in the small letters for it. The contents have the name alone.
TEST(HelpPagesHaveTheVersionBesideTheNameOfTheProgram) {
    constexpr std::wstring_view kName = L"%APPNAME% ";
    constexpr std::wstring_view kVersion = L"v %VERSION%";
    for (const HelpPage& page : HelpPages()) {
        const core::HelpPage read = core::ReadHelpPage(page.text);
        const auto title =
            std::ranges::find(read.blocks, core::HelpBlockKind::Title, &core::HelpBlock::kind);
        const bool found = title != read.blocks.end();
        CHECK_FOR(found, page.name);
        if (found) {
            CHECK_FOR(title->text == std::wstring(kName) + std::wstring(kVersion), page.name);
            CHECK_FOR(
                (title->quiet == std::vector<core::HelpRange>{{kName.size(), kVersion.size()}}),
                page.name);
        }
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
