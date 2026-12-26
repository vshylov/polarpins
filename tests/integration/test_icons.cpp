// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <cstdint>
#include <cwctype>
#include <format>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "app/resource.hpp"
#include "built_in_files.hpp"
#include "core/icon_scaling.hpp"
#include "icon_checks.hpp"
#include "render/image_codec.hpp"
#include "test_framework.hpp"
#include "ui/toolkit/toolbar_icons.hpp"
#include "win/content.hpp"

using namespace polarpins;
using test::ImagesOf;
using ui::ToolbarIcon;

namespace {

std::vector<ToolbarIcon> AllIcons() {
    std::vector<ToolbarIcon> icons;
    for (int i = static_cast<int>(ToolbarIcon::AddPhotos); i <= static_cast<int>(ToolbarIcon::Page);
         ++i) {
        icons.push_back(static_cast<ToolbarIcon>(i));
    }
    return icons;
}

// Whether two pictures are the same but for the rounding of a color: an image list keeps what
// it was given multiplied by its opacity, and that may come out one step off.
bool Alike(const std::vector<std::uint32_t>& one, const std::vector<std::uint32_t>& other) {
    if (one.size() != other.size()) {
        return false;
    }
    for (size_t i = 0; i < one.size(); ++i) {
        for (int shift = 0; shift < 32; shift += 8) {
            const int difference = static_cast<int>((one[i] >> shift) & 0xFF) -
                                   static_cast<int>((other[i] >> shift) & 0xFF);
            if (difference < -1 || difference > 1 || (shift == 24 && difference != 0)) {
                return false;
            }
        }
    }
    return true;
}

int VisiblePixels(const std::vector<std::uint32_t>& image) {
    int count = 0;
    for (const std::uint32_t pixel : image) {
        count += (pixel >> 24) >= 64 ? 1 : 0;
    }
    return count;
}

}  // namespace

TEST(EveryToolbarIconHasAFrameOfEverySize) {
    std::map<int, std::set<std::wstring>> icons;
    size_t frames = 0;
    render::ImageCodec codec;
    for (const std::wstring& name : test::BuiltInNames()) {
        // TOOL16_BACK and its like, of whatever size.
        frames += name.starts_with(L"tool") && name.size() > 4 && std::iswdigit(name[4]) ? 1 : 0;
        for (const int size : core::kIconFrames) {
            const std::wstring prefix = std::format(L"tool{}_", size);
            if (!name.starts_with(prefix)) {
                continue;
            }
            icons[size].insert(name.substr(prefix.size()));
            const core::PixelBuffer frame = codec.DecodeBytes(*win::FindContent(name));
            CHECK_FOR(frame.width == size && frame.height == size, name);
        }
    }
    const std::set<std::wstring>& smallest = icons[core::kIconFrames[0]];
    CHECK(!smallest.empty());
    for (const int size : core::kIconFrames) {
        CHECK_FOR(icons[size] == smallest, std::to_wstring(size));
    }
    // And no frame of a size that the program would never read.
    CHECK_EQ(frames, smallest.size() * std::size(core::kIconFrames));
}

TEST(ToolbarIconIsTheFrameOfItsSize) {
    render::ImageCodec codec;
    const ToolbarIcon back[] = {ToolbarIcon::Back};
    for (const int size : core::kIconFrames) {
        const win::UniqueImageList list = ui::CreateToolbarImageList(back, size);
        REQUIRE(list != nullptr);
        const auto images = ImagesOf(list.get());
        const core::PixelBuffer frame =
            codec.DecodeBytes(*win::FindContent(std::format(L"TOOL{}_BACK", size)));
        REQUIRE(images.size() == 1 && !frame.empty());
        CHECK_FOR(Alike(images.front(), frame.pixels), std::to_wstring(size));
    }
}

TEST(ToolbarIconOfASizeWithoutAFrameIsMadeFromTheNextLargerOne) {
    // At a custom scale of Windows, and above 400%, where only the largest frame is left.
    render::ImageCodec codec;
    const ToolbarIcon back[] = {ToolbarIcon::Back};
    const std::pair<int, int> sizesAndFrames[] = {{18, 20}, {44, 48}, {80, 64}};
    for (const auto& [size, from] : sizesAndFrames) {
        const win::UniqueImageList list = ui::CreateToolbarImageList(back, size);
        REQUIRE(list != nullptr);
        const auto images = ImagesOf(list.get());
        const core::PixelBuffer made = core::ResampleIcon(
            codec.DecodeBytes(*win::FindContent(std::format(L"TOOL{}_BACK", from))), size, size);
        REQUIRE(images.size() == 1 && made.width == size);
        CHECK_FOR(Alike(images.front(), made.pixels), std::to_wstring(size));
    }
}

TEST(ToolbarIconHasItsStraightEdgesOnWholePixels) {
    // The arrow of "Back" has a level shaft. In a frame whose size a grid of the drawings goes
    // into, each row of the shaft is wholly the rim, wholly the fill or wholly clear, so no row
    // is half covered: tools/draw_toolbar_icons.py took the drawing of the right grid. At 28
    // pixels, where no grid fits, the edges fall between the rows.
    const ToolbarIcon back[] = {ToolbarIcon::Back};
    const auto softRows = [&back](int size) {
        const win::UniqueImageList list = ui::CreateToolbarImageList(back, size);
        const auto images = ImagesOf(list.get());
        // The column at three quarters of the width meets nothing but the shaft.
        const size_t column = static_cast<size_t>(size) * 3 / 4;
        int soft = 0;
        for (int y = 0; y < size; ++y) {
            const std::uint32_t alpha =
                images.front()[static_cast<size_t>(y) * size + column] >> 24;
            soft += alpha != 0 && alpha != 255 ? 1 : 0;
        }
        return soft;
    };
    for (const int size : {16, 20, 24, 32, 40, 48, 64}) {
        CHECK_FOR(softRows(size) == 0, std::to_wstring(size));
    }
    CHECK(softRows(28) > 0);
}

TEST(EveryToolbarIconIsDrawn) {
    const std::vector<ToolbarIcon> icons = AllIcons();
    for (const int size : {16, 20, 24, 28, 32, 40, 48, 64}) {
        // In its colors, as a silhouette and as a shade.
        for (int look = 0; look < 3; ++look) {
            const win::UniqueImageList list =
                look == 0   ? ui::CreateToolbarImageList(icons, size)
                : look == 1 ? ui::CreateToolbarSilhouetteList(icons, size, RGB(255, 255, 255))
                            : ui::CreateToolbarShadeList(icons, size, RGB(255, 255, 255));
            CHECK(list != nullptr);
            const auto images = ImagesOf(list.get());
            CHECK(images.size() == icons.size());
            for (size_t i = 0; i < images.size(); ++i) {
                CHECK_FOR(static_cast<int>(images[i].size()) == size * size,
                          L"icon " + std::to_wstring(i + 1));
                // A missing icon would be transparent apart from one pixel.
                CHECK_FOR(VisiblePixels(images[i]) > size * size / 10,
                          L"icon " + std::to_wstring(i + 1) + L" at " + std::to_wstring(size));
            }
        }
    }
}

TEST(ShadeOfAnIconShowsWhatIsInItAndItsSilhouetteDoesNot) {
    // The clipboard of "Paste" at 20 pixels: its sheet, the board beside the sheet, and the sky
    // of the picture on the sheet. All three are opaque, so the silhouette is one blot there.
    constexpr int kSize = 20;
    const ToolbarIcon paste[] = {ToolbarIcon::Paste};
    const auto opacities = [](HIMAGELIST list) {
        const auto images = ImagesOf(list);
        const auto at = [&images](int x, int y) {
            return static_cast<int>(images.front()[static_cast<size_t>(y) * kSize + x] >> 24);
        };
        struct Opacities {
            int sheet;
            int board;
            int sky;
        };
        // The sky at the corner of the picture, where the aurora does not light it.
        return Opacities{at(10, 16), at(3, 10), at(6, 7)};
    };
    const win::UniqueImageList silhouettes =
        ui::CreateToolbarSilhouetteList(paste, kSize, RGB(112, 112, 112));
    const win::UniqueImageList shades =
        ui::CreateToolbarShadeList(paste, kSize, RGB(112, 112, 112));
    REQUIRE(silhouettes != nullptr && shades != nullptr);
    const auto blot = opacities(silhouettes.get());
    CHECK(blot.sheet == 255 && blot.board == 255 && blot.sky == 255);
    const auto shade = opacities(shades.get());
    // The sheet is nearly white, which is the lightest of the icon.
    CHECK(shade.sheet > 230);
    CHECK(shade.board < shade.sheet - 30);
    CHECK(shade.sky < shade.board - 30);
    CHECK(shade.sky >= 255 * 3 / 10);
}

TEST(EveryBuiltInIconIsUsed) {
    // Every icon has a picture of its own, and there are as many as built-in files.
    const std::vector<ToolbarIcon> icons = AllIcons();
    const win::UniqueImageList list = ui::CreateToolbarImageList(icons, 16);
    const auto images = ImagesOf(list.get());
    const std::set<std::vector<std::uint32_t>> distinct(images.begin(), images.end());
    CHECK(distinct.size() == icons.size());
    size_t files = 0;
    for (const std::wstring& name : test::BuiltInNames()) {
        files += name.starts_with(L"tool16_") ? 1 : 0;
    }
    CHECK(files == icons.size());
}

TEST(FileOfTheTestsShowsItsNoteAndStillHasTheIconOfTheProgram) {
    // The windows in these tests show the icon of the program, and Explorer shows the first one.
    const HMODULE tests = GetModuleHandleW(nullptr);
    const std::set<int> sizes{16, 20, 24, 32, 40, 48, 64, 256};
    const int note = test::FirstIcon(tests);
    CHECK(note != 0 && note != IDI_APP);
    CHECK(test::FrameSizes(tests, note) == sizes);
    CHECK(test::FrameSizes(tests, IDI_APP) == sizes);
}
