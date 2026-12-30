// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "built_in_files.hpp"
#include "core/help_contents.hpp"
#include "core/help_look.hpp"
#include "core/help_page.hpp"
#include "render/help_page_view.hpp"
#include "render/image_codec.hpp"
#include "scratch_folder.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"

using namespace polarpins;

// The fonts of the page differ between the computers that run these tests, so none of them
// asks where a line breaks or how high a text is. What a page looks like beside the browser
// that it was written for is compared outside the tests.

namespace {

constexpr float kBar = 17;  // the scroll bar of a pane, which takes room from the page

// What the tests give the view to draw: colors that the page itself has nowhere.
constexpr COLORREF kWallpaper = RGB(20, 120, 60);
constexpr COLORREF kLogo = RGB(200, 40, 160);
constexpr COLORREF kPicture = RGB(240, 200, 20);
constexpr COLORREF kWhite = RGB(255, 255, 255);

// A color as the pixels of a picture have it.
std::uint32_t Pixel(COLORREF color) {
    return 0xFF000000 | (static_cast<std::uint32_t>(GetRValue(color)) << 16) |
           (static_cast<std::uint32_t>(GetGValue(color)) << 8) | GetBValue(color);
}

core::HelpPage PageOf(const std::wstring& name) {
    core::HelpPage page = core::ReadHelpPage(test::HelpPageText(name));
    // A picture that the program draws is whole logical pixels large at every scale of a
    // screen. The pictures of the tests are as large as the page says, so the page says sizes
    // that every scale from 125% on has whole pixels for.
    for (core::HelpBlock& block : page.blocks) {
        block.pictureWidth -= block.pictureWidth % 4;
        block.pictureHeight -= block.pictureHeight % 4;
    }
    return page;
}

std::vector<std::wstring> PageNames() {
    return test::BuiltInNamesEndingWith(L".htm");
}

// What a view is given to draw a page with: the wallpaper and the logo as files, and the
// pictures that the program draws for the page, every one in one color and as large as the
// page says. The pictures of the program have every color, and so say nothing of what the view
// drew.
class Pictures {
public:
    // The wallpaper is small unless a test asks for one that is decoded at several sizes, as
    // that of the program is.
    explicit Pictures(const core::HelpPage& page, SIZE wallpaper = {160, 100}) {
        render::ImageCodec codec;
        files_.emplace(
            render::kHelpWallpaperFile,
            Packed(codec, test::SolidPicture(wallpaper.cx, wallpaper.cy, Pixel(kWallpaper))));
        files_.emplace(render::kHelpLogoFile,
                       Packed(codec, test::SolidPicture(88, 88, Pixel(kLogo))));
        for (const core::HelpBlock& block : page.blocks) {
            if (block.kind == core::HelpBlockKind::Picture) {
                sizes_.insert_or_assign(std::wstring(core::HelpSceneOf(block.picture)),
                                        SIZE{block.pictureWidth, block.pictureHeight});
            }
        }
    }

    render::HelpFiles files() {
        return [this](std::wstring_view name) -> std::string_view {
            const auto found = files_.find(name);
            return found == files_.end() ? std::string_view{} : std::string_view(found->second);
        };
    }

    // A page may also show a picture that is a file.
    void AddFile(const std::wstring& name, const core::PixelBuffer& image) {
        render::ImageCodec codec;
        files_.insert_or_assign(name, Packed(codec, image));
    }

    // The pictures in the pixels of a screen at the scale that was last set.
    render::HelpScenePictures scenes() {
        return [this](std::wstring_view name) -> core::PixelBuffer {
            const auto found = sizes_.find(name);
            if (found == sizes_.end()) {
                return {};
            }
            ++drawn_;
            return test::SolidPicture(
                static_cast<int>(std::lround(static_cast<float>(found->second.cx) * scale_)),
                static_cast<int>(std::lround(static_cast<float>(found->second.cy) * scale_)),
                Pixel(kPicture));
        };
    }

    void SetScale(float scale) { scale_ = scale; }
    // A picture comes out in this size from now on, in logical pixels, whatever the page says.
    void Resize(std::wstring_view picture, SIZE size) {
        sizes_.insert_or_assign(std::wstring(core::HelpSceneOf(picture)), size);
    }
    // How many pictures the view has had drawn.
    int drawn() const { return drawn_; }

    void Lose(std::wstring_view picture) { sizes_.erase(std::wstring(core::HelpSceneOf(picture))); }

private:
    std::string Packed(render::ImageCodec& codec, const core::PixelBuffer& image) {
        const std::filesystem::path path = folder_ / L"picture.png";
        CHECK(codec.SavePng(path, image, render::WaitForDisk::No));
        return test::ReadBytes(path);
    }

    test::ScratchFolder folder_;
    std::map<std::wstring, std::string, std::less<>> files_;
    std::map<std::wstring, SIZE, std::less<>> sizes_;
    float scale_ = 1;
    int drawn_ = 0;
};

// What a view drew into a pane: `top` is where the pane begins on the page, and everything is
// asked in the logical pixels of the page.
class Pane {
public:
    Pane(render::HelpPageView& view, float width, float height, float top, float scale = 1,
         bool onTheWay = false)
        : canvas_(static_cast<int>(std::lround(width * scale)),
                  static_cast<int>(std::lround(height * scale))),
          top_(top),
          scale_(scale) {
        const RECT rect = canvas_.rect();
        view.Paint(canvas_.dc(), rect.right, rect.bottom, top, onTheWay);
        pixels_ = canvas_.Pixels();
    }

    // The color at a place of the page.
    COLORREF At(float x, float y) const {
        return ColorOf(static_cast<int>(x * scale_), static_cast<int>((y - top_) * scale_));
    }

    // The color of a pixel of the screen, in a column of the page and one of the rows of the
    // pane.
    COLORREF InRow(float x, int row) const { return ColorOf(static_cast<int>(x * scale_), row); }
    int rows() const { return canvas_.rect().bottom; }

    // Whether a box of the page, made larger by `around`, has a pixel of about this color.
    bool Has(const core::RectF& box, COLORREF color, int tolerance, float around = 0) const {
        const core::RectF all = core::Inflated(box, around);
        const int left = std::max(static_cast<int>(all.x * scale_), 0);
        const int top = std::max(static_cast<int>((all.y - top_) * scale_), 0);
        const int right =
            std::min(static_cast<int>(std::ceil(all.right() * scale_)), canvas_.width());
        const int bottom = std::min(static_cast<int>(std::ceil((all.bottom() - top_) * scale_)),
                                    static_cast<int>(canvas_.rect().bottom));
        for (int y = top; y < bottom; ++y) {
            for (int x = left; x < right; ++x) {
                if (test::Apart(ColorOf(x, y), color) <= tolerance) {
                    return true;
                }
            }
        }
        return false;
    }

    // What the pixels of a box of the page are like, a text on its paper: how many shades they
    // have, and how far the color of any of them is from the shades between the paper, the
    // lightest of them, and the ink, the darkest. Each part of a color counts for itself.
    struct Shades {
        int count = 0;
        int offTheirLine = 0;
    };

    Shades ShadesIn(const core::RectF& box) const {
        const int left = std::max(static_cast<int>(box.x * scale_), 0);
        const int top = std::max(static_cast<int>((box.y - top_) * scale_), 0);
        const int right =
            std::min(static_cast<int>(std::ceil(box.right() * scale_)), canvas_.width());
        const int bottom = std::min(static_cast<int>(std::ceil((box.bottom() - top_) * scale_)),
                                    static_cast<int>(canvas_.rect().bottom));
        const auto light = [](COLORREF color) {
            return GetRValue(color) + GetGValue(color) + GetBValue(color);
        };
        COLORREF paper = RGB(0, 0, 0);
        COLORREF ink = RGB(255, 255, 255);
        std::set<COLORREF> colors;
        for (int y = top; y < bottom; ++y) {
            for (int x = left; x < right; ++x) {
                const COLORREF color = ColorOf(x, y);
                colors.insert(color);
                paper = light(color) > light(paper) ? color : paper;
                ink = light(color) < light(ink) ? color : ink;
            }
        }
        Shades shades{static_cast<int>(colors.size()), 0};
        const double whole = light(paper) - light(ink);
        for (const COLORREF color : colors) {
            // As much of the ink as the pixel has, by its lightness.
            const double part = whole > 0 ? (light(paper) - light(color)) / whole : 0;
            const auto off = [part](int ofPaper, int ofInk, int here) {
                return static_cast<int>(
                    std::lround(std::abs(ofPaper + (ofInk - ofPaper) * part - here)));
            };
            shades.offTheirLine = std::max(
                {shades.offTheirLine, off(GetRValue(paper), GetRValue(ink), GetRValue(color)),
                 off(GetGValue(paper), GetGValue(ink), GetGValue(color)),
                 off(GetBValue(paper), GetBValue(ink), GetBValue(color))});
        }
        return shades;
    }

private:
    COLORREF ColorOf(int x, int y) const {
        if (x < 0 || y < 0 || x >= canvas_.width() || y >= canvas_.rect().bottom) {
            return CLR_INVALID;
        }
        // Blue is the lowest byte of a pixel, and red the lowest of a color.
        const DWORD pixel = pixels_[static_cast<size_t>(y) * canvas_.width() + x];
        return RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF);
    }

    test::Canvas canvas_;
    std::vector<DWORD> pixels_;
    float top_;
    float scale_;
};

bool IsOnCover(const core::HelpBlock& block) {
    return block.kind == core::HelpBlockKind::Eyebrow || block.kind == core::HelpBlockKind::Title;
}

// The first block of the page that is of a kind, or that has a link.
size_t FirstOf(const core::HelpPage& page, core::HelpBlockKind kind) {
    const auto found = std::ranges::find(page.blocks, kind, &core::HelpBlock::kind);
    REQUIRE(found != page.blocks.end());
    return static_cast<size_t>(found - page.blocks.begin());
}

size_t FirstWithLink(const core::HelpPage& page) {
    const auto found = std::ranges::find_if(
        page.blocks, [](const core::HelpBlock& block) { return !block.links.empty(); });
    REQUIRE(found != page.blocks.end());
    return static_cast<size_t>(found - page.blocks.begin());
}

std::wstring Where(const std::wstring& page, float pane, size_t block) {
    return page + L" in a pane of " + std::to_wstring(static_cast<int>(pane)) + L" px, block " +
           std::to_wstring(block);
}

}  // namespace

TEST(HelpPageViewPutsTheBlocksOfEveryPageOneUnderTheOther) {
    constexpr float kClose = 0.01f;
    for (const std::wstring& name : PageNames()) {
        const core::HelpPage page = PageOf(name);
        Pictures pictures(page);
        render::HelpPageView view(page, pictures.files(), pictures.scenes());
        REQUIRE(view.ok());
        // From the narrowest pane that the help window has to a wide screen, and at the widths
        // where the page changes.
        for (const float pane : {200.0f, 300.0f, 440.0f, 700.0f, 760.0f, 1000.0f, 1600.0f}) {
            view.Layout(pane, kBar);
            const core::HelpLook look = core::HelpLookFor(pane, kBar);
            float cover = 0;   // where the cover ends
            float bottom = 0;  // of the block before, on the sheet
            for (size_t i = 0; i < page.blocks.size(); ++i) {
                const core::HelpBlock& block = page.blocks[i];
                const core::RectF box = view.BoxOf(i);
                const std::wstring where = Where(name, pane, i);
                CHECK_FOR(box.width > 0 && box.height > 0, where);
                CHECK_FOR(box.x >= look.column - kClose &&
                              box.right() <= look.column + look.columnWidth + kClose,
                          where);
                if (IsOnCover(block)) {
                    cover = std::max(cover, box.bottom());
                } else {
                    CHECK_FOR(box.y >= cover - kClose && box.y >= bottom - kClose, where);
                    bottom = box.bottom();
                }
                if (block.kind == core::HelpBlockKind::Picture) {
                    const core::RectF picture = view.PictureBoxOf(i);
                    CHECK_FOR(picture.width > 0 && picture.width <= block.pictureWidth + kClose,
                              where);
                    CHECK_FOR(picture.x >= box.x && picture.right() <= box.right() + kClose &&
                                  picture.y >= box.y && picture.bottom() <= box.bottom() + kClose,
                              where);
                    // In the shape that the page says, also where it is made smaller.
                    CHECK_FOR(std::abs(picture.height -
                                       picture.width * static_cast<float>(block.pictureHeight) /
                                           static_cast<float>(block.pictureWidth)) < 0.01f,
                              where);
                } else {
                    CHECK_FOR(view.LinesOf(i) >= 1, where);
                }
            }
            CHECK_FOR(view.height() >= bottom + 56 - kClose, Where(name, pane, 0));
        }
    }
}

TEST(HelpPageViewKeepsTheKeysOfOnePressOnOneLine) {
    // In every language, also where a line could break between any two letters of a key.
    for (const std::wstring& name : PageNames()) {
        const core::HelpPage page = PageOf(name);
        render::HelpPageView view(page, render::HelpFiles{});
        REQUIRE(view.ok());
        size_t keys = 0;
        for (const float pane : {300.0f, 440.0f, 700.0f, 1000.0f}) {
            view.Layout(pane, kBar);
            for (size_t i = 0; i < page.blocks.size(); ++i) {
                for (const core::HelpRange& key : page.blocks[i].keys) {
                    CHECK_FOR(view.BoxesOf(i, key).size() == 1, Where(name, pane, i));
                    ++keys;
                }
            }
        }
        CHECK_FOR(keys >= 4 * 20, name);
    }
}

TEST(HelpPageViewOpensEveryTopicBelowTheOneBefore) {
    for (const std::wstring& name : PageNames()) {
        const core::HelpPage page = PageOf(name);
        const std::vector<core::HelpTopic> topics =
            core::ParseHelpContents(test::BuiltInText(name));
        render::HelpPageView view(page, render::HelpFiles{});
        REQUIRE(view.ok());
        for (const float pane : {440.0f, 1000.0f}) {
            view.Layout(pane, kBar);
            float before = -1;
            for (const core::HelpTopic& topic : topics) {
                const std::optional<float> top = view.TopOf(topic.anchor);
                const std::wstring where = name + L" #" + topic.anchor;
                CHECK_FOR(top.has_value(), where);
                if (!top) {
                    continue;
                }
                // The first topic opens with the whole cover, and each of the others lower.
                CHECK_FOR(before < 0 ? *top == 0 : *top > before, where);
                CHECK_FOR(*top < view.height(), where);
                // A pane that has opened a topic shows that one, and a little above it still
                // the one before.
                CHECK_FOR(view.TopicAt(*top) == topic.anchor, where);
                CHECK_FOR(before < 0 || view.TopicAt(*top - 2) != topic.anchor, where);
                before = *top;
            }
            CHECK_FOR(!topics.empty() && view.TopicAt(view.height()) == topics.back().anchor, name);
            CHECK_FOR(!view.TopOf(L"nowhere").has_value(), name);

            // A topic of the sheet opens with the text of its heading 20 px below the top of
            // the pane: not with the line above the heading, nor with the room above that.
            const core::HelpLook look = core::HelpLookFor(pane, kBar);
            bool first = true;  // of the sheet
            for (size_t i = 0; i < page.blocks.size(); ++i) {
                const core::HelpBlock& block = page.blocks[i];
                if (IsOnCover(block)) {
                    continue;
                }
                const std::optional<float> top = view.TopOf(block.anchor);
                if (!block.anchor.empty() && top) {
                    const float text =
                        view.BoxOf(i).y + core::HelpFrameOf(block, look, first).textTop;
                    CHECK_FOR(std::abs(*top - (text - 20)) < 0.01f, name + L" #" + block.anchor);
                }
                first = false;
            }
        }
    }
}

TEST(HelpPageViewFindsEveryLinkWhereItStands) {
    for (const std::wstring& name : PageNames()) {
        const core::HelpPage page = PageOf(name);
        render::HelpPageView view(page, render::HelpFiles{});
        REQUIRE(view.ok());
        size_t links = 0;
        for (const float pane : {440.0f, 1000.0f}) {
            view.Layout(pane, kBar);
            for (size_t i = 0; i < page.blocks.size(); ++i) {
                for (size_t link = 0; link < page.blocks[i].links.size(); ++link) {
                    const render::HelpLinkPlace place{i, link};
                    const std::vector<core::RectF> boxes =
                        view.BoxesOf(i, page.blocks[i].links[link].range);
                    const std::wstring where = Where(name, pane, i);
                    CHECK_FOR(!boxes.empty(), where);
                    // On every line that the link is on.
                    for (const core::RectF& box : boxes) {
                        const std::optional<render::HelpLinkPlace> found =
                            view.LinkAt(box.x + box.width / 2, box.y + box.height / 2);
                        CHECK_FOR(found == place, where);
                    }
                    CHECK_FOR(view.Link(place) == &view.page().blocks[i].links[link], where);
                    ++links;
                }
            }
        }
        CHECK_FOR(links == 2 * 48, name);
        // Not in the margin of the page, not below it, and not for a place that it has not.
        const core::RectF first = view.BoxOf(FirstWithLink(page));
        CHECK_FOR(!view.LinkAt(first.x - 5, first.y + 5).has_value(), name);
        CHECK_FOR(!view.LinkAt(first.x + 5, view.height() + 100).has_value(), name);
        CHECK_FOR(view.Link({page.blocks.size(), 0}) == nullptr, name);
        CHECK_FOR(view.Link({FirstWithLink(page), 99}) == nullptr, name);
    }
}

// A line that breaks at a space keeps the space at its end. A link that went on in the next
// line was underlined under that space too, beyond its last word.
TEST(HelpPageViewEndsALinkOnALineWithItsLastWord) {
    constexpr size_t kWords = 40;
    constexpr size_t kLetters = 4;
    std::wstring words;
    for (size_t i = 0; i < kWords; ++i) {
        words += L"word ";
    }
    words.pop_back();
    const core::HelpPage page = core::ReadHelpPage(
        L"<html lang=\"en\">\n<body>\n<header class=\"cover\">\n<p class=\"eyebrow\">Help</p>"
        L"<h1 id=\"home\">Name</h1>\n</header>\n<main class=\"sheet\">\n<p><a href=\"#home\">" +
        words + L"</a></p>\n</main>\n</body>\n</html>\n");
    REQUIRE(page.problems.empty() && page.blocks.size() == 3);
    const size_t block = 2;
    REQUIRE(page.blocks[block].links.size() == 1);
    render::HelpPageView view(page, render::HelpFiles{});
    REQUIRE(view.ok());
    view.Layout(300, kBar);  // too narrow for forty words in a line
    const std::vector<core::RectF> lines = view.BoxesOf(block, page.blocks[block].links[0].range);
    REQUIRE(lines.size() >= 3);
    size_t word = 0;
    for (size_t line = 0; line + 1 < lines.size(); ++line) {
        // The last word of this line is the one before the first word that stands lower.
        core::RectF last;
        for (; word < kWords; ++word) {
            const std::vector<core::RectF> box =
                view.BoxesOf(block, {word * (kLetters + 1), kLetters});
            REQUIRE(box.size() == 1);
            if (box[0].y > lines[line].y + 1) {
                break;
            }
            last = box[0];
        }
        CHECK(last.width > 0);
        CHECK_NEAR(lines[line].right(), last.right(), 0.5f);
    }
}

TEST(HelpPageViewDrawsTheSheetOnTheDesktopOfAWidePane) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const core::HelpLook look = core::HelpLookFor(pane, kBar);
    const Pane top(view, pane - kBar, 600, 0);

    // The desktop at both sides of the sheet and behind the cover, which has no ground of its
    // own here.
    const float sheetEnd = look.column + look.columnWidth;
    CHECK(test::Apart(top.At(5, 300), kWallpaper) <= 2);
    CHECK(test::Apart(top.At(sheetEnd + 60, 300), kWallpaper) <= 2);
    CHECK(test::Apart(top.At(sheetEnd - 10, 8), kWallpaper) <= 2);
    // The sheet is white, from the end of the cover on.
    const size_t heading = FirstOf(page, core::HelpBlockKind::Heading);
    const core::RectF first = view.BoxOf(heading);
    CHECK(top.At(look.column + 10, first.y + 30) == kWhite);
    CHECK(top.At(sheetEnd - 10, first.y + 30) == kWhite);
    // The logo, and beside it the name of the program in white letters.
    const core::RectF title = view.BoxOf(FirstOf(page, core::HelpBlockKind::Title));
    CHECK(test::Apart(top.At(look.column + look.side + 22, title.y + 10), kLogo) <= 2);
    CHECK(top.Has(title, kWhite, 10));
    CHECK(!top.Has(title, RGB(30, 36, 64), 40));
    // The text of the sheet is dark, and that of a heading as well.
    CHECK(top.Has(first, RGB(19, 25, 54), 30));
    CHECK(top.Has(view.BoxOf(FirstOf(page, core::HelpBlockKind::Paragraph)), RGB(30, 36, 64), 30));
}

// The version is read together with the name of the program, and does not compete with it: it
// follows on the same line, in smaller letters of the color that the line above the name has.
TEST(HelpPageViewDrawsTheVersionBesideTheNameInQuietLetters) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const size_t title = FirstOf(page, core::HelpBlockKind::Title);
    REQUIRE(page.blocks[title].quiet.size() == 1);
    const core::HelpRange version = page.blocks[title].quiet[0];
    const std::vector<core::RectF> names = view.BoxesOf(title, {0, version.start - 1});
    const std::vector<core::RectF> versions = view.BoxesOf(title, version);
    REQUIRE(names.size() == 1 && versions.size() == 1);
    CHECK(versions[0].x > names[0].right());
    // In letters as large as those of the name it would be more than half as wide as it.
    CHECK(versions[0].width > 0 && versions[0].width < names[0].width * 0.4f);
    // One line, as high as it was without the version.
    CHECK_NEAR(view.BoxOf(title).height, core::HelpLookFor(pane, kBar).titleLine, 0.01f);

    // White of 78% on the wallpaper, and none of the white of the name. Twice as large, so
    // that the thin letters have pixels of their full color.
    pictures.SetScale(2);
    view.SetScale(2);
    view.Layout(pane, kBar);
    const Pane drawn(view, pane - kBar, 200, 0, 2);
    CHECK(drawn.Has(versions[0], RGB(203, 225, 212), 12));
    CHECK(!drawn.Has(versions[0], kWhite, 10));
    CHECK(drawn.Has(names[0], kWhite, 2));

    // A contrast theme has one color for texts.
    view.SetContrast(true);
    CHECK(Pane(view, pane - kBar, 200, 0, 2).Has(versions[0], GetSysColor(COLOR_WINDOWTEXT), 12));
}

TEST(HelpPageViewDrawsEveryPictureOnItsGround) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    int grounds[4] = {};
    for (size_t i = 0; i < page.blocks.size(); ++i) {
        const core::HelpBlock& block = page.blocks[i];
        if (block.kind != core::HelpBlockKind::Picture) {
            continue;
        }
        const core::RectF box = view.BoxOf(i);
        const core::RectF picture = view.PictureBoxOf(i);
        const Pane drawn(view, pane - kBar, box.height + 60, box.y - 30);
        const std::wstring where = Where(core::kHelpPageName, pane, i);
        // The picture itself, in its middle and near its corners.
        CHECK_FOR(
            test::Apart(drawn.At(picture.x + picture.width / 2, picture.y + picture.height / 2),
                        kPicture) <= 2,
            where);
        CHECK_FOR(test::Apart(drawn.At(picture.x + 6, picture.y + 6), kPicture) <= 2, where);
        CHECK_FOR(test::Apart(drawn.At(picture.right() - 6, picture.bottom() - 6), kPicture) <= 2,
                  where);
        // What it stands on: the wallpaper, or the color of the taskbar for a piece of a window.
        const COLORREF taskbar = RGB(238, 243, 250);
        const COLORREF ground = drawn.At(box.x + 8, box.y + 12);
        CHECK_FOR(test::Apart(ground,
                              block.ground == core::HelpGround::Plain ? taskbar : kWallpaper) <= 2,
                  where);
        if (block.ground == core::HelpGround::Taskbar) {
            // The taskbar of the picture goes on to both sides of it.
            CHECK_FOR(test::Apart(drawn.At(box.x + 8, box.bottom() - 6), taskbar) <= 2, where);
            CHECK_FOR(test::Apart(drawn.At(box.right() - 8, box.bottom() - 6), taskbar) <= 2,
                      where);
        }
        // Outside the box the sheet is white.
        CHECK_FOR(drawn.At(box.x + 8, box.y - 10) == kWhite, where);
        ++grounds[static_cast<int>(block.ground)];
    }
    // The page has pictures on each of the four.
    for (const int count : grounds) {
        CHECK(count > 0);
    }
}

TEST(HelpPageViewDrawsLinksAsThePointerAndTheKeyboardFindThem) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    render::HelpPageView view(page, render::HelpFiles{});
    REQUIRE(view.ok());
    const float pane = 700;
    view.Layout(pane, kBar);
    const size_t block = FirstWithLink(page);
    const render::HelpLinkPlace place{block, 0};
    const std::vector<core::RectF> boxes = view.BoxesOf(block, page.blocks[block].links[0].range);
    REQUIRE(!boxes.empty());
    const core::RectF link = boxes.front();
    const float top = link.y - 60;
    // The line under a link, two pixels below its letters, and the room at its left.
    const core::RectF under = {link.x, link.bottom() - 4, link.width, 8};
    const core::RectF beside = {link.x - 4, link.y, 3, link.height};
    const COLORREF blue = RGB(0, 95, 184);
    const COLORREF light = RGB(153, 191, 227);  // the blue of a link, four tenths of it on white
    const COLORREF dark = RGB(0, 74, 144);

    const Pane usual(view, pane - kBar, 200, top);
    CHECK(usual.Has(link, blue, 40));
    CHECK(usual.Has(under, light, 6));
    CHECK(!usual.Has(under, dark, 12));
    CHECK(!usual.Has(beside, blue, 60));

    // Under the pointer the link is darker, and its line as dark as its letters.
    view.SetPointedLink(place);
    const Pane pointed(view, pane - kBar, 200, top);
    CHECK(pointed.Has(under, dark, 12));
    CHECK(!pointed.Has(under, light, 6));
    view.SetPointedLink(std::nullopt);
    CHECK(Pane(view, pane - kBar, 200, top).Has(under, light, 6));
    // Pointing at a link that the page has not changes nothing.
    view.SetPointedLink(render::HelpLinkPlace{page.blocks.size() + 3, 0});
    CHECK(Pane(view, pane - kBar, 200, top).Has(under, light, 6));
    view.SetPointedLink(std::nullopt);

    // The link that the keyboard is on has a frame around it.
    view.SetFocusedLink(place);
    CHECK(Pane(view, pane - kBar, 200, top).Has(beside, blue, 12));
    view.SetFocusedLink(std::nullopt);
    CHECK(!Pane(view, pane - kBar, 200, top).Has(beside, blue, 60));
}

TEST(HelpPageViewMarksWhatASearchHasFound) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    render::HelpPageView view(page, render::HelpFiles{});
    REQUIRE(view.ok());
    const float pane = 700;
    view.Layout(pane, kBar);
    // Two words of the first paragraph.
    const size_t block = FirstOf(page, core::HelpBlockKind::Paragraph);
    REQUIRE(page.blocks[block].text.size() > 20);
    const render::HelpMark first{block, {0, 5}};
    const render::HelpMark second{block, {11, 4}};
    const core::RectF firstBox = view.BoxesOf(block, first.range).front();
    const core::RectF secondBox = view.BoxesOf(block, second.range).front();
    const float top = firstBox.y - 40;
    const COLORREF yellow = RGB(255, 226, 106);
    const COLORREF orange = RGB(255, 150, 50);

    CHECK(!Pane(view, pane - kBar, 120, top).Has(firstBox, yellow, 8));
    view.SetMarks({first, second}, std::nullopt);
    const Pane marked(view, pane - kBar, 120, top);
    CHECK(marked.Has(firstBox, yellow, 8) && marked.Has(secondBox, yellow, 8));
    CHECK(!marked.Has(firstBox, orange, 8));

    // The place that the search stands on is another color.
    view.SetMarks({first, second}, 1);
    const Pane current(view, pane - kBar, 120, top);
    CHECK(current.Has(firstBox, yellow, 8) && !current.Has(firstBox, orange, 8));
    CHECK(current.Has(secondBox, orange, 8) && !current.Has(secondBox, yellow, 8));

    // The marks stay through another layout, and go when the search does.
    view.Layout(pane + 100, kBar);
    const core::RectF moved = view.BoxesOf(block, second.range).front();
    CHECK(Pane(view, pane + 100 - kBar, 120, moved.y - 40).Has(moved, orange, 8));
    view.SetMarks({}, std::nullopt);
    const Pane cleared(view, pane + 100 - kBar, 120, moved.y - 40);
    CHECK(!cleared.Has(moved, orange, 8) && !cleared.Has(moved, yellow, 8));
    // A mark in a block that the page has not is nothing to draw.
    view.SetMarks({{page.blocks.size() + 1, {0, 3}}}, 0);
    CHECK(!Pane(view, pane + 100 - kBar, 120, moved.y - 40).Has(moved, orange, 8));
}

TEST(HelpPageViewHasTheSkyBehindTheNameInANarrowPane) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    for (const float pane : {440.0f, 280.0f}) {
        view.Layout(pane, kBar);
        const core::RectF first = view.BoxOf(FirstOf(page, core::HelpBlockKind::Heading));
        const core::RectF title = view.BoxOf(FirstOf(page, core::HelpBlockKind::Title));
        const Pane top(view, pane - kBar, 400, 0);
        const std::wstring where = std::to_wstring(static_cast<int>(pane));
        // The cover has the sky from edge to edge, and the text below it stands on white.
        CHECK_FOR(test::Apart(top.At(2, 2), kWallpaper) <= 2, where);
        CHECK_FOR(test::Apart(top.At(pane - kBar - 3, title.bottom() + 5), kWallpaper) <= 2, where);
        CHECK_FOR(top.At(2, first.y + 3) == kWhite, where);
        CHECK_FOR(top.Has(title, kWhite, 10), where);
        // The narrowest panes have no room for the logo.
        const bool hasLogo = top.Has({0, 0, title.x, title.bottom()}, kLogo, 2);
        CHECK_FOR(hasLogo == (pane > 300), where);
    }
}

TEST(HelpPageViewHasTheColorsOfAContrastTheme) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const core::HelpLook look = core::HelpLookFor(pane, kBar);
    const COLORREF ground = GetSysColor(COLOR_WINDOW);
    const COLORREF text = GetSysColor(COLOR_WINDOWTEXT);
    const core::RectF first = view.BoxOf(FirstOf(page, core::HelpBlockKind::Heading));

    view.SetContrast(true);
    const Pane top(view, pane - kBar, 400, 0);
    // No drawing behind the text: the ground of the theme everywhere, and a line in place of
    // the sky between the cover and the text.
    CHECK(top.At(5, 300) == ground);
    CHECK(top.At(look.column + 10, first.y + 30) == ground);
    CHECK(top.At(look.column + look.columnWidth - 10, 8) == ground);
    CHECK(top.At(look.column + 20, first.y - 1) == text);
    CHECK(top.Has(view.BoxOf(FirstOf(page, core::HelpBlockKind::Title)), text, 30));
    // A picture is still shown, in a frame.
    const size_t figure = FirstOf(page, core::HelpBlockKind::Picture);
    const core::RectF box = view.BoxOf(figure);
    const core::RectF picture = view.PictureBoxOf(figure);
    const Pane drawn(view, pane - kBar, box.height + 60, box.y - 30);
    CHECK(test::Apart(drawn.At(picture.x + picture.width / 2, picture.y + picture.height / 2),
                      kPicture) <= 2);
    CHECK(drawn.At(box.x + 30, box.y + 12) == ground);
    CHECK(drawn.Has({box.x + 30, box.y, 4, 2}, text, 30));
    // Every kind of block is drawn with it, down the whole page.
    for (float from = 0; from < view.height(); from += 2000) {
        const Pane part(view, pane - kBar, 2000, from);
        CHECK_FOR(part.At(5, from + 10) == ground, std::to_wstring(static_cast<int>(from)));
    }

    view.SetContrast(false);
    CHECK(test::Apart(Pane(view, pane - kBar, 400, 0).At(5, 300), kWallpaper) <= 2);
}

// In a dark window the sheet is as dark as the night of the cover, with light letters. The
// desktop beside the sheet and the pictures are as in a light window, and a contrast theme goes
// before the dark sheet.
TEST(HelpPageViewHasADarkSheetWithLightLettersInADarkWindow) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const core::HelpLook look = core::HelpLookFor(pane, kBar);
    const COLORREF sheet = RGB(28, 32, 49);
    const COLORREF letters = RGB(214, 219, 232);
    const core::RectF heading = view.BoxOf(FirstOf(page, core::HelpBlockKind::Heading));
    const core::RectF text = view.BoxOf(FirstOf(page, core::HelpBlockKind::Paragraph));
    const size_t figure = FirstOf(page, core::HelpBlockKind::Picture);
    const core::RectF box = view.BoxOf(figure);
    const core::RectF picture = view.PictureBoxOf(figure);
    // The sheet beside its text, where nothing else is drawn.
    const auto sheetOf = [&](const Pane& drawn) {
        return drawn.At(look.column + 10, heading.y + 30);
    };

    const float height = std::max(text.bottom() + 20, 400.0f);
    const Pane light(view, pane - kBar, height, 0);
    CHECK(sheetOf(light) == kWhite);
    CHECK(light.Has(text, kWhite, 0) && !light.Has(text, sheet, 0));

    view.SetDark(true);
    const Pane dark(view, pane - kBar, height, 0);
    CHECK(sheetOf(dark) == sheet);
    CHECK(dark.Has(heading, kWhite, 8));
    // The letters of the text are light, and nothing of the light sheet is left under them.
    CHECK(dark.Has(text, letters, 40));
    CHECK(dark.Has(text, sheet, 0) && !dark.Has(text, kWhite, 8));
    // The desktop beside the sheet, and the name of the program on the cover.
    CHECK(test::Apart(dark.At(5, 300), kWallpaper) <= 2);
    CHECK(dark.Has(view.BoxOf(FirstOf(page, core::HelpBlockKind::Title)), kWhite, 10));
    // A picture is the same, on the same ground.
    const Pane drawn(view, pane - kBar, box.height + 60, box.y - 30);
    CHECK(test::Apart(drawn.At(picture.x + picture.width / 2, picture.y + picture.height / 2),
                      kPicture) <= 2);
    // The sheet is dark down the whole page.
    for (float from = heading.y; from < view.height(); from += 2000) {
        const Pane part(view, pane - kBar, 100, from);
        CHECK_FOR(part.At(look.column + 3, from + 50) == sheet,
                  std::to_wstring(static_cast<int>(from)));
    }

    view.SetContrast(true);
    CHECK(sheetOf(Pane(view, pane - kBar, 400, 0)) == GetSysColor(COLOR_WINDOW));
    view.SetContrast(false);
    CHECK(sheetOf(Pane(view, pane - kBar, 400, 0)) == sheet);
    view.SetDark(false);
    CHECK(sheetOf(Pane(view, pane - kBar, 400, 0)) == kWhite);
}

// A key, a note, a warning and the number of a step have the colors that were written into
// their drawing before the page had them in its table: the page looked like this then.
TEST(HelpPageViewDrawsKeysNotesAndStepsInTheirColors) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    render::HelpPageView view(page, render::HelpFiles{});
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const auto withKeys = std::ranges::find_if(
        page.blocks, [](const core::HelpBlock& block) { return !block.keys.empty(); });
    REQUIRE(withKeys != page.blocks.end());
    const auto keyed = static_cast<size_t>(withKeys - page.blocks.begin());
    const size_t note = FirstOf(page, core::HelpBlockKind::Note);
    const size_t warning = FirstOf(page, core::HelpBlockKind::Warning);
    const size_t step = FirstOf(page, core::HelpBlockKind::Step);

    const auto drawn = [&view, pane](size_t block) {
        const core::RectF box = view.BoxOf(block);
        return Pane(view, pane - kBar, box.height + 40, box.y - 20);
    };
    // The middle of a mark that begins so far from the corner of its block: of the disc before
    // a note, or of the head of a pin. Only the letter is there, and what it stands on.
    const auto middleOfMark = [&view](size_t block, float x, float y) {
        const core::RectF box = view.BoxOf(block);
        return core::RectF{box.x + x + 5, box.y + y + 5, 8, 8};
    };
    // The line around a note, at the middle of its upper edge, and a place inside its corner.
    const auto edgeOf = [&view](size_t block) {
        const core::RectF box = view.BoxOf(block);
        return core::RectF{box.x + box.width / 2, box.y - 1, 2, 3};
    };
    const auto cornerOf = [&view](size_t block) {
        const core::RectF box = view.BoxOf(block);
        return core::RectF{box.x + box.width - 7, box.y + 5, 2, 2};
    };
    // The frame of a key: the middle of its upper edge, which lies above the letters.
    const core::RectF key = view.BoxesOf(keyed, page.blocks[keyed].keys.front()).front();
    const core::RectF topOfKey{key.x + key.width / 2 - 1, key.y - 1, 2, 3};

    CHECK(drawn(keyed).Has(topOfKey, RGB(207, 215, 230), 0));
    const Pane noted = drawn(note);
    CHECK(noted.Has(edgeOf(note), RGB(213, 226, 243), 0));
    CHECK(noted.Has(cornerOf(note), RGB(240, 245, 252), 0));
    CHECK(noted.Has(middleOfMark(note, 14, 12), RGB(26, 95, 180), 0));
    CHECK(noted.Has(middleOfMark(note, 14, 12), kWhite, 60));
    const Pane warned = drawn(warning);
    CHECK(warned.Has(edgeOf(warning), RGB(241, 210, 205), 0));
    CHECK(warned.Has(cornerOf(warning), RGB(253, 243, 241), 0));
    CHECK(warned.Has(middleOfMark(warning, 14, 12), kWhite, 60));
    CHECK(drawn(step).Has(middleOfMark(step, 4, 2), kWhite, 60));

    // In a dark window they have the colors of the dark sheet, and the marks keep their letters.
    view.SetDark(true);
    CHECK(drawn(keyed).Has(topOfKey, RGB(76, 85, 116), 0));
    const Pane notedInTheDark = drawn(note);
    CHECK(notedInTheDark.Has(edgeOf(note), RGB(48, 73, 122), 0));
    CHECK(notedInTheDark.Has(cornerOf(note), RGB(32, 44, 71), 0));
    CHECK(notedInTheDark.Has(middleOfMark(note, 14, 12), RGB(61, 127, 214), 0));
    CHECK(notedInTheDark.Has(middleOfMark(note, 14, 12), kWhite, 60));
    const Pane warnedInTheDark = drawn(warning);
    CHECK(warnedInTheDark.Has(edgeOf(warning), RGB(110, 59, 55), 0));
    CHECK(warnedInTheDark.Has(cornerOf(warning), RGB(58, 37, 37), 0));
    CHECK(warnedInTheDark.Has(middleOfMark(warning, 14, 12), kWhite, 60));
    CHECK(drawn(step).Has(middleOfMark(step, 4, 2), kWhite, 60));

    // A contrast theme draws all of them in the color of its text, on its ground, also in a
    // window that is dark without it.
    view.SetContrast(true);
    const COLORREF text = GetSysColor(COLOR_WINDOWTEXT);
    const COLORREF ground = GetSysColor(COLOR_WINDOW);
    CHECK(drawn(keyed).Has(topOfKey, text, 0));
    CHECK(drawn(note).Has(middleOfMark(note, 14, 12), text, 60));
    CHECK(drawn(note).Has(cornerOf(note), ground, 0));
    CHECK(drawn(warning).Has(middleOfMark(warning, 14, 12), text, 60));
    CHECK(drawn(step).Has(middleOfMark(step, 4, 2), text, 60));
}

TEST(HelpPageViewDrawsAtEveryScaleOfTheScreen) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const size_t figure = FirstOf(page, core::HelpBlockKind::Picture);
    const core::RectF box = view.BoxOf(figure);
    const core::RectF picture = view.PictureBoxOf(figure);
    const float height = view.height();
    for (const float scale : {1.0f, 1.25f, 1.5f, 2.0f, 0.0f}) {
        // A scale that no screen has changes nothing.
        view.SetScale(scale);
        if (scale > 0) {
            pictures.SetScale(scale);
        }
        view.Layout(pane, kBar);
        const std::wstring where = std::to_wstring(static_cast<int>(scale * 100));
        // The page is laid out in its own pixels, whatever the screen has for each.
        CHECK_FOR(view.height() == height && view.BoxOf(figure).y == box.y, where);
        const Pane drawn(view, pane - kBar, box.height + 60, box.y - 30, scale > 0 ? scale : 2);
        CHECK_FOR(
            test::Apart(drawn.At(picture.x + picture.width / 2, picture.y + picture.height / 2),
                        kPicture) <= 2,
            where);
        CHECK_FOR(test::Apart(drawn.At(picture.x + 3, picture.y + 3), kPicture) <= 2, where);
        CHECK_FOR(test::Apart(drawn.At(5, box.y), kWallpaper) <= 2, where);
        CHECK_FOR(drawn.At(box.x + 8, box.y - 10) == kWhite, where);
    }
}

// The picture of the menu of the notification icon ends with a taskbar of 48 logical pixels,
// which the page draws on at both sides of the picture. The page measured it from the bottom
// of the box: at 125% that was a part of a pixel away from where the picture has it, and the
// taskbar had a step at each side of the picture.
TEST(HelpPageViewDrawsTheTaskbarOnBesideAPictureFromTheRowThatItBeginsIn) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    const auto onTaskbar = std::ranges::find_if(page.blocks, [](const core::HelpBlock& block) {
        return block.kind == core::HelpBlockKind::Picture &&
               block.ground == core::HelpGround::Taskbar;
    });
    REQUIRE(onTaskbar != page.blocks.end());
    const auto figure = static_cast<size_t>(onTaskbar - page.blocks.begin());
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const COLORREF taskbar = RGB(238, 243, 250);

    // The rows of the screen after the last one of the picture, and the first one of the
    // taskbar beside it.
    struct Rows {
        int afterPicture = 0;
        int firstOfTaskbar = 0;
        COLORREF aboveTaskbar = CLR_INVALID;
    };
    const auto rowsAt = [&](float pane, float scale) {
        const core::RectF box = view.BoxOf(figure);
        const core::RectF picture = view.PictureBoxOf(figure);
        const Pane drawn(view, pane - kBar, box.height + 60, box.y - 30, scale);
        Rows rows{0, drawn.rows()};
        for (int row = drawn.rows() - 1; row >= 0; --row) {
            if (rows.afterPicture == 0 &&
                test::Apart(drawn.InRow(picture.x + picture.width / 2, row), kPicture) <= 2) {
                rows.afterPicture = row + 1;
            }
            if (test::Apart(drawn.InRow(box.x + 8, row), taskbar) <= 2) {
                rows.firstOfTaskbar = row;
            }
        }
        rows.aboveTaskbar = drawn.InRow(box.x + 8, rows.firstOfTaskbar - 1);
        return rows;
    };

    const float pane = 1000;
    for (const float scale : {1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.25f, 2.5f, 3.0f}) {
        view.SetScale(scale);
        pictures.SetScale(scale);
        view.Layout(pane, kBar);
        const Rows rows = rowsAt(pane, scale);
        const std::wstring where = std::to_wstring(static_cast<int>(scale * 100));
        CHECK_FOR(rows.afterPicture > 0, where);
        CHECK_FOR(
            rows.firstOfTaskbar == rows.afterPicture - static_cast<int>(std::lround(48 * scale)),
            where + L": " + std::to_wstring(rows.afterPicture - rows.firstOfTaskbar));
        // No row has a part of the taskbar: the wallpaper is right above it.
        CHECK_FOR(test::Apart(rows.aboveTaskbar, kWallpaper) <= 2, where);
    }

    // A pane that is narrower than the picture shows all of it smaller, its taskbar too.
    view.SetScale(1);
    pictures.SetScale(1);
    const SIZE wide{800, 400};
    pictures.Resize(onTaskbar->picture, wide);
    view.ForgetScenes();
    const float narrow = 500;
    view.Layout(narrow, kBar);
    const core::RectF place = view.PictureBoxOf(figure);
    REQUIRE(view.DrawScenesFor(place.y - 10, place.height + 20));
    view.Layout(narrow, kBar);
    const float smaller = view.PictureBoxOf(figure).width / static_cast<float>(wide.cx);
    REQUIRE(smaller > 0.3f && smaller < 0.7f);
    const Rows rows = rowsAt(narrow, 1);
    CHECK_NEAR(rows.afterPicture - rows.firstOfTaskbar, 48 * smaller, 1.0f);
}

// In the dark look the taskbar had the very color of the sheet: the picture that ends with it had
// no lower edge, and the pieces of windows that lie on that color had no ground at all.
TEST(HelpPageViewTellsTheTaskbarFromTheSheetInBothLooks) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    for (const bool dark : {false, true}) {
        view.SetDark(dark);
        view.Layout(pane, kBar);
        const COLORREF taskbar = dark ? RGB(42, 49, 73) : RGB(238, 243, 250);
        const COLORREF sheet = dark ? RGB(28, 32, 49) : kWhite;
        CHECK(test::Apart(taskbar, sheet) >= 12);
        int found = 0;
        for (size_t i = 0; i < page.blocks.size(); ++i) {
            const core::HelpBlock& block = page.blocks[i];
            if (block.kind != core::HelpBlockKind::Picture ||
                (block.ground != core::HelpGround::Taskbar &&
                 block.ground != core::HelpGround::Plain)) {
                continue;
            }
            const core::RectF box = view.BoxOf(i);
            const Pane drawn(view, pane - kBar, box.height + 60, box.y - 30);
            const std::wstring where =
                Where(core::kHelpPageName, pane, i) + (dark ? L", dark" : L", light");
            // Beside the picture, near the lower edge of the box, and the sheet under it.
            CHECK_FOR(drawn.At(box.x + 12, box.bottom() - 6) == taskbar, where);
            CHECK_FOR(drawn.At(box.x + 12, box.bottom() + 4) == sheet, where);
            ++found;
        }
        // The menu of the notification icon, and the two pieces of the Photo Manager.
        CHECK(found == 3);
    }
}

// The wallpaper under a picture ended one logical pixel before the box did, as it had in the style
// sheet, where a border that only a contrast theme showed took that pixel. The color below it
// showed there as a dark line along the sides, and the round corners had none. Under a photo that
// is higher than wide in a narrow pane, the wallpaper did not reach the top of the box at all.
TEST(HelpPageViewDrawsTheGroundOfAPictureUpToItsEdges) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const COLORREF taskbar = RGB(238, 243, 250);
    int grounds[4] = {};
    // In the narrowest pane, the picture with the taskbar has the ground of the others.
    for (const float pane : {280.0f, 1000.0f}) {
        for (const float scale : {1.0f, 1.25f, 1.5f, 2.0f, 3.0f}) {
            view.SetScale(scale);
            pictures.SetScale(scale);
            view.Layout(pane, kBar);
            for (size_t i = 0; i < page.blocks.size(); ++i) {
                const core::HelpBlock& block = page.blocks[i];
                if (block.kind != core::HelpBlockKind::Picture) {
                    continue;
                }
                const core::RectF box = view.BoxOf(i);
                const float top = box.y - 30;
                const Pane drawn(view, pane - kBar, box.height + 60, top, scale);
                // The pixels of the screen that the box begins with and ends before.
                const auto pixel = [scale](float at) {
                    return static_cast<int>(std::lround(at * scale));
                };
                const auto column = [scale](int at) {
                    return (static_cast<float>(at) + 0.5f) / scale;
                };
                const float left = column(pixel(box.x));
                const float right = column(pixel(box.right()) - 1);
                const float middle = box.x + box.width / 2;
                const int first = pixel(box.y) - pixel(top);
                const int last = pixel(box.bottom()) - pixel(top) - 1;
                const int upper = first + (last - first) / 4;

                const std::wstring where = Where(core::kHelpPageName, pane, i) + L", " +
                                           std::to_wstring(static_cast<int>(scale * 100)) + L"%";
                const COLORREF ground =
                    block.ground == core::HelpGround::Plain ? taskbar : kWallpaper;
                CHECK_FOR(test::Apart(drawn.InRow(middle, first), ground) <= 2, where + L", top");
                CHECK_FOR(test::Apart(drawn.InRow(left, upper), ground) <= 2, where + L", left");
                CHECK_FOR(test::Apart(drawn.InRow(right, upper), ground) <= 2, where + L", right");
                const bool endsWithTaskbar = block.ground == core::HelpGround::Taskbar &&
                                             !core::HelpLookFor(pane, kBar).tiny;
                if (!endsWithTaskbar) {
                    CHECK_FOR(test::Apart(drawn.InRow(middle, last), ground) <= 2,
                              where + L", bottom");
                }
                // The box ends there: the sheet is right beside it.
                CHECK_FOR(drawn.InRow(middle, first - 1) == kWhite, where + L", above");
                CHECK_FOR(drawn.InRow(middle, last + 1) == kWhite, where + L", below");
                ++grounds[static_cast<int>(block.ground)];
            }
        }
    }
    // The page has pictures on each of the four.
    for (const int count : grounds) {
        CHECK(count > 0);
    }
}

// The gray smoothing of Direct2D has 17 shades for the edges of a letter, and at 200 % only 5:
// the letters had steps where a browser draws a curve. The page has its letters in gray, as the
// browser had them, and in many more shades.
TEST(HelpPageViewSmoothsItsLettersInManyShadesOfGray) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    // A text of some lines without a link or a bold word: one ink on one paper.
    const size_t block = FirstOf(page, core::HelpBlockKind::Paragraph);
    REQUIRE(page.blocks[block].links.empty() && page.blocks[block].text.size() > 100);
    for (const float scale : {1.0f, 1.25f, 1.5f, 2.0f}) {
        view.SetScale(scale);
        view.Layout(pane, kBar);
        const core::RectF box = view.BoxOf(block);
        const Pane drawn(view, pane - kBar, box.height, box.y, scale);
        const Pane::Shades shades = drawn.ShadesIn(box);
        const std::wstring where = Where(core::kHelpPageName, pane * scale, block);
        CHECK_FOR(shades.count >= 50, where);
        // No letter has the red and blue edges of ClearType.
        CHECK_FOR(shades.offTheirLine <= 3, where);
    }
}

TEST(HelpPageViewDrawsThePageDownToItsEnd) {
    // Every block of every kind, in every language, in a narrow pane and in a wide one.
    for (const std::wstring& name : PageNames()) {
        const core::HelpPage page = PageOf(name);
        Pictures pictures(page);
        render::HelpPageView view(page, pictures.files(), pictures.scenes());
        REQUIRE(view.ok());
        for (const float pane : {360.0f, 900.0f}) {
            view.Layout(pane, kBar);
            const core::HelpLook look = core::HelpLookFor(pane, kBar);
            constexpr float kStep = 3000;
            for (float from = 0; from < view.height(); from += kStep) {
                const Pane part(view, pane - kBar, kStep, from);
                // The margin of the text stays white all the way down.
                // Near the end of this part, or of the page where that comes first: the last
                // part may be only some pixels high.
                const float inside = std::max(std::min(from + kStep, view.height()) - 20, from + 2);
                CHECK_FOR(part.At(look.column + 3, inside) == kWhite,
                          Where(name, pane, static_cast<size_t>(from)));
            }
        }
    }
}

TEST(HelpPageViewShowsWhatAPictureIsWhereItCannotBeRead) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    const size_t figure = FirstOf(page, core::HelpBlockKind::Picture);
    Pictures pictures(page);
    pictures.Lose(page.blocks[figure].picture);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    // The picture keeps the place that the page gives it, with its description in it.
    const core::RectF box = view.BoxOf(figure);
    const core::RectF picture = view.PictureBoxOf(figure);
    CHECK(picture.width == static_cast<float>(page.blocks[figure].pictureWidth) &&
          picture.height == static_cast<float>(page.blocks[figure].pictureHeight));
    const Pane drawn(view, pane - kBar, box.height + 60, box.y - 30);
    CHECK(!drawn.Has(picture, kPicture, 30));
    CHECK(drawn.Has(picture, kWhite, 2));
    CHECK(drawn.Has(picture, RGB(30, 36, 64), 40));

    // Without any file the page has its text, and the color of the sky where the wallpaper
    // would be.
    render::HelpPageView bare(page, render::HelpFiles{});
    REQUIRE(bare.ok());
    bare.Layout(pane, kBar);
    const Pane top(bare, pane - kBar, 400, 0);
    CHECK(test::Apart(top.At(5, 300), RGB(10, 21, 67)) <= 1);
    CHECK(top.Has(bare.BoxOf(FirstOf(page, core::HelpBlockKind::Title)), kWhite, 10));
}

// A pane that gets narrower step by step shows a wide picture at one size after another. The
// view kept every one of them, megabytes each, for as long as the help was open.
TEST(HelpPageViewKeepsOnePictureOfABlockHoweverOftenThePaneChanges) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    const auto wide = std::ranges::find_if(page.blocks, [](const core::HelpBlock& block) {
        return block.kind == core::HelpBlockKind::Picture && block.pictureWidth >= 600;
    });
    REQUIRE(wide != page.blocks.end());
    const size_t figure = static_cast<size_t>(wide - page.blocks.begin());
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    CHECK(view.picturesHeld() == 0);
    float last = 0;
    int sizes = 0;
    for (float pane = 520; pane >= 300; pane -= 20) {
        view.Layout(pane, kBar);
        const core::RectF picture = view.PictureBoxOf(figure);
        const Pane drawn(view, pane - kBar, picture.height, picture.y);
        CHECK_FOR(drawn.Has(picture, kPicture, 2), Where(core::kHelpPageName, pane, figure));
        sizes += picture.width != last ? 1 : 0;
        last = picture.width;
        CHECK_FOR(view.picturesHeld() == 1, Where(core::kHelpPageName, pane, figure));
    }
    CHECK(sizes >= 10);  // the picture was as wide as its room, in every pane

    // Wider again, the view shows the picture at its own size, and still holds one.
    view.Layout(1000, kBar);
    const core::RectF picture = view.PictureBoxOf(figure);
    const Pane drawn(view, 1000 - kBar, picture.height, picture.y);
    CHECK(drawn.Has(picture, kPicture, 2));
    CHECK(view.picturesHeld() == 1);
}

// A page that is scrolled fast stood still for every picture that it showed for the first time,
// and for the wallpaper under one. A pane that rests has the view decode those that are near,
// one at a time and the nearest first.
TEST(HelpPageViewReadiesThePicturesNearItsPaneTheNearestFirst) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page, {1600, 1000});
    std::vector<std::wstring> asked;
    render::HelpPageView view(
        page,
        [&asked, given = pictures.files()](std::wstring_view name) -> std::string_view {
            asked.emplace_back(name);
            return given(name);
        },
        [&asked, given = pictures.scenes()](std::wstring_view name) {
            asked.push_back(L"scene:" + std::wstring(name));
            return given(name);
        });
    REQUIRE(view.ok());
    const float pane = 1000;
    const float height = 500;
    const float reach = render::kHelpReadyReach * height;
    view.Layout(pane, kBar);
    std::vector<size_t> figures;
    for (size_t i = 0; i < page.blocks.size(); ++i) {
        if (page.blocks[i].kind == core::HelpBlockKind::Picture) {
            figures.push_back(i);
        }
    }
    REQUIRE(figures.size() > 5);
    REQUIRE(view.height() > 4 * (height + 2 * reach));
    // Not before the page has been drawn: the view does not know how high its pane is.
    CHECK(!view.ReadyAPicture(0));
    CHECK(view.picturesHeld() == 0);

    // How far a block is from a pane that begins at `top`, and how many pictures are no
    // farther from it than the view looks ahead.
    const auto away = [&view, height](size_t block, float top) {
        const core::RectF box = view.BoxOf(block);
        return std::max({top - box.bottom(), box.y - (top + height), 0.0f});
    };
    const auto nearby = [&](float top) {
        return static_cast<size_t>(std::ranges::count_if(
            figures, [&](size_t figure) { return away(figure, top) <= reach; }));
    };

    // A pane that has a picture below it, half as far away as the view looks ahead, has decoded
    // what it shows itself.
    const auto below = std::ranges::find_if(
        figures, [&](size_t figure) { return view.BoxOf(figure).y > height + reach / 2; });
    REQUIRE(below != figures.end());
    const float first = view.BoxOf(*below).y - height - reach / 2;
    { const Pane drawn(view, pane - kBar, height, first); }
    const size_t shown = view.picturesHeld();
    CHECK(shown < nearby(first));
    REQUIRE(nearby(first) < figures.size());

    // The others that are near, one for each call. None is nearer to the pane than the one
    // before, and none is farther than the view looks ahead.
    float last = 0;
    size_t calls = 0;
    size_t wallpapers = 0;
    asked.clear();
    while (view.ReadyAPicture(first)) {
        REQUIRE(++calls <= 3 * figures.size());
        REQUIRE(!asked.empty());
        const auto block = std::ranges::find_if(
            figures, [&](size_t figure) { return page.blocks[figure].picture == asked.back(); });
        if (block != figures.end()) {
            CHECK_FOR(away(*block, first) >= last && away(*block, first) <= reach, asked.back());
            last = away(*block, first);
        } else {
            CHECK_FOR(asked.back() == render::kHelpWallpaperFile, asked.back());
            ++wallpapers;
        }
    }
    CHECK(view.picturesHeld() == nearby(first));
    CHECK(!view.ReadyAPicture(first));

    // As far as that, the page asks for no file when it is drawn.
    asked.clear();
    for (float top = first; top <= first + reach; top += height) {
        const Pane drawn(view, pane - kBar, height, top);
    }
    CHECK(asked.empty());

    // The reader goes down the page and rests now and then. In the end every picture is
    // decoded, each where it belongs, and so is the wallpaper at the sizes in which it lies
    // under them, which are not the size that it has behind the page.
    for (float top = 0; top < view.height(); top += reach) {
        {
            const Pane drawn(view, pane - kBar, height, top);
        }
        asked.clear();
        while (view.ReadyAPicture(top)) {
            REQUIRE(++calls <= 6 * figures.size());
            wallpapers += !asked.empty() && asked.back() == render::kHelpWallpaperFile ? 1 : 0;
        }
    }
    CHECK(view.picturesHeld() == figures.size());
    CHECK(wallpapers >= 1);
    asked.clear();
    for (const size_t figure : figures) {
        const core::RectF box = view.PictureBoxOf(figure);
        const Pane drawn(view, pane - kBar, height, box.y - 20);
        CHECK_FOR(drawn.Has(box, kPicture, 2), Where(core::kHelpPageName, pane, figure));
    }
    CHECK(asked.empty());

    // Another scale has other sizes, and what is near is decoded anew.
    view.SetScale(2);
    pictures.SetScale(2);
    view.Layout(pane, kBar);
    { const Pane drawn(view, pane - kBar, height, first, 2); }
    CHECK(view.ReadyAPicture(first));
}

// A page that is scrolled on and on has no rest in which its view could get a picture ready,
// and stood still for every picture that it came to. With MakeAhead, another thread makes the
// pictures that the pane is near, and the wallpaper at the sizes in which it lies under them:
// the view only takes them, when the pane shows them or rests.
TEST(HelpPageViewHasThePicturesNearItsPaneMadeOnAnotherThread) {
    constexpr UINT kMadeMessage = WM_APP + 5;
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page, {1600, 1000});
    // What the view asked for, and on which thread. The view asks on two threads, so what it
    // is given to ask is under a lock.
    struct Asked {
        std::wstring name;
        DWORD thread;
    };
    std::mutex lock;
    std::vector<Asked> asked;
    const DWORD own = GetCurrentThreadId();
    const HWND told =
        CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    REQUIRE(told != nullptr);
    {
        render::HelpPageView view(
            page,
            [&, given = pictures.files()](std::wstring_view name) -> std::string_view {
                const std::scoped_lock guard(lock);
                asked.push_back({std::wstring(name), GetCurrentThreadId()});
                return given(name);
            },
            [&, given = pictures.scenes()](std::wstring_view name) {
                const std::scoped_lock guard(lock);
                asked.push_back({L"scene:" + std::wstring(name), GetCurrentThreadId()});
                return given(name);
            });
        REQUIRE(view.ok());
        view.MakeAhead(told, kMadeMessage);
        const float pane = 1000;
        const float height = 500;
        const float reach = render::kHelpReadyReach * height;
        view.Layout(pane, kBar);
        std::vector<size_t> figures;
        for (size_t i = 0; i < page.blocks.size(); ++i) {
            if (page.blocks[i].kind == core::HelpBlockKind::Picture) {
                figures.push_back(i);
            }
        }
        REQUIRE(figures.size() > 5);
        // How many of the names that begin so were asked for on this thread, or on another.
        const auto askedOn = [&](bool thisThread, std::wstring_view beginning = {}) {
            const std::scoped_lock guard(lock);
            return static_cast<size_t>(std::ranges::count_if(asked, [&](const Asked& one) {
                return (one.thread == own) == thisThread && one.name.starts_with(beginning);
            }));
        };
        // Lets the other thread make what is near a pane that begins there, and the view take
        // it as a pane that rests does. False if that does not come to an end.
        const auto rests = [&](float top) {
            const ULONGLONG end = GetTickCount64() + 20000;
            while (view.LackingNear(top).all > 0) {
                if (GetTickCount64() > end) {
                    return false;
                }
                if (!view.ReadyAPicture(top)) {
                    MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_POSTMESSAGE);
                }
                MSG message;
                while (PeekMessageW(&message, told, kMadeMessage, kMadeMessage, PM_REMOVE)) {}
            }
            return true;
        };

        // Not before the page has been drawn: the view does not know how high its pane is.
        view.LookAhead(0);
        CHECK(view.LackingNear(0).all == 0);

        // The pane goes down the page in steps that are as long as the view looks ahead. What
        // it shows first is made on its own thread: nothing was ahead of that. After that, the
        // view asks for nothing on its own thread, neither when it draws the page nor when it
        // takes what is made.
        size_t here = 0;
        size_t scenesHere = 0;
        for (float top = 0; top < view.height(); top += reach) {
            {
                const Pane drawn(view, pane - kBar, height, top);
            }
            if (top == 0) {
                here = askedOn(true);
                scenesHere = askedOn(true, L"scene:");
                CHECK(here >= 1);  // the wallpaper behind the page, at least
            }
            view.LookAhead(top);
            REQUIRE(rests(top));
        }
        CHECK(askedOn(true) == here);
        CHECK(view.picturesHeld() == figures.size());
        CHECK(askedOn(false, L"scene:") == figures.size() - scenesHere);
        CHECK(askedOn(false, render::kHelpWallpaperFile) >= 1);
        for (const size_t figure : figures) {
            const core::RectF box = view.PictureBoxOf(figure);
            const Pane drawn(view, pane - kBar, height, box.y - 20);
            CHECK_FOR(drawn.Has(box, kPicture, 2), Where(core::kHelpPageName, pane, figure));
        }
        CHECK(askedOn(true) == here);

        // Other pictures of the program, as in another language: the view forgets those that
        // it has, and those near the pane are made ahead again, by the new ones.
        constexpr COLORREF kOther = RGB(30, 60, 200);
        const core::RectF box = view.PictureBoxOf(figures.back());
        const float top = box.y - reach;
        { const Pane drawn(view, pane - kBar, height, top); }
        view.SetScenes([&, given = pictures.scenes()](std::wstring_view name) {
            const std::scoped_lock guard(lock);
            asked.push_back({L"other:" + std::wstring(name), GetCurrentThreadId()});
            core::PixelBuffer picture = given(name);
            std::ranges::fill(picture.pixels, Pixel(kOther));
            return picture;
        });
        CHECK(view.LackingNear(top).all >= 1);
        view.LookAhead(top);
        REQUIRE(rests(top));
        CHECK(askedOn(false, L"other:") >= 1);
        const Pane drawn(view, pane - kBar, height, box.y - 20);
        CHECK(drawn.Has(box, kOther, 2));
        CHECK(!drawn.Has(box, kPicture, 2));
        CHECK(askedOn(true) == here);
    }
    DestroyWindow(told);
}

// The wallpaper takes longer than any picture. A reader who turned the wheel as soon as the
// help was there came to the second picture while the other thread was still busy with the
// wallpaper under the first, and the page stood still for the picture. So the pictures are
// made first.
TEST(HelpPageViewHasThePicturesMadeAheadBeforeTheWallpaperUnderThem) {
    constexpr UINT kMadeMessage = WM_APP + 5;
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page, {1600, 1000});
    std::mutex lock;
    std::vector<std::wstring> asked;  // on the other thread, in that order
    const DWORD own = GetCurrentThreadId();
    const HWND told =
        CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    REQUIRE(told != nullptr);
    {
        render::HelpPageView view(
            page,
            [&, given = pictures.files()](std::wstring_view name) -> std::string_view {
                const std::scoped_lock guard(lock);
                if (GetCurrentThreadId() != own) {
                    asked.emplace_back(name);
                }
                return given(name);
            },
            [&, given = pictures.scenes()](std::wstring_view name) {
                const std::scoped_lock guard(lock);
                if (GetCurrentThreadId() != own) {
                    asked.push_back(L"scene:" + std::wstring(name));
                }
                return given(name);
            });
        REQUIRE(view.ok());
        view.MakeAhead(told, kMadeMessage);
        const float pane = 1000;
        const float height = 500;
        const float reach = render::kHelpReadyReach * height;
        view.Layout(pane, kBar);
        // Drawn where it shows no picture, the view has the wallpaper at one size: the one
        // behind the page.
        const size_t first = FirstOf(page, core::HelpBlockKind::Picture);
        REQUIRE(view.BoxOf(first).y > height);
        { const Pane drawn(view, pane - kBar, height, 0); }
        // A place of the page with two pictures or more near it, and a size of the wallpaper
        // under them that the view does not have.
        std::optional<float> place;
        size_t nearby = 0;
        for (size_t i = first; i < page.blocks.size() && !place; ++i) {
            if (page.blocks[i].kind != core::HelpBlockKind::Picture) {
                continue;
            }
            const float top = view.BoxOf(i).y - height;
            nearby = static_cast<size_t>(std::ranges::count_if(
                std::views::iota(size_t{0}, page.blocks.size()), [&](size_t j) {
                    const core::RectF box = view.BoxOf(j);
                    return page.blocks[j].kind == core::HelpBlockKind::Picture &&
                           box.bottom() >= top - reach && box.y <= top + height + reach;
                }));
            if (nearby >= 2 && view.LackingNear(top).all > nearby) {
                place = top;
            }
        }
        REQUIRE(place.has_value());

        view.LookAhead(*place);
        const ULONGLONG end = GetTickCount64() + 20000;
        while (view.LackingNear(*place).made < view.LackingNear(*place).all &&
               GetTickCount64() < end) {
            Sleep(5);
        }
        const std::scoped_lock guard(lock);
        const auto firstWallpaper = std::ranges::find(asked, render::kHelpWallpaperFile);
        REQUIRE(firstWallpaper != asked.end());
        CHECK(static_cast<size_t>(firstWallpaper - asked.begin()) == nearby);
        CHECK(std::ranges::none_of(firstWallpaper, asked.end(), [](const std::wstring& name) {
            return name.starts_with(L"scene:");
        }));
    }
    DestroyWindow(told);
}

// The wallpaper lies under a picture at a size of its own, which takes a tenth of a second to
// decode. A page that is on its way does not wait for a size that is to be made ahead: it has
// the wallpaper from another size meanwhile, and its own when it has arrived.
TEST(HelpPageViewHasTheWallpaperUnderAPictureFromAnotherSizeWhileThePageIsOnItsWay) {
    constexpr UINT kMadeMessage = WM_APP + 5;
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page, {1600, 1000});
    int wallpapers = 0;  // how often the view asked for the file
    const auto files = [&wallpapers, given = pictures.files()](std::wstring_view name) {
        wallpapers += name == render::kHelpWallpaperFile ? 1 : 0;
        return given(name);
    };
    const float pane = 1000;
    const float height = 500;
    const HWND told =
        CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    REQUIRE(told != nullptr);
    {
        render::HelpPageView view(page, files, pictures.scenes());
        REQUIRE(view.ok());
        // Nothing is named to the other thread here, so it makes nothing: what the view lacks
        // stays for the view.
        view.MakeAhead(told, kMadeMessage);
        view.Layout(pane, kBar);
        { const Pane drawn(view, pane - kBar, height, 0); }
        CHECK(!view.ShowsAStandIn());
        // The first picture under which the wallpaper has another size than behind the page.
        bool found = false;
        for (size_t figure = 0; figure < page.blocks.size() && !found; ++figure) {
            if (page.blocks[figure].kind != core::HelpBlockKind::Picture) {
                continue;
            }
            const core::RectF box = view.BoxOf(figure);
            const float top = view.PictureBoxOf(figure).y - 20;
            const int before = wallpapers;
            {
                const Pane onTheWay(view, pane - kBar, height, top, 1, true);
                if (!view.ShowsAStandIn()) {
                    continue;
                }
                found = true;
                CHECK(wallpapers == before);
                CHECK(onTheWay.Has(box, kWallpaper, 2));
            }
            // Arrived, the page has the wallpaper at the size that belongs there, and keeps it.
            {
                const Pane arrived(view, pane - kBar, height, top);
                CHECK(!view.ShowsAStandIn());
                CHECK(wallpapers > before);
                CHECK(arrived.Has(box, kWallpaper, 2));
            }
            const int decoded = wallpapers;
            const Pane again(view, pane - kBar, height, top, 1, true);
            CHECK(!view.ShowsAStandIn());
            CHECK(wallpapers == decoded);
        }
        CHECK(found);
    }
    DestroyWindow(told);

    // A view that has nothing made ahead decodes what it lacks at once, also on its way: no
    // other size would ever be replaced.
    render::HelpPageView alone(page, files, pictures.scenes());
    alone.Layout(pane, kBar);
    for (size_t figure = 0; figure < page.blocks.size(); ++figure) {
        if (page.blocks[figure].kind == core::HelpBlockKind::Picture) {
            const Pane onTheWay(alone, pane - kBar, height, alone.PictureBoxOf(figure).y - 20, 1,
                                true);
            CHECK_FOR(!alone.ShowsAStandIn(), Where(core::kHelpPageName, pane, figure));
        }
    }
}

// A picture that the program draws is as large as it comes out, in the language and at the
// scale of the moment. The page says how large that is about, and the view gives the picture
// that place until it is drawn: then it knows better, and asks to be laid out again.
TEST(HelpPageViewGivesAPictureOfTheProgramTheSizeThatItCameOutIn) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    const size_t figure = FirstOf(page, core::HelpBlockKind::Picture);
    const core::HelpBlock& block = page.blocks[figure];
    REQUIRE(!core::HelpSceneOf(block.picture).empty());
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const core::RectF expected = view.PictureBoxOf(figure);
    CHECK_NEAR(expected.width, block.pictureWidth, 0.01);
    CHECK_NEAR(expected.height, block.pictureHeight, 0.01);
    const float height = view.height();
    CHECK(!view.NeedsLayout());

    // As large as the page says: nothing moves.
    CHECK(!view.DrawScenesFor(expected.y - 10, expected.height + 20));
    CHECK(pictures.drawn() == 1 && view.picturesHeld() == 1);
    CHECK(!view.NeedsLayout());
    // And it is not drawn a second time for the same place.
    CHECK(!view.DrawScenesFor(expected.y - 10, expected.height + 20));
    { const Pane drawn(view, pane - kBar, expected.height + 20, expected.y - 10); }
    CHECK(pictures.drawn() == 1);

    // Another language has a wider and higher window: the picture comes out larger.
    const SIZE larger{block.pictureWidth + 40, block.pictureHeight + 24};
    pictures.Resize(block.picture, larger);
    view.ForgetScenes();
    CHECK(view.picturesHeld() == 0);
    CHECK(view.PictureBoxOf(figure).width == expected.width);  // its place stays until then
    CHECK(view.DrawScenesFor(expected.y - 10, expected.height + 20));
    CHECK(view.NeedsLayout());
    CHECK(pictures.drawn() == 2);
    view.Layout(pane, kBar);
    CHECK(!view.NeedsLayout());
    const core::RectF now = view.PictureBoxOf(figure);
    CHECK_NEAR(now.width, larger.cx, 0.01);
    CHECK_NEAR(now.height, larger.cy, 0.01);
    CHECK_NEAR(view.height(), height + 24, 0.01);
    // The page is drawn with the picture that was made, in its new place.
    const Pane drawn(view, pane - kBar, now.height + 20, now.y - 10);
    CHECK(pictures.drawn() == 2);
    CHECK(test::Apart(drawn.At(now.x + 2, now.y + 2), kPicture) <= 2);
    CHECK(test::Apart(drawn.At(now.right() - 3, now.bottom() - 3), kPicture) <= 2);

    // A picture that the pane does not show is not drawn for it.
    CHECK(!view.DrawScenesFor(0, 10));
    CHECK(pictures.drawn() == 2);
}

// A page can show a picture that is a file, as the first help did: it has the shape of the file
// and the width that the page says, and nothing has to be drawn for it.
TEST(HelpPageViewShowsAPictureThatIsAFileInTheShapeOfTheFile) {
    const core::HelpPage page = core::ReadHelpPage(
        L"<html lang=\"en\">\n<body>\n<header class=\"cover\">\n<p class=\"eyebrow\">Help</p>"
        L"<h1 id=\"home\">Name</h1>\n</header>\n<main class=\"sheet\">\n"
        L"<figure><img src=\"img/part.png\" width=\"60\" alt=\"A part\" /></figure>\n"
        L"<figure><img src=\"img/lost.png\" width=\"60\" alt=\"Lost\" /></figure>\n"
        L"</main>\n</body>\n</html>\n");
    REQUIRE(page.problems.empty() && page.blocks.size() == 4);
    Pictures pictures(page);
    // Twice the pixels of its place, as a picture for a screen at 200%.
    pictures.AddFile(L"img/part.png", test::SolidPicture(120, 80, Pixel(kPicture)));
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const core::RectF picture = view.PictureBoxOf(2);
    CHECK_NEAR(picture.width, 60, 0.01);
    CHECK_NEAR(picture.height, 40, 0.01);
    const Pane drawn(view, pane - kBar, picture.height + 20, picture.y - 10);
    CHECK(test::Apart(drawn.At(picture.x + 2, picture.y + 2), kPicture) <= 2);
    CHECK(test::Apart(drawn.At(picture.right() - 3, picture.bottom() - 3), kPicture) <= 2);
    CHECK(pictures.drawn() == 0 && !view.NeedsLayout());
    // A file that cannot be read keeps a place of a usual shape.
    CHECK_NEAR(view.PictureBoxOf(3).width, 60, 0.01);
    CHECK_NEAR(view.PictureBoxOf(3).height, 36, 0.01);
}

// The pictures show the program as it looks, so other colors of the program are other
// pictures: they are drawn again, and keep their places meanwhile.
TEST(HelpPageViewDrawsThePicturesOfTheProgramAgainWhenItsColorsChange) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    const size_t figure = FirstOf(page, core::HelpBlockKind::Picture);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    const float pane = 1000;
    view.Layout(pane, kBar);
    const core::RectF picture = view.PictureBoxOf(figure);
    const auto draw = [&] { const Pane drawn(view, pane - kBar, picture.height, picture.y); };
    draw();
    CHECK(pictures.drawn() == 1);
    draw();
    CHECK(pictures.drawn() == 1);

    view.SetDark(true);
    CHECK(view.picturesHeld() == 0);
    CHECK(view.PictureBoxOf(figure).height == picture.height);
    draw();
    CHECK(pictures.drawn() == 2);
    view.SetDark(true);  // the same colors again: the pictures stay
    draw();
    CHECK(pictures.drawn() == 2);

    view.SetContrast(true);
    draw();
    CHECK(pictures.drawn() == 3);
    view.SetContrast(false);
    view.SetDark(false);
    draw();
    CHECK(pictures.drawn() == 4);

    view.ForgetScenes();
    draw();
    CHECK(pictures.drawn() == 5);
}

// A screen reader reads a page line by line, as the pane shows it.
TEST(HelpPageViewSaysWhereTheLinesOfABlockBegin) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    size_t narrowLines = 0;
    size_t wideLines = 0;
    for (const float pane : {400.0f, 1000.0f}) {
        view.Layout(pane, kBar);
        for (size_t block = 0; block < page.blocks.size(); ++block) {
            const std::vector<size_t> starts = view.LineStartsOf(block);
            const std::wstring where = Where(core::kHelpPageName, pane, block);
            if (page.blocks[block].kind == core::HelpBlockKind::Picture) {
                CHECK_FOR(starts.empty(), where);
                continue;
            }
            REQUIRE(!starts.empty());
            CHECK_FOR(starts.front() == 0 && starts.size() == view.LinesOf(block), where);
            (pane < 500 ? narrowLines : wideLines) += starts.size();
            // Each line begins below the letter before it.
            for (size_t line = 1; line < starts.size(); ++line) {
                const size_t start = starts[line];
                REQUIRE(start > starts[line - 1] && start < page.blocks[block].text.size());
                const std::vector<core::RectF> before = view.BoxesOf(block, {start - 1, 1});
                const std::vector<core::RectF> first = view.BoxesOf(block, {start, 1});
                REQUIRE(!before.empty() && !first.empty());
                CHECK_FOR(first.front().y > before.front().y, where);
            }
        }
    }
    CHECK(narrowLines > wideLines);
}

TEST(HelpPageViewFindsThePlaceOfTheTextUnderAPoint) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    Pictures pictures(page);
    render::HelpPageView view(page, pictures.files(), pictures.scenes());
    REQUIRE(view.ok());
    view.Layout(700, kBar);
    const size_t block = FirstOf(page, core::HelpBlockKind::Paragraph);
    const std::wstring& text = page.blocks[block].text;
    REQUIRE(text.size() > 40);
    for (const size_t letter : {size_t{0}, text.size() / 2, text.size() - 2}) {
        if (!std::iswalnum(text[letter])) {
            continue;
        }
        const std::vector<core::RectF> boxes = view.BoxesOf(block, {letter, 1});
        REQUIRE(!boxes.empty());
        const core::RectF& box = boxes.front();
        const float y = box.y + box.height / 2;
        const std::wstring where = L"letter " + std::to_wstring(letter);
        // The left half of a letter is before it, the right half after it.
        CHECK_FOR(view.PlaceAt(block, box.x + box.width / 4, y) == letter, where);
        CHECK_FOR(view.PlaceAt(block, box.right() - box.width / 4, y) == letter + 1, where);
    }
    // Above the text of the block, and in a picture, there is no place.
    CHECK(!view.PlaceAt(block, view.BoxOf(block).x + 20, view.BoxOf(block).y - 30).has_value());
    const size_t picture = FirstOf(page, core::HelpBlockKind::Picture);
    const core::RectF shown = view.PictureBoxOf(picture);
    CHECK(!view.PlaceAt(picture, shown.x + 5, shown.y + 5).has_value());
    CHECK(!view.PlaceAt(page.blocks.size(), 10, 10).has_value());
    CHECK(view.LineStartsOf(page.blocks.size()).empty());
}

TEST(HelpPageViewHasNothingOfAPageThatIsEmptyOrNotLaidOut) {
    const core::HelpPage page = PageOf(core::kHelpPageName);
    render::HelpPageView unplaced(page, render::HelpFiles{});
    REQUIRE(unplaced.ok());
    // Before its first layout a view has no blocks anywhere, and draws its ground.
    CHECK(unplaced.height() == 0);
    CHECK(unplaced.BoxOf(0).width == 0 && unplaced.LinesOf(0) == 0);
    CHECK(unplaced.BoxesOf(0, {0, 3}).empty());
    CHECK(!unplaced.LinkAt(100, 100).has_value());
    CHECK(unplaced.TopicAt(500).empty());
    unplaced.SetPointedLink(render::HelpLinkPlace{0, 0});
    unplaced.SetMarks({{0, {0, 3}}}, 0);
    CHECK(Pane(unplaced, 300, 100, 0).At(5, 5) == kWhite);
    // A bitmap without pixels is nothing to draw into.
    test::Canvas canvas(10, 10);
    unplaced.Paint(canvas.dc(), 0, 10, 0);
    unplaced.Paint(canvas.dc(), 10, -1, 0);

    render::HelpPageView empty(core::HelpPage{}, render::HelpFiles{});
    REQUIRE(empty.ok());
    empty.Layout(1000, kBar);
    CHECK(empty.height() > 0);
    CHECK(empty.TopicAt(0).empty() && !empty.TopOf(L"home").has_value());
    CHECK(empty.BoxOf(0).width == 0 && empty.PictureBoxOf(0).width == 0);
    CHECK(empty.page().blocks.empty());
    CHECK(test::Apart(Pane(empty, 983, 100, 0).At(5, 5), RGB(10, 21, 67)) <= 1);
}
