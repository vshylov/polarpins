// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/help_page_view.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <iterator>
#include <memory>
#include <numbers>
#include <utility>

using Microsoft::WRL::ComPtr;

namespace polarpins::render {
namespace {

// The colors of the page.
constexpr UINT32 kSky = 0x0A1543;
// The taskbar, light and in a dark window: ui/help_scenes.cpp draws the taskbar so. Each is a
// little apart from the sheet of its look, or the pictures on it would have no edge.
constexpr UINT32 kTaskbar = 0xEEF3FA;
constexpr UINT32 kDarkTaskbar = 0x2A3149;
constexpr UINT32 kShadow = 0x030618;

// The drawing of the wallpaper is 1600 by 1000, whatever size its picture has. Its sky alone is
// what `svgView(viewBox(0,0,1600,600))` showed of it: the middle of the upper six tenths, as
// large as the whole drawing.
constexpr float kWallpaperWidth = 1600;
constexpr float kWallpaperHeight = 1000;
constexpr D2D1_RECT_F kWholeWallpaper = {0, 0, 1600, 1000};
constexpr D2D1_RECT_F kNightSky = {320, 0, 1280, 600};

constexpr float kLogoSide = 44;
constexpr float kLogoGap = 14;
constexpr float kEyebrowLine = 11;
constexpr float kEyebrowGap = 5;
constexpr float kEyebrowMark = 15;  // the pin before the small line, and the room after it
constexpr float kTopicRoom = 20;    // above the heading of a topic that opens
constexpr float kSheetEnd = 56;     // the room below the last block
// The taskbar that a picture ends with: ui/help_scenes.cpp draws it this high.
constexpr float kTaskbarHeight = 48;

// What the name begins with under which the wallpaper of a width is made ahead, before that
// width in pixels. No picture of the program has such a name: a page names those by a word.
constexpr std::wstring_view kWallpaperAhead = L"wallpaper:";

D2D1_COLOR_F Rgb(UINT32 rgb, float alpha = 1.0f) {
    return D2D1::ColorF(rgb, alpha);
}

D2D1_COLOR_F OfTheme(int index) {
    const COLORREF color = GetSysColor(index);
    return D2D1::ColorF(static_cast<float>(GetRValue(color)) / 255.0f,
                        static_cast<float>(GetGValue(color)) / 255.0f,
                        static_cast<float>(GetBValue(color)) / 255.0f);
}

D2D1_RECT_F Edges(const core::RectF& box) {
    return {box.x, box.y, box.right(), box.bottom()};
}

D2D1_RECT_F Inset(const D2D1_RECT_F& box, float by) {
    return {box.left + by, box.top + by, box.right - by, box.bottom - by};
}

DWRITE_TEXT_RANGE RangeOf(core::HelpRange range) {
    return {static_cast<UINT32>(range.start), static_cast<UINT32>(range.length)};
}

bool IsOnCover(core::HelpBlockKind kind) {
    return kind == core::HelpBlockKind::Eyebrow || kind == core::HelpBlockKind::Title;
}

std::wstring WallpaperAheadName(int width) {
    return std::format(L"{}{}", kWallpaperAhead, width);
}

// The wallpaper `width` pixels wide, in its own shape. Empty if Windows cannot read it.
core::PixelBuffer WallpaperAt(ImageCodec& codec, std::string_view bytes, int width) {
    int ownWidth = 0;
    int ownHeight = 0;
    if (!codec.SizeOfBytes(bytes, ownWidth, ownHeight) || ownWidth <= 0) {
        return {};
    }
    const int rows = static_cast<int>(std::lround(
        static_cast<float>(width) * static_cast<float>(ownHeight) / static_cast<float>(ownWidth)));
    return codec.DecodeBytes(bytes, width, std::max(rows, 1));
}

}  // namespace

HelpPageView::HelpPageView(core::HelpPage page, HelpFiles files, HelpScenePictures scenes)
    : page_(std::move(page)), files_(std::move(files)), scenes_(std::move(scenes)) {
    locale_ = page_.language.empty() ? L"en" : page_.language;
    sizes_.resize(page_.blocks.size());
    sceneSizes_.resize(page_.blocks.size());
    // The size of a picture is in its header: nothing is decoded for the layout. A picture
    // that the program draws has the size that the page expects, until it is drawn.
    for (size_t i = 0; i < page_.blocks.size(); ++i) {
        const core::HelpBlock& block = page_.blocks[i];
        int width = 0;
        int height = 0;
        if (block.kind != core::HelpBlockKind::Picture) {
            continue;
        }
        if (!core::HelpSceneOf(block.picture).empty()) {
            sceneSizes_[i] = {static_cast<float>(block.pictureWidth),
                              static_cast<float>(block.pictureHeight)};
        } else if (files_ && codec_.SizeOfBytes(files_(block.picture), width, height)) {
            sizes_[i] = {width, height};
        }
    }
    // The wallpaper as well: how wide it is decoded for a place depends on its own width.
    int width = 0;
    int height = 0;
    if (files_ && codec_.SizeOfBytes(files_(kHelpWallpaperFile), width, height)) {
        wallpaperSize_ = {width, height};
    }

    ComPtr<ID2D1DCRenderTarget> target;
    // The page is drawn into a bitmap of the pane, which the window copies to the screen. The
    // pixels of that bitmap have no transparency.
    const D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_SOFTWARE,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
    const D2D1_GRADIENT_STOP pin[] = {
        {0.0f, Rgb(0xFFA596)}, {0.42f, Rgb(0xF0463E)}, {1.0f, Rgb(0x9E1717)}};
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, direct2d_.GetAddressOf())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   &directWrite_)) ||
        FAILED(directWrite_->GetSystemFontCollection(&fonts_)) ||
        FAILED(direct2d_->CreateDCRenderTarget(&properties, &target)) ||
        FAILED(target->CreateGradientStopCollection(pin, 3, &pinStops_))) {
        return;
    }
    // The "&" of such a pointer gives the place for what it points to, not its own address.
    for (ComPtr<ID2D1SolidColorBrush>* brush :
         {std::addressof(paint_), std::addressof(text_), std::addressof(ink_),
          std::addressof(link_), std::addressof(pointedLink_), std::addressof(quiet_),
          std::addressof(markText_), std::addressof(currentMarkText_)}) {
        if (FAILED(target->CreateSolidColorBrush(Rgb(0), brush->GetAddressOf()))) {
            return;
        }
    }
    // WebView2 smoothed the letters of this page in gray, without the colors of ClearType, and
    // the page keeps that look. The gray smoothing of Direct2D has few shades for it, at 200 %
    // only five, and letters with steps along their curves. So ClearType draws the letters with
    // its color turned off, in more than a hundred shades, and smooths them from top to bottom
    // at every size, which Windows otherwise leaves to the font. How dark the letters are is as
    // Windows has it for the main screen.
    target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    ComPtr<IDWriteRenderingParams> ofWindows;
    ComPtr<IDWriteRenderingParams> gray;
    constexpr float kNoColor = 0;
    if (SUCCEEDED(directWrite_->CreateRenderingParams(&ofWindows)) &&
        SUCCEEDED(directWrite_->CreateCustomRenderingParams(
            ofWindows->GetGamma(), ofWindows->GetEnhancedContrast(), kNoColor,
            ofWindows->GetPixelGeometry(), DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, &gray))) {
        target->SetTextRenderingParams(gray.Get());
        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
    }
    target_ = target;

    // The families of the page, each with what it falls back to.
    const std::wstring plainFamily = FirstFamily({L"Segoe UI Variable Display", L"Segoe UI"});
    families_[static_cast<size_t>(core::HelpFace::Text)] =
        FirstFamily({L"Segoe UI Variable Text", L"Segoe UI"});
    families_[static_cast<size_t>(core::HelpFace::Interface)] = plainFamily;
    families_[static_cast<size_t>(core::HelpFace::Banner)] =
        FirstFamily({L"Sitka Banner", L"Sitka Display", L"Sitka Heading", L"Georgia"});
    families_[static_cast<size_t>(core::HelpFace::Heading)] =
        FirstFamily({L"Sitka Heading", L"Sitka Subheading", L"Sitka Text", L"Georgia"});
    serif_ = FirstFamily({L"Georgia", L"Times New Roman"});
    // Sitka and Georgia have no letters of these languages, and Windows would take a font for
    // the headings that does not go with the text under them.
    if (locale_.starts_with(L"ja") || locale_.starts_with(L"ko") || locale_.starts_with(L"zh")) {
        families_[static_cast<size_t>(core::HelpFace::Heading)] = plainFamily;
    }
    // Segoe UI has no Japanese letters. DirectWrite takes Yu Gothic UI for them, whose kana are
    // narrow, and the browser took Yu Gothic, with letters of the full width. The page keeps
    // that look, so the font is named.
    ComPtr<IDWriteFactory2> newer;
    ComPtr<IDWriteFontFallbackBuilder> builder;
    ComPtr<IDWriteFontFallback> usual;
    if (locale_.starts_with(L"ja") && SUCCEEDED(directWrite_.As(&newer)) &&
        SUCCEEDED(newer->CreateFontFallbackBuilder(&builder)) &&
        SUCCEEDED(newer->GetSystemFontFallback(&usual))) {
        const DWRITE_UNICODE_RANGE japanese[] = {
            {0x2E80, 0x9FFF}, {0xF900, 0xFAFF}, {0xFE30, 0xFE4F}, {0xFF00, 0xFFEF}};
        const wchar_t* families[] = {L"Yu Gothic"};
        if (SUCCEEDED(builder->AddMapping(japanese, 4, families, 1)) &&
            SUCCEEDED(builder->AddMappings(usual.Get()))) {
            builder->CreateFontFallback(&fallback_);
        }
    }
    UseColors();
}

HelpPageView::~HelpPageView() = default;

void HelpPageView::SetScale(float scale) {
    if (scale > 0 && scale != scale_) {
        scale_ = scale;
        // They were made for the pixels of another scale.
        pictures_.clear();
        logo_.Reset();
        if (ahead_) {
            ahead_->Forget();
        }
    }
}

void HelpPageView::SetContrast(bool contrast) {
    if (contrast != contrast_) {
        ForgetScenes();  // the program has other colors now, and so have its pictures
    }
    contrast_ = contrast;
    UseColors();
}

void HelpPageView::SetDark(bool dark) {
    if (dark != dark_) {
        ForgetScenes();
    }
    dark_ = dark;
    UseColors();
}

void HelpPageView::ForgetScenes() {
    std::erase_if(pictures_, [this](const auto& kept) {
        return !core::HelpSceneOf(page_.blocks[kept.first].picture).empty();
    });
    if (ahead_) {
        ahead_->Forget();
    }
}

void HelpPageView::SetScenes(HelpScenePictures scenes) {
    scenes_ = std::move(scenes);
    ForgetScenes();
    if (ahead_) {
        ahead_->Forget(MakerOfPictures());
    }
}

void HelpPageView::UseColors() {
    if (contrast_) {
        const D2D1_COLOR_F text = OfTheme(COLOR_WINDOWTEXT);
        const D2D1_COLOR_F ground = OfTheme(COLOR_WINDOW);
        const D2D1_COLOR_F link = OfTheme(COLOR_HOTLIGHT);
        // A key, a note and a warning are outlines there, with nothing filled.
        colors_ = {.ground = ground,
                   .text = text,
                   .ink = text,
                   .link = link,
                   .pointedLink = link,
                   .line = text,
                   .marker = text,
                   .title = text,
                   .eyebrow = text,
                   .mark = OfTheme(COLOR_HIGHLIGHT),
                   .markText = OfTheme(COLOR_HIGHLIGHTTEXT),
                   .currentMark = text,
                   .currentMarkText = ground,
                   .key = text,
                   .note = ground,
                   .noteEdge = text,
                   .warning = ground,
                   .warningEdge = text,
                   .noteMark = text,
                   .onMark = text};
    } else if (dark_) {
        // The sheet is as dark as the sky of the cover, and bluish as it is: the colors of the
        // light sheet, turned around. What a search has found stays on its yellow, with dark
        // letters.
        colors_ = {.ground = Rgb(0x1C2031),
                   .text = Rgb(0xD6DBE8),
                   .ink = Rgb(0xFFFFFF),
                   .link = Rgb(0x7FB6FF),
                   .pointedLink = Rgb(0xA9CEFF),
                   .line = Rgb(0x353C55),
                   .marker = Rgb(0x8A93AD),
                   .title = Rgb(0xFFFFFF),
                   .eyebrow = Rgb(0xFFFFFF, 0.78f),
                   .mark = Rgb(0xFFE26A),
                   .markText = Rgb(0),
                   .currentMark = Rgb(0xFF9632),
                   .currentMarkText = Rgb(0),
                   .key = Rgb(0x4C5574),
                   .note = Rgb(0x202C47),
                   .noteEdge = Rgb(0x30497A),
                   .warning = Rgb(0x3A2525),
                   .warningEdge = Rgb(0x6E3B37),
                   .noteMark = Rgb(0x3D7FD6),
                   .onMark = Rgb(0xFFFFFF)};
    } else {
        colors_ = {.ground = Rgb(0xFFFFFF),
                   .text = Rgb(0x1E2440),
                   .ink = Rgb(0x131936),
                   .link = Rgb(0x005FB8),
                   .pointedLink = Rgb(0x004A90),
                   .line = Rgb(0xDAE1EE),
                   .marker = Rgb(0x8A93AD),
                   .title = Rgb(0xFFFFFF),
                   .eyebrow = Rgb(0xFFFFFF, 0.78f),
                   .mark = Rgb(0xFFE26A),
                   .markText = Rgb(0),
                   .currentMark = Rgb(0xFF9632),
                   .currentMarkText = Rgb(0),
                   .key = Rgb(0xCFD7E6),
                   .note = Rgb(0xF0F5FC),
                   .noteEdge = Rgb(0xD5E2F3),
                   .warning = Rgb(0xFDF3F1),
                   .warningEdge = Rgb(0xF1D2CD),
                   .noteMark = Rgb(0x1A5FB4),
                   .onMark = Rgb(0xFFFFFF)};
    }
    if (!ok()) {
        return;
    }
    text_->SetColor(colors_.text);
    ink_->SetColor(colors_.ink);
    link_->SetColor(colors_.link);
    pointedLink_->SetColor(colors_.pointedLink);
    quiet_->SetColor(colors_.eyebrow);
    markText_->SetColor(colors_.markText);
    currentMarkText_->SetColor(colors_.currentMarkText);
}

std::wstring HelpPageView::FirstFamily(std::initializer_list<const wchar_t*> names) const {
    for (const wchar_t* name : names) {
        UINT32 index = 0;
        BOOL exists = FALSE;
        if (SUCCEEDED(fonts_->FindFamilyName(name, &index, &exists)) && exists) {
            return name;
        }
    }
    return L"Segoe UI";
}

HelpPageView::Face HelpPageView::FaceOf(const std::wstring& family, DWRITE_FONT_WEIGHT weight) {
    const std::wstring key = std::format(L"{}/{}", family, static_cast<int>(weight));
    if (const auto known = faces_.find(key); known != faces_.end()) {
        return known->second;
    }
    Face face;
    UINT32 index = 0;
    BOOL exists = FALSE;
    ComPtr<IDWriteFontFamily> found;
    ComPtr<IDWriteFont> font;
    if (SUCCEEDED(fonts_->FindFamilyName(family.c_str(), &index, &exists)) && exists &&
        SUCCEEDED(fonts_->GetFontFamily(index, &found)) &&
        SUCCEEDED(found->GetFirstMatchingFont(weight, DWRITE_FONT_STRETCH_NORMAL,
                                              DWRITE_FONT_STYLE_NORMAL, &font))) {
        DWRITE_FONT_METRICS metrics{};
        font->GetMetrics(&metrics);
        if (metrics.designUnitsPerEm > 0) {
            face.ascent = static_cast<float>(metrics.ascent) / metrics.designUnitsPerEm;
            face.descent = static_cast<float>(metrics.descent) / metrics.designUnitsPerEm;
        }
    }
    faces_.try_emplace(key, face);
    return face;
}

// The text of a block in its letters, as wide as `width`, with its bold words and its keys.
// The colors of its parts come from ColorWords.
HelpPageView::Words HelpPageView::MakeWords(const core::HelpBlock& block, float width) {
    Words words;
    const core::HelpLetters letters = core::HelpLettersOf(block.kind, look_);
    const std::wstring& family = families_[static_cast<size_t>(letters.face)];
    const DWRITE_FONT_WEIGHT weight =
        letters.semibold ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL;
    ComPtr<IDWriteTextFormat> format;
    if (FAILED(directWrite_->CreateTextFormat(family.c_str(), nullptr, weight,
                                              DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                              letters.size, locale_.c_str(), &format))) {
        return words;
    }
    // A word that is longer than the line is broken, as `overflow-wrap: break-word` did.
    format->SetWordWrapping(DWRITE_WORD_WRAPPING_EMERGENCY_BREAK);
    if (ComPtr<IDWriteTextFormat1> newer; fallback_ && SUCCEEDED(format.As(&newer))) {
        newer->SetFontFallback(fallback_.Get());
    }
    words.shown = core::HelpTextForLayout(block);
    std::wstring& text = words.shown.text;
    if (block.kind == core::HelpBlockKind::Eyebrow) {
        CharUpperBuffW(text.data(), static_cast<DWORD>(text.size()));
    }
    const UINT32 length = static_cast<UINT32>(text.size());
    if (FAILED(directWrite_->CreateTextLayout(text.data(), length, format.Get(),
                                              std::max(width, 1.0f), 1.0e6f, &words.layout))) {
        return words;
    }
    IDWriteTextLayout* layout = words.layout.Get();
    // Every line is as high as the look of its block says, with the letters in the middle. The
    // browser rounded what the letters have above and below the baseline to whole pixels.
    const Face face = FaceOf(family, weight);
    words.ascent = std::round(face.ascent * letters.size);
    words.descent = std::round(face.descent * letters.size);
    words.line = letters.line;
    words.baseline = (letters.line - (words.ascent + words.descent)) / 2 + words.ascent;
    layout->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, words.line, words.baseline);

    ComPtr<IDWriteTextLayout1> spacing;
    words.layout.As(&spacing);
    if (block.kind == core::HelpBlockKind::Eyebrow && spacing) {
        spacing->SetCharacterSpacing(0, letters.size * 0.1f, 0, {0, length});
    }
    for (const core::HelpRange& range : block.strong) {
        layout->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD, RangeOf(words.shown.Shown(range)));
    }
    const std::wstring& plainFamily = families_[static_cast<size_t>(core::HelpFace::Interface)];
    const float keySize = core::HelpKeySize(letters.size);
    const float keyRoom = core::HelpKeyRoom(keySize);
    for (const core::HelpRange& range : block.keys) {
        const DWRITE_TEXT_RANGE key = RangeOf(words.shown.Shown(range));
        if (key.length == 0) {
            continue;
        }
        layout->SetFontFamilyName(plainFamily.c_str(), key);
        layout->SetFontSize(keySize, key);
        layout->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD, key);
        // The frame of a key and the room inside it stand before its first letter and after
        // its last one.
        if (spacing && key.length == 1) {
            spacing->SetCharacterSpacing(keyRoom, keyRoom, 0, key);
        } else if (spacing) {
            spacing->SetCharacterSpacing(keyRoom, 0, 0, {key.startPosition, 1});
            spacing->SetCharacterSpacing(0, keyRoom, 0, {key.startPosition + key.length - 1, 1});
        }
    }
    for (const core::HelpRange& range : block.quiet) {
        const DWRITE_TEXT_RANGE quiet = RangeOf(words.shown.Shown(range));
        layout->SetFontFamilyName(plainFamily.c_str(), quiet);
        layout->SetFontSize(core::HelpQuietSize(letters.size), quiet);
        layout->SetFontWeight(DWRITE_FONT_WEIGHT_NORMAL, quiet);
    }
    DWRITE_TEXT_METRICS metrics{};
    layout->GetMetrics(&metrics);
    words.lines = metrics.lineCount;
    words.height = static_cast<float>(metrics.lineCount) * words.line;
    return words;
}

// Gives the parts of the text of a block their colors: bold words, keys and links, the version,
// what a search has found, and the link under the pointer.
void HelpPageView::ColorWords(size_t index) {
    const Words& words = placed_[index].words;
    IDWriteTextLayout* layout = words.layout.Get();
    if (!layout) {
        return;
    }
    const core::HelpBlock& block = page_.blocks[index];
    const auto color = [&](ID2D1Brush* brush, core::HelpRange range) {
        layout->SetDrawingEffect(brush, RangeOf(words.shown.Shown(range)));
    };
    layout->SetDrawingEffect(nullptr, {0, static_cast<UINT32>(words.shown.text.size())});
    for (const core::HelpRange& range : block.strong) {
        color(ink_.Get(), range);
    }
    for (const core::HelpRange& range : block.keys) {
        color(ink_.Get(), range);
    }
    for (size_t link = 0; link < block.links.size(); ++link) {
        const bool pointed = pointed_ == HelpLinkPlace{index, link};
        color(pointed ? pointedLink_.Get() : link_.Get(), block.links[link].range);
    }
    for (const core::HelpRange& range : block.quiet) {
        color(quiet_.Get(), range);
    }
    for (size_t mark = 0; mark < marks_.size(); ++mark) {
        if (marks_[mark].block == index) {
            color(currentMark_ == mark ? currentMarkText_.Get() : markText_.Get(),
                  marks_[mark].range);
        }
    }
}

std::vector<DWRITE_HIT_TEST_METRICS> HelpPageView::PiecesOf(const Words& words,
                                                            core::HelpRange range) {
    const DWRITE_TEXT_RANGE shown = RangeOf(words.shown.Shown(range));
    if (!words.layout || shown.length == 0) {
        return {};
    }
    UINT32 count = 0;
    words.layout->HitTestTextRange(shown.startPosition, shown.length, 0, 0, nullptr, 0, &count);
    std::vector<DWRITE_HIT_TEST_METRICS> pieces(count);
    if (count > 0 && FAILED(words.layout->HitTestTextRange(shown.startPosition, shown.length, 0, 0,
                                                           pieces.data(), count, &count))) {
        count = 0;
    }
    pieces.resize(count);
    // A line that breaks at a space keeps the space at its end, and DirectWrite counts it in.
    // The browser drew nothing of it: a link ended with its last word, not with a line under
    // the space after it.
    for (size_t i = 0; i + 1 < pieces.size(); ++i) {
        DWRITE_HIT_TEST_METRICS& piece = pieces[i];
        const size_t last = static_cast<size_t>(piece.textPosition) + piece.length - 1;
        FLOAT x = 0;
        FLOAT y = 0;
        DWRITE_HIT_TEST_METRICS space{};
        if (piece.length > 1 && last < words.shown.text.size() && words.shown.text[last] == L' ' &&
            SUCCEEDED(words.layout->HitTestTextPosition(static_cast<UINT32>(last), FALSE, &x, &y,
                                                        &space))) {
            piece.width = std::max(piece.width - space.width, 0.0f);
        }
    }
    return pieces;
}

void HelpPageView::Layout(float pane, float bar) {
    needsLayout_ = false;
    placed_.clear();
    tops_.clear();
    topics_.clear();
    height_ = 0;
    if (!ok()) {
        return;
    }
    content_ = std::max(pane - bar, 0.0f);
    look_ = core::HelpLookFor(pane, bar);
    const core::HelpLook& look = look_;
    const std::vector<core::HelpBlock>& blocks = page_.blocks;
    placed_.resize(blocks.size());

    // The cover: the logo, and beside it the small line and the name of the program.
    const float beside = look.tiny ? 0.0f : kLogoSide + kLogoGap;
    const float coverLeft = look.column + look.side + beside;
    const float coverWidth = std::max(look.columnWidth - 2 * look.side - beside, 0.0f);
    float y = look.coverTop;
    for (size_t i = 0; i < blocks.size(); ++i) {
        const core::HelpBlock& block = blocks[i];
        Placed& placed = placed_[i];
        if (block.kind == core::HelpBlockKind::Eyebrow) {
            placed.words = MakeWords(block, coverWidth - kEyebrowMark);
            placed.box = {coverLeft, y, coverWidth, kEyebrowLine};
            placed.text = {coverLeft + kEyebrowMark, y};
            y += kEyebrowLine + kEyebrowGap;
        } else if (block.kind == core::HelpBlockKind::Title) {
            placed.words = MakeWords(block, coverWidth);
            placed.box = {coverLeft, y, coverWidth, placed.words.height};
            placed.text = {coverLeft, y};
            y += placed.words.height;
            // The first topic opens with the whole cover.
            tops_[block.anchor] = 0;
            topics_.emplace_back(0.0f, i);
        }
    }
    logoAt_ = {look.column + look.side, look.coverTop + (y - look.coverTop - kLogoSide) / 2};
    coverBottom_ = y + look.coverBottom;

    // The sheet. Of the rooms that two blocks ask for where they meet, the larger one counts.
    const float left = look.column + look.side;
    const float width = std::max(look.columnWidth - 2 * look.side, 0.0f);
    y = coverBottom_;
    float room = 0;
    bool first = true;
    size_t group = 0;
    for (size_t i = 0; i < blocks.size(); ++i) {
        const core::HelpBlock& block = blocks[i];
        if (IsOnCover(block.kind)) {
            continue;
        }
        Placed& placed = placed_[i];
        const core::HelpFrame frame = core::HelpFrameOf(block, look, first);
        const float top = y + std::max(room, frame.above);
        float height = 0;
        if (block.kind == core::HelpBlockKind::Picture) {
            const core::HelpFigure figure =
                core::HelpSceneOf(block.picture).empty()
                    ? core::HelpFigureOf(block, look, width, sizes_[i].cx, sizes_[i].cy)
                    : core::HelpFigureOfSize(block, look, width, sceneSizes_[i].width,
                                             sceneSizes_[i].height);
            placed.picture = {left + figure.left, top + figure.top, figure.width,
                              figure.pictureHeight};
            height = figure.height;
        } else {
            placed.words = MakeWords(block, width - frame.textLeft - frame.textRight);
            placed.text = {left + frame.textLeft, top + frame.textTop};
            height = std::max(frame.textTop + placed.words.height + frame.textBottom, frame.least);
        }
        placed.box = {left, top, width, height};
        placed.rule = frame.rule;
        if (!block.anchor.empty()) {
            const float opens = top + frame.textTop - kTopicRoom;
            tops_[block.anchor] = opens;
            topics_.emplace_back(opens, i);
        }
        if (block.kind == core::HelpBlockKind::Option) {
            // The rows of a list of options have one frame.
            if (block.number == 1) {
                group = i;
            }
            if (block.lastOfList) {
                for (size_t row = group; row <= i; ++row) {
                    placed_[row].groupTop = placed_[group].box.y;
                    placed_[row].groupBottom = top + height;
                }
            }
        }
        y = top + height;
        room = frame.below;
        first = false;
    }
    height_ = y + room + kSheetEnd;
    for (size_t i = 0; i < placed_.size(); ++i) {
        ColorWords(i);
    }
}

std::optional<float> HelpPageView::TopOf(std::wstring_view anchor) const {
    const auto found = tops_.find(anchor);
    if (found == tops_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::wstring_view HelpPageView::TopicAt(float top) const {
    std::wstring_view anchor;
    for (const auto& [opens, block] : topics_) {
        // Half a pixel more: a pane stands on whole pixels of the screen.
        if (anchor.empty() || opens <= top + 0.5f) {
            anchor = page_.blocks[block].anchor;
        }
    }
    return anchor;
}

core::RectF HelpPageView::BoxOf(size_t block) const {
    return block < placed_.size() ? placed_[block].box : core::RectF{};
}

core::RectF HelpPageView::PictureBoxOf(size_t block) const {
    return block < placed_.size() ? placed_[block].picture : core::RectF{};
}

unsigned HelpPageView::LinesOf(size_t block) const {
    return block < placed_.size() ? placed_[block].words.lines : 0;
}

std::vector<core::RectF> HelpPageView::BoxesOf(size_t block, core::HelpRange range) const {
    std::vector<core::RectF> boxes;
    if (block >= placed_.size()) {
        return boxes;
    }
    const Placed& placed = placed_[block];
    for (const DWRITE_HIT_TEST_METRICS& piece : PiecesOf(placed.words, range)) {
        // As high as the letters, not as the line.
        boxes.push_back({placed.text.x + piece.left,
                         placed.text.y + piece.top + placed.words.baseline - placed.words.ascent,
                         piece.width, placed.words.ascent + placed.words.descent});
    }
    return boxes;
}

std::vector<size_t> HelpPageView::LineStartsOf(size_t block) const {
    const Words* words = block < placed_.size() ? &placed_[block].words : nullptr;
    UINT32 count = 0;
    if (!words || !words->layout) {
        return {};
    }
    words->layout->GetLineMetrics(nullptr, 0, &count);
    std::vector<DWRITE_LINE_METRICS> lines(count);
    if (count == 0 || FAILED(words->layout->GetLineMetrics(lines.data(), count, &count))) {
        return {};
    }
    // A line begins in the text of the layout, which has marks that the block does not: it
    // begins in the block with the first letter that is there.
    const std::vector<size_t>& places = words->shown.places;
    std::vector<size_t> starts{0};
    size_t at = 0;
    for (const DWRITE_LINE_METRICS& line : lines) {
        const auto letter = std::ranges::lower_bound(places, at);
        const auto start = static_cast<size_t>(letter - places.begin());
        if (start > starts.back() && start + 1 < places.size()) {
            starts.push_back(start);
        }
        at += line.length;
    }
    return starts;
}

std::optional<size_t> HelpPageView::PlaceAt(size_t block, float x, float y) const {
    const Placed* placed = block < placed_.size() ? &placed_[block] : nullptr;
    if (!placed || !placed->words.layout || y < placed->text.y ||
        y >= placed->text.y + placed->words.height) {
        return std::nullopt;
    }
    BOOL trailing = FALSE;
    BOOL inside = FALSE;
    DWRITE_HIT_TEST_METRICS letter{};
    if (FAILED(placed->words.layout->HitTestPoint(x - placed->text.x, y - placed->text.y, &trailing,
                                                  &inside, &letter))) {
        return std::nullopt;
    }
    // The layout has marks that the block does not. Before a letter is before the last letter
    // of the block that is there or earlier, and after it before the next one that is there or
    // later.
    const std::vector<size_t>& places = placed->words.shown.places;
    if (trailing) {
        const auto next = std::ranges::lower_bound(
            places, static_cast<size_t>(letter.textPosition) + letter.length);
        return std::min(static_cast<size_t>(next - places.begin()), places.size() - 1);
    }
    const auto after = std::ranges::upper_bound(places, static_cast<size_t>(letter.textPosition));
    return after == places.begin() ? 0 : static_cast<size_t>(after - places.begin()) - 1;
}

std::optional<HelpLinkPlace> HelpPageView::LinkAt(float x, float y) const {
    for (size_t i = 0; i < placed_.size(); ++i) {
        const Placed& placed = placed_[i];
        const core::HelpBlock& block = page_.blocks[i];
        if (!placed.words.layout || block.links.empty() || y < placed.box.y ||
            y >= placed.box.bottom()) {
            continue;
        }
        BOOL trailing = FALSE;
        BOOL inside = FALSE;
        DWRITE_HIT_TEST_METRICS letter{};
        if (FAILED(placed.words.layout->HitTestPoint(x - placed.text.x, y - placed.text.y,
                                                     &trailing, &inside, &letter)) ||
            !inside) {
            continue;
        }
        for (size_t link = 0; link < block.links.size(); ++link) {
            const core::HelpRange shown = placed.words.shown.Shown(block.links[link].range);
            if (letter.textPosition >= shown.start &&
                letter.textPosition < shown.start + shown.length) {
                return HelpLinkPlace{i, link};
            }
        }
    }
    return std::nullopt;
}

const core::HelpLink* HelpPageView::Link(HelpLinkPlace place) const {
    if (place.block >= page_.blocks.size() ||
        place.link >= page_.blocks[place.block].links.size()) {
        return nullptr;
    }
    return &page_.blocks[place.block].links[place.link];
}

void HelpPageView::SetPointedLink(std::optional<HelpLinkPlace> link) {
    const std::optional<HelpLinkPlace> before = std::exchange(pointed_, link);
    for (const std::optional<HelpLinkPlace>& changed : {before, pointed_}) {
        if (changed && changed->block < placed_.size()) {
            ColorWords(changed->block);
        }
    }
}

void HelpPageView::SetFocusedLink(std::optional<HelpLinkPlace> link) {
    focused_ = link;
}

void HelpPageView::SetMarks(std::vector<HelpMark> marks, std::optional<size_t> current) {
    const std::vector<HelpMark> before = std::exchange(marks_, std::move(marks));
    currentMark_ = current;
    const std::vector<HelpMark>* const changed[] = {&before, &marks_};
    for (const std::vector<HelpMark>* marksOfOne : changed) {
        for (const HelpMark& mark : *marksOfOne) {
            if (mark.block < placed_.size()) {
                ColorWords(mark.block);
            }
        }
    }
}

// --- Pictures

ComPtr<ID2D1Bitmap> HelpPageView::BitmapOf(const core::PixelBuffer& pixels) const {
    ComPtr<ID2D1Bitmap> bitmap;
    if (!pixels.empty()) {
        const D2D1_BITMAP_PROPERTIES properties = D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
        target_->CreateBitmap(
            D2D1::SizeU(static_cast<UINT32>(pixels.width), static_cast<UINT32>(pixels.height)),
            pixels.pixels.data(), static_cast<UINT32>(pixels.width) * 4, properties, &bitmap);
    }
    return bitmap;
}

// The wallpaper in the smallest of its sizes that is at least `pixels` wide. Each size is 1.41
// times narrower than the one before, so the drawing is never made much smaller while it is
// drawn, which would make its stars flicker.
// How wide the wallpaper is decoded for a drawing that is this many pixels wide: one of a row
// of widths, each 1.41 times the one before. 0 if Windows cannot read it.
int HelpPageView::WallpaperStep(float pixels) const {
    if (wallpaperSize_.cx <= 0) {
        return 0;
    }
    constexpr float kStep = std::numbers::sqrt2_v<float>;
    constexpr float kNarrowest = 400;
    float width = static_cast<float>(wallpaperSize_.cx);
    while (width / kStep >= std::max(pixels, kNarrowest)) {
        width /= kStep;
    }
    return static_cast<int>(std::lround(width));
}

// With `mayStandIn`, on a page that is on its way, a size that is still being made ahead is
// not waited for: the nearest size that is there is given in its place, the next larger one if
// there is one. Under a picture nobody tells them apart while the page moves, and the
// wallpaper takes a tenth of a second. The page gets the right one when it arrives.
ID2D1Bitmap* HelpPageView::WallpaperFor(float pixels, bool mayStandIn) {
    const int made = WallpaperStep(pixels);
    if (made <= 0) {
        return nullptr;
    }
    if (const auto held = wallpapers_.find(made); held != wallpapers_.end()) {
        return held->second.Get();
    }
    const std::wstring name = WallpaperAheadName(made);
    if (mayStandIn && onTheWay_ && ahead_ && !ahead_->Has(name)) {
        auto other = wallpapers_.lower_bound(made);
        other = other == wallpapers_.end() && !wallpapers_.empty() ? std::prev(other) : other;
        if (other != wallpapers_.end() && other->second) {
            standIn_ = true;
            return other->second.Get();
        }
    }
    // The one that was made ahead, or else it is decoded now.
    std::optional<core::PixelBuffer> drawing = ahead_ ? ahead_->Take(name) : std::nullopt;
    if (!drawing) {
        drawing =
            WallpaperAt(codec_, files_ ? files_(kHelpWallpaperFile) : std::string_view{}, made);
    }
    return (wallpapers_[made] = BitmapOf(*drawing)).Get();
}

// The picture of a block at the size that it is drawn in. One is kept for each block, the one
// that was drawn last: a pane that gets narrower step by step asks for a picture at one size
// after another, and all of them together would be the memory of hundreds of pictures.
ID2D1Bitmap* HelpPageView::PictureOf(size_t block, int width, int height) {
    Picture& kept = pictures_[block];
    if (kept.width != width) {
        const std::wstring_view scene = core::HelpSceneOf(page_.blocks[block].picture);
        if (!scene.empty()) {
            kept.bitmap = SceneOf(block, scene, width, height);
        } else {
            const std::string_view bytes =
                files_ ? files_(page_.blocks[block].picture) : std::string_view{};
            kept.bitmap = BitmapOf(codec_.DecodeBytes(bytes, width, height));
        }
        kept.width = width;
    }
    return kept.bitmap.Get();
}

// A picture that the program draws now, for a place that is `width` by `height` pixels. If it
// comes out in another size than the page has laid out for it, the page is to be laid out
// again: the picture is as it came then, and `width` is its own. Otherwise it fits its place,
// made smaller where a narrow pane has less room for it.
ComPtr<ID2D1Bitmap> HelpPageView::SceneOf(size_t block, std::wstring_view scene, int& width,
                                          int height) {
    // The one that was made ahead, or else it is drawn now.
    std::optional<core::PixelBuffer> ahead = ahead_ ? ahead_->Take(scene) : std::nullopt;
    core::PixelBuffer pixels;
    if (ahead) {
        pixels = std::move(*ahead);
    } else if (scenes_) {
        pixels = scenes_(scene);
    }
    if (pixels.empty()) {
        return nullptr;
    }
    const D2D1_SIZE_F made{static_cast<float>(pixels.width) / scale_,
                           static_cast<float>(pixels.height) / scale_};
    D2D1_SIZE_F& known = sceneSizes_[block];
    if (std::abs(made.width - known.width) > 0.01f ||
        std::abs(made.height - known.height) > 0.01f) {
        known = made;
        needsLayout_ = true;
        width = pixels.width;
        return BitmapOf(pixels);
    }
    if (pixels.width != width || pixels.height != height) {
        pixels = codec_.Resized(pixels, width, height);
    }
    return BitmapOf(pixels);
}

bool HelpPageView::DrawScenesFor(float top, float viewHeight) {
    if (!ok()) {
        return false;
    }
    for (size_t i = 0; i < placed_.size(); ++i) {
        const core::HelpBlock& block = page_.blocks[i];
        const core::RectF& box = placed_[i].box;
        if (block.kind != core::HelpBlockKind::Picture ||
            core::HelpSceneOf(block.picture).empty() || pictures_.contains(i) ||
            box.bottom() <= top || box.y >= top + viewHeight) {
            continue;
        }
        const core::RectF& at = placed_[i].picture;
        PictureOf(i, static_cast<int>(std::lround(at.width * scale_)),
                  static_cast<int>(std::lround(at.height * scale_)));
    }
    return needsLayout_;
}

// What the pictures near a pane lack, those first that are nearest to what it shows, and of a
// block its picture before the wallpaper under it. Nothing before the page has been drawn, as
// the height of its pane is not known then.
std::vector<HelpPageView::Lack> HelpPageView::LacksNear(float top) const {
    std::vector<Lack> lacks;
    if (!ok() || viewHeight_ <= 0) {
        return lacks;
    }
    for (size_t i = 0; i < placed_.size(); ++i) {
        if (page_.blocks[i].kind != core::HelpBlockKind::Picture) {
            continue;
        }
        // The size that DrawFigure asks for. A picture has none on a page that is not laid out.
        const core::RectF& at = placed_[i].picture;
        const int width = static_cast<int>(std::lround(at.width * scale_));
        const int height = static_cast<int>(std::lround(at.height * scale_));
        if (width <= 0 || height <= 0) {
            continue;
        }
        // How far the block is from what the pane shows, and not at all if it is there.
        const core::RectF& box = placed_[i].box;
        const float away = std::max({top - box.bottom(), box.y - (top + viewHeight_), 0.0f});
        if (away > kHelpReadyReach * viewHeight_) {
            continue;
        }
        const auto kept = pictures_.find(i);
        if (kept == pictures_.end() || kept->second.width != width) {
            lacks.push_back({i, {width, height}, 0, away});
        }
        if (const std::optional<Ground> ground = GroundOf(i)) {
            const float pixels = WallpaperPixels(*ground);
            const int step = WallpaperStep(pixels);
            if (step > 0 && !wallpapers_.contains(step)) {
                lacks.push_back({i, {}, pixels, away});
            }
        }
    }
    std::ranges::stable_sort(lacks, {}, &Lack::away);
    return lacks;
}

// The name under which a picture is made ahead. None for a picture that is a file: it is
// decoded on the thread of the view.
std::wstring HelpPageView::AheadNameOf(const Lack& lack) const {
    if (lack.wallpaper > 0) {
        return WallpaperAheadName(WallpaperStep(lack.wallpaper));
    }
    return std::wstring(core::HelpSceneOf(page_.blocks[lack.block].picture));
}

// In the order in which they are to be made: the pictures before the sizes of the wallpaper.
// A page that comes to a picture which is not made stands still for it, and under a picture
// the wallpaper of another size does until its own is there, while the wallpaper takes longer
// than any picture.
std::vector<std::wstring> HelpPageView::AheadNamesOf(const std::vector<Lack>& lacks) const {
    std::vector<std::wstring> names;
    for (const bool wallpaper : {false, true}) {
        for (const Lack& lack : lacks) {
            if ((lack.wallpaper > 0) != wallpaper) {
                continue;
            }
            std::wstring name = AheadNameOf(lack);
            // The wallpaper of one size lies under several pictures.
            if (!name.empty() && std::ranges::find(names, name) == names.end()) {
                names.push_back(std::move(name));
            }
        }
    }
    return names;
}

// What the other thread makes a picture with. It has copies of the files and the scenes: the
// view may get other scenes while a picture is made.
HelpPicturesAhead::Maker HelpPageView::MakerOfPictures() const {
    return [files = files_, scenes = scenes_](std::wstring_view name) -> core::PixelBuffer {
        if (name.starts_with(kWallpaperAhead)) {
            ImageCodec codec;  // of this thread
            const std::wstring width(name.substr(kWallpaperAhead.size()));
            return WallpaperAt(codec, files ? files(kHelpWallpaperFile) : std::string_view{},
                               static_cast<int>(std::wcstol(width.c_str(), nullptr, 10)));
        }
        return scenes ? scenes(name) : core::PixelBuffer{};
    };
}

void HelpPageView::MakeAhead(HWND window, UINT message) {
    if (ok()) {
        ahead_ = std::make_unique<HelpPicturesAhead>(MakerOfPictures(), window, message);
    }
}

void HelpPageView::StopMakingAhead() {
    ahead_.reset();
}

void HelpPageView::LookAhead(float top) {
    if (ahead_) {
        ahead_->Want(AheadNamesOf(LacksNear(top)));
    }
}

HelpPageView::Lacking HelpPageView::LackingNear(float top) const {
    Lacking lacking;
    for (const Lack& lack : LacksNear(top)) {
        ++lacking.all;
        lacking.made += ahead_ && ahead_->Has(AheadNameOf(lack)) ? 1 : 0;
    }
    return lacking;
}

bool HelpPageView::ReadyAPicture(float top) {
    const std::vector<Lack> lacks = LacksNear(top);
    if (ahead_) {
        ahead_->Want(AheadNamesOf(lacks));
    }
    // The nearest that can be had now. What the other thread has not made yet is left to it.
    const auto ready = std::ranges::find_if(lacks, [this](const Lack& lack) {
        const std::wstring name = ahead_ ? AheadNameOf(lack) : std::wstring();
        return name.empty() || ahead_->Has(name);
    });
    if (ready == lacks.end()) {
        return false;
    }
    if (ready->wallpaper > 0) {
        WallpaperFor(ready->wallpaper);
    } else {
        PictureOf(ready->block, ready->picture.cx, ready->picture.cy);
    }
    return true;
}

// --- Drawing

float HelpPageView::Snap(float value) const {
    return std::round(value * scale_) / scale_;
}

// How high the taskbar is that the picture of a block ends with, as the page shows it. The
// picture has it in whole pixels of the screen, and a pane that is narrower than the picture
// shows all of the picture smaller.
float HelpPageView::TaskbarIn(size_t index) const {
    const float whole = std::round(kTaskbarHeight * scale_) / scale_;
    const float own = sceneSizes_[index].width > 0
                          ? sceneSizes_[index].width
                          : static_cast<float>(page_.blocks[index].pictureWidth);
    const float shown = placed_[index].picture.width;
    return own > 0 && shown < own ? whole * shown / own : whole;
}

// A box with a ground of its own begins and ends at whole pixels of the screen, as the browser
// painted it: its edges are sharp.
D2D1_RECT_F HelpPageView::Snapped(const core::RectF& box) const {
    return {Snap(box.x), Snap(box.y), Snap(box.right()), Snap(box.bottom())};
}

ID2D1SolidColorBrush* HelpPageView::Brush(const D2D1_COLOR_F& color, float alpha) {
    paint_->SetColor(D2D1::ColorF(color.r, color.g, color.b, color.a * alpha));
    return paint_.Get();
}

// How wide the part of the drawing is that lies on `area`: it covers the area, or is 1.6 times
// as wide. A drawing of that width is as high as the area is wide, so an area that is higher
// than wide, as a photo has in a narrow pane, gets a larger one, which reaches its top.
float HelpPageView::WallpaperWidth(const D2D1_RECT_F& area, bool cover) {
    const float areaWidth = area.right - area.left;
    const float areaHeight = area.bottom - area.top;
    return cover ? kWallpaperWidth *
                       std::max(areaWidth / kWallpaperWidth, areaHeight / kWallpaperHeight)
                 : std::max(areaWidth, areaHeight) * 1.6f;
}

// How many pixels of the screen the whole drawing would be wide under a picture.
float HelpPageView::WallpaperPixels(const Ground& ground) const {
    return WallpaperWidth(ground.area, ground.cover) * kWallpaperWidth /
           (ground.view.right - ground.view.left) * scale_;
}

// What lies under the picture of a block: nothing in a contrast theme, and nothing for a piece
// of a window, which lies on the color of the taskbar.
std::optional<HelpPageView::Ground> HelpPageView::GroundOf(size_t index) const {
    const core::HelpBlock& block = page_.blocks[index];
    if (contrast_ || block.ground == core::HelpGround::Plain) {
        return std::nullopt;
    }
    // All of the box: the color under a wallpaper that ends before it would be a line along its
    // sides, and not along its round corners.
    const D2D1_RECT_F box = Snapped(placed_[index].box);
    if (block.ground == core::HelpGround::Desktop) {
        // Photos lie on the desktop, so theirs has the mountains.
        return Ground{box, kWholeWallpaper, false, 0.7f, 1.0f};
    }
    return Ground{box, kNightSky, true, 0.5f, 0.5f};
}

// The wallpaper as the ground of `area`. `view` is the part of the drawing that is shown, as
// large as the whole drawing would be. WallpaperWidth says how large it is, and `atX` and `atY`
// say where it lies, as `background-position` did.
void HelpPageView::Wallpaper(const D2D1_RECT_F& area, const D2D1_RECT_F& view, bool cover,
                             float atX, float atY, bool underPicture) {
    const float areaWidth = area.right - area.left;
    const float areaHeight = area.bottom - area.top;
    const float width = WallpaperWidth(area, cover);
    const float height = width * kWallpaperHeight / kWallpaperWidth;
    const float x = area.left + (areaWidth - width) * atX;
    const float y = area.top + (areaHeight - height) * atY;
    // The whole drawing would be this many pixels of the screen wide.
    ID2D1Bitmap* bitmap =
        WallpaperFor(width * kWallpaperWidth / (view.right - view.left) * scale_, underPicture);
    if (!bitmap) {
        return;
    }
    const float unit = static_cast<float>(bitmap->GetPixelSize().width) / kWallpaperWidth;
    target_->PushAxisAlignedClip(area, D2D1_ANTIALIAS_MODE_ALIASED);
    target_->DrawBitmap(
        bitmap, D2D1::RectF(x, y, x + width, y + height), 1.0f,
        D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
        D2D1::RectF(view.left * unit, view.top * unit, view.right * unit, view.bottom * unit));
    target_->PopAxisAlignedClip();
}

void HelpPageView::Rounded(const D2D1_RECT_F& box, float radius, const D2D1_COLOR_F& color) {
    target_->FillRoundedRectangle(D2D1::RoundedRect(box, radius, radius), Brush(color));
}

// A frame of one pixel inside the box.
void HelpPageView::Outlined(const D2D1_RECT_F& box, float radius, const D2D1_COLOR_F& color) {
    target_->DrawRoundedRectangle(D2D1::RoundedRect(Inset(box, 0.5f), radius, radius), Brush(color),
                                  1.0f);
}

// What is drawn until PopLayer stays inside the rounded box.
void HelpPageView::PushRounded(const D2D1_RECT_F& box, float radius) {
    ComPtr<ID2D1RoundedRectangleGeometry> shape;
    direct2d_->CreateRoundedRectangleGeometry(D2D1::RoundedRect(box, radius, radius), &shape);
    target_->PushLayer(D2D1::LayerParameters(box, shape.Get()), nullptr);
}

// The head of a pin: `radial-gradient(circle at 36% 30%, ...)`, which ends at the corner that
// is farthest from its middle. With a contrast theme it is a dot in the color of the text.
void HelpPageView::Pin(float x, float y, float size, bool shadow) {
    const D2D1_POINT_2F middle = {x + size / 2, y + size / 2};
    const D2D1_ELLIPSE head = D2D1::Ellipse(middle, size / 2, size / 2);
    if (contrast_) {
        target_->FillEllipse(head, Brush(colors_.text));
        return;
    }
    if (shadow) {
        // `0 1px 2px` of black: a soft edge, one pixel lower.
        const D2D1_POINT_2F lower = {middle.x, middle.y + 1};
        target_->FillEllipse(D2D1::Ellipse(lower, size / 2 + 1.2f, size / 2 + 1.2f),
                             Brush(Rgb(0), 0.07f));
        target_->FillEllipse(D2D1::Ellipse(lower, size / 2 + 0.5f, size / 2 + 0.5f),
                             Brush(Rgb(0), 0.13f));
    }
    const float reach = size * std::sqrt(0.64f * 0.64f + 0.70f * 0.70f);
    ComPtr<ID2D1RadialGradientBrush> brush;
    if (SUCCEEDED(target_->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties({x + size * 0.36f, y + size * 0.30f}, {0, 0}, reach,
                                                reach),
            pinStops_.Get(), &brush))) {
        target_->FillEllipse(head, brush.Get());
    }
}

// A letter or a number in the middle of a round mark.
void HelpPageView::Letter(const wchar_t* text, const std::wstring& family, float size,
                          const D2D1_RECT_F& box, const D2D1_COLOR_F& color) {
    ComPtr<IDWriteTextFormat> format;
    ComPtr<IDWriteTextLayout> layout;
    const float line = box.bottom - box.top;
    if (FAILED(directWrite_->CreateTextFormat(family.c_str(), nullptr, DWRITE_FONT_WEIGHT_BOLD,
                                              DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                              size, locale_.c_str(), &format)) ||
        FAILED(format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER)) ||
        FAILED(format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP)) ||
        FAILED(directWrite_->CreateTextLayout(text, static_cast<UINT32>(wcslen(text)), format.Get(),
                                              box.right - box.left, line, &layout))) {
        return;
    }
    const Face face = FaceOf(family, DWRITE_FONT_WEIGHT_BOLD);
    const float ascent = std::round(face.ascent * size);
    const float descent = std::round(face.descent * size);
    layout->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, line,
                           (line - (ascent + descent)) / 2 + ascent);
    target_->DrawTextLayout({box.left, box.top}, layout.Get(), Brush(color));
}

void HelpPageView::DrawCover() {
    const float left = look_.wide ? look_.column : 0.0f;
    const float right = look_.wide ? look_.column + look_.columnWidth : content_;
    if (contrast_) {
        // A line in place of the sky parts the cover from the text.
        target_->FillRectangle({left, Snap(coverBottom_) - 1, right, Snap(coverBottom_)},
                               Brush(colors_.text));
    } else if (!look_.wide) {
        // The night sky behind the name of the program.
        const D2D1_RECT_F cover = {0, 0, content_, coverBottom_};
        target_->FillRectangle(cover, Brush(Rgb(kSky)));
        Wallpaper(cover, kNightSky, true, 0.5f, 0.3f);
    }
    if (look_.tiny) {
        return;
    }
    const int pixels = static_cast<int>(std::lround(kLogoSide * scale_));
    if (!logo_ && files_) {
        logo_ = BitmapOf(codec_.DecodeBytes(files_(kHelpLogoFile), pixels, pixels));
    }
    if (!logo_) {
        return;
    }
    const float x = Snap(logoAt_.x);
    const float y = Snap(logoAt_.y);
    const float side = static_cast<float>(pixels) / scale_;
    if (!contrast_) {
        // `drop-shadow(0 2px 5px ...)`: the shape of the logo in black, soft and two pixels
        // lower. The shape is drawn several times, a little apart, in place of a blur.
        constexpr D2D1_POINT_2F kShifts[] = {{0, 2},       {-2, 2},       {2, 2},
                                             {0, 0},       {0, 4},        {-1.4f, 0.6f},
                                             {1.4f, 0.6f}, {-1.4f, 3.4f}, {1.4f, 3.4f}};
        target_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        for (const D2D1_POINT_2F& shift : kShifts) {
            const D2D1_RECT_F at = {x + shift.x, y + shift.y, x + shift.x + side,
                                    y + shift.y + side};
            target_->FillOpacityMask(logo_.Get(), Brush(Rgb(0), 0.055f),
                                     D2D1_OPACITY_MASK_CONTENT_GRAPHICS, &at, nullptr);
        }
        target_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    }
    target_->DrawBitmap(logo_.Get(), D2D1::RectF(x, y, x + side, y + side), 1.0f,
                        D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
}

void HelpPageView::DrawSheet() {
    if (!look_.wide || contrast_) {
        return;
    }
    const float left = look_.column;
    const float right = look_.column + look_.columnWidth;
    const float top = coverBottom_;
    const float bottom = height_ + 100;  // its lower corners are never seen
    // `box-shadow: 0 0 40px`: the edge of the sheet through a blur of 20 px, as a ring for
    // every pixel of the distance from it.
    constexpr float kBlur = 20;
    constexpr float kRadius = 16;
    for (int ring = 0; ring < 52; ++ring) {
        const float away = static_cast<float>(ring) + 0.5f;
        const float alpha = 0.45f * 0.5f * std::erfc(away / (kBlur * std::numbers::sqrt2_v<float>));
        target_->DrawRoundedRectangle(
            D2D1::RoundedRect({left - away, top - away, right + away, bottom}, kRadius + away,
                              kRadius + away),
            Brush(Rgb(kShadow), alpha), 1.0f);
    }
    Rounded({left, top, right, bottom}, kRadius, colors_.ground);
}

void HelpPageView::DrawFigure(size_t index) {
    const Placed& placed = placed_[index];
    const core::HelpBlock& block = page_.blocks[index];
    const D2D1_RECT_F box = Snapped(placed.box);
    const bool onTaskbar = block.ground == core::HelpGround::Taskbar && !look_.tiny;
    // The picture is shown in whole pixels of the screen.
    const float x = Snap(placed.picture.x);
    const float y = Snap(placed.picture.y);
    const int width = static_cast<int>(std::lround(placed.picture.width * scale_));
    const int height = static_cast<int>(std::lround(placed.picture.height * scale_));
    const D2D1_RECT_F at = {x, y, x + static_cast<float>(width) / scale_,
                            y + static_cast<float>(height) / scale_};
    if (contrast_) {
        Outlined(box, 10, colors_.text);
    } else if (block.ground == core::HelpGround::Plain) {
        // A piece of a window is not on the desktop: it lies on the color of the taskbar.
        Rounded(box, 10, Rgb(dark_ ? kDarkTaskbar : kTaskbar));
    } else {
        PushRounded(box, 10);
        target_->FillRectangle(box, Brush(Rgb(kSky)));
        if (const std::optional<Ground> ground = GroundOf(index)) {
            Wallpaper(ground->area, ground->view, ground->cover, ground->atX, ground->atY, true);
        }
        if (onTaskbar) {
            // The picture ends with a piece of the taskbar, which goes on at both sides of it
            // from the row of the screen that it begins in.
            target_->FillRectangle({box.left, at.bottom - TaskbarIn(index), box.right, box.bottom},
                                   Brush(Rgb(dark_ ? kDarkTaskbar : kTaskbar)));
        }
        target_->PopLayer();
    }
    if (width <= 0 || height <= 0) {
        return;
    }
    ID2D1Bitmap* picture = PictureOf(index, width, height);
    if (!picture) {
        // Windows cannot read the file: the place of the picture, and what it shows in words.
        Rounded(at, 4, colors_.ground);
        ComPtr<IDWriteTextFormat> format;
        if (SUCCEEDED(directWrite_->CreateTextFormat(
                families_[static_cast<size_t>(core::HelpFace::Text)].c_str(), nullptr,
                DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 13,
                locale_.c_str(), &format))) {
            target_->DrawText(block.description.c_str(),
                              static_cast<UINT32>(block.description.size()), format.Get(),
                              Inset(at, 8), text_.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        return;
    }
    // The picture of the taskbar meets the taskbar that is drawn around it.
    if (!onTaskbar) {
        PushRounded(at, 4);
    }
    target_->DrawBitmap(picture, at, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    if (!onTaskbar) {
        target_->PopLayer();
    }
}

void HelpPageView::DrawWords(size_t index) {
    const Placed& placed = placed_[index];
    const Words& words = placed.words;
    const core::HelpBlock& block = page_.blocks[index];
    if (!words.layout) {
        return;
    }
    // What the search has found, behind its letters.
    for (size_t mark = 0; mark < marks_.size(); ++mark) {
        if (marks_[mark].block != index) {
            continue;
        }
        const bool current = currentMark_ == mark;
        for (const core::RectF& box : BoxesOf(index, marks_[mark].range)) {
            const float around = current ? 2.0f : 1.0f;
            Rounded(Inset(Edges(box), -around), 2 + around,
                    current ? colors_.currentMark : colors_.mark);
        }
    }
    // The keys, each in its frame.
    if (!block.keys.empty()) {
        const std::wstring& plainFamily = families_[static_cast<size_t>(core::HelpFace::Interface)];
        const float size = core::HelpKeySize(core::HelpLettersOf(block.kind, look_).size);
        const Face face = FaceOf(plainFamily, DWRITE_FONT_WEIGHT_SEMI_BOLD);
        const float ascent = std::round(face.ascent * size);
        const float descent = std::round(face.descent * size);
        for (const core::HelpRange& key : block.keys) {
            for (const DWRITE_HIT_TEST_METRICS& piece : PiecesOf(words, key)) {
                const float line = Snap(placed.text.y + piece.top + words.baseline);
                const D2D1_RECT_F frame = {placed.text.x + piece.left, line - ascent - 2,
                                           placed.text.x + piece.left + piece.width,
                                           line + descent + 3};
                // A frame of one pixel that is two pixels thick below, as a key has an edge.
                Rounded(frame, 5, colors_.key);
                Rounded({frame.left + 1, frame.top + 1, frame.right - 1, frame.bottom - 2}, 4,
                        colors_.ground);
            }
        }
    }
    ID2D1Brush* brush = text_.Get();
    if (block.kind == core::HelpBlockKind::Eyebrow) {
        brush = Brush(colors_.eyebrow);
    } else if (block.kind == core::HelpBlockKind::Title) {
        brush = Brush(colors_.title);
    } else if (block.kind == core::HelpBlockKind::Heading ||
               block.kind == core::HelpBlockKind::Subheading) {
        brush = ink_.Get();
    }
    target_->DrawTextLayout(placed.text, words.layout.Get(), brush);

    // A line under each link, lighter than its letters until the pointer is on it, and a frame
    // around the link that the keyboard is on.
    const float thick = std::max(1.0f, std::round(scale_)) / scale_;
    for (size_t link = 0; link < block.links.size(); ++link) {
        const HelpLinkPlace place{index, link};
        const bool pointed = pointed_ == place;
        for (const DWRITE_HIT_TEST_METRICS& piece : PiecesOf(words, block.links[link].range)) {
            const float line = Snap(placed.text.y + piece.top + words.baseline + 2);
            target_->FillRectangle({placed.text.x + piece.left, line,
                                    placed.text.x + piece.left + piece.width, line + thick},
                                   Brush(pointed ? colors_.pointedLink : colors_.link,
                                         pointed || contrast_ ? 1.0f : 0.4f));
        }
        if (focused_ == place) {
            for (const core::RectF& box : BoxesOf(index, block.links[link].range)) {
                target_->DrawRoundedRectangle(D2D1::RoundedRect(Inset(Edges(box), -2), 3, 3),
                                              Brush(colors_.link), 2.0f);
            }
        }
    }
}

void HelpPageView::DrawBlock(size_t index) {
    const Placed& placed = placed_[index];
    const core::HelpBlock& block = page_.blocks[index];
    const D2D1_RECT_F box = Edges(placed.box);
    const std::wstring& plainFamily = families_[static_cast<size_t>(core::HelpFace::Interface)];
    switch (block.kind) {
        case core::HelpBlockKind::Eyebrow:
            Pin(box.left, box.top + 1.5f, 8, true);
            break;
        case core::HelpBlockKind::Heading:
            if (placed.rule > 0) {
                // The line above the heading, and the head of a pin that holds it.
                target_->FillRectangle(
                    {box.left, Snap(box.top), box.right, Snap(box.top) + placed.rule},
                    Brush(colors_.line));
                Pin(box.left, box.top - 4, 9, true);
            }
            break;
        case core::HelpBlockKind::Note:
        case core::HelpBlockKind::Warning: {
            const bool warning = block.kind == core::HelpBlockKind::Warning;
            const D2D1_RECT_F frame = Snapped(placed.box);
            const D2D1_RECT_F mark = {frame.left + 14, frame.top + 12, frame.left + 32,
                                      frame.top + 30};
            const D2D1_ELLIPSE round = D2D1::Ellipse({mark.left + 9, mark.top + 9}, 9, 9);
            if (contrast_) {
                Outlined(frame, 8, colors_.text);
                target_->DrawEllipse(D2D1::Ellipse(round.point, 8.5f, 8.5f), Brush(colors_.text),
                                     1.0f);
            } else {
                Rounded(frame, 8, warning ? colors_.warningEdge : colors_.noteEdge);
                Rounded(Inset(frame, 1), 7, warning ? colors_.warning : colors_.note);
                if (warning) {
                    Pin(mark.left, mark.top, 18, false);
                } else {
                    target_->FillEllipse(round, Brush(colors_.noteMark));
                }
            }
            Letter(warning ? L"!" : L"i", warning ? plainFamily : serif_, 12, mark, colors_.onMark);
            break;
        }
        case core::HelpBlockKind::Item: {
            // Where the browser put the disc of an item, in whole pixels of the screen: two
            // thirds of what the letters have above the baseline away from the item, and half
            // as wide as that.
            const int ascent = static_cast<int>(std::lround(placed.words.ascent * scale_));
            const int away = ascent * 2 / 3;
            const int size = (away + 1) / 2;
            const float item = std::round((placed.text.x - 2) * scale_);
            const float line = std::round((placed.text.y + placed.words.baseline) * scale_);
            const float left = (item - static_cast<float>(away + size)) / scale_;
            const float top =
                (line - static_cast<float>(ascent) + static_cast<float>(3 * (ascent - away) / 2)) /
                scale_;
            const float radius = static_cast<float>(size) / scale_ / 2;
            target_->FillEllipse(D2D1::Ellipse({left + radius, top + radius}, radius, radius),
                                 Brush(colors_.marker));
            break;
        }
        case core::HelpBlockKind::Feature:
            Pin(box.left + 2, box.top + 0.56f * look_.body + 3, 7, false);
            break;
        case core::HelpBlockKind::Step: {
            // The steps are counted on the heads of pins.
            const D2D1_RECT_F mark = {box.left, box.top - 2, box.left + 26, box.top + 24};
            if (contrast_) {
                target_->DrawEllipse(D2D1::Ellipse({mark.left + 13, mark.top + 13}, 12.5f, 12.5f),
                                     Brush(colors_.text), 1.0f);
            } else {
                Pin(mark.left, mark.top, 26, true);
            }
            Letter(std::to_wstring(block.number).c_str(), plainFamily, 13, mark, colors_.onMark);
            break;
        }
        case core::HelpBlockKind::Option: {
            // The frame of the whole list as far as this row reaches, and the line above the
            // row.
            const D2D1_RECT_F row = Snapped(placed.box);
            target_->PushAxisAlignedClip(row, D2D1_ANTIALIAS_MODE_ALIASED);
            Outlined({row.left, Snap(placed.groupTop), row.right, Snap(placed.groupBottom)}, 9.5f,
                     colors_.line);
            target_->PopAxisAlignedClip();
            if (block.number != 1) {
                target_->FillRectangle({row.left + 1, row.top, row.right - 1, row.top + 1},
                                       Brush(colors_.line));
            }
            break;
        }
        case core::HelpBlockKind::Picture:
            DrawFigure(index);
            return;
        default:
            break;
    }
    DrawWords(index);
}

void HelpPageView::Paint(HDC dc, int width, int height, float top, bool onTheWay) {
    const RECT bounds = {0, 0, width, height};
    if (!ok() || width <= 0 || height <= 0 || FAILED(target_->BindDC(dc, &bounds))) {
        return;
    }
    target_->SetDpi(96 * scale_, 96 * scale_);
    const float paneWidth = static_cast<float>(width) / scale_;
    viewHeight_ = static_cast<float>(height) / scale_;
    onTheWay_ = onTheWay;
    standIn_ = false;
    target_->BeginDraw();
    target_->SetTransform(D2D1::Matrix3x2F::Identity());
    target_->Clear(colors_.ground);
    if (look_.wide && !contrast_) {
        // The desktop stays where it is when the text moves.
        const D2D1_RECT_F pane = {0, 0, paneWidth, viewHeight_};
        target_->FillRectangle(pane, Brush(Rgb(kSky)));
        Wallpaper(pane, kWholeWallpaper, true, 0.5f, 1.0f);
    }
    // The pane stands on whole pixels of the screen, so that the letters stay sharp.
    const float from = Snap(top);
    target_->SetTransform(D2D1::Matrix3x2F::Translation(0, -from));
    if (!placed_.empty()) {
        DrawCover();
        DrawSheet();
    }
    for (size_t i = 0; i < placed_.size(); ++i) {
        // A pin, a mark or a frame can stand a little outside its box.
        const core::RectF& box = placed_[i].box;
        if (box.bottom() + 12 >= from && box.y - 12 <= from + viewHeight_) {
            DrawBlock(i);
        }
    }
    target_->SetTransform(D2D1::Matrix3x2F::Identity());
    // A view that could not draw draws again next time: it has nothing that depends on the
    // bitmap it drew into.
    target_->EndDraw();
}

}  // namespace polarpins::render
