// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "app/resource.hpp"
#include "built_in_files.hpp"
#include "icon_checks.hpp"
#include "render/image_codec.hpp"
#include "test_framework.hpp"
#include "ui/toolkit/fugue_icons.hpp"
#include "win/content.hpp"

using namespace polarpins;
using ui::FugueIcon;

namespace {

std::vector<FugueIcon> AllIcons() {
    std::vector<FugueIcon> icons;
    for (int i = static_cast<int>(FugueIcon::FolderOpenSlide);
         i <= static_cast<int>(FugueIcon::Page); ++i) {
        icons.push_back(static_cast<FugueIcon>(i));
    }
    return icons;
}

// The pixels of every image in the list, premultiplied BGRA.
std::vector<std::vector<std::uint32_t>> ImagesOf(HIMAGELIST list) {
    std::vector<std::vector<std::uint32_t>> images;
    const int count = ImageList_GetImageCount(list);
    for (int i = 0; i < count; ++i) {
        IMAGEINFO info{};
        BITMAP bitmap{};
        if (!ImageList_GetImageInfo(list, i, &info) ||
            !GetObjectW(info.hbmImage, sizeof(bitmap), &bitmap)) {
            images.emplace_back();
            continue;
        }
        BITMAPINFO format{};
        format.bmiHeader.biSize = sizeof(format.bmiHeader);
        format.bmiHeader.biWidth = bitmap.bmWidth;
        format.bmiHeader.biHeight = -bitmap.bmHeight;
        format.bmiHeader.biPlanes = 1;
        format.bmiHeader.biBitCount = 32;
        format.bmiHeader.biCompression = BI_RGB;
        std::vector<std::uint32_t> all(static_cast<size_t>(bitmap.bmWidth) * bitmap.bmHeight);
        const HDC dc = GetDC(nullptr);
        GetDIBits(dc, info.hbmImage, 0, static_cast<UINT>(bitmap.bmHeight), all.data(), &format,
                  DIB_RGB_COLORS);
        ReleaseDC(nullptr, dc);
        std::vector<std::uint32_t> image;
        for (LONG y = info.rcImage.top; y < info.rcImage.bottom; ++y) {
            for (LONG x = info.rcImage.left; x < info.rcImage.right; ++x) {
                image.push_back(all[static_cast<size_t>(y) * bitmap.bmWidth + x]);
            }
        }
        images.push_back(std::move(image));
    }
    return images;
}

int VisiblePixels(const std::vector<std::uint32_t>& image) {
    int count = 0;
    for (const std::uint32_t pixel : image) {
        count += (pixel >> 24) >= 64 ? 1 : 0;
    }
    return count;
}

}  // namespace

TEST(FugueIconsComeInBothSizes) {
    std::set<std::wstring> small16;
    std::set<std::wstring> large32;
    render::ImageCodec codec;
    for (const std::wstring& name : test::BuiltInNames()) {
        if (name.starts_with(L"fugue16_")) {
            small16.insert(name.substr(8));
            const core::PixelBuffer image = codec.DecodeBytes(*win::FindContent(name));
            CHECK_FOR(image.width == 16 && image.height == 16, name);
        } else if (name.starts_with(L"fugue32_")) {
            large32.insert(name.substr(8));
            const core::PixelBuffer image = codec.DecodeBytes(*win::FindContent(name));
            CHECK_FOR(image.width == 32 && image.height == 32, name);
        }
    }
    CHECK(!small16.empty());
    CHECK(small16 == large32);
}

TEST(EveryToolbarIconIsDrawn) {
    const std::vector<FugueIcon> icons = AllIcons();
    for (const int size : {16, 20, 24, 32, 40}) {
        for (const bool silhouette : {false, true}) {
            const win::UniqueImageList list =
                silhouette ? ui::CreateFugueSilhouetteList(icons, size, RGB(255, 255, 255))
                           : ui::CreateFugueImageList(icons, size);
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

TEST(EveryBuiltInIconIsUsed) {
    // Every icon has a picture of its own, and there are as many as built-in files.
    const std::vector<FugueIcon> icons = AllIcons();
    const win::UniqueImageList list = ui::CreateFugueImageList(icons, 16);
    const auto images = ImagesOf(list.get());
    const std::set<std::vector<std::uint32_t>> distinct(images.begin(), images.end());
    CHECK(distinct.size() == icons.size());
    size_t files = 0;
    for (const std::wstring& name : test::BuiltInNames()) {
        files += name.starts_with(L"fugue16_") ? 1 : 0;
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
