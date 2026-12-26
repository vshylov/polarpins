# 0086. The pictures of the help are PNG and JPEG XR files

Accepted, 2026-12. The owner chose it on 2026-12-19. It replaces what
[decision 0020](0020-the-pictures-of-the-help-are-webp-files.md) says about WebP files. That
every language stays in the program holds.
[Decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) replaces it but for the
wallpaper and the logo, and for the copies of the site: the program draws the pictures of its
help itself, and `tools/pack_help_pictures.py` is gone.

## Context

The program draws the page of its help itself
([decision 0085](0085-the-help-shows-its-page-without-a-browser.md)), and reads the pictures
with WIC, as it reads the pictures of the photos. The pictures were WebP files, which the
browser read by itself. WIC reads them only where the codec of the Microsoft Store is
installed: in Windows Sandbox, a Windows 11 without the programs of the Store, it opened none
of them (`0x88982F8B`). Every Windows has the codecs for PNG and JPEG XR files, and both keep
the transparency that 128 of the 130 pictures have.

Measured on 2026-12-19 with the 130 pictures as they are made, at a scale of 200%, 35.6 MB as
PNG files:

| How they are packed | The 60 with a photo in them | The 70 without | Together |
| --- | --- | --- | --- |
| WebP, as before: the smaller of with and without losses | 5.51 MB | 0.83 MB | 6.34 MB |
| PNG, as small as Pillow makes it | 32.56 MB | 2.57 MB | 35.13 MB |
| JPEG XR at quality level 40 | 4.80 MB | 3.39 MB | 8.19 MB |
| JPEG XR without losses | | 11.49 MB | |
| PNG, or JPEG XR where that is under half the size | 4.80 MB | 2.57 MB | 7.37 MB |

As JPEG XR files the 60 were nearer to the pictures as they are made than as WebP files: 38.5 dB
against 36.6 dB, on average. A picture with a photo was at most 0.31 of its PNG file as a JPEG XR
file, and every other one at least 0.92.

## Decision

- **A picture of the help is a PNG file, unless it is less than half as big as a JPEG XR
  file.** `tools/pack_help_pictures.py` packs each both ways. So a menu or a dialog keeps every
  pixel, and a picture with a photo in it loses what nobody sees. The rule gives the same 60
  and 70 as WebP did.
- **Windows packs the JPEG XR files,** with the codec that unpacks them in the program
  (`tools/pack_jpeg_xr.ps1`), at its quality level 40 for the colors and without losses for the
  transparency.
- **A page names the file as it is packed**, `photo_wnds.jxr` or `addphotos_menu.png`, and
  `tools/make_screenshots.ps1` sets the name with the width.
- **The pictures that the README and the site show are WebP files in
  `site/pictures/screenshots`,** which the same script makes from the same pictures: a browser
  reads no JPEG XR file. They are the six files that were in the help before, byte for byte.
- **The wallpaper of the page is a JPEG XR file and the logo a PNG file,** pictures of their
  drawings that `tools/make_help_ground.py` has Edge render: the wallpaper 3200 by 2000 pixels
  at quality level 15, in 127 KB, the logo 352 by 352 pixels with its transparency, in 59 KB.

## Why not the alternatives

- **A decoder for WebP in the program.** A new dependency, or some thousand lines of our own,
  for a megabyte.
- **Asking Windows for the codec of the Store.** The help would have no pictures where it is
  missing, and Setup cannot install it.
- **JPEG.** It has no transparency, and the pictures stand on the wallpaper of the page with
  round corners and shadows.
- **PNG for every picture.** 35 MB.
- **JPEG XR for every picture.** With losses, a menu is larger than its PNG file and its letters
  are not exact. Without losses, four times larger.
- **The wallpaper as a JPEG file.** The sky is a slow change of dark colors, where its squares
  show first. At quality 95 it took 462 KB and was 50.0 dB from the drawing, with pixels up to
  19 steps of 255 off. The JPEG XR file is 52.0 dB from it, with none more than 14 off.
- **The wallpaper and the logo as the drawings that they are.** See
  [decision 0084](0084-direct2d-and-directwrite-draw-the-page-of-the-help.md).
- **The README and the site with the PNG and JPEG XR files.** GitHub and browsers show no JPEG
  XR file. Six small files in `site` are less than a second way to make them.

## Consequences

- The pictures of a page take about 0.7 MB, and those of all languages 7.2 MB, against 6.2 MB as
  WebP files: the program file is that megabyte larger.
- Packing runs on Windows only, with Python, Pillow and PowerShell. The same Windows and the
  same Pillow give the same files.
- The tests run in Windows Sandbox, where WebP files could not be read:
  `WindowsReadsEveryPictureOfTheHelp` decodes every picture of the program there.
- A picture that gets a photo, or loses one, changes the ending of its name.
  `tools/make_screenshots.ps1` writes the new name into the pages and says what
  `resources/content.rc` has to list.
- After a change of `site/pictures/wallpaper.svg` or of the icon of the program, run
  `tools/make_help_ground.py`: nothing notices that the pictures are older than their drawings.
- Nobody has compared the JPEG XR pictures with the WebP ones by eye, side by side. The owner
  sees them in the help.
