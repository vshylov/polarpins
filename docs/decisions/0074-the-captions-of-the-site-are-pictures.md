# 0074. The captions of the photos on the site are pictures of their words

Accepted, 2026-12. The owner chose it on 2026-12-16 from three options.
Since [decision 0118](0118-the-site-is-in-every-language-of-the-program.md) the captions are
translated: every language of the site has a picture of each, and Japanese, Chinese and Korean
captions are in fonts of their own.

## Context

The captions of the photos were texts in Sylfaen, Segoe Print and Segoe Script. Only Windows has
these fonts, and the site loads none ([0014](0014-the-site-shows-a-desktop.md)). The owner looked at
the site on a Galaxy S26 Ultra and found "Summer" and "October" in another font: Android had one
handwriting font for both, which does not look like either. Every system but Windows does something
like that. The captions are a part of what the site shows, photos as the program draws them, and the
words of the pages are not: those may be in the font of the reader's system.

## Decision

- **Each caption is an SVG picture of its words**, in `site/static/captions`. It has the outlines of
  the letters, so it is as sharp as a text at every size and every scale.
- **`tools/make_site_captions.ps1` draws them**, from a table of texts, fonts and colors. It uses the
  text layout of Windows itself (WPF), and needs nothing that has to be installed. The pictures are
  in the repository, because the site is built on Linux, which does not have the fonts.
- **The text stays, as the `alt` text.** A screen reader reads it, and a browser shows it if the
  picture is missing.
- **A caption without its picture stops the build** of the site, so it cannot be forgotten.
- **The check of the widths measures the pictures as texts**, as it did with the captions before:
  `LETTERED` in `tools/site_widths.py`.

The terms of the fonts of Windows allow pictures of words, also on a site: see "Can I make graphic
files using the fonts" in the [questions about them](https://learn.microsoft.com/en-us/typography/fonts/font-faq).

## Why not the alternatives

- **A font that the site loads.** Microsoft does not let anyone put the fonts of Windows on a server,
  or turn them into WOFF files. A free font would be the same everywhere, but not the one that a
  photo on Windows has, so the captions would change on Windows as well. The content security
  policy would have to allow fonts, for four captions.
- **Leaving it.** Nothing was broken. But the site shows what the program does, and a phone is where
  many see it first.
- **Pictures made of pixels**, such as WebP. They would need three sizes each, like the photos, and
  turned letters would be softer.

## Consequences

- A new caption, another font or another color is a line in the table of the script, and a run of it
  on Windows.
- A picture has its color in it. The same words in the same font can be there in one color only:
  "Slow Sunday" in Segoe Print is light, for the dark frame.
- The pictures are 2 to 6 KB each as they are sent, and 18 KB together.
- `color` of `figcaption` in the style sheet is only for the `alt` texts.
- A browser draws light letters on dark a little bolder as a text than as a picture, so the caption
  in the dark frame is a little thinner than it was. The others look as before.
