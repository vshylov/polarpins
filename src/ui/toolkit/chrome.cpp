// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/chrome.hpp"

#include <algorithm>
#include <cwchar>
#include <iterator>
#include <mutex>
#include <optional>

#include "core/color.hpp"
#include "render/gdiplus.hpp"
#include "render/handle.hpp"
#include "ui/strings.hpp"
#include "win/accent_color.hpp"
#include "win/dark_mode.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui::chrome {
namespace {

// What the palette has been asked for: the accent color of Windows as it was
// last read, while the palette takes it, and the dark colors. The help paints
// with the palette on a thread of its own.
struct Accent {
    std::mutex lock;
    bool inUse = false;
    std::optional<win::AccentColors> read;
    bool dark = false;  // the palette is the dark one
};

Accent& TheAccent() {
    static Accent accent;
    return accent;
}

COLORREF InkOn(COLORREF fill) {
    const core::Color ink = core::InkOn({255, GetRValue(fill), GetGValue(fill), GetBValue(fill)});
    return RGB(ink.r, ink.g, ink.b);
}

bool IsHighContrast() {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
           (contrast.dwFlags & HCF_HIGHCONTRASTON) != 0;
}

gp::Color ToGdiplus(COLORREF color, BYTE alpha) {
    return {alpha, GetRValue(color), GetGValue(color), GetBValue(color)};
}

gp::RectF ToRectF(const RECT& rect) {
    return {static_cast<float>(rect.left), static_cast<float>(rect.top),
            static_cast<float>(rect.right - rect.left), static_cast<float>(rect.bottom - rect.top)};
}

// The same shape, half a border inside, so that the stroke stays within the rectangle.
gp::RectF Inset(gp::RectF rect, float amount) {
    rect.Inflate(-amount, -amount);
    return rect;
}

void DrawEllipseIn(HDC dc, const gp::RectF& bounds, const Paint& paint) {
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    if (paint.fillAlpha != 0) {
        gp::SolidBrush brush(ToGdiplus(paint.fill, paint.fillAlpha));
        graphics.FillEllipse(&brush, bounds);
    }
    if (paint.borderAlpha != 0 && paint.borderWidth > 0) {
        const float width = static_cast<float>(paint.borderWidth);
        gp::Pen pen(ToGdiplus(paint.border, paint.borderAlpha), width);
        graphics.DrawEllipse(&pen, Inset(bounds, width / 2));
    }
}

// Whether the system has the very family that the font names. Asked for one
// it lacks, it gives another without a word.
bool HasFamily(const LOGFONTW& font) {
    const win::UniqueFont created(CreateFontIndirectW(&font));
    if (!created) {
        return false;
    }
    wchar_t given[LF_FACESIZE]{};
    const win::UniqueDc dc(CreateCompatibleDC(nullptr));
    const win::ScopedSelectObject selected(dc.get(), created.get());
    GetTextFaceW(dc.get(), LF_FACESIZE, given);
    return CompareStringOrdinal(given, -1, font.lfFaceName, -1, TRUE) == CSTR_EQUAL;
}

}  // namespace

Palette CurrentPalette() {
    Palette palette;
    palette.accent = GetSysColor(COLOR_HIGHLIGHT);
    palette.onAccent = GetSysColor(COLOR_HIGHLIGHTTEXT);
    if (IsHighContrast()) {
        palette.highContrast = true;
        palette.base = GetSysColor(COLOR_BTNFACE);
        palette.divider = GetSysColor(COLOR_BTNTEXT);
        palette.text = GetSysColor(COLOR_BTNTEXT);
        palette.mutedText = GetSysColor(COLOR_BTNTEXT);
        palette.hover = GetSysColor(COLOR_HIGHLIGHT);
        palette.pressed = GetSysColor(COLOR_HIGHLIGHT);
        palette.track = GetSysColor(COLOR_BTNTEXT);
        palette.control = GetSysColor(COLOR_HIGHLIGHT);
        palette.onControl = GetSysColor(COLOR_HIGHLIGHTTEXT);
        // An outline alone, the way these themes set things apart.
        palette.card = palette.base;
        palette.cardEdge = palette.text;
        palette.ink = palette.text;
        palette.paper = palette.base;
        palette.disabledFace = palette.base;
        palette.thumb = GetSysColor(COLOR_WINDOW);
        palette.field = GetSysColor(COLOR_WINDOW);
        palette.fieldText = GetSysColor(COLOR_WINDOWTEXT);
        palette.handle = palette.control;
        return palette;
    }
    std::optional<win::AccentColors> accent;
    {
        Accent& shared = TheAccent();
        const std::lock_guard lock(shared.lock);
        palette.dark = shared.dark;
        if (shared.inUse) {
            accent = shared.read;
        }
    }
    // The blue of the checked boxes that Windows 11 draws on a light background, so that
    // the program's controls and the system's agree in one dialog.
    constexpr COLORREF kBlue = RGB(0, 95, 184);
    if (palette.dark) {
        palette.ink = RGB(255, 255, 255);
        palette.paper = RGB(0, 0, 0);
        // What Windows 11 gives a dark title bar that has no accent color.
        palette.base = RGB(32, 32, 32);
        palette.divider = Mix(palette.base, palette.ink, 22);
        palette.text = palette.ink;
        palette.mutedText = Mix(palette.base, palette.ink, 165);
        palette.hover = Mix(palette.base, palette.ink, 20);
        palette.pressed = Mix(palette.base, palette.ink, 38);
        palette.track = Mix(palette.base, palette.ink, 110);
        // The blue of the checked boxes that Windows 11 draws on a dark background.
        palette.control = RGB(96, 205, 255);
        palette.onControl = palette.paper;
        // The gray of a dark menu of Windows 11: a sheet and a menu have one tone.
        palette.card = Mix(palette.base, palette.ink, 13);
        palette.cardEdge = Mix(palette.card, palette.ink, 20);
        palette.disabledFace = palette.ink;
        // The disc that Windows 11 gives the thumb of a slider there.
        palette.thumb = RGB(69, 69, 69);
        // Where the content is, the window is darker than its bars, as a dark window of
        // Explorer is.
        palette.field = RGB(25, 25, 25);
        palette.fieldText = palette.text;
        palette.handle = kBlue;
        return accent ? WithSystemAccent(palette, *accent) : palette;
    }
    palette.ink = RGB(0, 0, 0);
    palette.paper = RGB(255, 255, 255);
    // What Windows 11 gives a title bar that has no accent color.
    palette.base = RGB(243, 243, 243);
    palette.divider = RGB(229, 229, 229);
    palette.text = RGB(27, 27, 27);
    palette.mutedText = RGB(96, 96, 96);
    palette.hover = Mix(palette.base, palette.ink, 15);
    palette.pressed = Mix(palette.base, palette.ink, 28);
    palette.track = Mix(palette.base, palette.ink, 110);
    palette.control = kBlue;
    palette.onControl = RGB(255, 255, 255);
    palette.card = Mix(palette.base, palette.paper, 212);
    palette.cardEdge = palette.divider;
    palette.disabledFace = RGB(249, 249, 249);
    palette.thumb = palette.paper;
    palette.field = GetSysColor(COLOR_WINDOW);
    palette.fieldText = GetSysColor(COLOR_WINDOWTEXT);
    palette.handle = palette.control;
    return accent ? WithSystemAccent(palette, *accent) : palette;
}

void UseDarkPalette(bool use) {
    {
        Accent& shared = TheAccent();
        const std::lock_guard lock(shared.lock);
        shared.dark = use;
    }
    // The menus belong to the whole program, as the palette does.
    win::UseDarkMenus(use);
}

bool UsesDarkPalette() {
    Accent& shared = TheAccent();
    const std::lock_guard lock(shared.lock);
    return shared.dark;
}

void UseSystemAccent(bool use) {
    const std::optional<win::AccentColors> read =
        use ? win::ReadAccentColors() : std::optional<win::AccentColors>{};
    Accent& shared = TheAccent();
    const std::lock_guard lock(shared.lock);
    shared.inUse = use;
    shared.read = read;
}

bool UsesSystemAccent() {
    Accent& shared = TheAccent();
    const std::lock_guard lock(shared.lock);
    return shared.inUse;
}

bool RefreshSystemAccent() {
    if (!UsesSystemAccent()) {
        return false;
    }
    const std::optional<win::AccentColors> read = win::ReadAccentColors();
    Accent& shared = TheAccent();
    const std::lock_guard lock(shared.lock);
    if (!shared.inUse || read == shared.read) {
        return false;
    }
    shared.read = read;
    return true;
}

void NotifyPaletteChanged() {
    EnumWindows(
        [](HWND window, LPARAM) -> BOOL {
            DWORD process = 0;
            GetWindowThreadProcessId(window, &process);
            if (process == GetCurrentProcessId()) {
                PostMessageW(window, WM_SYSCOLORCHANGE, 0, 0);
            }
            return TRUE;
        },
        0);
}

Palette WithSystemAccent(Palette palette, const win::AccentColors& accent) {
    if (palette.highContrast) {
        return palette;
    }
    palette.accent = accent.accent;
    palette.onAccent = InkOn(accent.accent);
    palette.control = palette.dark ? accent.lighter : accent.darker;
    palette.onControl = InkOn(palette.control);
    palette.handle = accent.darker;
    return palette;
}

int HairlineWidth(UINT dpi) {
    return std::max(1, static_cast<int>(dpi) / 96);
}

LOGFONTW InterfaceFont(const LOGFONTW& system) {
    const wchar_t* const family = strings::FontFamily();
    const size_t length = wcsnlen(family, LF_FACESIZE);
    if (length == 0 || length >= LF_FACESIZE) {
        return system;
    }
    LOGFONTW font = system;
    wcscpy_s(font.lfFaceName, family);
    return HasFamily(font) ? font : system;
}

LOGFONTW HeadingFont(const LOGFONTW& text) {
    constexpr wchar_t kSemibold[] = L" Semibold";
    LOGFONTW heading = text;
    heading.lfWeight = FW_SEMIBOLD;
    if (wcsnlen(text.lfFaceName, LF_FACESIZE) + std::size(kSemibold) <= LF_FACESIZE) {
        wcscat_s(heading.lfFaceName, kSemibold);
        if (HasFamily(heading)) {
            return heading;
        }
    }
    heading = text;
    heading.lfWeight = FW_BOLD;
    return heading;
}

void AddRoundedRect(gp::GraphicsPath& path, float x, float y, float width, float height,
                    float radius) {
    const float diameter = std::max(0.0f, std::min({radius * 2, width, height}));
    if (diameter <= 0) {
        path.AddRectangle(gp::RectF(x, y, width, height));
        return;
    }
    path.AddArc(x, y, diameter, diameter, 180, 90);
    path.AddArc(x + width - diameter, y, diameter, diameter, 270, 90);
    path.AddArc(x + width - diameter, y + height - diameter, diameter, diameter, 0, 90);
    path.AddArc(x, y + height - diameter, diameter, diameter, 90, 90);
    path.CloseFigure();
}

COLORREF Mix(COLORREF under, COLORREF over, int alpha) {
    const auto channel = [alpha](int below, int above) {
        return static_cast<BYTE>((below * (255 - alpha) + above * alpha + 127) / 255);
    };
    return RGB(channel(GetRValue(under), GetRValue(over)),
               channel(GetGValue(under), GetGValue(over)),
               channel(GetBValue(under), GetBValue(over)));
}

COLORREF DisabledText(const Palette& palette) {
    constexpr int kInk = 92;  // of 255, over the bars
    return palette.highContrast ? GetSysColor(COLOR_GRAYTEXT)
                                : Mix(palette.base, palette.ink, kInk);
}

COLORREF GrayText(const Palette& palette) {
    return palette.dark ? DisabledText(palette) : GetSysColor(COLOR_GRAYTEXT);
}

COLORREF OpenListColor(const Palette& palette) {
    return palette.dark ? palette.card : palette.field;
}

void DrawRoundedRect(HDC dc, const RECT& rect, int radius, const Paint& paint) {
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const gp::RectF bounds = ToRectF(rect);
    if (paint.fillAlpha != 0) {
        gp::GraphicsPath path;
        AddRoundedRect(path, bounds.X, bounds.Y, bounds.Width, bounds.Height,
                       static_cast<float>(radius));
        gp::SolidBrush brush(ToGdiplus(paint.fill, paint.fillAlpha));
        graphics.FillPath(&brush, &path);
    }
    if (paint.borderAlpha != 0 && paint.borderWidth > 0) {
        const float width = static_cast<float>(paint.borderWidth);
        gp::GraphicsPath path;
        const gp::RectF inner = Inset(bounds, width / 2);
        AddRoundedRect(path, inner.X, inner.Y, inner.Width, inner.Height,
                       static_cast<float>(radius) - width / 2);
        gp::Pen pen(ToGdiplus(paint.border, paint.borderAlpha), width);
        graphics.DrawPath(&pen, &path);
    }
}

void DrawEllipse(HDC dc, const RECT& rect, const Paint& paint) {
    DrawEllipseIn(dc, ToRectF(rect), paint);
}

void DrawCard(HDC dc, const RECT& area, const Palette& palette, UINT dpi) {
    constexpr int kCardRadius = 6;
    Paint paint;
    paint.fill = palette.card;
    paint.fillAlpha = 255;
    paint.border = palette.cardEdge;
    paint.borderAlpha = 255;
    paint.borderWidth = HairlineWidth(dpi);
    DrawRoundedRect(dc, area, MulDiv(kCardRadius, static_cast<int>(dpi), 96), paint);
}

void FillSolidRect(HDC dc, const RECT& rect, COLORREF color) {
    const win::UniqueBrush brush(CreateSolidBrush(color));
    FillRect(dc, &rect, brush.get());
}

void DrawCardDivider(HDC dc, const RECT& area, int top, const Palette& palette, UINT dpi) {
    const int line = HairlineWidth(dpi);
    const RECT divider{area.left + line, top, area.right - line, top + line};
    FillSolidRect(dc, divider, palette.cardEdge);
}

void DrawRing(HDC dc, const RECT& rect, int radius, COLORREF thick, COLORREF thin, UINT dpi) {
    const int outer = MulDiv(2, static_cast<int>(dpi), 96);
    Paint ring;
    ring.border = thick;
    ring.borderAlpha = 255;
    ring.borderWidth = outer;
    DrawRoundedRect(dc, rect, radius, ring);

    RECT inside = rect;
    InflateRect(&inside, -outer, -outer);
    ring.border = thin;
    ring.borderWidth = HairlineWidth(dpi);
    DrawRoundedRect(dc, inside, std::max(radius - outer, 0), ring);
}

void DrawFocusRing(HDC dc, const RECT& rect, int radius, const Palette& palette, UINT dpi) {
    DrawRing(dc, rect, radius, palette.text, palette.paper, dpi);
}

void DrawChevron(HDC dc, const RECT& rect, bool up, COLORREF color, UINT dpi) {
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const float scale = static_cast<float>(dpi) / 96;
    gp::Pen pen(ToGdiplus(color, 255), 2.0f * scale);
    pen.SetStartCap(gp::LineCapRound);
    pen.SetEndCap(gp::LineCapRound);
    pen.SetLineJoin(gp::LineJoinRound);

    const float centerX = static_cast<float>(rect.left + rect.right) / 2.0f;
    const float centerY = static_cast<float>(rect.top + rect.bottom) / 2.0f;
    const float halfWidth = 4.0f * scale;
    const float halfHeight = 2.0f * scale;
    const float direction = up ? 1.0f : -1.0f;
    const gp::PointF points[] = {
        {centerX - halfWidth, centerY + halfHeight * direction},
        {centerX, centerY - halfHeight * direction},
        {centerX + halfWidth, centerY + halfHeight * direction},
    };
    graphics.DrawLines(&pen, points, 3);
}

void DrawSliderTrack(HDC dc, const RECT& track, int filledTo, COLORREF rail, COLORREF fill) {
    const int radius = (track.bottom - track.top) / 2;
    Paint paint;
    paint.fill = rail;
    paint.fillAlpha = 255;
    DrawRoundedRect(dc, track, radius, paint);
    paint.fill = fill;
    const RECT filled{track.left, track.top, filledTo, track.bottom};
    DrawRoundedRect(dc, filled, radius, paint);
}

void DrawSliderThumb(HDC dc, const RECT& thumb, int dotSize, COLORREF dot, const Palette& palette,
                     int hairline) {
    constexpr BYTE kBorderAlpha = 46;
    Paint disc;
    disc.fill = palette.thumb;
    disc.fillAlpha = 255;
    // A dark rim in either palette: the disc is lighter than what it lies on in both.
    disc.border = palette.dark ? palette.paper : palette.ink;
    disc.borderAlpha = palette.highContrast ? BYTE{255} : kBorderAlpha;
    disc.borderWidth = hairline;
    DrawEllipse(dc, thumb, disc);

    // The dot is placed in the middle of the disc to a fraction of a pixel.
    // A disc and a dot of an odd and an even size have no middle in common on
    // whole pixels, and in whole pixels the dot lay half a pixel aside, so that
    // its ring was a pixel wider on two sides: at 125% a pressed dot in a
    // dialog, and the dot of the status bar at rest.
    const gp::RectF bounds = ToRectF(thumb);
    const auto size = static_cast<float>(dotSize);
    Paint mark;
    mark.fill = dot;
    mark.fillAlpha = 255;
    DrawEllipseIn(dc,
                  gp::RectF(bounds.X + (bounds.Width - size) / 2,
                            bounds.Y + (bounds.Height - size) / 2, size, size),
                  mark);
}

render::HandleColors HandleColorsOf(const Palette& palette) {
    const auto opaque = [](COLORREF color) {
        return core::Color{255, GetRValue(color), GetGValue(color), GetBValue(color)};
    };
    render::HandleColors colors;
    colors.dot = opaque(palette.handle);
    if (palette.highContrast) {
        colors.disc = opaque(GetSysColor(COLOR_WINDOW));
        colors.rim = opaque(palette.text);
        colors.shadowAlpha = 0;
    }
    return colors;
}

}  // namespace polarpins::ui::chrome
