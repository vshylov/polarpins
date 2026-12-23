# 0105. The pictures for the Store show the real program, in every language, and are made by a script

Accepted, 2026-12. The owner saw a trial of two pictures and chose this on 2026-12-23.

## Context

The page in the Microsoft Store needs pictures of the program, up to ten for each language, and
the texts of the page are in 14 languages. The pictures of the help are of windows on a hidden
desktop, with the photos drawn as the program would draw them. That is enough to explain a
window, but nobody buys a program for a window: the first picture has to show photos on a desktop.
Such a desktop has a taskbar and a wallpaper, and those of a person's computer show what else is
installed there.

## Decision

- **The pictures are of the real program on a real desktop,** in a session of Windows Sandbox
  with 2560 x 1440 pixels at 200%, with the wallpaper of the site and the photos of the help.
  `tools/make_store_screenshots.ps1` makes them. Nothing is put together afterwards. Only the
  pointer is drawn, which no picture of a screen has.
- **There are six, in all 14 languages,** in the order of the "Screenshot captions" in
  `packaging/store/listing`: photos on the desktop, the grip, the properties, the Crop Board, the
  Photo Manager and the menu of the icon. The windows, the words under the photos and the clock
  are in the language of the page.
- **The grip, the properties and the menu are cut out of the screen,** pixel for pixel. On a whole
  screen they are too small to see. The Store wants 1366 x 768 pixels or more, and these have
  1600 x 900 at least.
- **The pictures are not in the repository.** They have 150 MB together, would be there again
  with every change of a text, and the script makes them in seven minutes. The Store keeps those
  that it shows.

## Why not the alternatives

- **English pictures for every language.** The Store shows them where a language has none of its
  own. But then a German page speaks of the "Foto-Manager" beside a picture of the "Photo
  Manager", and somebody who reads no English does not see that the program speaks German.
- **Pictures made by hand.** 84 of them, again after every change of a text.
- **Words on the pictures,** as many programs in the Store have them. The Store shows the caption
  beside each picture, and words on it would be one more thing to translate and to lay out.
- **Larger photos.** The program makes no photo longer than a third of the height of the screen,
  so a picture with larger ones would promise what it does not do.

## Consequences

- After a change of a window, a menu or a text that the pictures show, somebody has to make them
  again before the next submission, and look at them. No check says that they are old.
- A new language needs a table in `tools/store_shots/captions.toml`. Without one the script stops.
- Windows itself is in English in the sandbox. Nothing of it with words is in the pictures.
- The script takes the numbers of the commands and messages from the headers of the program, as
  the smoke tests do, but it has numbers of its own for the places that it clicks: the third photo
  in the Photo Manager and the second command of the menu. After a change of these windows, look
  whether the right ones are chosen.
