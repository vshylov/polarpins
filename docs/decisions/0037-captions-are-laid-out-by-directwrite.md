# 0037. Captions are laid out by DirectWrite and filled by GDI+, with emoji in their own colors

Accepted, 2026-12.
[Decision 0039](0039-the-letters-of-a-caption-stand-where-its-font-puts-them.md) replaces what it
says about the places of the letters: a caption has them where its font puts them, without the
room that GDI+ gave them. The lines stay where GDI+ drew them. That a caption whose font has all
its letters looks as before, which the consequences below say, went with that. The numbers are
from benches on the owner's computer, a Windows 11 in English (`en-US`), with the code before and
after.

## Context

A caption was a GDI+ path. `GraphicsPath::AddString` put the outlines of its letters there, and
GDI+ filled the path with the color of the text, a little paler at the top. GDI+ knows no color
fonts. An emoji that the font of the caption, or a font that Windows links to it, has as a letter
came out as that letter, in the color of the text, and the sign after it that asks for the
colored picture (U+FE0F) as an empty box. On 2026-12-07 the owner showed a red heart typed as
"❤️" that came out as a black heart with a box beside it. Most emoji lie beyond the first 65,536
code points of Unicode, such as 😀, and came out as boxes, because GDI+ takes no other font for
them.

## Decision

**DirectWrite lays out every caption on one line: in its font, in the fonts of Windows for what
that font lacks, and with an emoji as the colored layers of its picture. The outlines go into
GDI+ paths, and GDI+ fills them as it filled the caption before** (`render/caption_outline.cpp`).
Direct2D is not used: its header gives only the type of the object that takes the outlines.

- GDI+ still chooses the font: the family by its name, and the styles that it offers.
  DirectWrite takes the face that GDI takes for that name and those styles
  (`IDWriteGdiInterop::CreateFontFromLOGFONT`). Where GDI thickens or slants a face because it
  has no bold or italic of its own under that name, DirectWrite would take another face of the
  family that is really bold or italic. So the text is laid out in the plain face, and its runs
  are drawn with the face that GDI thickens or slants. A light face made bold stays a thickened
  light face, as before.
- Letters with marks are composed first (normalization form C), as GDI+ drew them. Without it a
  decomposed "é" in Trebuchet MS had its accent beside the letter.
- For the characters that the font lacks, DirectWrite chooses the fonts by the locale of the
  user (`GetUserDefaultLocaleName`), not by the language of the program.
- The layers of an emoji are filled with their own colors, at full strength. The text keeps its
  color, paler at the top, and the paler look while the caption is being typed.
- **The letters and lines stand where GDI+ put them.** The usual string format of GDI+ sets
  every letter 3% further from the next than the font does, and in a line from right to left it
  puts that room at the right of each letter too. GDI+ centered an underline and a line through
  the text on the place that the font gives for it, where DirectWrite starts the line there. The
  caption does both (`kGdiplusTracking`), so a caption whose font has all its letters looks as
  GDI+ drew it, but for single pixels at the edges of the letters. A mark that the font sets on a
  letter moves with the room, by 3% of the letter's width, as it did.
- If DirectWrite does not know the font, the caption is a GDI+ path as before.
- The list of the Photo Manager cuts a caption that is too long between two signs
  (`core::CutBetweenSigns`), so that it does not cut through an emoji, a flag or a letter with its
  mark.
- The owner chose this for every caption, not only for those with an emoji.

## Why not the alternatives

- **Direct2D draws the captions.** It shows the emoji of Windows 11 with their gradients (COLR
  version 1), where this way has the flat pictures of version 0. But Direct2D draws into a target
  of its own, which has to be put into the bitmap of the photo, and it took 3 to 21 ms more for
  each drawing of a photo on the bench. That is on the thread that shares its input with
  Explorer, see [decision 0002](0002-nothing-slow-on-the-ui-thread.md). The program would also
  draw a photo in two ways.
- **DirectWrite only for a caption with an emoji.** Adding an emoji would change the width of the
  letters around it, and the program would lay out text in two ways.
- **Leaving out U+FE0F.** The box beside the heart would go, but the heart would stay black, and
  the emoji beyond the first 65,536 code points would still be boxes.
- **Drawing the text with GDI+ (`DrawString`) or GDI.** Neither draws color fonts.
- **The places of DirectWrite.** They are those that the font asks for, and the first version of
  this change had them: captions were 2 to 4% narrower than before. On 2026-12-07 the owner
  compared the two and found GDI+ a little blacker. The letters themselves were the same, pixel
  for pixel, and so was the sum of their darkness: their places on the pixels differed, and a
  stem that falls on one column of pixels looks blacker than one that falls across two. He
  chose the places of GDI+, which keep the captions of every profile as they were.

## Consequences

- An emoji has the colors and the shape of Segoe UI Emoji, flat. Emoji that are joined into
  one, such as a family or a hand with a skin tone, are one picture.
- Windows has no flags. Two letters that stand for a country, as for Ukraine, show as the two
  letters "UA".
- The field where the caption is typed shows emoji in black and white. It is a standard edit
  control.
- A caption whose font has all its letters looks as before. A bench drew 15 captions under a
  photo of 267 logical pixels at 125%, with the code before and after. Those in Latin, Cyrillic
  and Korean letters, in five fonts, bold, italic and underlined, differed from before by less
  than 0.2 of 255 levels on average. So did Arabic and Hebrew with their vowel marks, and Thai,
  in fonts that have them, when GDI+ and DirectWrite outlines were compared.
- In Trebuchet MS, a mark on a letter that has no composed form, such as q with an acute accent,
  stands beside the letter. GDI+ set it over the letter, where the font has no place for it, and
  DirectWrite does not.
- For the letters that Trebuchet MS lacks, DirectWrite takes other fonts than GDI+ did. With the
  locale `en-US`, these are Yu Gothic UI for Japanese and Chinese, Malgun Gothic for Korean and
  Segoe UI for Hebrew. The Japanese, Chinese and Hebrew captions are thinner than before, the
  Korean ones nearly the same. With `zh-CN` the Chinese characters are in Microsoft YaHei UI,
  with `zh-TW` in Microsoft JhengHei UI, and with `ko-KR` the Japanese ones are in Malgun
  Gothic. A Chinese caption can still have characters from two fonts: with `en-US`, one of the
  four of the sample in the window of the default style is from Microsoft JhengHei UI, and with
  `zh-CN` all four are from Microsoft YaHei UI. The language of the program has no part in it.
  Arabic and Thai in Trebuchet MS come from other fonts than before, too.
- Drawing a photo takes as long as before. Each figure is the median of 60 drawings on the
  bench, of a photo of 267 logical pixels with its caption:

  | Caption | 125%, before | 125%, after | 200%, before | 200%, after |
  | --- | --- | --- | --- | --- |
  | "Polar night" | 16.39 ms | 16.26 ms | 34.56 ms | 34.15 ms |
  | Five emoji | 16.57 ms | 16.72 ms | 34.68 ms | 34.67 ms |

- The pictures of the help were made again in Windows Sandbox. The window of the default style
  in Japanese and Chinese changed, for the fonts of its sample, and those two pictures were
  replaced. Fourteen others, of the window of the default style and of the caption "Mona Lisa"
  on the desktop, differed in at most 137 pixels by more than 8 of 255 levels, at the edges of
  letters, and were kept as they were. Made again, they come out with those pixels.
- `dwrite.lib` is a part of Windows, so there is nothing to ship. `IDWriteFactory2` needs
  Windows 8.1 or later.
- What was tried is in [tried.md](../tried.md#captions-laid-out-by-directwrite-with-emoji-in-their-colors), and what was not in
  [the roadmap](../roadmap.md).
