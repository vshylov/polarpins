# 0020. The pictures of the help are WebP files, and every language stays in the program

Accepted, 2026-12.
[Decision 0086](0086-the-pictures-of-the-help-are-png-and-jpeg-xr-files.md) replaces the WebP
files with PNG and JPEG XR files, which every Windows reads. That every language stays in the
program holds. Since [Decision 0116](0116-the-program-draws-the-pictures-of-its-help.md)
the program draws the pictures itself, and has no files of them.

## Context

With two languages the program took 7.9 MB, and 6.2 MB of that were the 20 pictures of the help,
PNG files made at a scale of 200%: 1.9 MB for the four that show no text, and about 2.2 MB for the
eight of each language. The page and the texts of a language take about 60 KB. The owner plans
more languages and asked whether each could be a DLL of its own, so that the program does not grow
by 2.2 MB with every one.

## Decision

- **The pictures are WebP files.** `tools/pack_help_pictures.py` packs each one twice, without
  losses and with them at quality 90, and keeps the smaller file. A menu or a dialog is smaller
  without losses and keeps every pixel. A picture with a photo in it is five to eight times
  smaller with them.
- **Every language stays in the program**, as
  [decision 0008](0008-one-statically-linked-program-file.md) says.
- **The repository has no PNG files of these pictures.** `tools/make_screenshots.ps1` makes them
  in `out`, which git ignores, and packs them from there. The site and the README show the WebP
  files.
- `core::ResolveHelpRequest` serves `.webp`, and `.png` no longer. A test fails when the pictures
  of one page take 1 MB or more.

The 20 pictures now take 1.0 MB and the program 2.7 MB. A language with all eight pictures of its
own adds about 0.45 MB, so ten languages would take about 6.2 MB, less than two did before.

## Why not the alternatives

- **A DLL for each language**, with resources only, which the program would load as data and
  search before itself. It can be done, and without the DLL the program would speak English. But it
  moves the bytes and removes none: the installer and the Zip archive still carry every language,
  unless a language is downloaded apart, and the program has no code for the network. It also
  gives up the one file of decision 0008. A DLL can be lost or belong to another version, so its
  version would have to be checked, and each one has to be built, installed, listed with its
  SHA-256 and, one day, signed.
- **The multilingual resources of Windows (MUI)** follow the language of Windows. The program has
  a setting of its own.
- **PNG files that are packed harder.** `optimize` of Pillow took off 4%.
- **WebP without losses for every picture** takes 3.6 MB: a photo does not pack well that way.
- **Quality 95** takes 1.4 MB. At 90 the text of a window showed no difference from the PNG file,
  with one pixel of the picture to one of the screen, and the site has always shown these pictures
  at 82.
- **AVIF.** At quality 80 Pillow made 0.95 MB of the pictures, which is between WebP at 80 and at
  90, so it promised little. It was not tried further.
- **The PNG files beside the WebP files in the repository.** Two sets of the same pictures can
  come apart, and the script makes the PNG files again whenever they are needed.

## Consequences

- Making the pictures needs Python with Pillow (`python -m pip install pillow`). Building, the
  tests and CI do not.
- A picture that is packed with losses is not exact. In 2026-12 pieces of the Crop Board and the
  Photo Manager were compared with the PNG files at one pixel to one: the title, the menu, the
  toolbar and the status bar showed no difference. The photos in them were not compared piece by
  piece.
- The same PNG files and the same version of Pillow give the same WebP files: a run of the whole
  script changed nothing in the help. Another version of Pillow may pack the same pixels into other
  bytes.
- The site makes its copies from the WebP files. The copies of the pictures that are packed with
  losses differ from those made from the PNG files by about 1 of 255 a pixel on average, and
  those of the others not at all.
- A page may show the English picture where it has none of its own, and the test
  `HelpPagesShowPicturesInTheirLanguage` allows that. The Crop Board and the Photo Manager are
  about 70% of what a language adds, so a language can do without its own pictures of them if the
  size matters again.
- If languages have to leave the program one day, `win::FindContent` is the only place that finds
  a built-in file.
