#!/usr/bin/env python3
"""Makes the toolbar icons, resources/icons/toolbar: their drawings, and the frames of them
that the program reads.

    python tools/draw_toolbar_icons.py          writes the drawings and the frames
    python tools/draw_toolbar_icons.py --check  only says which files differ from them

Every icon is drawn three times, for a grid of 16, 20 and 24 pixels, because a drawing that is
only made larger has its edges between the pixels, and they blur. Here every straight edge lies
on a whole pixel of its grid. The drawings are SVG files in the folder drawings.

The program draws no drawings. It reads a frame, a PNG file, for each size that an icon of 16
logical pixels has at a display scale from 100% to 400%, and makes any other size from the
next larger frame. A frame comes from the drawing whose grid goes into its size a whole number
of times: 16 for 100%, 200% and 400%, 20 for 125% and 250%, 24 for 150% and 300%. The frames of
28, 36 and 56 pixels, for 175%, 225% and 350%, have no such grid and come from the drawing for
24, so their edges are a little softer.

polarpins_icon_frames draws the frames, with Direct2D. This script builds it first, which
needs a build folder: cmake --preset default. With Pillow (python -m pip install pillow) it
also writes out/toolbar-icons/preview.png, every frame on a light and on a dark bar: look at it
before you commit the frames.

The numbers that an icon picks with `pick` are for the three grids, in their order. A drawing
has a viewBox and no size, so it fills the frame, and it uses only what the SVG support of
Direct2D knows: no text, filters, masks or style sheets. A gradient is in the units of the
drawing, since one in the units of a shape has no size on a straight stroke.

Change an icon here, run this, look at the preview, and build the program.
"""

from __future__ import annotations

import math
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TARGET = ROOT / "resources" / "icons" / "toolbar"
PAINTER = ROOT / "build" / "Release" / "polarpins_icon_frames.exe"
PREVIEW = ROOT / "out" / "toolbar-icons" / "preview.png"
GRIDS = (16, 20, 24)
# The sizes of the frames: core::kIconFrames has the same.
FRAMES = (16, 20, 24, 28, 32, 36, 40, 48, 56, 64)

# Two tones of a fill, from top to bottom, and the rim around it.
PAPER = ("#FFFFFF", "#E4EAF4")
SKY = ("#0D1650", "#16508E")
AMBER = ("#FFE08A", "#F2AC38", "#B5741A")
AMBER_BACK = ("#DFA03A", "#C98A22")
BLUE = ("#8DCFFF", "#2B82E4", "#1B5CB3")
ARC = ("#58ABF5", "#1B63C4")
GREEN = ("#8AE8A4", "#1FA655", "#147C3E")
RED = ("#FF9A8B", "#DC3A35", "#A32121")
MINT = ("#8CEBD0", "#2BAA89", "#1A7B63")
# The book of the contents of the help, and the bookmark of a page in it: as strong as the red
# of the house beside them, which the lighter mint was not.
BOOK = ("#35D6A6", "#0C9872", "#086A50")
SLATE = ("#AEC1D9", "#6682A8", "#3F5A7F")
STEEL = ("#F3F6FA", "#B7C1CF", "#6C7A8E")
GLASS = ("#F4FBFF", "#A9D8FF")
EDGE = "#101C36"  # around paper, at 45%
AURORA = "#5BF3BC"
TRACK = "#A7B3C5"
INK = "#8496B2"  # the lines of a page


def n(value: float) -> str:
    text = f"{value:.3f}".rstrip("0").rstrip(".")
    return "0" if text in ("-0", "") else text


def pts(*points: tuple[float, float]) -> str:
    return "M" + " L".join(f"{n(x)},{n(y)}" for x, y in points)


class Drawing:
    """The elements of one drawing, in the order they are painted."""

    def __init__(self, grid: int) -> None:
        self.g = grid
        self.defs: list[str] = []
        self.body: list[str] = []
        self.count = 0

    def pick(self, *values):
        """The value for the grid of this drawing, of those for 16, 20 and 24."""
        return values[GRIDS.index(self.g)]

    def name(self, prefix: str) -> str:
        self.count += 1
        return f"{prefix}{self.count}"

    def add(self, text: str) -> None:
        self.body.append(text)

    def fade(self, tones, y1: float, y2: float, x1: float = 0, x2: float = 0) -> str:
        """A linear gradient in the units of the drawing."""
        name = self.name("f")
        self.defs.append(
            f'<linearGradient id="{name}" gradientUnits="userSpaceOnUse" x1="{n(x1)}" '
            f'y1="{n(y1)}" x2="{n(x2)}" y2="{n(y2)}"><stop offset="0" stop-color="{tones[0]}"/>'
            f'<stop offset="1" stop-color="{tones[1]}"/></linearGradient>'
        )
        return f"url(#{name})"

    def rect(self, x, y, w, h, fill, r=0, opacity=None) -> None:
        extra = f' rx="{n(r)}" ry="{n(r)}"' if r else ""
        extra += f' fill-opacity="{n(opacity)}"' if opacity is not None else ""
        self.add(
            f'<rect x="{n(x)}" y="{n(y)}" width="{n(w)}" height="{n(h)}"{extra} fill="{fill}"/>'
        )

    def circle(self, cx, cy, r, fill, opacity=None) -> None:
        extra = f' fill-opacity="{n(opacity)}"' if opacity is not None else ""
        self.add(f'<circle cx="{n(cx)}" cy="{n(cy)}" r="{n(r)}"{extra} fill="{fill}"/>')

    def shape(self, d: str, fill, opacity=None) -> None:
        extra = f' fill-opacity="{n(opacity)}"' if opacity is not None else ""
        self.add(f'<path d="{d}"{extra} fill="{fill}"/>')

    def line(self, d: str, color, width, cap="round", opacity=None) -> None:
        extra = f' stroke-opacity="{n(opacity)}"' if opacity is not None else ""
        self.add(
            f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{n(width)}" '
            f'stroke-linecap="{cap}" stroke-linejoin="round"{extra}/>'
        )

    def ribbon(self, d: str, tones, width, y1, y2) -> None:
        """A stroke with a rim of one pixel at each side."""
        self.line(d, tones[2], width + 2)
        self.line(d, self.fade(tones, y1, y2), width)

    def mirrored(self, draw) -> None:
        """What `draw` paints, with left and right changed."""
        self.add(f'<g transform="translate({self.g} 0) scale(-1 1)">')
        draw()
        self.add("</g>")

    def svg(self, title: str) -> str:
        lines = [
            f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {self.g} {self.g}">',
            f"  <!-- Polar Pins toolbar icon: {title}, the drawing for {self.g} px.",
            "       tools/draw_toolbar_icons.py writes this file: change the icon there. -->",
        ]
        if self.defs:
            lines += ["  <defs>", *(f"    {line}" for line in self.defs), "  </defs>"]
        depth = 1
        for line in self.body:
            depth -= line.startswith("</g>")
            lines.append("  " * depth + line)
            depth += line.startswith("<g ")
        return "\n".join(lines) + "\n</svg>\n"


# ---- what the icons share -------------------------------------------------------------------


def picture(d: Drawing, x, y, w, h) -> None:
    """The polar night of the application icon: sky, aurora, peaks."""
    clip = d.name("c")
    d.defs.append(
        f'<clipPath id="{clip}"><rect x="{n(x)}" y="{n(y)}" width="{n(w)}" height="{n(h)}"/>'
        "</clipPath>"
    )
    d.add(f'<g clip-path="url(#{clip})">')
    d.rect(x, y, w, h, d.fade(SKY, y, y + h))

    def at(px, py):
        return f"{n(x + px * w)},{n(y + py * h)}"

    # A band of light with a glow, not a thin line: that one reads as a chart.
    band = f"M{at(-0.15, 0.46)} C{at(0.25, 0.16)} {at(0.55, 0.50)} {at(1.15, 0.14)}"
    if h >= 6:
        d.line(band, AURORA, 0.42 * h, opacity=0.3)
    d.line(band, AURORA, max(1.1, 0.17 * h))
    middle = n(x + 0.54 * w)
    if w >= 7:
        d.shape(f"M{at(0.82, 0.66)} L{at(0.56, 1)} H{n(x + 1.1 * w)}Z", "#7CA3D4")
    d.shape(
        f"M{at(0.40, 0.50)} L{at(-0.06, 1)} H{middle}Z",
        d.fade(("#FFFFFF", "#A9C7EA"), y + 0.5 * h, y + h),
    )
    d.shape(
        f"M{at(0.40, 0.50)} L{at(0.92, 1)} H{middle}Z",
        d.fade(("#A9C6E8", "#6C95CB"), y + 0.5 * h, y + h),
    )
    d.add("</g>")


def paper(d: Drawing, x, y, w, h) -> None:
    """A white sheet with its edge, which is part of the given size."""
    d.rect(x, y, w, h, EDGE, d.pick(1.4, 1.7, 2.0), 0.45)
    d.rect(x + 1, y + 1, w - 2, h - 2, d.fade(PAPER, y + 1, y + h - 1), d.pick(0.6, 0.8, 1.0))


def photo(d: Drawing, x, y, w, h, foot) -> None:
    """An instant photo: the edge, the paper, and the picture over a margin of `foot` pixels."""
    paper(d, x, y, w, h)
    picture(d, x + 2, y + 2, w - 4, h - 3 - foot)


# ---- the icons ------------------------------------------------------------------------------


def add_photos(d: Drawing) -> None:
    """A photo in an open folder."""
    p = d.pick
    bx, by, bw, bh = p((1, 5, 14, 10), (1, 6, 18, 13), (1, 7, 22, 16))
    tab = p((1, 3, 5, 4), (1, 3, 6, 5), (1, 4, 8, 5))
    back = d.fade(AMBER_BACK, tab[1], by + bh)
    d.rect(*tab, back, p(1, 1.2, 1.5))
    d.rect(bx, by, bw, bh, back, p(1.4, 1.7, 2))
    photo(d, *p((5, 1, 10, 11), (6, 1, 13, 14), (8, 1, 15, 16)), foot=p(3, 4, 4))
    fy = p(8, 10, 12)
    bottom = by + bh
    d.rect(bx, fy, bw, bottom - fy, AMBER[2], p(1.4, 1.7, 2))
    front = d.fade(AMBER, fy + 1, bottom - 1)
    d.rect(bx + 1, fy + 1, bw - 2, bottom - fy - 2, front, p(0.6, 0.8, 1))
    d.rect(bx + 2, fy + 1, bw - 4, 1, "#FFF3C4")


def paste(d: Drawing) -> None:
    """A photo on a clipboard."""
    p = d.pick
    x, y, w, h = p((2, 2, 12, 13), (2, 2, 16, 17), (3, 3, 18, 20))
    d.rect(x, y, w, h, SLATE[2], p(2, 2.5, 3))
    d.rect(x + 1, y + 1, w - 2, h - 2, d.fade(SLATE, y + 1, y + h - 1), p(1, 1.5, 2))
    sx, sy, sw, sh = p((4, 5, 8, 9), (5, 6, 10, 12), (6, 8, 12, 14))
    d.rect(sx, sy, sw, sh, d.fade(PAPER, sy, sy + sh), p(0.6, 0.8, 1))
    picture(d, sx + 1, sy + 1, sw - 2, p(5, 7, 9))
    cx, cy, cw, ch = p((5, 1, 6, 3), (6, 1, 8, 4), (8, 1, 8, 5))
    d.rect(cx, cy, cw, ch, STEEL[2], p(1, 1.2, 1.5))
    d.rect(cx + 1, cy + 1, cw - 2, ch - 2, d.fade(STEEL, cy + 1, cy + ch - 1), p(0, 0.4, 0.6))


def crop(d: Drawing) -> None:
    """A picture between the two corners of a crop tool."""
    p = d.pick
    t = p(2, 2, 3)  # how thick the bars are
    a, b = p((3, 11), (4, 14), (4, 17))  # where the two bars of a corner begin
    far = d.g - 1
    picture(d, a + t, a + t, b - a - t, b - a - t)
    tone = d.fade(AMBER[1:], 1, far, 1, far)
    # The corner at the bottom left, then the one at the top right.
    for x, y, w, h in (
        (a, 1, t, b + t - 1), (a, b, far - a, t), (1, a, b + t - 1, t), (b, a, t, far - a),
    ):
        d.rect(x, y, w, h, tone)
    if t == 3:
        # Bars of three pixels have room for a light line along their middle.
        light = d.fade(AMBER, 1, far, 1, far)
        for x, y, w, h in (
            (a + 1, 2, 1, b), (a + 1, b + 1, far - a - 2, 1),
            (2, a + 1, b, 1), (b + 1, a + 1, 1, far - a - 2),
        ):
            d.rect(x, y, w, h, light)


def properties(d: Drawing) -> None:
    """A sheet with three sliders."""
    p = d.pick
    paper(d, *p((2, 1, 12, 14), (2, 1, 16, 18), (3, 2, 18, 20)))
    track = p(1, 2, 2)
    knob = p(3, 4, 4)
    rows = p((4, 8, 12), (4, 9, 14), (6, 11, 16))
    left, right = p((4, 12), (5, 15), (6, 18))
    places = p((10.5, 6.5, 9.5), (12, 8, 11), (15, 9, 13))
    # A track is all gray: one that is colored up to its knob reads as an arrow.
    for row, cx, tones in zip(rows, places, (BLUE, MINT, AMBER)):
        d.rect(left, row, right - left, track, TRACK, track / 2)
        d.circle(cx, row + track / 2, knob / 2, tones[2])
        d.circle(cx, row + track / 2, knob / 2 - p(0.5, 0.8, 0.8), tones[1])


def delete(d: Drawing) -> None:
    """A red cross."""
    a, b = d.pick((4, 12), (5, 15), (6, 18))
    cross = pts((a, a), (b, b)) + " " + pts((b, a), (a, b))
    d.ribbon(cross, RED, d.pick(2.2, 2.8, 3.4), a - 1, b + 1)


def copy(d: Drawing) -> None:
    """Two photos."""
    p = d.pick
    photo(d, *p((1, 1, 9, 11), (1, 1, 12, 14), (1, 1, 14, 17)), foot=p(3, 4, 5))
    photo(d, *p((6, 4, 9, 11), (7, 5, 12, 14), (9, 6, 14, 17)), foot=p(3, 4, 5))


def rotate_left(d: Drawing) -> None:
    """A photo, and an arrow that goes around its corner against the clock."""
    p = d.pick
    cx, cy, r = p((10, 9, 7), (13, 12, 9), (15.5, 13.5, 11))
    turn = math.radians(-58)
    start = (cx + r * math.cos(turn), cy + r * math.sin(turn))
    arc = f"M{n(start[0])},{n(start[1])} A{n(r)},{n(r)} 0 0 0 {n(cx - r)},{n(cy)}"
    half, tall = p((2.5, 3.5), (3, 4), (4, 5.5))
    head = pts((cx - r - half, cy - 0.5), (cx - r + half, cy - 0.5), (cx - r, cy + tall)) + "Z"
    tone = d.fade(ARC, cy - r, cy + tall)
    d.line(arc, tone, p(2, 2, 3), cap="butt")
    d.add(
        f'<path d="{head}" fill="{tone}" stroke="{tone}" stroke-width="1" '
        'stroke-linejoin="round"/>'
    )
    photo(d, *p((6, 5, 9, 10), (8, 7, 11, 12), (9, 8, 14, 15)), foot=p(3, 3, 4))


def apply(d: Drawing) -> None:
    """A green check mark."""
    p = d.pick
    mark = pts(*p(
        ((3, 8.5), (6.5, 12), (13, 4.5)),
        ((4, 10.5), (8, 14.5), (16, 5.5)),
        ((4.5, 12.5), (9.5, 17.5), (19.5, 6.5)),
    ))
    d.ribbon(mark, GREEN, p(2.4, 3, 3.6), p(3, 4, 5), p(13, 16, 19))


def back(d: Drawing) -> None:
    """An arrow to the left."""
    p = d.pick
    y = p(8, 9.5, 12)
    tip, reach, end = p((3, 4.5, 13), (4, 5.5, 16), (4.5, 7, 19.5))
    head = pts((tip + reach, y - reach), (tip, y), (tip + reach, y + reach))
    d.ribbon(head + " " + pts((tip, y), (end, y)), BLUE, p(2, 3, 4), y - reach, y + reach)


def home(d: Drawing) -> None:
    """A house."""
    p = d.pick
    d.rect(*p((11, 2, 2, 5), (14, 3, 2, 6), (16, 4, 3, 7)), RED[2])
    wx, wy, ww, wh = p((3, 7, 10, 8), (4, 9, 12, 10), (5, 11, 14, 12))
    paper(d, wx, wy, ww, wh)
    dx, dy, dw = p((7, 10, 2), (9, 13, 2), (10, 16, 4))
    d.rect(dx, dy, dw, wy + wh - 1 - dy, d.fade(AMBER[1:], dy, wy + wh))
    roof = pts(*p(
        ((2, 8), (8, 2.5), (14, 8)),
        ((2.5, 10), (10, 3), (17.5, 10)),
        ((3, 12), (12, 3.5), (21, 12)),
    ))
    d.ribbon(roof, RED, p(1.8, 2.2, 3), p(2, 3, 3), p(9, 11, 13))


def search(d: Drawing) -> None:
    """A magnifying glass."""
    p = d.pick
    c, outer, glass = p((6.5, 5.5, 3.5), (8, 7, 4.5), (9.5, 8.5, 5.5))
    a, b = p((10.8, 14), (13.4, 17.5), (16, 21.5))
    handle = pts((a, a), (b, b))
    d.line(handle, AMBER[2], p(3.6, 4.2, 5))
    d.line(handle, d.fade(AMBER, a, b), p(1.6, 2.2, 3))
    d.circle(c, c, outer, BLUE[2])
    d.circle(c, c, outer - p(0.7, 0.8, 1), d.fade(BLUE, c - outer, c + outer))
    d.circle(c, c, glass + p(0.5, 0.6, 0.7), BLUE[2], 0.55)
    d.circle(c, c, glass, d.fade(GLASS, c - glass, c + glass))


def find(d: Drawing, previous: bool) -> None:
    """A smaller arrow, down for the next place and up for the one before."""
    p = d.pick
    x = p(8, 10, 11.5)
    top, tip, reach = p((4, 12, 3), (5, 15, 4), (6, 18, 5))
    side = reach
    if previous:
        top, tip, reach = d.g - top, d.g - tip, -reach
    head = pts((x - side, tip - reach), (x, tip), (x + side, tip - reach))
    shaft = pts((x, top), (x, tip))
    d.ribbon(head + " " + shaft, BLUE, p(2, 2, 3), min(top, tip), max(top, tip))


def book(d: Drawing) -> None:
    """A closed book."""
    p = d.pick
    x, y, w, h = p((2, 1, 12, 14), (3, 1, 14, 18), (3, 2, 18, 21))
    d.rect(x, y, w, h, BOOK[2], p(1.5, 2, 2.5))
    d.rect(x + 1, y + 1, w - 2, h - 2, d.fade(BOOK, y + 1, y + h - 1), p(0.5, 1, 1.5))
    spine = p(2, 3, 3)
    d.rect(x + 1, y + 1, spine, h - 2, BOOK[2], 0, 0.55)
    pages = p(2, 3, 3)
    top = y + h - 2 - pages
    edges = d.fade(("#FFFFFF", "#D5DEEA"), top, top + pages)
    d.rect(x + 1 + spine, top, w - 2 - spine, pages, edges)
    d.rect(*p((7, 4, 4, 2), (9, 5, 5, 3), (10, 7, 7, 3)), "#F2FFFA", p(0.5, 0.8, 1), 0.92)


def page(d: Drawing) -> None:
    """A sheet with a folded corner, a bookmark and lines of text.

    In the contents of the help it stands for a place on the page, which is what a bookmark
    marks, and the bookmark has the color of the book that the place belongs to.
    """
    p = d.pick
    x0, y0, x1, y1, fold = p((3, 1, 13, 15, 3), (4, 1, 16, 19, 4), (5, 2, 19, 22, 5))
    outline = pts((x0, y0), (x1 - fold, y0), (x1, y0 + fold), (x1, y1), (x0, y1)) + "Z"
    d.shape(outline, EDGE, 0.45)
    sheet = pts(
        (x0 + 1, y0 + 1), (x1 - fold - 0.4, y0 + 1), (x1 - 1, y0 + fold + 0.4),
        (x1 - 1, y1 - 1), (x0 + 1, y1 - 1),
    ) + "Z"
    d.shape(sheet, d.fade(PAPER, y0 + 1, y1 - 1))
    corner = pts(
        (x1 - fold - 0.5, y0 + 1), (x1 - fold - 0.5, y0 + fold + 0.5), (x1 - 1, y0 + fold + 0.5)
    ) + "Z"
    d.shape(corner, "#BAC6D9")
    # The ribbon hangs over the top of the sheet by a pixel, and ends in two tips.
    left, wide, top, bottom, notch = p((5, 3, 0, 8, 1.5), (6, 4, 0, 10, 2), (7, 5, 1, 13, 2.5))
    right, middle = left + wide, left + wide / 2
    ribbon = pts(
        (left, top), (right, top), (right, bottom), (middle, bottom - notch), (left, bottom)
    ) + "Z"
    if wide < 4:
        # Three pixels have no room for a rim, so the ribbon has a tone between rim and fill.
        d.shape(ribbon, d.fade(("#22C194", "#0B8767"), top, bottom))
    else:
        d.shape(ribbon, BOOK[2])
        tip = bottom - 1 - 2 * notch / wide
        inner = pts(
            (left + 1, top + 1), (right - 1, top + 1), (right - 1, tip),
            (middle, bottom - notch - 1), (left + 1, tip),
        ) + "Z"
        d.shape(inner, d.fade(BOOK, top + 1, bottom - 1))
    # The lines of text go on under the ribbon.
    rows = p((10, 12), (12, 14, 16), (15, 18))
    widths = p((6, 4), (8, 8, 5), (8, 5))
    for row, width in zip(rows, widths):
        d.rect(x0 + p(2, 2, 3), row, width, p(1, 1, 2), INK)


# The names of the files, and what draws them. Each stands for a button, not for a shape.
ICONS = {
    "add-photos": add_photos,
    "paste": paste,
    "crop": crop,
    "properties": properties,
    "delete": delete,
    "copy": copy,
    "rotate-left": rotate_left,
    "rotate-right": lambda d: d.mirrored(lambda: rotate_left(d)),
    "apply": apply,
    "back": back,
    "forward": lambda d: d.mirrored(lambda: back(d)),
    "home": home,
    "search": search,
    "find-next": lambda d: find(d, previous=False),
    "find-previous": lambda d: find(d, previous=True),
    "book": book,
    "page": page,
}


def grid_for(size: int) -> int:
    """The grid whose drawing a frame of `size` pixels comes from.

    A grid that goes into the size a whole number of times keeps its edges on whole pixels, and
    of two such grids the larger one has more detail. A size that none goes into gets the
    largest grid that is not above it.
    """
    whole = [grid for grid in GRIDS if size % grid == 0]
    below = [grid for grid in GRIDS if grid <= size]
    return max(whole or below or GRIDS[:1])


def write_drawings(folder: Path) -> list[Path]:
    """Writes the drawings into the folder as they lie in TARGET, and returns their places."""
    written = []
    for grid in GRIDS:
        for name, draw in ICONS.items():
            drawing = Drawing(grid)
            draw(drawing)
            place = Path("drawings") / str(grid) / f"{name}.svg"
            (folder / place).parent.mkdir(parents=True, exist_ok=True)
            (folder / place).write_text(drawing.svg(name), encoding="utf-8", newline="\n")
            written.append(place)
    return written


def paint_frames(folder: Path) -> list[Path]:
    """Has polarpins_icon_frames draw every frame from its drawing in the folder."""
    built = subprocess.run(
        ["cmake", "--build", "--preset", "release", "--target", "polarpins_icon_frames"],
        cwd=ROOT, capture_output=True, text=True, check=False,
    )
    if built.returncode != 0 or not PAINTER.exists():
        sys.exit(
            "polarpins_icon_frames could not be built. It needs a build folder: "
            "cmake --preset default\n" + built.stdout[-2000:] + built.stderr[-2000:]
        )
    painted = []
    lines = []
    for size in FRAMES:
        (folder / str(size)).mkdir(parents=True, exist_ok=True)
        for name in ICONS:
            place = Path(str(size)) / f"{name}.png"
            drawing = folder / "drawings" / str(grid_for(size)) / f"{name}.svg"
            lines.append(f"{size}\t{drawing}\t{folder / place}\n")
            painted.append(place)
    listing = folder / "frames.txt"
    listing.write_text("".join(lines), encoding="utf-8", newline="\n")
    done = subprocess.run([str(PAINTER), str(listing)], capture_output=True, text=True, check=False)
    listing.unlink()
    if done.returncode != 0:
        sys.exit("polarpins_icon_frames failed:\n" + done.stdout + done.stderr)
    return painted


def same_picture(one: Path, other: Path) -> bool:
    """Whether two files hold the same picture.

    A PNG file may have other bytes for the same pixels on another Windows, so with Pillow the
    pixels decide, and a frame that only differs in its bytes stays as it is.
    """
    if one.read_bytes() == other.read_bytes():
        return True
    if one.suffix != ".png":
        return False
    try:
        from PIL import Image
    except ImportError:
        return False
    with Image.open(one) as first, Image.open(other) as second:
        return first.size == second.size and (
            first.convert("RGBA").tobytes() == second.convert("RGBA").tobytes()
        )


def write_preview() -> None:
    """Every frame on the light bar and on the dark one, each row a size."""
    try:
        from PIL import Image
    except ImportError:
        print("no preview: it needs Pillow (python -m pip install pillow)")
        return
    gap = 10
    cell = max(FRAMES) + gap
    height = sum(size + gap for size in FRAMES) + gap
    sheet = Image.new("RGB", (cell * len(ICONS) + gap, height * 2), (243, 243, 243))
    sheet.paste((32, 32, 32), (0, height, sheet.width, height * 2))
    for part in range(2):
        y = part * height + gap
        for size in FRAMES:
            for column, name in enumerate(ICONS):
                with Image.open(TARGET / str(size) / f"{name}.png") as frame:
                    picture = frame.convert("RGBA")
                x = gap + column * cell + (cell - gap - size) // 2
                sheet.paste(picture, (x, y), picture)
            y += size + gap
    PREVIEW.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(PREVIEW)
    print("preview: " + PREVIEW.relative_to(ROOT).as_posix())


def bring_up_to_date(folder: Path, wanted: list[Path], check: bool) -> list[str]:
    """Says which of the wanted files differ from those in the folder, where they were just
    made, and puts them right unless only a check is asked for."""
    said = []
    for place in wanted:
        if (TARGET / place).exists() and same_picture(folder / place, TARGET / place):
            continue
        said.append(("differs: " if check else "written: ") + place.as_posix())
        if not check:
            (TARGET / place).parent.mkdir(parents=True, exist_ok=True)
            (TARGET / place).write_bytes((folder / place).read_bytes())
    return said


def clear_away(wanted: list[Path], check: bool) -> list[str]:
    """Says which drawings and frames are of an icon that is no more, and removes them unless
    only a check is asked for."""
    said = []
    for path in sorted([*TARGET.rglob("*.svg"), *TARGET.rglob("*.png")]):
        place = path.relative_to(TARGET)
        if place in wanted:
            continue
        said.append(("not wanted: " if check else "removed: ") + place.as_posix())
        if not check:
            path.unlink()
    return said


def main() -> int:
    check = "--check" in sys.argv[1:]
    with tempfile.TemporaryDirectory() as made:
        folder = Path(made)
        wanted = write_drawings(folder) + paint_frames(folder)
        stale = bring_up_to_date(folder, wanted, check)
    stale += clear_away(wanted, check)
    for line in stale:
        print(line)
    if check:
        return 1 if stale else 0
    write_preview()
    return 0


if __name__ == "__main__":
    sys.exit(main())
