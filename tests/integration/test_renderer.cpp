// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <format>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/photo_layout.hpp"
#include "core/photo_style.hpp"
#include "render/caption_outline.hpp"
#include "render/photo_renderer.hpp"
#include "render/picture.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/layer_bitmap.hpp"

using namespace polarpins;

namespace {

struct Rendered {
    core::PhotoLayout layout;
    core::PixelBuffer pixels;

    std::uint32_t At(float x, float y) const {
        return test::PixelAt(pixels, static_cast<int>(std::floor(x)),
                             static_cast<int>(std::floor(y)));
    }
};

// The dot of a grip, premultiplied BGRA: the blue of the dialogs' sliders.
constexpr std::uint32_t kAccent = 0xFF005FB8;

// Draws a photo of 200 logical pixels, at 100% scale unless another is given, as a
// photo window would.
Rendered Render(const core::PhotoStyle& style, const core::PixelBuffer& picture, float angle = 0,
                const std::optional<render::Grip>& grip = std::nullopt, float scale = 1.0f) {
    core::PhotoPlacement placement;
    placement.centerX = 400;
    placement.centerY = 300;
    placement.sideLength = 200;
    placement.angle = angle;
    const float aspect = static_cast<float>(picture.width) / static_cast<float>(picture.height);
    Rendered result;
    result.layout = core::ComputePhotoLayout(placement, style, aspect, scale);
    win::LayerBitmap layer;
    CHECK(layer.Resize(result.layout.width, result.layout.height));
    const render::Picture source(picture, picture.width, picture.height);
    render::RenderPhoto(layer, result.layout, style, *source.bitmap(), angle, grip);
    result.pixels = test::SolidPicture(layer.width(), layer.height(), 0);
    std::memcpy(result.pixels.pixels.data(), layer.bits(), result.pixels.pixels.size() * 4);
    return result;
}

bool IsGray(std::uint32_t pixel, int low, int high) {
    const int r = test::Channel(pixel, 2);
    const int g = test::Channel(pixel, 1);
    const int b = test::Channel(pixel, 0);
    return test::Channel(pixel, 3) == 255 && r >= low && r <= high && std::abs(r - g) <= 3 &&
           std::abs(g - b) <= 3;
}

// The grip's disc as it lies in the layer of a turned photo.
core::PointF KnobOf(const Rendered& rendered, float angle) {
    return core::RotatePoint(angle, rendered.layout.gripPoint, rendered.layout.center);
}

int CountAccentPixels(const Rendered& rendered) {
    int count = 0;
    for (const std::uint32_t pixel : rendered.pixels.pixels) {
        count += test::CloseTo(pixel, kAccent, 8);
    }
    return count;
}

render::Grip GripIn(render::HandleState state) {
    render::Grip grip;
    grip.state = state;
    return grip;
}

// The pixels of a rectangle whose red, green and blue the predicate wants.
template <typename Wanted>
int CountPixelsIn(const Rendered& rendered, const core::RectF& rect, Wanted wanted) {
    int count = 0;
    for (int y = static_cast<int>(rect.y); y < static_cast<int>(rect.bottom()); ++y) {
        for (int x = static_cast<int>(rect.x); x < static_cast<int>(rect.right()); ++x) {
            const std::uint32_t pixel = test::PixelAt(rendered.pixels, x, y);
            count +=
                wanted(test::Channel(pixel, 2), test::Channel(pixel, 1), test::Channel(pixel, 0))
                    ? 1
                    : 0;
        }
    }
    return count;
}

bool IsDark(int r, int, int) {
    return r < 100;
}

int CountDarkPixels(const Rendered& rendered, const core::RectF& rect) {
    return CountPixelsIn(rendered, rect, IsDark);
}

// How much black lies on the light frame, in whole pixels. Thin strokes have
// few pixels that are all dark, so their count says little about weight.
double InkIn(const Rendered& rendered, const core::RectF& rect) {
    double ink = 0;
    for (int y = static_cast<int>(rect.y); y < static_cast<int>(rect.bottom()); ++y) {
        for (int x = static_cast<int>(rect.x); x < static_cast<int>(rect.right()); ++x) {
            const int red = test::Channel(test::PixelAt(rendered.pixels, x, y), 2);
            ink += red < 200 ? (255 - red) / 255.0 : 0;
        }
    }
    return ink;
}

// A text from code points, so that the source says which ones it holds.
std::wstring Text(std::initializer_list<char32_t> points) {
    std::wstring text;
    for (char32_t point : points) {
        if (point >= 0x10000) {
            point -= 0x10000;
            text += static_cast<wchar_t>(0xD800 + (point >> 10));
            text += static_cast<wchar_t>(0xDC00 + (point & 0x3FF));
        } else {
            text += static_cast<wchar_t>(point);
        }
    }
    return text;
}

// Where the dark pixels of a caption are, and the rows that are dark from its
// left end to its right, as a line under or through the whole caption is.
struct CaptionInk {
    int top = -1;
    int bottom = -1;
    std::vector<int> fullRows;
};

CaptionInk InkOf(const Rendered& rendered) {
    const core::RectF& area = rendered.layout.textRect;
    const auto dark = [&](int x, int y) {
        return IsDark(test::Channel(test::PixelAt(rendered.pixels, x, y), 2), 0, 0);
    };
    int left = -1;
    int right = -1;
    CaptionInk ink;
    for (int y = static_cast<int>(area.y); y < static_cast<int>(area.bottom()); ++y) {
        for (int x = static_cast<int>(area.x); x < static_cast<int>(area.right()); ++x) {
            if (dark(x, y)) {
                ink.top = ink.top < 0 ? y : ink.top;
                ink.bottom = y;
                left = left < 0 ? x : std::min(left, x);
                right = std::max(right, x);
            }
        }
    }
    for (int y = ink.top; y >= 0 && y <= ink.bottom; ++y) {
        int light = 0;
        for (int x = left + 1; x < right; ++x) {
            light += dark(x, y) ? 0 : 1;
        }
        if (light <= 2) {
            ink.fullRows.push_back(y);
        }
    }
    return ink;
}

// A path filled black on white, scaled to a height and moved to the corner, as
// the darkness of each pixel. The width is that of the bitmap.
std::vector<std::uint8_t> Filled(const Gdiplus::GraphicsPath& source, float height, int& width) {
    std::unique_ptr<Gdiplus::GraphicsPath> path(source.Clone());
    Gdiplus::RectF bounds;
    path->GetBounds(&bounds);
    const float ratio = height / bounds.Height;
    Gdiplus::Matrix matrix;
    matrix.Scale(ratio, ratio);
    matrix.Translate(2 / ratio - bounds.X, 2 / ratio - bounds.Y);
    path->Transform(&matrix);
    width = static_cast<int>(std::ceil(bounds.Width * ratio)) + 4;
    const int rows = static_cast<int>(std::ceil(height)) + 4;
    Gdiplus::Bitmap bitmap(width, rows, PixelFormat32bppARGB);
    Gdiplus::Graphics graphics(&bitmap);
    graphics.Clear(Gdiplus::Color(255, 255, 255, 255));
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    const Gdiplus::SolidBrush black(Gdiplus::Color(255, 0, 0, 0));
    graphics.FillPath(&black, path.get());
    std::vector<std::uint8_t> ink(static_cast<size_t>(width) * rows);
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < width; ++x) {
            Gdiplus::Color color;
            bitmap.GetPixel(x, y, &color);
            ink[static_cast<size_t>(y) * width + x] = static_cast<std::uint8_t>(255 - color.GetR());
        }
    }
    return ink;
}

}  // namespace

TEST(PhotoShowsThePictureInItsFrame) {
    const core::PhotoStyle style;
    const Rendered photo = Render(style, test::SolidPicture(100, 100, test::kRed));
    const core::PhotoLayout& layout = photo.layout;
    CHECK(photo.pixels.width == layout.width && photo.pixels.height == layout.height);
    CHECK(test::CloseTo(
        photo.At(layout.center.x, layout.pictureRect.y + layout.pictureRect.height / 2), test::kRed,
        2));
    // The frame is the light gray of the default style, with a gradient and a pattern.
    const float frameX = (layout.backgroundRect.x + layout.pictureRect.x) / 2;
    CHECK(IsGray(photo.At(frameX, layout.center.y), 215, 250));
    const float captionY = layout.textRect.y + layout.textRect.height / 2;
    CHECK(IsGray(photo.At(layout.center.x, captionY), 215, 250));
}

TEST(PhotoCastsAShadowAndLeavesTheRestClear) {
    const Rendered photo = Render(core::PhotoStyle{}, test::SolidPicture(100, 100, test::kRed));
    const core::PhotoLayout& layout = photo.layout;
    CHECK(test::PixelAt(photo.pixels, 0, 0) == test::kClear);
    CHECK(test::PixelAt(photo.pixels, layout.width - 1, 0) == test::kClear);
    // Between the frame and the edge of the shadow, the black shadow shows through.
    const std::uint32_t shadow = photo.At(
        layout.center.x, (layout.backgroundRect.bottom() + layout.shadowRect.bottom()) / 2);
    const int alpha = test::Channel(shadow, 3);
    CHECK(alpha > 0 && alpha < 128);
    CHECK(test::Channel(shadow, 2) == 0 && test::Channel(shadow, 1) == 0);
}

// The edge of a frame is a dark line with a light one inside it. Each is half a
// logical pixel wide, so where the two fell inside a pixel decided what was left
// of them: an upright photo had its light line on two sides, on all or on none,
// and that changed with the width of the shadow, which moved the photo by half
// a pixel at a time.
TEST(UprightFrameHasTheSameEdgeOnEverySideWhateverTheShadow) {
    const auto picture = test::SolidPicture(150, 100, test::kRed);
    for (const float scale : {1.0f, 1.25f, 2.0f}) {
        for (int shadow = core::kMinShadowWidth; shadow <= core::kMaxShadowWidth; ++shadow) {
            core::PhotoStyle style;
            style.shadowWidth = shadow;
            const Rendered photo = Render(style, picture, 0, std::nullopt, scale);
            const core::RectF& paper = photo.layout.backgroundRect;
            const float line = core::kFrameEdge * scale / 2;
            // From the first pixel of the light line to one that the frame fills.
            // The pattern of the paper begins further inside.
            const float inside = std::ceil(line) + 1;
            const float middleX = paper.x + paper.width / 5;  // beside the caption
            const float middleY = photo.layout.center.y;
            struct Side {
                const wchar_t* name;
                float x;
                float y;
                float dx;
                float dy;
            };
            const Side sides[] = {
                {L"left", paper.x - line + 0.5f, middleY, 1, 0},
                {L"right", paper.right() + line - 0.5f, middleY, -1, 0},
                {L"top", middleX, paper.y - line + 0.5f, 0, 1},
                {L"bottom", middleX, paper.bottom() + line - 0.5f, 0, -1},
            };
            for (const Side& side : sides) {
                const std::wstring what =
                    std::format(L"scale {}, shadow {}, {}", scale, shadow, side.name);
                const std::uint32_t light = photo.At(side.x, side.y);
                const std::uint32_t frame =
                    photo.At(side.x + side.dx * inside, side.y + side.dy * inside);
                const std::uint32_t dark = photo.At(side.x - side.dx, side.y - side.dy);
                CHECK_FOR(test::Channel(light, 3) == 255 && test::Channel(frame, 3) == 255, what);
                CHECK_FOR(test::Channel(light, 1) >= test::Channel(frame, 1) + 5, what);
                // Outside it, the dark line covers half a pixel or more.
                CHECK_FOR(test::Channel(dark, 3) >= 110, what);
            }
        }
    }
}

// A wider shadow once took its room from the photo, which grew smaller. Now
// the photo keeps every pixel, and only the shadow around it changes.
TEST(ShadowChangesNoPixelOfThePhoto) {
    const auto picture = test::SplitPicture(150, 100, test::kBlue, test::kRed);
    core::PhotoStyle style;
    style.text = L"Hi";
    for (const float scale : {1.0f, 1.25f}) {
        for (const float angle : {0.0f, 20.0f}) {
            style.shadowWidth = core::kMinShadowWidth;
            const Rendered narrow = Render(style, picture, angle, std::nullopt, scale);
            // What lies well inside the photo, as it is before it is turned.
            const core::RectF inner = core::Inflated(narrow.layout.backgroundRect, -3 * scale);
            for (const int shadow : {2, 5, core::kMaxShadowWidth}) {
                style.shadowWidth = shadow;
                const Rendered wide = Render(style, picture, angle, std::nullopt, scale);
                const int shiftX = narrow.layout.originX - wide.layout.originX;
                const int shiftY = narrow.layout.originY - wide.layout.originY;
                int compared = 0;
                int changed = 0;
                for (int y = 0; y < narrow.pixels.height; ++y) {
                    for (int x = 0; x < narrow.pixels.width; ++x) {
                        const core::PointF point = core::RotatePoint(
                            -angle, {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f},
                            narrow.layout.center);
                        if (point.x < inner.x || point.x > inner.right() || point.y < inner.y ||
                            point.y > inner.bottom()) {
                            continue;
                        }
                        ++compared;
                        changed +=
                            !test::CloseTo(test::PixelAt(narrow.pixels, x, y),
                                           test::PixelAt(wide.pixels, x + shiftX, y + shiftY), 3);
                    }
                }
                const std::wstring what =
                    std::format(L"scale {}, angle {}, shadow {}", scale, angle, shadow);
                CHECK_FOR(compared > 10000, what);
                CHECK_FOR(changed == 0, what);
                // The shadow itself has grown: the window holds more of it.
                CHECK_FOR(wide.layout.width > narrow.layout.width, what);
            }
        }
    }
}

TEST(EditedPhotoShowsItsGrip) {
    const core::PhotoStyle style;
    const auto picture = test::SolidPicture(100, 100, test::kRed);
    const Rendered editing = Render(style, picture, 0, render::Grip{});
    const core::PhotoLayout& layout = editing.layout;
    // A light disc with a dot in the accent color on the edge of the photo,
    // a small light one in its center, and a light line between them.
    const core::PointF knob = layout.gripPoint;
    CHECK(test::CloseTo(editing.At(knob.x, knob.y), kAccent, 8));
    CHECK(test::CloseTo(editing.At(knob.x, knob.y - layout.gripRadius * 0.85f), test::kWhite, 8));
    CHECK(test::CloseTo(editing.At(layout.center.x, layout.center.y), test::kWhite, 8));
    // The line is thinner than two pixels, so no pixel of it has to be all white.
    const float halfway = (layout.center.x + knob.x) / 2;
    int lightest = 0;
    for (const float dy : {-1.0f, 0.0f, 1.0f}) {
        lightest = std::max(lightest, test::Channel(editing.At(halfway, layout.center.y + dy), 1));
    }
    CHECK(lightest > 150);
    CHECK(test::Channel(editing.At(halfway, layout.center.y + 6), 1) == 0);  // the red picture
    // While editing, the frame is plain: no gradient and no pattern.
    const float frameX = (layout.backgroundRect.x + layout.pictureRect.x) / 2;
    CHECK(editing.At(frameX, layout.center.y) == 0xFFEBEBEB);

    const Rendered shown = Render(style, picture, 0);
    CHECK(CountAccentPixels(shown) == 0);
    CHECK(test::CloseTo(shown.At(layout.center.x, layout.center.y), test::kRed, 2));
}

// As the thumb of a slider does in the dialogs.
TEST(GripDotGrowsUnderThePointerAndShrinksWhileHeld) {
    const auto picture = test::SolidPicture(100, 100, test::kRed);
    const core::PhotoStyle style;
    const int idle =
        CountAccentPixels(Render(style, picture, 30, GripIn(render::HandleState::Idle)));
    const int hot = CountAccentPixels(Render(style, picture, 30, GripIn(render::HandleState::Hot)));
    const int dragged =
        CountAccentPixels(Render(style, picture, 30, GripIn(render::HandleState::Dragged)));
    CHECK(dragged > 20);
    CHECK(idle > dragged * 5 / 4);
    CHECK(hot > idle * 5 / 4);
    // The disc itself stays as it is.
    const Rendered held = Render(style, picture, 30, GripIn(render::HandleState::Dragged));
    const core::PointF knob = KnobOf(held, 30);
    CHECK(test::CloseTo(held.At(knob.x, knob.y - held.layout.gripRadius * 0.85f), test::kWhite, 8));
}

// With no shadow of the photo's own, the grip's disc touches the edge of what
// the photo itself needs of the window. The rim and the shadow of the grip
// reach further, and the window's edge must not cut them.
TEST(GripIsDrawnWholeWhereverThePhotoPutsIt) {
    core::PhotoStyle style;
    style.shadowWidth = 0;
    const auto picture = test::SolidPicture(100, 100, test::kRed);
    for (const float angle : {0.0f, 90.0f, 180.0f, 270.0f, 33.0f}) {
        const Rendered photo = Render(style, picture, angle, render::Grip{});
        const std::wstring what = std::format(L"{} degrees", angle);
        int cut = 0;
        for (int x = 0; x < photo.pixels.width; ++x) {
            cut += test::Channel(test::PixelAt(photo.pixels, x, 0), 3) > 3;
            cut += test::Channel(test::PixelAt(photo.pixels, x, photo.pixels.height - 1), 3) > 3;
        }
        for (int y = 0; y < photo.pixels.height; ++y) {
            cut += test::Channel(test::PixelAt(photo.pixels, 0, y), 3) > 3;
            cut += test::Channel(test::PixelAt(photo.pixels, photo.pixels.width - 1, y), 3) > 3;
        }
        CHECK_FOR(cut == 0, what);

        // The shadow falls down the screen however the photo is turned. On
        // the side of the grip that looks away from the photo nothing else is
        // drawn: to the right of it at 0 degrees, to the left at 180.
        if (angle == 0 || angle == 180) {
            const core::PointF knob = KnobOf(photo, angle);
            const float out = angle == 0 ? 1.0f : -1.0f;
            const float reach = photo.layout.gripRadius + 2.5f;
            const float aside = knob.x + out * reach * 0.6f;
            const int below = test::Channel(photo.At(aside, knob.y + reach * 0.8f), 3);
            const int above = test::Channel(photo.At(aside, knob.y - reach * 0.8f), 3);
            CHECK_FOR(below > above + 10, what);
        }
    }
}

TEST(TurnedPhotoTurnsThePicture) {
    const auto picture = test::SplitPicture(100, 100, test::kBlue, test::kRed);
    const Rendered upright = Render(core::PhotoStyle{}, picture, 0);
    const Rendered upsideDown = Render(core::PhotoStyle{}, picture, 180);
    const core::RectF& rect = upright.layout.pictureRect;
    const float y = rect.y + rect.height / 2;
    const float left = rect.x + rect.width / 4;
    const float right = rect.right() - rect.width / 4;
    CHECK(test::CloseTo(upright.At(left, y), test::kBlue, 2));
    CHECK(test::CloseTo(upright.At(right, y), test::kRed, 2));

    // Turned around the center of the photo: a point moves to the opposite side of it.
    const core::PointF center = upsideDown.layout.center;
    const auto opposite = [&](float x, float y0) {
        return upsideDown.At(2 * center.x - x, 2 * center.y - y0);
    };
    CHECK(test::CloseTo(opposite(left, y), test::kBlue, 2));
    CHECK(test::CloseTo(opposite(right, y), test::kRed, 2));
}

TEST(CaptionIsDrawnInTheTextArea) {
    core::PhotoStyle style;
    const auto picture = test::SolidPicture(100, 100, test::kRed);
    const Rendered blank = Render(style, picture);
    CHECK(CountDarkPixels(blank, blank.layout.textRect) == 0);

    // A short caption fills the height of the text area, not its width.
    style.text = L"Hi";
    const core::RectF area = blank.layout.textRect;
    core::RectF leftEnd = area;
    leftEnd.width *= 0.3f;
    core::RectF rightEnd = leftEnd;
    rightEnd.x = area.right() - rightEnd.width;

    const Rendered centered = Render(style, picture);
    CHECK(CountDarkPixels(centered, area) > 30);
    CHECK(CountDarkPixels(centered, leftEnd) == 0 && CountDarkPixels(centered, rightEnd) == 0);
    style.textAlign = core::TextAlign::Left;
    const Rendered left = Render(style, picture);
    CHECK(CountDarkPixels(left, leftEnd) > 30 && CountDarkPixels(left, rightEnd) == 0);
    style.textAlign = core::TextAlign::Right;
    const Rendered right = Render(style, picture);
    CHECK(CountDarkPixels(right, leftEnd) == 0 && CountDarkPixels(right, rightEnd) > 30);
}

TEST(CaptionOfSpacesDrawsNothing) {
    core::PhotoStyle style;
    style.text = L"   ";
    style.font.name = L"No Such Font Anywhere";
    const Rendered photo = Render(style, test::SolidPicture(100, 100, test::kRed));
    CHECK(CountDarkPixels(photo, photo.layout.textRect) == 0);
}

// A red heart and the selector that asks for its color picture. GDI+ drew a
// heart in the color of the text, and a box for the selector. The text is green
// here, as nothing in the heart is: the one of Windows 10 has a black outline.
TEST(EmojiInACaptionHasItsOwnColorsAndNoBox) {
    const auto picture = test::SolidPicture(100, 100, test::kBlue);
    const auto isGreen = [](int r, int g, int b) { return g - std::max(r, b) > 40; };
    core::PhotoStyle style;
    style.textColor = {255, 0, 160, 0};
    style.text = Text({0x2764, 0xFE0F});
    const Rendered photo = Render(style, picture);
    const core::RectF& area = photo.layout.textRect;
    const int red = CountPixelsIn(
        photo, area, [](int r, int g, int b) { return r > 180 && g < 110 && b < 130; });
    CHECK(red > 40);
    CHECK(CountPixelsIn(photo, area, isGreen) == 0);

    // A letter beside it is seen by its color.
    style.text += L"l";
    const Rendered withLetter = Render(style, picture);
    CHECK(CountPixelsIn(withLetter, withLetter.layout.textRect, isGreen) > 10);
}

// Most emoji lie beyond the first 65536 code points and take two UTF-16 units.
// GDI+ found no font for them and drew a box.
TEST(EmojiBeyondTheBasicPlaneIsDrawn) {
    core::PhotoStyle style;
    style.text = Text({0x1F600});  // a grinning face, yellow
    const Rendered photo = Render(style, test::SolidPicture(100, 100, test::kBlue));
    const int yellow = CountPixelsIn(photo, photo.layout.textRect, [](int r, int g, int b) {
        return r > 200 && g > 150 && b < 110;
    });
    CHECK(yellow > 40);
}

// A letter and its mark may come as two characters, as in text from a Mac.
// Trebuchet MS, the font of a new photo, cannot place the mark, which then
// stood beside the letter. GDI+ put it over the letter.
TEST(LetterAndItsMarkLookLikeTheComposedLetter) {
    const auto picture = test::SolidPicture(100, 100, test::kBlue);
    core::PhotoStyle style;
    style.text = Text({'C', 'a', 'f', 'e', 0x0301});
    const Rendered decomposed = Render(style, picture);
    style.text = Text({'C', 'a', 'f', 0x00E9});
    const Rendered composed = Render(style, picture);
    CHECK(decomposed.pixels.pixels == composed.pixels.pixels);
}

// The letters of a caption stand where its font puts them, as in a browser.
// GDI+ lays out a text so in its typographic format, and it is another
// program than DirectWrite, so its outlines are what the caption is compared
// with: a pixel that differs is one where the places do. The usual format of
// GDI+ gives every letter 3% of its width more room, and so did the captions
// until 2026-12. The lines are centered where the font starts them, as GDI+
// draws them in both formats.
TEST(CaptionHasTheSpacingOfItsFont) {
    // q with an acute accent has no letter of its own, so Arial sets the mark
    // on it. Trebuchet MS cannot, see decision 0037.
    const std::wstring mark = Text({'a', 'q', 0x301, 'z'});
    // Hello in Arabic and peace in Hebrew, with vowel marks, from right to left.
    const std::wstring arabic =
        Text({0x645, 0x64E, 0x631, 0x652, 0x62D, 0x64E, 0x628, 0x64B, 0x627});
    const std::wstring hebrew = Text({0x5E9, 0x5B8, 0x5C1, 0x5DC, 0x5D5, 0x5B9, 0x5DD});
    // A harbor in Russian: its first two letters are a pair that fonts move together.
    const std::wstring cyrillic = Text({0x413, 0x430, 0x432, 0x430, 0x43D, 0x44C});
    constexpr INT kPlain = Gdiplus::FontStyleRegular;
    constexpr INT kUnder = Gdiplus::FontStyleUnderline;
    constexpr INT kStrike = Gdiplus::FontStyleStrikeout;
    const struct {
        const wchar_t* font;
        std::wstring caption;
        INT style;
    } cases[] = {{L"Trebuchet MS", L"AVATAR Tower", kPlain},
                 {L"Trebuchet MS", L"Polar night 2024", kPlain},
                 {L"Trebuchet MS", L"Ski trip", kUnder},
                 {L"Trebuchet MS", cyrillic, kPlain},
                 {L"Arial", L"AVATAR Tower", kPlain},
                 {L"Arial", L"Polar night 2024", kPlain},
                 {L"Arial", L"Ski trip", kUnder},
                 {L"Arial", L"Ski trip", kStrike},
                 {L"Arial", cyrillic, kPlain},
                 {L"Arial", mark, kPlain},
                 {L"Arial", arabic, kPlain},
                 {L"Arial", hebrew, kPlain},
                 {L"Arial", arabic + L" 2024", kUnder}};
    for (const auto& [font, caption, style] : cases) {
        const Gdiplus::FontFamily family(font);
        Gdiplus::GraphicsPath expected(Gdiplus::FillModeWinding);
        Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
        format.SetFormatFlags(format.GetFormatFlags() | Gdiplus::StringFormatFlagsNoWrap);
        CHECK(expected.AddString(caption.c_str(), -1, &family, style, 1, Gdiplus::PointF(0, 0),
                                 &format) == Gdiplus::Ok);
        render::CaptionFont captionFont{font};
        captionFont.underline = style == kUnder;
        captionFont.strikeout = style == kStrike;
        const auto layers = render::CaptionOutlines(caption, captionFont);
        CHECK(layers.size() == 1);
        if (layers.size() != 1) {
            continue;
        }
        int widthExpected = 0;
        int widthNow = 0;
        const auto inkExpected = Filled(expected, 100, widthExpected);
        const auto inkNow = Filled(*layers.front().path, 100, widthNow);
        CHECK(std::abs(widthNow - widthExpected) <= 1);
        const size_t rows = inkExpected.size() / static_cast<size_t>(widthExpected);
        int inked = 0;
        int differ = 0;
        for (size_t y = 0; y < rows; ++y) {
            for (int x = 0; x < std::min(widthExpected, widthNow); ++x) {
                const int wanted = inkExpected[y * static_cast<size_t>(widthExpected) + x];
                const int is = inkNow[y * static_cast<size_t>(widthNow) + x];
                inked += wanted > 128 ? 1 : 0;
                differ += std::abs(wanted - is) > 128 ? 1 : 0;
            }
        }
        CHECK(differ * 200 < inked);
    }
}

// Half of a pair is not text, which a profile may still hold. DirectWrite lays
// out the rest of the caption all the same: GDI+ would draw it too, so the
// outlines are asked for themselves.
TEST(CaptionWithHalfAPairIsDrawn) {
    const std::wstring caption = Text({'H', 'i', 0xD83D});
    const auto layers = render::CaptionOutlines(caption, {L"Trebuchet MS"});
    CHECK(!layers.empty() && layers.front().path->GetPointCount() > 0);

    core::PhotoStyle style;
    style.text = caption;
    const Rendered photo = Render(style, test::SolidPicture(100, 100, test::kBlue));
    CHECK(CountDarkPixels(photo, photo.layout.textRect) > 30);
}

// Under the name "Segoe UI Light" Windows has only the light face. With the bold
// switch GDI thickens it, and so the caption does, as it always did: the bold
// face of the family would be far heavier.
TEST(BoldOnALightFaceThickensIt) {
    const auto picture = test::SolidPicture(100, 100, test::kBlue);
    const auto ink = [&](const wchar_t* face, bool bold) {
        core::PhotoStyle style;
        style.text = L"Hi";
        style.font.name = face;
        style.font.bold = bold;
        const Rendered photo = Render(style, picture, 0, std::nullopt, 2.0f);
        return InkIn(photo, photo.layout.textRect);
    };
    const double light = ink(L"Segoe UI Light", false);
    const double thickened = ink(L"Segoe UI Light", true);
    const double bold = ink(L"Segoe UI", true);
    CHECK(light > 50);
    CHECK(thickened > light * 1.25);
    CHECK(thickened < bold * 0.6);
}

TEST(UnderlineAndStrikeoutCrossTheWholeCaption) {
    const auto picture = test::SolidPicture(100, 100, test::kBlue);
    core::PhotoStyle style;
    style.text = L"Hi";
    const CaptionInk plain = InkOf(Render(style, picture, 0, std::nullopt, 2.0f));
    CHECK(plain.top >= 0);
    CHECK(plain.fullRows.empty());

    style.font.underline = true;
    const CaptionInk underlined = InkOf(Render(style, picture, 0, std::nullopt, 2.0f));
    // The line is the lowest of the ink.
    CHECK(!underlined.fullRows.empty() && underlined.fullRows.back() == underlined.bottom);

    style.font.underline = false;
    style.font.strikeout = true;
    const CaptionInk struck = InkOf(Render(style, picture, 0, std::nullopt, 2.0f));
    const int height = struck.bottom - struck.top;
    CHECK(!struck.fullRows.empty());
    for (const int row : struck.fullRows) {
        CHECK(row > struck.top + height / 4 && row < struck.bottom - height / 4);
    }
}

TEST(FramelessPhotoIsOnlyThePicture) {
    core::PhotoStyle style;
    style.frameWidth = 0;
    const Rendered photo = Render(style, test::SolidPicture(150, 100, test::kGreen));
    const core::PhotoLayout& layout = photo.layout;
    CHECK(test::CloseTo(photo.At(layout.backgroundRect.x + 3, layout.center.y), test::kGreen, 2));
    CHECK(test::CloseTo(photo.At(layout.center.x, layout.backgroundRect.bottom() - 3), test::kGreen,
                        2));
}
