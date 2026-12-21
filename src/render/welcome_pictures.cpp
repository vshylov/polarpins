// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/welcome_pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string_view>
#include <vector>

#include "core/blur.hpp"
#include "core/vector_path.hpp"
#include "render/gdiplus.hpp"

namespace gp = Gdiplus;

// Every picture is drawn in small units of its own, like the 126 units of a
// photo in the program's icon (resources/icons/app), so that it shows the same
// at any size and reads at the size of a photo on the desktop. The shapes are
// given as the path data of SVG, those of the icon just as its drawings have
// them. The colors are the icon's and those of the wallpaper of the site.

namespace polarpins::render {
namespace {

gp::Color Rgb(std::uint32_t rgb, float opacity = 1.0f) {
    return {static_cast<BYTE>(std::lround(std::clamp(opacity, 0.0f, 1.0f) * 255)),
            static_cast<BYTE>(rgb >> 16), static_cast<BYTE>(rgb >> 8), static_cast<BYTE>(rgb)};
}

struct Stop {
    float at = 0;
    std::uint32_t rgb = 0;
    float opacity = 1.0f;
};

// A gradient along a line. Where a gradient ends, GDI+ draws its first line of pixels again,
// so the brush reaches a little further than the stops at both ends.
std::unique_ptr<gp::LinearGradientBrush> Gradient(const gp::PointF& from, const gp::PointF& to,
                                                  std::initializer_list<Stop> stops) {
    constexpr float kMargin = 0.05f;
    const gp::PointF step((to.X - from.X) * kMargin, (to.Y - from.Y) * kMargin);
    const gp::PointF start(from.X - step.X, from.Y - step.Y);
    const gp::PointF end(to.X + step.X, to.Y + step.Y);

    std::vector<gp::Color> colors;
    std::vector<gp::REAL> places;
    colors.push_back(Rgb(stops.begin()->rgb, stops.begin()->opacity));
    places.push_back(0);
    for (const Stop& stop : stops) {
        colors.push_back(Rgb(stop.rgb, stop.opacity));
        places.push_back((kMargin + stop.at) / (1 + 2 * kMargin));
    }
    colors.push_back(colors.back());
    places.push_back(1);

    auto brush =
        std::make_unique<gp::LinearGradientBrush>(start, end, colors.front(), colors.back());
    brush->SetInterpolationColors(colors.data(), places.data(), static_cast<INT>(colors.size()));
    brush->SetWrapMode(gp::WrapModeTileFlipXY);
    return brush;
}

// A gradient from a height down to another.
std::unique_ptr<gp::LinearGradientBrush> Down(float top, float bottom,
                                              std::initializer_list<Stop> stops) {
    return Gradient(gp::PointF(0, top), gp::PointF(0, bottom), stops);
}

gp::PointF PointOf(core::PointF point) {
    return {point.x, point.y};
}

void AddPath(gp::GraphicsPath& path, std::string_view data) {
    gp::PointF current;
    gp::PointF start;
    for (const core::PathStep& step : core::ParsePath(data)) {
        const gp::PointF point = PointOf(step.point);
        switch (step.kind) {
            case core::PathStep::Kind::MoveTo:
                path.StartFigure();
                start = point;
                current = point;
                break;
            case core::PathStep::Kind::LineTo:
                path.AddLine(current, point);
                current = point;
                break;
            case core::PathStep::Kind::CurveTo:
                path.AddBezier(current, PointOf(step.control1), PointOf(step.control2), point);
                current = point;
                break;
            case core::PathStep::Kind::Close:
                path.CloseFigure();
                current = start;
                break;
        }
    }
}

void Fill(gp::Graphics& g, std::string_view data, const gp::Brush& brush) {
    gp::GraphicsPath path;
    AddPath(path, data);
    g.FillPath(&brush, &path);
}

void Fill(gp::Graphics& g, std::string_view data, std::uint32_t rgb, float opacity = 1.0f) {
    const gp::SolidBrush brush(Rgb(rgb, opacity));
    Fill(g, data, brush);
}

void RoundEnds(gp::Pen& pen) {
    pen.SetStartCap(gp::LineCapRound);
    pen.SetEndCap(gp::LineCapRound);
    pen.SetLineJoin(gp::LineJoinRound);
}

void Stroke(gp::Graphics& g, std::string_view data, std::uint32_t rgb, float opacity, float width) {
    gp::GraphicsPath path;
    AddPath(path, data);
    gp::Pen pen(Rgb(rgb, opacity), width);
    RoundEnds(pen);
    g.DrawPath(&pen, &path);
}

void Oval(gp::Graphics& g, float x, float y, float radiusX, float radiusY, std::uint32_t rgb,
          float opacity = 1.0f) {
    const gp::SolidBrush brush(Rgb(rgb, opacity));
    g.FillEllipse(&brush, gp::RectF(x - radiusX, y - radiusY, radiusX * 2, radiusY * 2));
}

void Disc(gp::Graphics& g, float x, float y, float radius, std::uint32_t rgb,
          float opacity = 1.0f) {
    Oval(g, x, y, radius, radius, rgb, opacity);
}

void Box(gp::Graphics& g, float x, float y, float width, float height, std::uint32_t rgb,
         float opacity = 1.0f) {
    const gp::SolidBrush brush(Rgb(rgb, opacity));
    g.FillRectangle(&brush, gp::RectF(x, y, width, height));
}

// A bar with round ends, with x in its middle: a glint on water.
void Glint(gp::Graphics& g, float x, float y, float width, float height, std::uint32_t rgb,
           float opacity) {
    gp::Pen pen(Rgb(rgb, opacity), height);
    RoundEnds(pen);
    const float half = (width - height) / 2;
    g.DrawLine(&pen, gp::PointF(x - half, y), gp::PointF(x + half, y));
}

// Two wings, far away.
void Bird(gp::Graphics& g, float x, float y, float size, std::uint32_t rgb) {
    gp::GraphicsPath path;
    path.AddBezier(gp::PointF(x - size, y), gp::PointF(x - size * 0.66f, y - size * 0.75f),
                   gp::PointF(x - size * 0.33f, y - size * 0.75f), gp::PointF(x, y));
    path.AddBezier(gp::PointF(x, y), gp::PointF(x + size * 0.33f, y - size * 0.75f),
                   gp::PointF(x + size * 0.66f, y - size * 0.75f), gp::PointF(x + size, y));
    gp::Pen pen(Rgb(rgb), size * 0.17f);
    RoundEnds(pen);
    g.DrawPath(&pen, &path);
}

// Numbers that look thrown, and are the same on every computer and at every start: the
// generator of the standard library need not be.
class Dice {
public:
    explicit Dice(std::uint32_t seed) : state_(seed) {}

    // From 0 up to 1.
    float Next() {
        state_ = state_ * 1664525u + 1013904223u;
        return static_cast<float>(state_ >> 8) / 16777216.0f;
    }

private:
    std::uint32_t state_;
};

// Over the upper part of a picture, this wide and high. They are dimmer towards its lower
// edge, where the sky is lighter.
void Stars(gp::Graphics& g, int count, std::uint32_t seed, float width, float height) {
    Dice dice(seed);
    for (int i = 0; i < count; ++i) {
        const float x = dice.Next() * width;
        const float y = dice.Next() * height;
        const float radius = 0.2f + dice.Next() * dice.Next() * 0.5f;
        const float opacity = (0.45f + dice.Next() * 0.5f) * (1.0f - 0.7f * y / height);
        Disc(g, x, y, radius, 0xFFFFFF, opacity);
    }
}

void DrawInUnits(gp::Graphics& g, int pixelWidth, int pixelHeight, float width, float height) {
    g.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    g.ScaleTransform(static_cast<gp::REAL>(pixelWidth) / width,
                     static_cast<gp::REAL>(pixelHeight) / height);
}

// The picture that a scene is drawn on.
struct Frame {
    gp::Graphics& g;
    int pixelWidth;
    int pixelHeight;
    float width;   // in the units of the scene
    float height;  // in the units of the scene
};

// What is drawn here comes out soft, as with feGaussianBlur in the drawings of the icon and
// of the site: `softness` is its stdDeviation, in the units of the scene. GDI+ has no blur
// that could be relied on, so the layer is blurred by hand. A soft shape has no detail, so
// the layer is smaller than the picture, and blurring it costs little.
class SoftLayer {
public:
    SoftLayer(const Frame& frame, float softness) : frame_(frame) {
        const float unit = static_cast<float>(frame.pixelWidth) / frame.width;
        const float pixels = softness * unit;
        const int reduction = std::clamp(static_cast<int>(pixels / 3), 1, 16);
        layer_.width = std::max(1, frame.pixelWidth / reduction);
        layer_.height = std::max(1, frame.pixelHeight / reduction);
        layer_.pixels.assign(static_cast<size_t>(layer_.width) * layer_.height, 0);
        // The blur of core/blur.hpp is as wide as its radius and a half.
        radius_ = std::max(
            1, static_cast<int>(std::lround(pixels / static_cast<float>(reduction) - 0.5f)));
        bitmap_ = std::make_unique<gp::Bitmap>(layer_.width, layer_.height, layer_.width * 4,
                                               PixelFormat32bppPARGB,
                                               reinterpret_cast<BYTE*>(layer_.pixels.data()));
        graphics_ = std::make_unique<gp::Graphics>(bitmap_.get());
        DrawInUnits(*graphics_, layer_.width, layer_.height, frame.width, frame.height);
    }

    gp::Graphics& g() { return *graphics_; }

    // Puts the layer on the picture. Nothing may be drawn on it after that.
    void DrawOver() {
        graphics_->Flush();
        core::BlurPixels(layer_, radius_);
        // Without the mirrored edge, the layer would fade out along the edges of the picture.
        gp::ImageAttributes attributes;
        attributes.SetWrapMode(gp::WrapModeTileFlipXY);
        const gp::InterpolationMode before = frame_.g.GetInterpolationMode();
        frame_.g.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic);
        frame_.g.DrawImage(bitmap_.get(), gp::RectF(0, 0, frame_.width, frame_.height), 0, 0,
                           static_cast<gp::REAL>(layer_.width),
                           static_cast<gp::REAL>(layer_.height), gp::UnitPixel, &attributes);
        frame_.g.SetInterpolationMode(before);
    }

private:
    Frame frame_;
    core::PixelBuffer layer_;
    int radius_ = 1;
    std::unique_ptr<gp::Bitmap> bitmap_;
    std::unique_ptr<gp::Graphics> graphics_;
};

// A warm evening: the photo behind in the program's icon, made wider. 168 x 126 units.
void WarmEvening(const Frame& frame) {
    gp::Graphics& g = frame.g;
    g.FillRectangle(
        Down(0, 126, {{0, 0xFFD06C}, {0.45f, 0xFF915C}, {0.7f, 0xEE5F78}, {1, 0xEE5F78}}).get(),
        gp::RectF(0, 0, 168, 126));
    {
        SoftLayer soft(frame, 5.0f);
        Disc(soft.g(), 98, 74, 30, 0xFFF4C9, 0.45f);
        soft.DrawOver();
    }
    Disc(g, 98, 74, 19, 0xFFF4C9);

    // A far shore at the right, the headland at the left.
    Fill(g, "M168,76 C156,74 147,80 136,82 L122,86 H168Z", 0xB8456F);
    Fill(g, "M0,68 C16,62 30,73 46,78 L64,86 H0Z", 0x8A2F63);

    g.FillRectangle(Down(86, 126, {{0, 0xC9476E}, {1, 0x6A2864}}).get(), gp::RectF(0, 86, 168, 40));
    // The path of the sun on the water.
    Glint(g, 98, 91.6f, 38, 3.2f, 0xFFE2A8, 0.9f);
    Glint(g, 98, 98.6f, 26, 3.2f, 0xFFE2A8, 0.75f);
    Glint(g, 98, 105.6f, 16, 3.2f, 0xFFE2A8, 0.6f);
    Glint(g, 98, 112.6f, 8, 3.2f, 0xFFE2A8, 0.45f);

    // A boat under sail.
    Fill(g, "M136,89 h13 l-2.4,3.4 h-8.2Z", 0x5A2159);
    Fill(g, "M143,74 L143,88 L150.5,88Z", 0x8A2F63);
    Fill(g, "M142,77 L142,88 L137,88Z", 0x8A2F63);

    Fill(g, "M0,113 C40,105 86,124 168,110 V126 H0Z", 0x4A1B47);
    Bird(g, 122, 36, 8, 0x8A2F63);
    Bird(g, 139, 49, 6, 0x8A2F63);
    Bird(g, 30, 30, 5, 0x8A2F63);
}

// An iceberg by day. 126 x 168 units.
void Iceberg(const Frame& frame) {
    gp::Graphics& g = frame.g;
    g.FillRectangle(Down(0, 96, {{0, 0x1F78C4}, {0.6f, 0x63B9EA}, {1, 0xCDEBFB}}).get(),
                    gp::RectF(0, 0, 126, 97));
    {
        SoftLayer soft(frame, 4.0f);
        Disc(soft.g(), 97, 25, 15, 0xFFFFFF, 0.5f);
        soft.DrawOver();
    }
    Disc(g, 97, 25, 8, 0xFFFFFF);

    // The ice at the horizon.
    Fill(g, "M0,91 L16,89 L38,90.5 L58,88.5 L82,90.5 L104,88.8 L126,90.5 V97 H0Z", 0xEAF5FD);
    Box(g, 0, 94, 126, 3, 0xA9CDEB);

    g.FillRectangle(Down(96, 168, {{0, 0x1C7C96}, {1, 0x0E3F73}}).get(), gp::RectF(0, 96, 126, 72));

    // What the water shows of the iceberg.
    Fill(g, "M20,96 L29,111 L44,115 L52,131 L64,137 L75,132 L83,121 L97,116 L106,96Z", 0xBFE6FF,
         0.24f);

    // The iceberg: the lit side with its brightest face and its darker foot, then the shaded
    // side with its foot and the face between the two.
    Fill(g, "M20,96 L29,68 L44,61 L52,33 L64,21 L66,96Z", 0xF4F9FF);
    Fill(g, "M52,33 L64,21 L63,58 L49,64Z", 0xFFFFFF);
    Fill(g, "M20,96 L29,68 L44,61 L49,64 L41,96Z", 0xD8E8F9);
    Fill(g, "M64,21 L75,30 L83,52 L97,60 L106,96 L66,96Z", 0x9DBFE6);
    Fill(g, "M83,52 L97,60 L106,96 L88,96Z", 0x84A9D8);
    Fill(g, "M64,21 L75,30 L72,58 L66,96Z", 0xB4D0EE);

    Glint(g, 63, 99, 96, 1.6f, 0xDDF3FF, 0.55f);
    Glint(g, 16, 106, 16, 1.6f, 0xDDF3FF, 0.45f);
    Glint(g, 104, 112, 18, 1.6f, 0xDDF3FF, 0.4f);
    Glint(g, 34, 126, 22, 1.6f, 0xDDF3FF, 0.35f);
    Glint(g, 92, 146, 26, 1.6f, 0xDDF3FF, 0.3f);
    Glint(g, 22, 158, 14, 1.6f, 0xDDF3FF, 0.25f);

    // Two floes, each over its own shaded edge.
    Fill(g, "M6,138.6 l11,-3 l13,1 l5,4 l-13,3.2 l-12,-1Z", 0x84A9D8);
    Fill(g, "M6,137 l11,-3 l13,1 l5,4 l-13,3.2 l-12,-1Z", 0xF4F9FF);
    Fill(g, "M70,156.4 l8,-2.4 l10,0.6 l4,3 l-10,2.6 l-9,-0.8Z", 0x84A9D8);
    Fill(g, "M70,155 l8,-2.4 l10,0.6 l4,3 l-10,2.6 l-9,-0.8Z", 0xF4F9FF);

    // A red boat, the color of the pin of the icon, over what the water shows of it.
    Glint(g, 99, 128.5f, 17, 1.6f, 0x7A1C1C, 0.45f);
    Fill(g, "M89,121 h20 l-3.4,5.4 h-13.6Z", 0xE2453B);
    Box(g, 95.5f, 116.6f, 7.5f, 4.4f, 0xFFFFFF);
    Box(g, 97, 117.8f, 2, 1.8f, 0x17628A);
    Box(g, 100, 117.8f, 2, 1.8f, 0x17628A);

    Bird(g, 26, 30, 7, 0x17508A);
    Bird(g, 41, 42, 5, 0x17508A);
}

// The polar night: the photo in front in the program's icon. 126 x 126 units.
void PolarNight(const Frame& frame) {
    gp::Graphics& g = frame.g;
    g.FillRectangle(Down(0, 126, {{0, 0x090D30}, {0.55f, 0x102E6C}, {1, 0x1C7C96}}).get(),
                    gp::RectF(0, 0, 126, 126));
    Stars(g, 46, 7, 126, 92);

    // The northern lights: a far ribbon, then the curtain that fades upwards from its bright
    // lower edge.
    {
        SoftLayer soft(frame, 3.0f);
        Stroke(soft.g(), "M-8,18 C20,10 44,36 70,24 S108,12 134,20", 0x8A6CF5, 0.30f, 20);
        Stroke(soft.g(), "M-8,30 C20,18 44,42 70,30 S108,16 134,26", 0x35C4F0, 0.42f, 10);
        Stroke(soft.g(), "M-8,26 C16,4 40,36 66,20 S104,0 134,14", 0x7E6CF2, 0.22f, 26);
        Stroke(soft.g(), "M-8,40 C16,18 40,50 66,34 S104,14 134,28", 0x2FD3C4, 0.38f, 20);
        Stroke(soft.g(), "M-8,51 C16,29 40,61 66,45 S104,25 134,39", 0x45ECA9, 0.70f, 12);
        soft.DrawOver();
    }
    {
        SoftLayer soft(frame, 1.2f);
        Stroke(soft.g(), "M-8,57 C16,35 40,67 66,51 S104,31 134,45", 0xC9FFE2, 0.95f, 3.2f);
        soft.DrawOver();
    }

    // The Pole Star.
    Disc(g, 99, 15, 5.5f, 0xBFE6FF, 0.22f);
    Disc(g, 99, 15, 2.1f, 0xFFFFFF);

    // A far range, then two peaks, each with a lit and a shaded side, and the snow in front.
    Fill(g, "M0,101 L14,89 L24,96 L40,79 L54,93 L66,85 L80,97 L96,81 L110,93 L126,85 V126 H0Z",
         0x1A4886);
    Fill(g, "M96,80 L64,126 L104,126 L99,110 L103,100 L97,90Z", 0xD8E8F9);
    Fill(g, "M96,80 L134,120 V126 H104 L99,110 L103,100 L97,90Z", 0x84A9D8);
    Fill(g, "M50,60 L-2,126 H62 L55,106 L60,94 L52,79Z", 0xF4F9FF);
    Fill(g, "M50,60 L106,126 H62 L55,106 L60,94 L52,79Z", 0x9DBFE6);
    Fill(g, "M0,117 C24,109 52,123 82,116 S112,111 126,115 V126 H0Z",
         *Down(110, 126, {{0, 0xFFFFFF}, {1, 0xC4D9F1}}));
}

// A lighthouse after sunset. 126 x 168 units.
void Lighthouse(const Frame& frame) {
    gp::Graphics& g = frame.g;
    g.FillRectangle(
        Down(
            0, 124,
            {{0, 0x171347}, {0.45f, 0x4B3A98}, {0.75f, 0xB565A7}, {0.92f, 0xF58E86}, {1, 0xFFC08A}})
            .get(),
        gp::RectF(0, 0, 126, 125));
    Stars(g, 30, 3, 126, 62);

    // The two beams, each fading away from the lantern.
    {
        SoftLayer soft(frame, 1.6f);
        Fill(soft.g(), "M63,52 L-14,18 L-14,50Z",
             *Gradient(gp::PointF(63, 52), gp::PointF(-14, 34),
                       {{0, 0xFFE9A8, 0.85f}, {1, 0xFFE9A8, 0.16f}}));
        Fill(soft.g(), "M63,52 L140,44 L140,64Z",
             *Gradient(gp::PointF(63, 52), gp::PointF(140, 54),
                       {{0, 0xFFE9A8, 0.7f}, {1, 0xFFE9A8, 0.12f}}));
        soft.DrawOver();
    }

    // A far shore, and the sea with the last light on it.
    Fill(g, "M126,117 C113,113 101,119 88,121 L78,124 H126Z", 0x6A3F97);
    g.FillRectangle(Down(124, 168, {{0, 0x7A4AA5}, {1, 0x2A1C63}}).get(),
                    gp::RectF(0, 124, 126, 44));
    Glint(g, 30, 128.6f, 30, 1.8f, 0xFFC08A, 0.55f);
    Glint(g, 100, 131, 22, 1.8f, 0xFFC08A, 0.45f);
    Glint(g, 18, 138, 16, 1.8f, 0xFFC08A, 0.35f);
    Glint(g, 108, 146, 14, 1.8f, 0xFFC08A, 0.28f);
    Glint(g, 12, 154, 12, 1.8f, 0xFFC08A, 0.22f);

    // The rock.
    Fill(g, "M22,168 L31,142 L44,129 L60,122 L77,124 L90,135 L100,151 L106,168Z", 0x2B1E57);
    Fill(g, "M31,142 L44,129 L60,122 L58,139 L43,152Z", 0x40307A);

    // The tower narrows upwards. It is white with two red bands, and every part has its
    // shaded half. Then the door and a window.
    Fill(g, "M52,124 L56,62 L70,62 L74,124Z", 0xF7F2FA);
    Fill(g, "M63,62 L70,62 L74,124 L63,124Z", 0xD5C9E8);
    Fill(g, "M55.2,74 L63,74 L63,87 L54.4,87Z", 0xE2453B);
    Fill(g, "M63,74 L70.8,74 L71.6,87 L63,87Z", 0xB52D29);
    Fill(g, "M53.5,100 L63,100 L63,112 L52.8,112Z", 0xE2453B);
    Fill(g, "M63,100 L72.5,100 L73.2,112 L63,112Z", 0xB52D29);
    Fill(g, "M60.4,124 V116.6 C60.4,113.6 65.6,113.6 65.6,116.6 V124Z", 0x2B1E57);
    Box(g, 61.6f, 91.5f, 2.8f, 4.5f, 0x2B1E57);

    // The light around the lantern, the gallery, the lantern and its roof.
    {
        SoftLayer soft(frame, 3.0f);
        Disc(soft.g(), 63, 52, 10, 0xFFF4C9, 0.75f);
        soft.DrawOver();
    }
    Box(g, 51.5f, 58.4f, 23, 3.6f, 0x2B1E57);
    Box(g, 56.5f, 47, 13, 11.4f, 0xFFEDB0);
    Box(g, 60.3f, 47, 0.9f, 11.4f, 0x2B1E57);
    Box(g, 64.8f, 47, 0.9f, 11.4f, 0x2B1E57);
    Fill(g, "M54.5,47 L63,37.5 L63,47Z", 0xE2453B);
    Fill(g, "M63,37.5 L71.5,47 L63,47Z", 0xB52D29);
    Disc(g, 63, 37, 1.3f, 0x2B1E57);

    Bird(g, 98, 84, 6, 0x2B1E57);
    Bird(g, 110, 94, 4.5f, 0x2B1E57);
}

// A fir with its foot at the base: three tiers, the lower ones wider, each with a lit and a
// shaded half.
void Fir(gp::Graphics& g, float x, float base, float height) {
    const float width = height * 0.5f;
    const gp::SolidBrush lit(Rgb(0x1F4A78));
    const gp::SolidBrush shaded(Rgb(0x143457));
    Box(g, x - height * 0.035f, base - height * 0.12f, height * 0.07f, height * 0.14f, 0x102A46);
    for (int tier = 0; tier < 3; ++tier) {
        const float top = base - height + static_cast<float>(tier) * height * 0.24f;
        const float bottom = top + height * 0.42f;
        const float half = width * (0.5f + static_cast<float>(tier) * 0.25f) / 2 * 1.25f;
        const gp::PointF left[] = {{x, top}, {x - half, bottom}, {x, bottom}};
        const gp::PointF right[] = {{x, top}, {x + half, bottom}, {x, bottom}};
        g.FillPolygon(&lit, left, 3);
        g.FillPolygon(&shaded, right, 3);
    }
}

// A cabin in the snow at dusk. 189 x 126 units.
void Cabin(const Frame& frame) {
    gp::Graphics& g = frame.g;
    g.FillRectangle(
        Down(
            0, 92,
            {{0, 0x0B1440}, {0.42f, 0x1F3A86}, {0.68f, 0x6A5FBE}, {0.86f, 0xEE8CA0}, {1, 0xFFC78A}})
            .get(),
        gp::RectF(0, 0, 189, 126));
    Stars(g, 34, 21, 189, 46);
    {
        SoftLayer soft(frame, 3.0f);
        Disc(soft.g(), 150, 24, 12, 0xFFF4C9, 0.4f);
        soft.DrawOver();
    }
    Disc(g, 150, 24, 7, 0xFFF8E6);

    Fill(g,
         "M0,84 L20,66 L34,76 L56,54 L74,72 L92,62 L112,78 L134,58 L152,74 L170,64 L189,76 "
         "V126 H0Z",
         0x4A4699);
    // Snow on the tops, where the last light is.
    Fill(g, "M56,54 L47,63 L53,61 L57,66 L62,61 L66,64Z", 0xF3B7BC);
    Fill(g, "M134,58 L125,67 L131,65 L135,70 L140,65 L144,67Z", 0xF3B7BC);
    Fill(g, "M20,66 L14,72 L19,71 L22,74 L27,71Z", 0xF3B7BC);

    Fill(g, "M0,92 C30,80 60,96 100,88 S160,78 189,90 V126 H0Z",
         *Down(82, 126, {{0, 0xB9BFE8}, {1, 0x8E96CF}}));
    Fir(g, 16, 96, 36);
    Fir(g, 30, 98, 26);
    Fir(g, 45, 99, 31);
    Fir(g, 148, 93, 28);
    Fir(g, 163, 96, 40);
    Fir(g, 178, 95, 27);

    // The light of the window on the snow behind the cabin.
    {
        SoftLayer soft(frame, 4.0f);
        Disc(soft.g(), 108, 96, 13, 0xFFD06C, 0.5f);
        soft.DrawOver();
    }

    // Smoke.
    Disc(g, 117.5f, 64, 2.2f, 0xFFFFFF, 0.5f);
    Disc(g, 120, 58.5f, 3, 0xFFFFFF, 0.4f);
    Disc(g, 123.5f, 52, 3.8f, 0xFFFFFF, 0.3f);
    Disc(g, 128, 44.5f, 4.6f, 0xFFFFFF, 0.2f);

    // The cabin: its chimney with snow on it, the wall with its shaded half, the door, the
    // window with its light and its bars, the roof and the snow on it.
    Box(g, 114, 70, 5.5f, 11, 0x6B1F2B);
    Box(g, 113.2f, 68.6f, 7.1f, 2.2f, 0xFFFFFF);
    Box(g, 85, 84, 38, 24, 0xDA3830);
    Box(g, 104, 84, 19, 24, 0xB52D29);
    Box(g, 90, 92, 7.5f, 16, 0x6B1F2B);
    Box(g, 102.5f, 90.5f, 12, 10, 0x6B1F2B);
    Box(g, 103.5f, 91.5f, 10, 8, 0xFFD06C);
    Box(g, 108.1f, 91.5f, 0.9f, 8, 0x6B1F2B);
    Box(g, 103.5f, 95.1f, 10, 0.9f, 0x6B1F2B);
    Fill(g, "M81,86 L104,67 L127,86Z", 0x6B1F2B);
    Fill(g, "M79,86.5 L104,65 L129,86.5 L124.5,86.5 L104,70.4 L83.5,86.5Z", 0xFFFFFF);

    // The snow in front, and the light of the window on it.
    Fill(g, "M0,108 C40,99 80,113 120,107 S170,100 189,105 V126 H0Z",
         *Down(100, 126, {{0, 0xFFFFFF}, {1, 0xC4D9F1}}));
    {
        SoftLayer soft(frame, 3.0f);
        Oval(soft.g(), 109, 111, 15, 3.5f, 0xFFD06C, 0.42f);
        soft.DrawOver();
    }
}

using Scene = void (*)(const Frame& frame);

// In the order of core::WelcomePicture, as the sizes of core::WelcomePhotos are.
constexpr Scene kScenes[core::kWelcomePictureCount] = {WarmEvening, Iceberg, PolarNight, Lighthouse,
                                                       Cabin};

}  // namespace

core::PixelBuffer DrawWelcomePicture(core::WelcomePicture picture, int longerSide) {
    const auto index = static_cast<size_t>(picture);
    if (index >= static_cast<size_t>(core::kWelcomePictureCount) || longerSide < 1) {
        return {};
    }
    const core::WelcomePhoto& photo = core::WelcomePhotos()[index];
    const auto width = static_cast<float>(photo.unitsWide);
    const auto height = static_cast<float>(photo.unitsHigh);
    const float scale = static_cast<float>(longerSide) / std::max(width, height);

    core::PixelBuffer canvas;
    canvas.width = std::max(1, static_cast<int>(std::lround(width * scale)));
    canvas.height = std::max(1, static_cast<int>(std::lround(height * scale)));
    canvas.pixels.assign(static_cast<size_t>(canvas.width) * canvas.height, 0xFF000000);
    gp::Bitmap bitmap(canvas.width, canvas.height, canvas.width * 4, PixelFormat32bppPARGB,
                      reinterpret_cast<BYTE*>(canvas.pixels.data()));
    gp::Graphics graphics(&bitmap);
    if (bitmap.GetLastStatus() != gp::Ok || graphics.GetLastStatus() != gp::Ok) {
        return {};
    }
    DrawInUnits(graphics, canvas.width, canvas.height, width, height);
    kScenes[index](Frame{graphics, canvas.width, canvas.height, width, height});
    graphics.Flush();
    return canvas;
}

core::PixelBuffer DrawSamplePicture(int side) {
    if (side < 1) {
        return {};
    }
    const auto extent = static_cast<gp::REAL>(side);
    core::PixelBuffer picture;
    picture.width = side;
    picture.height = side;
    picture.pixels.assign(static_cast<size_t>(side) * side, 0);
    gp::Bitmap canvas(side, side, side * 4, PixelFormat32bppPARGB,
                      reinterpret_cast<BYTE*>(picture.pixels.data()));
    gp::Graphics graphics(&canvas);
    if (canvas.GetLastStatus() != gp::Ok || graphics.GetLastStatus() != gp::Ok) {
        return {};
    }
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);

    // A gradient that ends where its shape ends repeats its first line there.
    gp::LinearGradientBrush sky(gp::PointF(0, -1), gp::PointF(0, extent + 1),
                                gp::Color(255, 9, 13, 48), gp::Color(255, 28, 124, 150));
    const gp::Color skyColors[] = {gp::Color(255, 9, 13, 48), gp::Color(255, 16, 46, 108),
                                   gp::Color(255, 28, 124, 150)};
    const gp::REAL skyStops[] = {0, 0.55f, 1};
    sky.SetInterpolationColors(skyColors, skyStops, static_cast<INT>(std::size(skyColors)));
    graphics.FillRectangle(&sky, gp::RectF(0, 0, extent, extent));

    const gp::SolidBrush moon(gp::Color(255, 244, 247, 252));
    graphics.FillEllipse(&moon,
                         gp::RectF(extent * 0.68f, extent * 0.14f, extent * 0.12f, extent * 0.12f));

    // Two hills of snow, the far one in the shade. Each is a curve along its
    // top, closed around the corners below the picture.
    const auto hill = [&](std::initializer_list<gp::PointF> top, gp::Color light, gp::Color dark) {
        gp::GraphicsPath shape;
        shape.AddCurve(top.begin(), static_cast<INT>(top.size()));
        shape.AddLine(gp::PointF(extent + 8, extent + 8), gp::PointF(-8, extent + 8));
        shape.CloseFigure();
        const gp::LinearGradientBrush snow(gp::PointF(0, extent * 0.5f), gp::PointF(0, extent + 1),
                                           light, dark);
        graphics.FillPath(&snow, &shape);
    };
    hill({{-8, extent * 0.74f},
          {extent * 0.22f, extent * 0.6f},
          {extent * 0.5f, extent * 0.7f},
          {extent * 0.78f, extent * 0.56f},
          {extent + 8, extent * 0.68f}},
         gp::Color(255, 150, 178, 214), gp::Color(255, 96, 128, 176));
    hill({{-8, extent * 0.86f},
          {extent * 0.3f, extent * 0.76f},
          {extent * 0.62f, extent * 0.88f},
          {extent + 8, extent * 0.78f}},
         gp::Color(255, 255, 255, 255), gp::Color(255, 196, 217, 241));
    graphics.Flush();
    return picture;
}

}  // namespace polarpins::render
