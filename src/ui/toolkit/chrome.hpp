// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "win/handles.hpp"

namespace Gdiplus {
class GraphicsPath;
}

namespace polarpins::render {
struct HandleColors;
}

namespace polarpins::win {
struct AccentColors;
}

namespace polarpins::ui::chrome {

// The colors of the frame windows. The menu, the toolbars and the status bar
// share the quiet tone of a standard Windows 11 title bar, and the content lies
// on it as a lighter sheet. With a high contrast theme everything comes from
// the system colors. The dark palette has the tones that Windows 11 gives its
// own dark windows: the bars are those of a dark title bar, and what lies on
// them is told apart by being lighter or darker than they are.
struct Palette {
    bool highContrast = false;
    bool dark = false;     // never with a contrast theme
    COLORREF base = 0;     // the bars
    COLORREF divider = 0;  // hairlines between the bars and the content
    COLORREF text = 0;
    COLORREF mutedText = 0;  // the status bar
    COLORREF accent = 0;     // selected photos and items of a list, the slider of the status bar
    COLORREF onAccent = 0;   // text on it
    COLORREF hover = 0;      // a button under the pointer
    COLORREF pressed = 0;
    COLORREF track = 0;      // the empty part of a slider
    COLORREF control = 0;    // a dialog's main button and its sliders up to the thumb
    COLORREF onControl = 0;  // text on them
    COLORREF card = 0;       // a sheet that groups controls in a dialog
    COLORREF cardEdge = 0;   // its outline and the lines between its rows
    // Black and white, or with a contrast theme the color of the text and that of the bars.
    // Laid thin over another color, the ink gives the controls their edges and the tones of
    // their states, which stand out from the bars, and the paper is its opposite. In the
    // dark palette the ink is white and the paper black. The tones above are mixed from
    // them. A control that needs black or white takes these, so that no color of the theme
    // is written into it as a number.
    COLORREF ink = 0;
    COLORREF paper = 0;
    COLORREF disabledFace = 0;  // a button that takes no press, thin over what lies behind it
    COLORREF thumb = 0;         // the disc of a slider's thumb
    COLORREF field = 0;         // where text is typed, and what a list has behind its items
    COLORREF fieldText = 0;     // the text there
    // The dot of a handle that lies on a picture. Its disc is white in every palette, so the
    // dot is the control color of the light one.
    COLORREF handle = 0;
};

Palette CurrentPalette();

// Whether the palette is the dark one, and the menus of Windows with it. Off until it is
// turned on, and a contrast theme keeps its own colors either way. The windows already
// open take the change when they are told that the colors have changed.
void UseDarkPalette(bool use);
bool UsesDarkPalette();

// Whether the palette takes the accent color of Windows instead of the
// program's own blue. Off until it is turned on. Turning it on reads the
// color; a contrast theme keeps its own colors either way. The windows
// already open take the change when they are told that the colors have
// changed.
void UseSystemAccent(bool use);
bool UsesSystemAccent();

// Reads the accent color of Windows again, after the user has changed it.
// Whether the palette has changed with it; never while it is not in use.
bool RefreshSystemAccent();

// Asks every window of the process, on any thread, to take the palette as it
// is now. They get the message that Windows sends when its own colors change.
void NotifyPaletteChanged();

// The palette with the accent color of Windows where the program has its
// own blue: the accent where the system has its highlight, and on the controls
// the shade that Windows 11 gives its own ones, the darker one, or the lighter
// one in the dark palette. A contrast theme's palette comes back as it is.
Palette WithSystemAccent(Palette palette, const win::AccentColors& accent);

// The color of `over` laid on `under` with the given opacity, 0..255.
COLORREF Mix(COLORREF under, COLORREF over, int alpha);

// The text and the icons of a disabled control in a dialog: a gray between the
// bars and their text, or the color that a contrast theme has for them.
COLORREF DisabledText(const Palette& palette);

// The text of an item that cannot be chosen, in a list or a menu bar: the gray that Windows
// has for it. In the dark palette, where that gray would hardly show, the one of DisabledText.
COLORREF GrayText(const Palette& palette);

// What a list that opens from a closed one has behind its items: the color of a field, or in
// the dark palette that of a sheet, so that the list is lighter than the dialog under it.
COLORREF OpenListColor(const Palette& palette);

// The width of the thinnest line: one pixel until the scale reaches 200%.
int HairlineWidth(UINT dpi);

// The font of the texts in the program's windows, given that of the system's
// messages: the same, but in the family that the interface language asks for,
// if it asks for one and the system has it, see strings::FontFamily. Menus,
// hints and title bars are drawn by the system and keep its font.
LOGFONTW InterfaceFont(const LOGFONTW& system);

// The font of a heading over the given text: the semibold cut of its family,
// of the same size. GDI knows a family in two weights, regular and bold, and
// for a weight between them thickens the regular face by a pixel, which is
// coarse; the real semibold is a family of its own, as "Segoe UI Semibold".
// A family that has none gives its bold face.
LOGFONTW HeadingFont(const LOGFONTW& text);

// Runs the painter on an off-screen copy of the rectangle and shows the result
// in one step, so that no half-drawn state reaches the screen. The painter gets
// a DC and the rectangle in it, which starts at the origin.
template <typename Painter>
void PaintOffScreen(HDC target, const RECT& rect, Painter&& paint) {
    const int width = rect.right - rect.left;
    const int height = rect.bottom - rect.top;
    if (width <= 0 || height <= 0) {
        return;
    }
    const win::UniqueDc memory(CreateCompatibleDC(target));
    const win::UniqueBitmap bitmap(CreateCompatibleBitmap(target, width, height));
    if (!memory || !bitmap) {
        return;
    }
    const win::ScopedSelectObject selected(memory.get(), bitmap.get());
    paint(memory.get(), RECT{0, 0, width, height});
    BitBlt(target, rect.left, rect.top, width, height, memory.get(), 0, 0, SRCCOPY);
}

// Fills a rectangle with a solid color.
void FillSolidRect(HDC dc, const RECT& rect, COLORREF color);

// How a rounded shape is painted. An alpha of 0 leaves that part out.
struct Paint {
    COLORREF fill = 0;
    BYTE fillAlpha = 0;
    COLORREF border = 0;
    BYTE borderAlpha = 0;
    int borderWidth = 1;  // pixels, drawn inside the edge
};

// Adds a closed rounded rectangle to the path.
void AddRoundedRect(Gdiplus::GraphicsPath& path, float x, float y, float width, float height,
                    float radius);

// Both are antialiased.
void DrawRoundedRect(HDC dc, const RECT& rect, int radius, const Paint& paint);
void DrawEllipse(HDC dc, const RECT& rect, const Paint& paint);

// A card: a lighter sheet with rounded corners that groups rows of controls in
// a dialog. A divider is the line between two of its rows, at the given top.
void DrawCard(HDC dc, const RECT& area, const Palette& palette, UINT dpi);
void DrawCardDivider(HDC dc, const RECT& area, int top, const Palette& palette, UINT dpi);

// A ring of two lines within the rectangle: a thick one, and a hairline of
// another color inside it.
void DrawRing(HDC dc, const RECT& rect, int radius, COLORREF thick, COLORREF thin, UINT dpi);

// The mark of the keyboard focus: a dark ring with a light one inside it, both
// within the rectangle.
void DrawFocusRing(HDC dc, const RECT& rect, int radius, const Palette& palette, UINT dpi);

// A chevron in the middle of the rectangle that points up or down: a line, so
// that it is sharp at any display scale.
void DrawChevron(HDC dc, const RECT& rect, bool up, COLORREF color, UINT dpi);

// A slider's track, in the fill color up to filledTo and in the rail color
// after it.
void DrawSliderTrack(HDC dc, const RECT& track, int filledTo, COLORREF rail, COLORREF fill);

// The dot of a slider's thumb grows under the pointer and shrinks while the
// thumb is dragged. Logical pixels.
inline constexpr int kSliderDot = 10;
inline constexpr int kSliderDotHot = 12;
inline constexpr int kSliderDotPressed = 8;

// A slider's thumb: a light disc with a dot of the given size and color.
void DrawSliderThumb(HDC dc, const RECT& thumb, int dotSize, COLORREF dot, const Palette& palette,
                     int hairline);

// The colors of the handles that lie on a picture, as the grip of a photo and
// the corners of the Crop Board's selection do: those of a slider's thumb.
render::HandleColors HandleColorsOf(const Palette& palette);

}  // namespace polarpins::ui::chrome
