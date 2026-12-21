// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cstring>
#include <format>
#include <optional>
#include <string>

#include "core/photo_layout.hpp"
#include "render/photo_renderer.hpp"
#include "render/picture.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/shade_wall.hpp"
#include "win/layer_bitmap.hpp"

using namespace polarpins;

namespace {

// The wall's constant alpha, as in shade_wall.cpp.
constexpr int kShadeAlpha = 128;

core::PixelBuffer Copy(const win::LayerBitmap& layer) {
    core::PixelBuffer pixels = test::SolidPicture(layer.width(), layer.height(), 0);
    std::memcpy(pixels.pixels.data(), layer.bits(), pixels.pixels.size() * 4);
    return pixels;
}

struct Edge {
    int lightPixels = 0;  // of the photo, brighter than the dimmed middle of its frame
    int halo = 0;         // the most the wall darkens the desktop beside the photo
};

// A white photo under the wall, as the photo window and the wall draw them.
Edge DimmedEdge(const core::PhotoStyle& style, float scale, float angle, bool showGrip) {
    core::PhotoPlacement placement;
    placement.centerX = 400.3;
    placement.centerY = 300.6;
    placement.sideLength = 120;
    placement.angle = angle;
    const core::PhotoLayout layout = core::ComputePhotoLayout(placement, style, 1.0f, scale);

    win::LayerBitmap photoLayer;
    CHECK(photoLayer.Resize(layout.width, layout.height));
    const auto white = test::SolidPicture(200, 200, test::kWhite);
    const render::Picture picture(white, white.width, white.height);
    render::RenderPhoto(photoLayer, layout, style, *picture.bitmap(), angle,
                        showGrip ? std::optional(render::Grip{}) : std::nullopt);
    const core::PixelBuffer photo = Copy(photoLayer);

    win::LayerBitmap wallLayer;
    CHECK(wallLayer.Resize(layout.width, layout.height));
    const ui::ShadeShape shape = ui::ShadeShapeOf(layout, style, angle, showGrip);
    ui::PaintShade(wallLayer, POINT{layout.originX, layout.originY}, {&shape, 1});
    const core::PixelBuffer wall = Copy(wallLayer);

    Edge edge;
    for (size_t i = 0; i < photo.pixels.size(); ++i) {
        const std::uint32_t pixel = photo.pixels[i];
        const int cover = test::Channel(wall.pixels[i], 3) * kShadeAlpha / 255;
        // On a black desktop a white frame dimmed by half is 128.
        const int color =
            std::max({test::Channel(pixel, 0), test::Channel(pixel, 1), test::Channel(pixel, 2)});
        if (color * (255 - cover) / 255 > 140) {
            ++edge.lightPixels;
        }
        // On a white desktop, the part of it that shows through the photo.
        edge.halo = std::max(edge.halo, (255 - test::Channel(pixel, 3)) * cover / 255);
    }
    return edge;
}

}  // namespace

// The frame reaches a logical pixel outside the photo, so the wall has to as
// well, or a dimmed photo keeps a light outline at 200%.
TEST(ShadeCoversTheEdgesOfThePhotoAtEveryScale) {
    core::PhotoStyle framed;
    framed.background = core::Color{255, 255, 255, 255};
    framed.shadowWidth = 0;
    core::PhotoStyle frameless = framed;
    frameless.frameWidth = 0;
    for (const float scale : {1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f, 3.0f}) {
        for (const float angle : {0.0f, 13.7f, 45.0f}) {
            for (const bool showGrip : {false, true}) {
                for (const core::PhotoStyle* style : {&framed, &frameless}) {
                    const Edge edge = DimmedEdge(*style, scale, angle, showGrip);
                    const std::wstring what =
                        std::format(L"{}% at {} degrees, {}, {}", scale * 100, angle,
                                    style == &framed ? L"framed" : L"frameless",
                                    showGrip ? L"grip" : L"no grip");
                    // A light outline is hundreds of pixels, and so is a grip
                    // left bright. A single smoothed pixel where the grip
                    // crosses the edge may be a little lighter.
                    CHECK_FOR(edge.lightPixels <= 2, what);
                    // Nor is the wall wider than the frame. Without a frame the
                    // picture fades out inside its edge, so a hairline remains.
                    if (style == &framed) {
                        CHECK_FOR(edge.halo < 64, what);
                    }
                }
            }
        }
    }
}
