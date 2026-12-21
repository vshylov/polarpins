// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/photo_renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "core/color.hpp"
#include "core/geometry.hpp"
#include "render/caption_outline.hpp"

namespace gp = Gdiplus;

namespace polarpins::render {
namespace {

constexpr float kPictureSmoothing = 4.0f;
constexpr float kPatternCell = 6.0f;
constexpr std::uint8_t kShadowAlpha = 72;
constexpr std::uint8_t kPatternAlpha = 40;
constexpr std::uint8_t kCaptionFadeAlpha = 215;
constexpr std::uint8_t kCaptionEditAlpha = 235;
constexpr int kFrameGradientOffset = 5;
constexpr int kFrameEdgeShade = 15;
constexpr float kPictureEdge = 0.5f;  // physical pixels of a smoothed picture without a frame
// Logical pixels: the line from the center to the grip, and the disc in the center.
constexpr float kGripStem = 1.5f;
constexpr float kPivotRadius = 3.0f;
// The window leaves room around the grip for all of it.
static_assert(kHandleRim + kHandleShadowReach < core::kGripHalo);
constexpr int kPatternShade = 5;
constexpr gp::REAL kCaptionMeasureSize = 1;

gp::RectF ToGdi(const core::RectF& rect) {
    return {rect.x, rect.y, rect.width, rect.height};
}

gp::PointF ToGdi(core::PointF point) {
    return {point.x, point.y};
}

gp::Color ToGdi(core::Color color) {
    return {color.a, color.r, color.g, color.b};
}

// Draws a tiny bitmap with a gradient outline,
// stretched over the photo so that interpolation produces the soft edge.
void DrawShadow(gp::Graphics& graphics, const core::RectF& rect, float blur, core::Color color) {
    const int width = static_cast<int>(rect.width / blur + blur / 2);
    const int height = static_cast<int>(rect.height / blur + blur / 2);
    if (width < 3 || height < 3) {
        return;
    }

    gp::Bitmap halo(width, height, PixelFormat32bppARGB);
    gp::Graphics haloGraphics(&halo);
    haloGraphics.SetSmoothingMode(gp::SmoothingModeNone);
    haloGraphics.SetPixelOffsetMode(gp::PixelOffsetModeNone);

    const float x1 = 1;
    const float y1 = 1;
    const float x2 = static_cast<float>(width - 1);
    const float y2 = static_cast<float>(height - 1);
    const gp::Color faint = ToGdi(core::WithAlpha(kShadowAlpha / 10, color));
    const gp::Color strong = ToGdi(core::WithAlpha(kShadowAlpha, color));
    const gp::REAL factors[] = {0, 1, 1, 0};
    const gp::REAL positions[] = {0, 1.0f / 3, 2.0f / 3, 1};

    const auto edge = [&](const gp::PointF& from, const gp::PointF& to, const gp::PointF& lineFrom,
                          const gp::PointF& lineTo) {
        gp::LinearGradientBrush brush(from, to, faint, strong);
        brush.SetBlend(factors, positions, 4);
        gp::Pen pen(&brush, 1);
        haloGraphics.DrawLine(&pen, lineFrom, lineTo);
    };
    edge({x1, y1}, {x2, y1}, {x1, y1}, {x2, y1});
    edge({x2, y1}, {x2, y2}, {x2, y1 + 1}, {x2, y2});
    edge({x2, y2}, {x1, y2}, {x2 - 1, y2}, {x1, y2});
    edge({x1, y2}, {x1, y1}, {x1, y2 - 1}, {x1, y1 + 1});

    const auto smoothing = graphics.GetSmoothingMode();
    const auto interpolation = graphics.GetInterpolationMode();
    graphics.SetSmoothingMode(gp::SmoothingModeDefault);
    graphics.SetInterpolationMode(gp::InterpolationModeDefault);
    graphics.DrawImage(&halo, ToGdi(rect));
    graphics.SetSmoothingMode(smoothing);
    graphics.SetInterpolationMode(interpolation);
}

void DrawFrame(gp::Graphics& graphics, const core::PhotoLayout& layout, const gp::Brush& brush,
               const core::GradientColors& colors) {
    const float smoothing = kPictureSmoothing * layout.scale;
    gp::Region region(ToGdi(core::Inflated(layout.backgroundRect, smoothing)));
    region.Exclude(ToGdi(layout.pictureRect));
    graphics.SetClip(&region);

    gp::SolidBrush edgeDark(ToGdi(core::Shade(colors.dark, kFrameEdgeShade)));
    const float edge = core::kFrameEdge * layout.scale;
    graphics.FillRectangle(&edgeDark, ToGdi(core::Inflated(layout.backgroundRect, edge)));
    gp::SolidBrush edgeLight(ToGdi(core::Shade(colors.light, -kFrameEdgeShade)));
    graphics.FillRectangle(&edgeLight, ToGdi(core::Inflated(layout.backgroundRect, edge / 2)));
    graphics.FillRectangle(&brush, ToGdi(layout.backgroundRect));
    graphics.ResetClip();
}

void DrawPicture(gp::Graphics& graphics, const core::PhotoLayout& layout, gp::Bitmap& bitmap,
                 const gp::Brush& frameBrush, bool framed) {
    const float smoothing = kPictureSmoothing * layout.scale;
    const core::RectF& picture = layout.pictureRect;
    const float sourceWidth = static_cast<float>(bitmap.GetWidth());
    const float sourceHeight = static_cast<float>(bitmap.GetHeight());

    graphics.SetInterpolationMode(picture.width < sourceWidth && framed
                                      ? gp::InterpolationModeHighQualityBicubic
                                      : gp::InterpolationModeBilinear);
    if (framed) {
        gp::ImageAttributes attributes;
        attributes.SetWrapMode(gp::WrapModeClamp, gp::Color(255, 255, 255, 255), TRUE);
        graphics.DrawImage(&bitmap, ToGdi(picture), 0, 0, sourceWidth, sourceHeight, gp::UnitPixel,
                           &attributes);
        // Hides the jagged picture edge when the photo is rotated.
        gp::Pen edge(&frameBrush, smoothing);
        graphics.DrawRectangle(&edge, ToGdi(core::Inflated(picture, -layout.scale)));
    } else {
        const float sourceInset = smoothing * (sourceWidth / picture.width);
        const gp::RectF destination = ToGdi(core::Inflated(picture, smoothing));
        graphics.SetClip(destination);
        graphics.DrawImage(&bitmap, destination, -sourceInset, -sourceInset,
                           sourceWidth + sourceInset * 2, sourceHeight + sourceInset * 2,
                           gp::UnitPixel);
        graphics.ResetClip();
    }
}

void DrawPaperTexture(gp::Graphics& graphics, const core::PhotoLayout& layout,
                      const core::GradientColors& colors) {
    const float smoothing = kPictureSmoothing * layout.scale;
    const core::RectF& bg = layout.backgroundRect;

    gp::Region region(ToGdi(core::Inflated(bg, -2 * layout.scale)));
    region.Exclude(ToGdi(core::Inflated(layout.pictureRect, -(smoothing - 2 * layout.scale))));
    graphics.SetClip(&region);

    gp::Pen pen(ToGdi(core::WithAlpha(kPatternAlpha, core::Shade(colors.dark, kPatternShade))),
                layout.scale);
    const float step = kPatternCell * layout.scale;
    const float limitX = std::trunc(bg.right()) * 2;
    const float limitY = std::trunc(bg.bottom()) * 2;
    float i = std::trunc(bg.x);
    float j = std::trunc(bg.y);
    while (i <= limitX || j <= limitY) {
        graphics.DrawLine(&pen, bg.x, j, i, bg.y);
        graphics.DrawLine(&pen, bg.right(), j, bg.right() - i, bg.y);
        i += step;
        j += step;
    }
    graphics.ResetClip();
}

INT ChooseFontStyle(const gp::FontFamily& family, const core::PhotoFont& font) {
    bool bold = font.bold;
    bool italic = font.italic;
    bool underline = font.underline;
    bool strikeout = font.strikeout;

    // Some families have no regular face, so one of the others becomes the base.
    INT style = gp::FontStyleRegular;
    if (!family.IsStyleAvailable(gp::FontStyleRegular)) {
        if (family.IsStyleAvailable(gp::FontStyleBold)) {
            style |= gp::FontStyleBold;
            bold = false;
        } else if (family.IsStyleAvailable(gp::FontStyleItalic)) {
            style |= gp::FontStyleItalic;
            italic = false;
        } else if (family.IsStyleAvailable(gp::FontStyleUnderline)) {
            style |= gp::FontStyleUnderline;
            underline = false;
        } else if (family.IsStyleAvailable(gp::FontStyleStrikeout)) {
            style |= gp::FontStyleStrikeout;
            strikeout = false;
        }
    }
    const auto add = [&](bool wanted, INT flag) {
        if (wanted && family.IsStyleAvailable(style | flag)) {
            style |= flag;
        }
    };
    add(bold, gp::FontStyleBold);
    add(italic, gp::FontStyleItalic);
    add(underline, gp::FontStyleUnderline);
    add(strikeout, gp::FontStyleStrikeout);
    return style;
}

std::unique_ptr<gp::FontFamily> OpenFontFamily(const std::wstring& name) {
    auto family = std::make_unique<gp::FontFamily>(name.c_str());
    if (family->GetLastStatus() == gp::Ok && family->IsAvailable()) {
        return family;
    }
    family = std::make_unique<gp::FontFamily>(core::PhotoFont{}.name.c_str());
    if (family->GetLastStatus() == gp::Ok && family->IsAvailable()) {
        return family;
    }
    return std::unique_ptr<gp::FontFamily>(gp::FontFamily::GenericSansSerif()->Clone());
}

// GDI+ still chooses the family and its styles, as it did when it drew the
// caption, so that a profile keeps the fonts of its captions. DirectWrite lays
// them out, since GDI+ knows no color fonts and no characters beyond the first
// 65536. Should DirectWrite not know the font, GDI+ lays out the caption, in
// its typographic format: the usual one gives every letter 3% more room than
// the font does, and DirectWrite gives none.
std::vector<CaptionLayer> CaptionLayers(const core::PhotoStyle& style) {
    const auto family = OpenFontFamily(style.font.name);
    const INT fontStyle = ChooseFontStyle(*family, style.font);
    wchar_t name[LF_FACESIZE]{};
    family->GetFamilyName(name);
    const CaptionFont font{
        name, (fontStyle & gp::FontStyleBold) != 0, (fontStyle & gp::FontStyleItalic) != 0,
        (fontStyle & gp::FontStyleUnderline) != 0, (fontStyle & gp::FontStyleStrikeout) != 0};
    std::vector<CaptionLayer> layers = CaptionOutlines(style.text, font);
    if (layers.empty()) {
        auto path = std::make_unique<gp::GraphicsPath>(gp::FillModeWinding);
        gp::StringFormat format(gp::StringFormat::GenericTypographic());
        format.SetFormatFlags(format.GetFormatFlags() | gp::StringFormatFlagsNoWrap);
        if (path->AddString(style.text.c_str(), -1, family.get(), fontStyle, kCaptionMeasureSize,
                            gp::PointF(0, 0), &format) == gp::Ok) {
            layers.push_back({std::move(path), std::nullopt});
        }
    }
    return layers;
}

// The caption is a path fitted into the text area, so it scales and rotates
// with the photo instead of being limited to whole font sizes. An emoji keeps
// its own colors, at full strength.
void DrawCaption(gp::Graphics& graphics, const core::PhotoLayout& layout,
                 const core::PhotoStyle& style, bool showGrip) {
    const core::RectF& rect = layout.textRect;
    if (style.text.empty() || rect.width <= 0 || rect.height <= 0) {
        return;
    }

    std::vector<CaptionLayer> layers = CaptionLayers(style);
    gp::RectF bounds;
    bool inked = false;
    for (const CaptionLayer& layer : layers) {
        gp::RectF part;
        if (layer.path->GetPointCount() == 0 || layer.path->GetBounds(&part) != gp::Ok) {
            continue;  // spaces
        }
        if (inked) {
            gp::RectF::Union(bounds, bounds, part);
        } else {
            bounds = part;
            inked = true;
        }
    }
    if (!inked || bounds.Width <= 0 || bounds.Height <= 0) {
        return;  // only whitespace
    }
    const float ratio = std::min(rect.width / bounds.Width, rect.height / bounds.Height);
    const float freeWidth = rect.width - bounds.Width * ratio;
    float offsetX = 0;
    if (style.textAlign == core::TextAlign::Center) {
        offsetX = freeWidth / 2;
    } else if (style.textAlign == core::TextAlign::Right) {
        offsetX = freeWidth;
    }
    const float offsetY = (rect.height - bounds.Height * ratio) / 2;

    gp::Matrix matrix;
    matrix.Scale(ratio, ratio);
    matrix.Translate((rect.x + offsetX) / ratio - bounds.X, (rect.y + offsetY) / ratio - bounds.Y);

    std::unique_ptr<gp::Brush> text;
    if (showGrip) {
        text = std::make_unique<gp::SolidBrush>(
            ToGdi(core::WithAlpha(kCaptionEditAlpha, style.textColor)));
    } else {
        text = std::make_unique<gp::LinearGradientBrush>(
            ToGdi(rect), ToGdi(core::WithAlpha(kCaptionFadeAlpha, style.textColor)),
            ToGdi(style.textColor), 90.0f, TRUE);
    }
    for (CaptionLayer& layer : layers) {
        layer.path->Transform(&matrix);
        if (layer.color) {
            gp::SolidBrush brush(ToGdi(*layer.color));
            graphics.FillPath(&brush, layer.path.get());
        } else {
            graphics.FillPath(text.get(), layer.path.get());
        }
    }
}

// Drawn upright, so that the shadows fall the same way however the photo is turned.
void DrawGrip(gp::Graphics& graphics, const core::PhotoLayout& layout, float angle,
              const Grip& grip) {
    gp::Matrix turned;
    graphics.GetTransform(&turned);
    graphics.ResetTransform();

    const core::PointF knob = core::RotatePoint(angle, layout.gripPoint, layout.center);
    const float radius = layout.gripRadius;
    const float scale = layout.scale;
    const float stem = kGripStem * scale;
    // The line has the handle's rim on both sides, to show on a light picture too.
    gp::Pen casing(ToGdi(grip.colors.rim), stem + kHandleRim * scale * 2);
    graphics.DrawLine(&casing, ToGdi(layout.center), ToGdi(knob));
    gp::Pen line(ToGdi(grip.colors.disc), stem);
    graphics.DrawLine(&line, ToGdi(layout.center), ToGdi(knob));

    DrawHandle(graphics, layout.center, kPivotRadius * scale, 0, scale, grip.colors);
    DrawHandle(graphics, knob, radius, HandleDotRadius(radius, grip.state), scale, grip.colors);
    graphics.SetTransform(&turned);
}

}  // namespace

float PaintedOutset(const core::PhotoLayout& layout, const core::PhotoStyle& style) {
    return style.frameWidth > 0 ? core::kFrameEdge * layout.scale : kPictureEdge;
}

void RenderPhoto(win::LayerBitmap& layer, const core::PhotoLayout& layout,
                 const core::PhotoStyle& style, gp::Bitmap& picture, float angle,
                 const std::optional<Grip>& grip) {
    const bool showGrip = grip.has_value();
    layer.Clear();
    gp::Bitmap canvas(layer.width(), layer.height(), layer.width() * 4, PixelFormat32bppPARGB,
                      static_cast<BYTE*>(layer.bits()));
    gp::Graphics graphics(&canvas);

    gp::Matrix transform;
    transform.RotateAt(angle, ToGdi(layout.center));
    graphics.SetTransform(&transform);

    DrawShadow(graphics, layout.shadowRect, layout.shadow, style.shadow);

    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetCompositingQuality(gp::CompositingQualityHighQuality);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHighQuality);

    const core::GradientColors colors =
        core::MakeGradientColors(style.background, kFrameGradientOffset);
    std::unique_ptr<gp::Brush> frameBrush;
    if (showGrip) {
        frameBrush = std::make_unique<gp::SolidBrush>(ToGdi(style.background));
    } else {
        frameBrush = std::make_unique<gp::LinearGradientBrush>(
            ToGdi(layout.backgroundRect), ToGdi(colors.dark), ToGdi(colors.light), -angle + 45);
    }

    const bool framed = style.frameWidth > 0;
    if (framed) {
        DrawFrame(graphics, layout, *frameBrush, colors);
    }
    DrawPicture(graphics, layout, picture, *frameBrush, framed);
    if (framed && style.texturedBackground && !showGrip) {
        DrawPaperTexture(graphics, layout, colors);
    }
    DrawCaption(graphics, layout, style, showGrip);
    if (grip) {
        DrawGrip(graphics, layout, angle, *grip);
    }
}

}  // namespace polarpins::render
