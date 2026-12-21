// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/caption_outline.hpp"

#include <d2d1.h>  // only the sink that DirectWrite fills with outlines; nothing of Direct2D
#include <dwrite_2.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cwchar>
#include <vector>

using Microsoft::WRL::ComPtr;
namespace gp = Gdiplus;

namespace polarpins::render {
namespace {

// Outlines scale without loss, so any size will do. Without wrapping the
// width only has to hold the line.
constexpr float kLayoutSize = 64;
constexpr float kLayoutWidth = 1.0e6f;
constexpr UINT16 kTextColorLayer = 0xFFFF;

// The compilers also take a fold over `iid == __uuidof(Bases)`, but CLion does not see the pack
// inside __uuidof and marks it as an error. A pack in template arguments it does see.
template <typename Type>
bool IsInterface(REFIID iid) {
    return iid == __uuidof(Type);
}

// An object that DirectWrite calls back during one call and does not keep, so
// it lives on the stack and counts no references.
template <typename Interface, typename... Bases>
class OnTheStack : public Interface {
public:
    STDMETHOD(QueryInterface)(REFIID iid, void** object) override {
        if (IsInterface<IUnknown>(iid) || IsInterface<Interface>(iid) ||
            (IsInterface<Bases>(iid) || ...)) {
            *object = static_cast<Interface*>(this);
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return 1; }
    STDMETHOD_(ULONG, Release)() override { return 1; }

    OnTheStack(const OnTheStack&) = delete;
    OnTheStack& operator=(const OnTheStack&) = delete;
    OnTheStack(OnTheStack&&) = delete;
    OnTheStack& operator=(OnTheStack&&) = delete;

protected:
    // Only the object itself goes out of scope: nothing deletes or copies it
    // through this class.
    OnTheStack() = default;
    ~OnTheStack() = default;
};

// Puts the figures that DirectWrite gives into a GDI+ path, moved to where
// the glyph run lies.
class PathSink final : public OnTheStack<IDWriteGeometrySink> {
public:
    PathSink(gp::GraphicsPath& path, float x, float y) : path_(path), x_(x), y_(y) {}

    // The path fills by the winding rule, as glyph outlines expect.
    STDMETHOD_(void, SetFillMode)(D2D1_FILL_MODE) override {}
    STDMETHOD_(void, SetSegmentFlags)(D2D1_PATH_SEGMENT) override {}
    STDMETHOD_(void, BeginFigure)(D2D1_POINT_2F start, D2D1_FIGURE_BEGIN) override {
        path_.StartFigure();
        current_ = At(start);
    }
    STDMETHOD_(void, AddLines)(const D2D1_POINT_2F* points, UINT32 count) override {
        for (UINT32 i = 0; i < count; ++i) {
            const gp::PointF next = At(points[i]);
            path_.AddLine(current_, next);
            current_ = next;
        }
    }
    STDMETHOD_(void, AddBeziers)(const D2D1_BEZIER_SEGMENT* beziers, UINT32 count) override {
        for (UINT32 i = 0; i < count; ++i) {
            const gp::PointF next = At(beziers[i].point3);
            path_.AddBezier(current_, At(beziers[i].point1), At(beziers[i].point2), next);
            current_ = next;
        }
    }
    STDMETHOD_(void, EndFigure)(D2D1_FIGURE_END end) override {
        if (end == D2D1_FIGURE_END_CLOSED) {
            path_.CloseFigure();
        }
    }
    STDMETHOD(Close)() override { return S_OK; }

private:
    gp::PointF At(D2D1_POINT_2F point) const { return {point.x + x_, point.y + y_}; }

    gp::GraphicsPath& path_;
    float x_;
    float y_;
    gp::PointF current_;
};

// The face that GDI chose for the caption's font, and a text format that
// lets DirectWrite lay out the text in it.
struct CaptionFace {
    ComPtr<IDWriteTextFormat> format;
    // Where GDI thickens or slants a face, the format asks for the plain face,
    // because the family may have a real bold or italic one of its own, which
    // DirectWrite would take. Its runs are then drawn with the face of GDI.
    ComPtr<IDWriteFontFace> plain;
    ComPtr<IDWriteFontFace> simulated;
};

bool ReferenceKeyOf(IDWriteFontFace* face, std::vector<std::uint8_t>& key) {
    UINT32 count = 0;
    if (FAILED(face->GetFiles(&count, nullptr)) || count != 1) {
        return false;
    }
    ComPtr<IDWriteFontFile> file;
    const void* data = nullptr;
    UINT32 size = 0;
    if (FAILED(face->GetFiles(&count, &file)) || FAILED(file->GetReferenceKey(&data, &size))) {
        return false;
    }
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    key.assign(bytes, bytes + size);
    return true;
}

// Whether two faces are the same face of the same file. DirectWrite gave one
// object for both in every case tried, but it does not promise that.
bool SameFace(IDWriteFontFace* a, IDWriteFontFace* b) {
    std::vector<std::uint8_t> keyA;
    std::vector<std::uint8_t> keyB;
    return a->GetIndex() == b->GetIndex() && a->GetSimulations() == b->GetSimulations() &&
           ReferenceKeyOf(a, keyA) && ReferenceKeyOf(b, keyB) && keyA == keyB;
}

ComPtr<IDWriteFont> FontFromGdi(IDWriteGdiInterop* interop, const std::wstring& family, bool bold,
                                bool italic) {
    LOGFONTW selector{};
    wcsncpy_s(selector.lfFaceName, family.c_str(), _TRUNCATE);
    selector.lfWeight = bold ? FW_BOLD : FW_NORMAL;
    selector.lfItalic = italic ? TRUE : FALSE;
    selector.lfCharSet = DEFAULT_CHARSET;
    ComPtr<IDWriteFont> font;
    if (FAILED(interop->CreateFontFromLOGFONT(&selector, &font))) {
        return nullptr;
    }
    return font;
}

// Any of its names will do: DirectWrite finds a family by each of them.
bool FamilyNameOf(IDWriteFont* font, std::wstring& name) {
    ComPtr<IDWriteFontFamily> family;
    ComPtr<IDWriteLocalizedStrings> names;
    UINT32 length = 0;
    if (FAILED(font->GetFontFamily(&family)) || FAILED(family->GetFamilyNames(&names)) ||
        names->GetCount() == 0 || FAILED(names->GetStringLength(0, &length))) {
        return false;
    }
    name.assign(static_cast<size_t>(length) + 1, L'\0');
    if (FAILED(names->GetString(0, name.data(), length + 1))) {
        return false;
    }
    name.resize(length);
    return true;
}

// What the face of GDI is without its simulations: the face that GDI takes
// under the same name when the styles it made up are not asked for.
void FindPlainFace(IDWriteGdiInterop* interop, const CaptionFont& font, IDWriteFont* chosen,
                   ComPtr<IDWriteFont>& asked, CaptionFace& face) {
    const DWRITE_FONT_SIMULATIONS simulations = chosen->GetSimulations();
    const bool thickened = (simulations & DWRITE_FONT_SIMULATIONS_BOLD) != 0;
    const bool slanted = (simulations & DWRITE_FONT_SIMULATIONS_OBLIQUE) != 0;
    const ComPtr<IDWriteFont> plain =
        FontFromGdi(interop, font.family, font.bold && !thickened, font.italic && !slanted);
    if (!plain || plain->GetSimulations() != DWRITE_FONT_SIMULATIONS_NONE ||
        FAILED(plain->CreateFontFace(&face.plain)) ||
        FAILED(chosen->CreateFontFace(&face.simulated))) {
        face.plain.Reset();
        face.simulated.Reset();
        return;
    }
    asked = plain;
}

bool ChooseFace(IDWriteFactory2* factory, const CaptionFont& font, CaptionFace& face) {
    ComPtr<IDWriteGdiInterop> interop;
    if (FAILED(factory->GetGdiInterop(&interop))) {
        return false;
    }
    const ComPtr<IDWriteFont> chosen =
        FontFromGdi(interop.Get(), font.family, font.bold, font.italic);
    if (!chosen) {
        return false;
    }
    ComPtr<IDWriteFont> asked = chosen;
    if (chosen->GetSimulations() != DWRITE_FONT_SIMULATIONS_NONE) {
        FindPlainFace(interop.Get(), font, chosen.Get(), asked, face);
    }
    // The locale of the user picks the fonts for characters that the font
    // lacks, such as the Japanese forms of Chinese characters in Japan.
    wchar_t locale[LOCALE_NAME_MAX_LENGTH] = L"en-us";
    GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH);
    std::wstring family;
    if (!FamilyNameOf(asked.Get(), family) ||
        FAILED(factory->CreateTextFormat(family.c_str(), nullptr, asked->GetWeight(),
                                         asked->GetStyle(), asked->GetStretch(), kLayoutSize,
                                         locale, &face.format))) {
        return false;
    }
    face.format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    return true;
}

// A letter and its mark may come as two characters, as in text from a Mac.
// Many fonts, Trebuchet MS among them, have the composed letter but cannot
// place a mark, which would then stand beside the letter.
std::wstring Composed(const std::wstring& text) {
    const int length = static_cast<int>(text.size());
    const int estimate = NormalizeString(NormalizationC, text.data(), length, nullptr, 0);
    if (estimate <= 0) {
        return text;
    }
    std::wstring composed(static_cast<size_t>(estimate), L'\0');
    const int written =
        NormalizeString(NormalizationC, text.data(), length, composed.data(), estimate);
    if (written <= 0) {
        return text;  // not well-formed, such as half of a pair
    }
    composed.resize(static_cast<size_t>(written));
    return composed;
}

std::uint8_t ByteOf(float value) {
    return static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255));
}

// Turns what the layout draws into layers. An emoji of a color font becomes
// the layers of its picture, each in its color, as Windows defines them in the
// font. Text and lines are in the color of the text.
class OutlineRenderer final : public OnTheStack<IDWriteTextRenderer, IDWritePixelSnapping> {
public:
    OutlineRenderer(IDWriteFactory2* factory, const CaptionFace& face,
                    std::vector<CaptionLayer>& layers)
        : factory_(factory), face_(face), layers_(layers) {}

    // Outlines in units of the layout, which the caption scales as a whole.
    STDMETHOD(IsPixelSnappingDisabled)(void*, BOOL* disabled) override {
        *disabled = TRUE;
        return S_OK;
    }
    STDMETHOD(GetCurrentTransform)(void*, DWRITE_MATRIX* transform) override {
        *transform = DWRITE_MATRIX{1, 0, 0, 1, 0, 0};
        return S_OK;
    }
    STDMETHOD(GetPixelsPerDip)(void*, FLOAT* pixels) override {
        *pixels = 1;
        return S_OK;
    }

    STDMETHOD(DrawGlyphRun)(void*, FLOAT x, FLOAT y, DWRITE_MEASURING_MODE mode,
                            const DWRITE_GLYPH_RUN* glyphRun,
                            const DWRITE_GLYPH_RUN_DESCRIPTION* description, IUnknown*) override {
        DWRITE_GLYPH_RUN run = *glyphRun;
        if (face_.simulated && SameFace(run.fontFace, face_.plain.Get())) {
            run.fontFace = face_.simulated.Get();
        }
        ComPtr<IDWriteColorGlyphRunEnumerator> colors;
        const HRESULT translated =
            factory_->TranslateColorGlyphRun(x, y, &run, description, mode, nullptr, 0, &colors);
        if (translated == DWRITE_E_NOCOLOR) {
            return Add(run, x, y, std::nullopt);
        }
        if (FAILED(translated)) {
            return translated;
        }
        BOOL more = FALSE;
        while (SUCCEEDED(colors->MoveNext(&more)) && more) {
            const DWRITE_COLOR_GLYPH_RUN* layer = nullptr;
            if (FAILED(colors->GetCurrentRun(&layer))) {
                return E_FAIL;
            }
            std::optional<core::Color> color;
            if (layer->paletteIndex != kTextColorLayer) {
                const DWRITE_COLOR_F& c = layer->runColor;
                color = core::Color{ByteOf(c.a), ByteOf(c.r), ByteOf(c.g), ByteOf(c.b)};
            }
            const HRESULT added =
                Add(layer->glyphRun, layer->baselineOriginX, layer->baselineOriginY, color);
            if (FAILED(added)) {
                return added;
            }
        }
        return S_OK;
    }
    STDMETHOD(DrawUnderline)(void*, FLOAT x, FLOAT y, const DWRITE_UNDERLINE* underline,
                             IUnknown*) override {
        AddBar(x, y + underline->offset, underline->width, underline->thickness);
        return S_OK;
    }
    STDMETHOD(DrawStrikethrough)(void*, FLOAT x, FLOAT y, const DWRITE_STRIKETHROUGH* strikethrough,
                                 IUnknown*) override {
        AddBar(x, y + strikethrough->offset, strikethrough->width, strikethrough->thickness);
        return S_OK;
    }
    // A caption has no objects in its text.
    STDMETHOD(DrawInlineObject)(void*, FLOAT, FLOAT, IDWriteInlineObject*, BOOL, BOOL,
                                IUnknown*) override {
        return S_OK;
    }

private:
    // Text joins a layer of text just before it, so that plain text is one path,
    // as GDI+ made it. Layers of color stay apart, in the order of the font.
    gp::GraphicsPath& PathFor(std::optional<core::Color> color) {
        if (!color && !layers_.empty() && !layers_.back().color) {
            return *layers_.back().path;
        }
        layers_.push_back({std::make_unique<gp::GraphicsPath>(gp::FillModeWinding), color});
        return *layers_.back().path;
    }

    // The letters stand where the layout puts them, which is where the font
    // does: with the room that it gives each letter, and with its pairs of
    // letters moved together.
    HRESULT Add(const DWRITE_GLYPH_RUN& run, float x, float y, std::optional<core::Color> color) {
        PathSink sink(PathFor(color), x, y);
        return run.fontFace->GetGlyphRunOutline(run.fontEmSize, run.glyphIndices, run.glyphAdvances,
                                                run.glyphOffsets, run.glyphCount, run.isSideways,
                                                run.bidiLevel % 2 != 0, &sink);
    }

    // The font gives where a line starts. GDI+ centered the line there, so the
    // caption does.
    void AddBar(float x, float y, float width, float thickness) {
        PathFor(std::nullopt).AddRectangle(gp::RectF(x, y - thickness / 2, width, thickness));
    }

    IDWriteFactory2* factory_;
    const CaptionFace& face_;
    std::vector<CaptionLayer>& layers_;
};

}  // namespace

std::vector<CaptionLayer> CaptionOutlines(const std::wstring& caption, const CaptionFont& font) {
    std::vector<CaptionLayer> layers;
    const std::wstring text = Composed(caption);
    ComPtr<IDWriteFactory2> factory;
    CaptionFace face;
    ComPtr<IDWriteTextLayout> layout;
    if (text.empty() ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory2),
                                   reinterpret_cast<IUnknown**>(factory.GetAddressOf()))) ||
        !ChooseFace(factory.Get(), font, face) ||
        FAILED(factory->CreateTextLayout(text.data(), static_cast<UINT32>(text.size()),
                                         face.format.Get(), kLayoutWidth, kLayoutSize * 2,
                                         &layout))) {
        return layers;
    }
    const DWRITE_TEXT_RANGE all{0, static_cast<UINT32>(text.size())};
    layout->SetUnderline(font.underline ? TRUE : FALSE, all);
    layout->SetStrikethrough(font.strikeout ? TRUE : FALSE, all);
    OutlineRenderer renderer(factory.Get(), face, layers);
    if (FAILED(layout->Draw(nullptr, &renderer, 0, 0))) {
        layers.clear();
    }
    return layers;
}

}  // namespace polarpins::render
