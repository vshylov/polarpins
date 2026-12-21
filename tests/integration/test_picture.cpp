// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/picture.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"

using namespace polarpins;
namespace gp = Gdiplus;

TEST(PictureWrapsItsPixelsForGdiplus) {
    core::PixelBuffer pixels = test::SolidPicture(4, 2, test::kBlue);
    pixels.pixels[0] = test::kRed;
    const render::Picture picture(std::move(pixels), 400, 200);
    CHECK(picture.hasPixels());
    CHECK_NEAR(picture.aspect(), 2.0, 1e-6);
    gp::Bitmap* bitmap = picture.bitmap();
    CHECK(bitmap->GetWidth() == 4 && bitmap->GetHeight() == 2);
    gp::Color color;
    CHECK(bitmap->GetPixel(0, 0, &color) == gp::Ok);
    CHECK(color.GetValue() == test::kRed);
    CHECK(bitmap->GetPixel(3, 1, &color) == gp::Ok);
    CHECK(color.GetValue() == test::kBlue);
}

TEST(PictureAsksForMoreDetailWhenGrown) {
    render::Picture picture(test::SolidPicture(100, 50, test::kRed), 400, 200);
    CHECK(!picture.NeedsPixelsFor(80));
    CHECK(!picture.NeedsPixelsFor(100));
    CHECK(picture.NeedsPixelsFor(101));
    // The whole picture is in memory: there is no more detail to get.
    picture.SetPixels(test::SolidPicture(400, 200, test::kRed));
    CHECK(!picture.NeedsPixelsFor(2000));
}

TEST(PictureWithoutPixelsNeedsThem) {
    render::Picture picture(test::SolidPicture(10, 10, test::kRed), 10, 10);
    picture.ReleasePixels();
    CHECK(!picture.hasPixels() && picture.bitmap() == nullptr);
    CHECK(picture.NeedsPixelsFor(1));
    CHECK_NEAR(picture.aspect(), 1.0, 1e-6);
    picture.SetPixels(core::PixelBuffer{});
    CHECK(!picture.hasPixels());
    const render::Picture empty(core::PixelBuffer{}, 30, 10);
    CHECK(!empty.hasPixels());
    CHECK_NEAR(empty.aspect(), 3.0, 1e-6);
}
