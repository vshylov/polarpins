// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/pixel_buffer.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;

namespace {

// 1 2 3
// 4 5 6
PixelBuffer Sample() {
    return {3, 2, {1, 2, 3, 4, 5, 6}};
}

bool Is(const PixelBuffer& image, int width, int height, std::vector<std::uint32_t> pixels) {
    return image.width == width && image.height == height && image.pixels == pixels;
}

}  // namespace

TEST(OrientationNormalKeepsImage) {
    CHECK(Is(ApplyExifOrientation(Sample(), 1), 3, 2, {1, 2, 3, 4, 5, 6}));
    CHECK(Is(ApplyExifOrientation(Sample(), 0), 3, 2, {1, 2, 3, 4, 5, 6}));
    CHECK(Is(ApplyExifOrientation(Sample(), 9), 3, 2, {1, 2, 3, 4, 5, 6}));
}

TEST(OrientationMirrorHorizontal) {
    CHECK(Is(ApplyExifOrientation(Sample(), 2), 3, 2, {3, 2, 1, 6, 5, 4}));
}

TEST(OrientationRotate180) {
    CHECK(Is(ApplyExifOrientation(Sample(), 3), 3, 2, {6, 5, 4, 3, 2, 1}));
}

TEST(OrientationMirrorVertical) {
    CHECK(Is(ApplyExifOrientation(Sample(), 4), 3, 2, {4, 5, 6, 1, 2, 3}));
}

TEST(OrientationTranspose) {
    CHECK(Is(ApplyExifOrientation(Sample(), 5), 2, 3, {1, 4, 2, 5, 3, 6}));
}

TEST(OrientationRotate90Clockwise) {
    CHECK(Is(ApplyExifOrientation(Sample(), 6), 2, 3, {4, 1, 5, 2, 6, 3}));
}

TEST(OrientationTransverse) {
    CHECK(Is(ApplyExifOrientation(Sample(), 7), 2, 3, {6, 3, 5, 2, 4, 1}));
}

TEST(OrientationRotate270Clockwise) {
    CHECK(Is(ApplyExifOrientation(Sample(), 8), 2, 3, {3, 6, 2, 5, 1, 4}));
}

TEST(OrientationSwapFlag) {
    CHECK(!OrientationSwapsSides(1));
    CHECK(!OrientationSwapsSides(4));
    CHECK(OrientationSwapsSides(5));
    CHECK(OrientationSwapsSides(8));
}

TEST(EmptyCropMeansWholeImage) {
    CHECK((ResolveCrop(100, 50, CropRatio{}) == PixelRect{0, 0, 100, 50}));
    CHECK(Is(CropPixels(Sample(), CropRatio{}), 3, 2, {1, 2, 3, 4, 5, 6}));
}

TEST(CropByRatio) {
    CHECK((ResolveCrop(100, 50, CropRatio{0.25f, 0.2f, 0.5f, 0.6f}) == PixelRect{25, 10, 50, 30}));
}

TEST(CropCutsPixels) {
    const CropRatio crop{1.0f / 3 + 0.01f, 0, 2.0f / 3, 1.0f};
    CHECK(Is(CropPixels(Sample(), crop), 2, 2, {2, 3, 5, 6}));
}

TEST(CropStaysInsideImage) {
    const PixelRect rect = ResolveCrop(100, 50, CropRatio{0.9f, 0.9f, 5.0f, 5.0f});
    CHECK(rect.x + rect.width <= 100);
    CHECK(rect.y + rect.height <= 50);
    const PixelRect edge = ResolveCrop(100, 50, CropRatio{2.0f, 2.0f, 0.001f, 0.001f});
    CHECK(edge.width >= 1 && edge.height >= 1);
    CHECK(edge.x + edge.width <= 100 && edge.y + edge.height <= 50);
}

// WIC and GDI are told in 32 bits how many bytes a picture takes. Counted in 32 bits, the
// 2^32 bytes of 2^30 pixels came to none.
TEST(BytesOfRowsAreCountedOnlyIf32BitsHoldThem) {
    CHECK(BytesOfRows(12, 3) == std::uint32_t{36});
    CHECK(BytesOfRows(0, 3) == std::uint32_t{0});
    CHECK(BytesOfRows(12, 0) == std::uint32_t{0});
    // A picture of 32768 by 32767 pixels, and one of a row more.
    CHECK(BytesOfRows(4 * 32768, 32767) == std::uint32_t{4294836224});
    CHECK(BytesOfRows(4 * 32768, 32768) == std::nullopt);
    CHECK(BytesOfRows(0xFFFFFFFF, 1) == std::uint32_t{0xFFFFFFFF});
    CHECK(BytesOfRows(1, 0xFFFFFFFF) == std::uint32_t{0xFFFFFFFF});
    CHECK(BytesOfRows(0x100000000, 1) == std::nullopt);
    CHECK(BytesOfRows(1, 0x100000000) == std::nullopt);
    CHECK(BytesOfRows(0x100000000, 0) == std::nullopt);
    // Numbers whose product 64 bits do not hold either: it would come to 0 and to 4.
    CHECK(BytesOfRows(0x100000000, 0x100000000) == std::nullopt);
    CHECK(BytesOfRows(0x8000000000000001, 4) == std::nullopt);
}

TEST(SupportedPictureNames) {
    CHECK(IsSupportedPictureName(L"C:\\photos\\Summer.JPG"));
    CHECK(IsSupportedPictureName(L"a.jpeg"));
    CHECK(IsSupportedPictureName(L"a.b.png"));
    CHECK(IsSupportedPictureName(L"scan.tiff"));
    CHECK(IsSupportedPictureName(L"new.webp"));
    CHECK(!IsSupportedPictureName(L"notes.txt"));
    CHECK(!IsSupportedPictureName(L"noextension"));
    CHECK(!IsSupportedPictureName(L"archive.jpg.zip"));
    CHECK(!IsSupportedPictureName(L"C:\\photos.jpg\\readme"));
    CHECK(!IsSupportedPictureName(L"almost.jp"));
    CHECK(!IsSupportedPictureName(L"trailing."));
}

TEST(EveryPatternOfEveryFormatIsSupported) {
    for (const PictureFormat& format : PictureFormats()) {
        CHECK(!format.name.empty());
        std::wstring_view rest = format.patterns;
        CHECK(!rest.empty());
        while (!rest.empty()) {
            const size_t end = std::min(rest.find(L';'), rest.size());
            const std::wstring pattern(rest.substr(0, end));
            CHECK_FOR(pattern.starts_with(L"*.") && pattern.size() > 2, pattern);
            CHECK_FOR(IsSupportedPictureName(L"photo" + pattern.substr(1)), pattern);
            std::wstring upper = L"PHOTO" + pattern.substr(1);
            for (wchar_t& c : upper) {
                c = static_cast<wchar_t>(towupper(c));
            }
            CHECK_FOR(IsSupportedPictureName(upper), upper);
            rest.remove_prefix(std::min(end + 1, rest.size()));
        }
    }
}

TEST(AllPicturePatternsJoinTheFormatsInTheirOrder) {
    CHECK(AllPicturePatterns() ==
          L"*.jpg;*.jpeg;*.jpe;*.jfif;*.bmp;*.dib;*.png;*.gif;*.tif;*.tiff;*.webp;*.heic;*.heif");
    CHECK(PictureFormats().size() == 7);
    CHECK(PictureFormats().front().name == L"JPEG");
}
