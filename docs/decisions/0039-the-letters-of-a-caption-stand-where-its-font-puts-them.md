# 0039. The letters of a caption stand where its font puts them

Accepted, 2026-12. It replaces what
[decision 0037](0037-captions-are-laid-out-by-directwrite.md) says about the places of the
letters. The rest of that decision stands. The numbers are from a bench on the owner's computer,
a Windows 11 in English (`en-US`) at 125%.

## Context

Since decision 0037 DirectWrite lays out the captions. They kept the places that GDI+ had given
their letters: the usual string format of GDI+ gives every letter 3% of its width more room than
its font does. The owner had chosen that on 2026-12-07, when a caption with the places of GDI+
looked a little blacker to him than one with the places of the font. The letters were the same,
and so was the sum of their darkness: their stems fell on other pixels.

On 2026-12-08 the owner showed three photos with captions in Ink Free and Segoe UI and found that
the room between the letters looked a little unnatural. A bench drew the same captions with the
renderer of the program and measured them:

- **The program put every letter where its font does, times 1.03.** The kerning of the font was
  there: "Te" and "AV" stood as close as the font asks. So the room of GDI+ was all that
  differed from the font.
- **A browser puts the letters where the font does.** Microsoft Edge gave each of the 128
  letters of four texts in Segoe UI, Trebuchet MS, Ink Free and Arial the width that the layout
  of DirectWrite gives it, to a thousandth of the font size: "Test" in Segoe UI is 1.712 times
  the font size wide in both, and was 3% wider in a caption.
- **The room was uneven.** It was a share of each letter's own width, so a wide letter got more
  of it than a narrow one: in Trebuchet MS, 0.009 of the font size after an "i" and 0.016 after
  an "o". The gap between the ink of two letters grew by much more than 3%: in Segoe UI the one
  between "s" and "t" from 0.063 to 0.076 of the font size, by a fifth, and the one between "l"
  and "a" from 0.125 to 0.132.
- Under a photo 294 pixels wide at 125%, the caption "Test" in Segoe UI was 91 pixels wide where
  the font makes it 88.

## Decision

**A caption has its letters where its font puts them: each with the room that the font gives it,
and the pairs that the font moves together as close as it asks. The program adds nothing.**

- `render/caption_outline.cpp` takes the outlines of every run of glyphs as the layout of
  DirectWrite gives it.
- An underline and a line through the text stay centered on the place that the font gives for
  them, as decision 0037 has them.
- If DirectWrite does not know the font, GDI+ lays out the caption in its typographic format
  (`StringFormat::GenericTypographic`), which adds no room either.
- The owner chose this on 2026-12-08, from a sheet that showed five captions both ways, three
  times enlarged and in their real size.

## Why not the alternatives

- **The places of GDI+**, as they were. No other program shows a text so: the eye knows the
  letters of Segoe UI from Windows and from every browser, where they stand closer. No version of
  Polar Pins has been published, so no user has captions that would change.
- **Less room, or the same room after every letter.** It would be even, but still a look that
  only Polar Pins has, with nothing that asks for it.

## Consequences

- A caption is fitted into its place as a whole. A short one, which is as high as its place,
  is about 3% narrower than before. A long one, which is as wide as its place, has letters about
  3% larger.
- The stems of the letters fall on other pixels than before. A caption can look a little lighter
  or a little blacker than it did, as the owner saw on 2026-12-07.
- GDI+ in its typographic format puts the letters where DirectWrite does, kerning included. A
  test compares the outlines of both (`CaptionHasTheSpacingOfItsFont`): Latin and Cyrillic
  letters in Trebuchet MS and Arial, a mark that the font sets on a letter, Arabic and Hebrew
  with their vowel marks, an underline and a line through the text.
- The time to draw a photo was not measured again. The change takes work away: the widths of the
  letters are no longer copied and multiplied.
- The pictures of the help were made again in Windows Sandbox at 200%. Of the 130, the 16 that
  show a caption changed and were replaced: the window of the default style in every language,
  the four photos on the desktop and the photo with its grip. The other 114 came out as they
  were, byte for byte.
- What was tried is in [tried.md](../tried.md#the-letters-of-a-caption-where-its-font-puts-them), and what was not in
  [the roadmap](../roadmap.md).
