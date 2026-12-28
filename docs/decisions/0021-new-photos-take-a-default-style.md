# 0021. New photos take a default style, which the user sets in a window with a sample

Accepted, 2026-12.
[Decision 0026](0026-the-side-of-a-photo-does-not-count-its-shadow.md) made the sample 200 logical
pixels, and since [decision 0062](0062-the-window-of-the-settings-is-called-settings-in-english.md)
the item below "Default style..." is "Settings...".

## Context

Every new photo had the look that is built into the program: a light frame, a black shadow, a
centered caption in Trebuchet MS. Someone who wanted another look had to change every photo after
adding it, or add each photo from one that had the look already.

The owner asked for a window like the properties of a photo that sets what new photos get, opened
from the menu of the tray icon and from the Photo Manager. "Defaults" in the properties of a photo
should then give that style, "Defaults" in the new window the look that the program comes with,
and the window should have no text to type. Shown the window alone and the window with a sample
photo, the owner chose the one with the sample.

## Decision

**The options have a default style: a `PhotoStyle` without a caption
(`AppOptions::defaultStyle`). A photo that is added by itself takes it.**

- It is in `options.ini`, in a section `[DefaultStyle]` with the `Properties.*` keys of a photo
  except `Properties.Text`. So it is in a backup with the other settings, and a restored profile
  brings its own.
- **It is a pattern, not a link.** A photo takes the style once, when it is added. Changing the
  style changes no photo, and a photo whose section in `photos.ini` lacks a key gets the built-in
  value as before.
- **A photo added from another one continues that photo's look**, as it always did: from the menu
  of a photo, dropped on a photo or on its thumbnail, or added in the Photo Manager while the
  photo with the focus is selected. Everything else takes the default style: the menu of the tray
  icon, the Photo Manager without such a photo, and the clipboard.
- The size and the angle of a new photo are not a part of it. They are no part of `PhotoStyle`,
  and a new photo is placed and turned by `core::MakeNewPlacement`.
- **The window is the properties window in another mode** (`PropertiesSubject::DefaultStyle`). It
  edits a copy that a delegate inside `PhotoEditors` keeps. Only OK hands the copy on, and the
  options are then saved at once. There is one such window at most, and it is closed like the
  other editors when a profile is restored.
- **The field of the text is there and disabled**, with the words "Every photo has its own", as
  it is for several photos. The rows then stand where the properties of a photo have them.
- **"Defaults" means one step back.** In the properties of a photo it gives the default style and
  leaves the caption. In the window of the default style it gives the built-in look. The texture
  of the frame is a setting of the program in both.
- **The sample** is a photo beside the rows, drawn by the renderer of the desktop, straight and
  208 logical pixels at its longer side, with the caption "Sample caption" so that the font
  shows. It has the picture of the top photo, from its thumbnail, and a drawing in the colors of
  the program's icon until that has come and when there are no photos.
- The commands are "Default style..." above "Options..." in the menu of the tray icon, and the
  last item of the "Options" menu of the Photo Manager, under a line. It is not an option of the
  Photo Manager, but that menu is where a setting is looked for.
- The version of the profile format stays 2.

## Why not the alternatives

- **The window without a sample.** The owner was shown it and chose the sample. Without one, the
  only way to see a style is to add a photo.
- **The rows in the options window.** It would have the same eight controls in another layout,
  with code of their own for the fonts and their weights, and no room for a sample.
- **Photos that follow the default style until they are changed.** It would need a mark in every
  photo and would change dozens of photos at once on OK. Nobody asked for it, and "Defaults" in
  the properties does the same for the photos that the user selects.
- **Reading a missing key of a photo from the default style.** An older profile, or a file edited
  by hand, would change its photos whenever the default style changes.
- **A caption in the default style.** Every photo has its own, and a new one starts without.
- **A later version of the format.** An older program reads the new `options.ini` rightly. It
  leaves the section out when it saves, which loses a setting and no photo. A later version would
  keep that program from opening the profile at all.

## Consequences

- "Defaults" in the properties of a photo no longer gives the built-in look once the default
  style has been changed. To get that look back for a photo, bring the default style back first.
- After an older version of the program has saved the profile, the default style is the built-in
  one again.
- A new property of the look is in the default style and in its file by itself, through
  `DescribeStyle`. Make sure that the sample shows it.
- The thumbnail of the sample is at most 512 pixels at its longer side. Above a display scale of
  about 245% the sample is made larger than its picture and is a little soft.
- `Command::DefaultStyle` stands after `Close` in its list, not beside `Options`: the smoke tests
  posted the numbers of the commands, written out. They take them from the list now, so a
  command can stand anywhere in it ([lessons](../lessons.md#driving-the-program-from-outside)).
- What was tried with the window, by the tests and by the owner, is in
  [tried.md](../tried.md#the-default-style-and-its-window).
