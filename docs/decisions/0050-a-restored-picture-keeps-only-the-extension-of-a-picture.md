# 0050. A restored picture keeps only the extension of a picture, and its photo stays

Accepted, 2026-12. The owner chose it on 2026-12-11 among three ways that he was shown, after the
review of that day.

## Context

A backup is a file from elsewhere: someone else can have made it, with a program or by hand. Its
list names the picture of each photo, and the file of that name in the archive is put into
`images` of the profile under the number that the photo gets (`core::PlanRestore`). Until
2026-12-11 it kept the extension that the backup had for it. A backup whose list said
`Picture=setup.exe` put its file of that name into the profile as `00012.exe`: with the bytes and
the extension that its maker had chosen, at a place that can be guessed, and written by Polar
Pins, so without the mark that Windows gives a file from the Internet. Nothing in the program
runs such a file. But it is one of the steps that someone needs who wants a program of their own
to run on the computer, and the folder of the pictures is to hold pictures.

The extension says little about a picture in this program:

- **The decoder does not look at it.** WIC finds the decoder for a file by its first bytes
  (`DecodeGoesByTheBytesOfAFileAndNotByItsName`). A JPEG is read under the name of a PNG, under
  an extension that says nothing, and without one.
- **A picture of a profile can have any extension, or none.** The window for adding pictures has
  "All files", and a picture that is added keeps its extension, in small letters
  (`core::ProfilePictureName`). A picture of a format whose decoder was installed later, such as
  AVIF or JPEG XL, gets into a profile so, and so does a picture that a browser has saved under a
  name without an extension. A backup of that profile has them under those names.

## Decision

**The picture of a restored photo keeps its extension only if it is one of a picture format that
the program knows**: those that the window for adding pictures offers, which
`core::IsSupportedPictureName` tells. **Otherwise it gets none**, and is `00012`. **The photo is
restored either way.** What is in the file decides whether it is shown: a picture is, and
anything else gives a photo whose picture cannot be read, as a damaged picture of a backup does.

The rule is in `PlanRestore` and nowhere else. It looks at the name that it is about to give,
not at the one of the backup, so that it does not matter how either is taken apart.

## Why not the alternatives

- **Counting such a photo as lost,** as one whose picture is missing in the archive. This was the
  advice at first. It would lose real photos: every picture that was added from "All files"
  under an extension that the program does not list. The user would be told their number before
  the profile is replaced, but a backup that does not bring back a photo that it holds is no
  backup of it.
- **Leaving it as it was.** Nothing runs the file, and the program takes its libraries from
  System32 alone ([decision 0040](0040-the-program-file-asks-windows-for-its-protections.md)).
  But the rule costs one line and no photo, and without it the profile is a place where a file
  from elsewhere gets the name that its maker wants.
- **A list of extensions that are refused,** such as `exe`, `cmd` and `lnk`. Windows and the
  programs on it run or open more kinds of files than such a list can keep up with.
- **Reading the file before it is put in place,** to see whether it is a picture. Every picture
  would be decoded twice, since the restored photos are loaded right after. And a file can be a
  picture and a script at once, so its extension would still have to go.
- **The same rule for a picture that is added.** The user has chosen that file, it is decoded
  before it is copied, and what is no picture never gets into the profile. Its extension is what
  the user sees when they look into the folder.
- **The same rule where the list of a profile is read.** The list names files that are in the
  folder already. Nothing is made under a name from it, and a picture with another name would no
  longer be found.

## Consequences

- **A picture under another extension has none after a restore.** `00012.avif` of the backup is
  `00012` in the profile, and the list names it so. Names without an extension are nothing new:
  a picture that was added from a file without one has always had such a name, and the number
  of a photo is read from it as from any other (`core::PhotoIdOfPicture`).
- **When such a picture is turned in the Crop Board, it becomes a PNG,** also if it is a JPEG
  inside, because `IsJpegName` goes by the name. That was so before, for a JPEG under another
  extension.
- **A new format in `kPictureFormats` keeps its extension from then on,** with nothing else to
  change. `RestoredPictureKeepsOnlyTheExtensionOfAPicture` goes through the formats.
- **Not tried: a picture whose decoder is installed apart,** such as AVIF, JPEG XL or the raw
  format of a camera, restored without its extension. The documentation of WIC ("How the Windows
  Imaging Component Works", under discovery and arbitration) says that a decoder is found by a
  pattern in the file, and that the decoders which match are asked which of them reads it best.
  It does not say which one wins for a raw format that is a TIFF file inside. If the decoder of
  TIFF did, such a photo would show the small picture that the camera put into the file. The
  backup still has the picture under its name.
