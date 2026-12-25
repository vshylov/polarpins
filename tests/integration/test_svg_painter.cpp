// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <cstdint>
#include <format>
#include <string>
#include <string_view>

#include "render/svg_painter.hpp"
#include "test_framework.hpp"

using namespace polarpins;

namespace {

constexpr std::uint32_t kRed = 0xFFFF0000u;
constexpr std::uint32_t kGreen = 0xFF00FF00u;

// A drawing of 16 by 16 units that has no size of its own, as those of the toolbar icons.
std::string Drawing(std::string_view shapes, std::string_view size = "") {
    return std::format(R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"{}>{}</svg>)",
                       size, shapes);
}

std::uint32_t At(const core::PixelBuffer& image, int x, int y) {
    return image.pixels[static_cast<size_t>(y) * image.width + x];
}

}  // namespace

TEST(SvgDrawingFillsTheSizeItIsDrawnAt) {
    // The left half of the drawing is red, so at 20 pixels ten columns are, to the last pixel.
    const render::SvgPainter painter;
    REQUIRE(painter.ok());
    const std::string half = Drawing(R"(<rect x="0" y="0" width="8" height="16" fill="#FF0000"/>)");
    for (const int size : {16, 20, 40}) {
        const core::PixelBuffer image = painter.Draw(half, size, size);
        REQUIRE(image.width == size && image.height == size);
        REQUIRE(image.pixels.size() == static_cast<size_t>(size) * size);
        for (const int y : {0, size / 2, size - 1}) {
            CHECK_EQ(At(image, 0, y), kRed);
            CHECK_EQ(At(image, size / 2 - 1, y), kRed);
            CHECK_EQ(At(image, size / 2, y), 0u);
            CHECK_EQ(At(image, size - 1, y), 0u);
        }
    }
}

TEST(SvgDrawingMayBeWiderThanHigh) {
    const render::SvgPainter painter;
    const core::PixelBuffer image =
        painter.Draw(Drawing(R"(<rect width="16" height="16" fill="#FF0000"/>)"), 12, 6);
    REQUIRE(image.width == 12 && image.height == 6);
    // The square of the drawing stays a square, in the middle of the wider picture.
    CHECK_EQ(At(image, 6, 3), kRed);
    CHECK_EQ(At(image, 0, 3), 0u);
    CHECK_EQ(At(image, 11, 3), 0u);
}

TEST(SvgDrawingHasPremultipliedPixels) {
    // White at half its opacity: every color is as large as the opacity, not 255.
    const render::SvgPainter painter;
    const core::PixelBuffer image = painter.Draw(
        Drawing(R"(<rect width="16" height="16" fill="#FFFFFF" fill-opacity="0.5"/>)"), 16, 16);
    REQUIRE(!image.empty());
    const std::uint32_t pixel = At(image, 8, 8);
    const std::uint32_t alpha = pixel >> 24;
    CHECK(alpha == 127 || alpha == 128);
    CHECK_EQ(pixel, alpha * 0x01010101u);
}

TEST(SvgDrawingKnowsWhatTheIconsAreMadeOf) {
    const render::SvgPainter painter;
    // A gradient in the units of the drawing along a straight stroke, which has no height for
    // a gradient in its own units.
    const std::string_view fadingStroke =
        R"svg(<defs><linearGradient id="f" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="16"
        y2="0"><stop offset="0" stop-color="#FF0000"/><stop offset="1" stop-color="#0000FF"/>
        </linearGradient></defs>
        <path d="M0,8 H16" fill="none" stroke="url(#f)" stroke-width="4"/>)svg";
    const core::PixelBuffer stroke = painter.Draw(Drawing(fadingStroke), 16, 16);
    REQUIRE(!stroke.empty());
    CHECK_EQ(At(stroke, 8, 2), 0u);
    CHECK(At(stroke, 0, 8) >> 24 == 0xFF && ((At(stroke, 0, 8) >> 16) & 0xFF) > 200);
    CHECK(At(stroke, 15, 8) >> 24 == 0xFF && (At(stroke, 15, 8) & 0xFF) > 200);

    // A group that is clipped, a rounded rectangle, and a shape that is turned over.
    const std::string_view clippedAndTurned =
        R"svg(<defs><clipPath id="c"><rect x="4" y="4" width="8" height="8"/></clipPath></defs>
        <g clip-path="url(#c)"><rect width="16" height="16" rx="3" ry="3" fill="#00FF00"/></g>
        <g transform="translate(16 0) scale(-1 1)">
        <rect x="0" y="0" width="2" height="2" fill="#FF0000"/></g>)svg";
    const core::PixelBuffer clipped = painter.Draw(Drawing(clippedAndTurned), 16, 16);
    REQUIRE(!clipped.empty());
    CHECK_EQ(At(clipped, 8, 8), kGreen);
    CHECK_EQ(At(clipped, 4, 4), kGreen);
    CHECK_EQ(At(clipped, 3, 8), 0u);
    CHECK_EQ(At(clipped, 15, 0), kRed);
    CHECK_EQ(At(clipped, 0, 0), 0u);
}

TEST(SvgDrawingWithASizeOfItsOwnDoesNotFillAnother) {
    // Why the drawings of the icons have a viewBox only: this one stays 16 pixels wide.
    const render::SvgPainter painter;
    const core::PixelBuffer image = painter.Draw(
        Drawing(R"(<rect width="16" height="16" fill="#FF0000"/>)", R"( width="16" height="16")"),
        32, 32);
    REQUIRE(image.width == 32 && image.height == 32);
    CHECK_EQ(At(image, 8, 8), kRed);
    CHECK_EQ(At(image, 24, 24), 0u);
}

TEST(SvgThatCannotBeDrawnGivesNoPicture) {
    const render::SvgPainter painter;
    const std::string drawing = Drawing(R"(<rect width="16" height="16" fill="#FF0000"/>)");
    CHECK(painter.Draw("this is no drawing", 16, 16).empty());
    CHECK(painter.Draw("<svg", 16, 16).empty());
    CHECK(painter.Draw("", 16, 16).empty());
    CHECK(painter.Draw(drawing, 0, 16).empty());
    CHECK(painter.Draw(drawing, 16, -1).empty());
    CHECK(painter.Draw(drawing, 5000, 16).empty());
    CHECK(!painter.Draw(drawing, 16, 16).empty());
}
