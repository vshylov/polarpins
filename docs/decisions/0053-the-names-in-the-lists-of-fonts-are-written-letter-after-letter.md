# 0053. The names in the lists of fonts are written letter after letter

Accepted, 2026-12. The owner chose it on 2026-12-13 among three ways, after he had seen the
names written in each of them and had measured them on three computers.

## Context

The properties of a photo list the installed fonts, each name in its own font, and the weights
of a family, each in itself. An open list shows thirty lines, so a page of it is in thirty
fonts. The lines are drawn on the UI thread, which must not wait
([0002](0002-nothing-slow-on-the-ui-thread.md)): the photo windows share their input queue with
Explorer.

Every line was written with `DrawTextW`, as the other texts of the windows are. `DrawTextW`
shapes its text: it kerns the letters and joins them where the font says so, and takes a letter
that the font lacks from another font. For a font that the process has not written in before,
that took about 2 ms on a laptop of 2023 and 10 ms on a Windows 10 in a virtual machine, and
0.5 ms and 0.04 ms for a font written in before.

Measured on 2026-12-12 by a program made for it, which wrote the names of the installed fonts
into a list like that of the program, each way in five processes of its own, in turns. In
milliseconds, with what the same list takes when all its lines are in one font in brackets:

| | Laptop, Windows 11, Remote Desktop, 79 fonts | Desktop computer, Windows 11, 203 fonts | Windows 10 22H2 in VMware, 71 fonts |
| --- | --- | --- | --- |
| The list opens for the first time | 95 (13) | 267 (203) | 631 (226) |
| The first page down | 75 (10) | 387 (325) | 701 (389) |
| A page of fonts shown before | 28 (10) | 37 (17) | 109 (51) |

On the last two computers the effects of Windows are on, and Windows itself takes 0.2 s to
slide a list open and 0.33 to 0.39 s to scroll its first page. The rest was the names. On that
Windows 10 the owner had seen the list open late and its lines come late when he scrolled.

## Decision

**A line that is in a font of its own is written by `ExtTextOutW`, letter after letter as the
font has them,** where Windows would add no more than kerning and ligatures to it:

- the text stands letter by letter: Latin, Greek and Cyrillic letters, digits and the signs
  among them (`core::StandsLetterByLetter`),
- the font has every letter of it (`GetGlyphIndicesW`),
- and it fits the line, so that it needs no ellipsis.

Any other line is written with `DrawTextW`, as before. `DrawComboBoxItem` does that for
`ItemText::Plain`, which the list of fonts, its field and the list of weights ask for. The
lists that are in the font of the window, such as that of the languages, are written with
`DrawTextW` as they were: all their lines are in one font, which the window has used already.

## Why not the alternatives

- **Leaving it as it was.** The numbers above.
- **The places of the letters from DirectWrite, and the letters drawn by GDI as before**
  (`IDWriteTextAnalyzer::GetGlyphs` and `GetGdiCompatibleGlyphPlacements`, then `ExtTextOutW`
  with `ETO_GLYPH_INDEX`). It keeps the kerning and the ligatures: 2, 2 and 1 names looked
  different on the three computers, against 14, 17 and 8 with the way that was chosen. It
  opened the list as soon. But a page of fonts shown before was no quicker than with
  `DrawTextW`, 32, 41 and 118 ms, since writing by the numbers of the glyphs took 0.2 ms a
  name however often, and it would be about 150 lines that turn to DirectWrite for every line
  of a list.
- **Writing every name once on another thread, when the window opens,** and leaving the list as
  it was. What Windows has learned about a font serves the whole process, so the list then
  opened as soon as with the other two ways, and looked as before. But that thread worked for
  0.2, 0.46 and 0.87 s at every opening of the window, and longer with more fonts. A list that
  is opened before it has finished waits as before, and a page of fonts shown before was no
  quicker.
- **`ExtTextOutW` with `ETO_IGNORELANGUAGE`,** which keeps Windows from looking at the text at
  all. It saved 0.2 ms for each font that the process had not written in before, and 0.7 ms on
  that Windows 10. The documentation of Windows calls the flag reserved for the system. The
  measurements of the chosen way were made with it. By that reckoning the program takes about
  5 ms more for a page than they say on the laptop, and about 20 ms more on that Windows 10.
- **Drawing the names with DirectWrite altogether.** Laying a name out took it 0.04 ms for a new
  font. Every name would look different then, drawn by another rasterizer than the rest of the
  window. It was not tried.

## Consequences

- **The names in the lists have no kerning and no ligatures.** Verdana, Times New Roman,
  Trebuchet MS, Yu Gothic, Javanese Text, Segoe Script, Sans Serif Collection and the three
  Segoe UI Variable are among those that stand a little wider, and Segoe Script is less joined.
  A caption in the font has both ([0039](0039-the-letters-of-a-caption-stand-where-its-font-puts-them.md)),
  so a name in the list is no longer spaced as a caption in that font is. The typeface is the
  same.
- **The list opens sooner.** With the program itself, on the laptop, the old and the new one in
  turns and six processes of each: the list opened for the first time in 18 to 25 ms in place
  of 92 to 115, its next page came in 33 to 38 ms, and once 54, in place of 70 to 78, and the
  last one in 22 to 31 ms, and once 43, in place of 74 to 82. The measuring program, which
  wrote with `ETO_IGNORELANGUAGE`, gave for the three computers: the first opening 21, 209 and
  309 ms, the first page down 33, 340 and 467 ms, and a page of fonts shown before 10, 39 and
  62 ms. What is left on the last two is mostly Windows itself, which no list of the program
  can change.
- **The name of a font that lacks letters of it is written as before,** and takes as long: the
  fonts of icons, two or three on each computer. So is a name in another script, as a Windows
  in Japanese gives the names of its fonts, and a name too long for its line.
- **The letters of every line are still measured** so that none is cut
  (`GetGlyphOutlineW` in `ReachOfLetters`): 25 ms for the whole list on the laptop, about 100 ms
  on the desktop computer and 117 ms on that Windows 10, in every way that was measured. That
  is left as it is, and is written down with
  [what was tried](../tried.md#the-open-list-of-fonts).
- **The tests count calls.** No test can show by the clock that a list opens sooner. A stand-in
  for `DrawTextW` in the import table of the test program counts how often the code asks for
  it (`draw_text_calls.hpp`): not for a plain name in its own font, once for a name whose font
  lacks a letter, for one in Hebrew and for one too long for its line. The pictures of a plain
  name are compared with letters put where `DrawTextW` begins its text.
