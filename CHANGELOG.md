# Changelog

What a user can notice in each version. The format is that of
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the versions follow
[Semantic Versioning](https://semver.org/). The text under a version becomes the notes of its
release.

## [Unreleased]

The first version.

### Added

- Photos on the desktop, with a frame, a shadow and a caption. They stay there when the desktop is
  shown with Win+D. The letters of a caption stand as its font spaces them, as a browser shows
  the same text.
- Emoji in captions, in their own colors, also those joined into one, such as a family or a hand
  with a skin tone. Windows has no flags, so a flag shows as its two letters. The field where you
  type the caption shows emoji in black and white. Letters that the font of a caption does not
  have, such as Japanese ones in Trebuchet MS, are taken from the fonts that Windows has for the
  language that it is set to.
- Five photos to start with. When Polar Pins starts with nothing of its own yet, neither photos nor
  settings, it puts five photos in the middle of the main monitor and opens the Photo Manager
  below them, so that there is something to see and to try at once. The program draws their
  pictures itself. They are photos like any other: move them, change them or delete them, and they
  do not come back. `--no-welcome` on the command line starts with an empty desktop instead.
- Moving, turning and resizing photos with the mouse, and locking them.
- A photo that is added on top of another one, dropped on it, pasted or chosen from its menu, is
  turned a little from it, so that the edges of the photo below can still be seen. Several photos
  are fanned out, and many lie around it as a heap that is wider the more there are. None of them
  is turned over, and the heap stays on the screen.
- The size of a photo is that of the photo itself. A wider or a narrower shadow lies around it and
  leaves the photo as large as it was, and where it was. A photo that is not turned lies on whole
  pixels of the screen, so the fine dark and light lines along the edge of its frame look the same
  on every side, whatever its size and its shadow.
- Photos on several monitors, also at different display scales. A photo moved to another monitor
  takes the size for that monitor, also when it is dragged there from the Photo Manager and dropped
  at the edge between the two. Photos stay on their monitors when another monitor is made the
  primary one. They also stay as they are while nobody is connected to the session, as after a
  Remote Desktop connection was closed, and are where they were when it is opened again. Photos
  that were still being added when it was closed are then beside the others, too.
- A default style for new photos: their frame, their shadow and the look of their caption. Set it
  with "Default style..." in the menu of the icon in the notification area, or in the "Options"
  menu of the Photo Manager, in a window that shows a sample photo. The photos that are there keep
  their look, and the "Defaults" button in the properties of a photo gives it this style.
- The Photo Manager, for all the photos at once. It opens with all their captions in place, and each
  thumbnail takes the place of a gray sign as soon as it has been read, those in view first. While
  the photos of a backup are restored, or the program has just started, all of them have their
  places at once too. A photo can be selected as soon as it is on the desktop. Photos dragged from
  it to the desktop hang from the point where they are dropped, and move onto the screen if part of
  them would lie beyond its edge. Its toolbar has buttons to add photos from files or from the
  clipboard, to change the picture of one and crop it, to open the properties of the selected
  photos, and to delete them, in the order that the menus have. While several photos are selected,
  the one that "Make same" takes the angle, the size or the style from is marked more strongly: its
  thumbnail has a darker background and a thicker outline, or a ring around it with a contrast
  theme. A right click on another selected thumbnail makes that photo the one to follow.
- "Randomize" in the Photo Manager, for a little disorder after "Make same": its items turn each
  selected photo by 2 to 6 degrees, make it 4 to 10 percent larger or smaller, or move it by 4 to
  10 percent of its size, each photo by its own chance. It works for a single photo too, and a
  photo on the screen stays on it. "Randomize" and "Make same" are gray, and open nothing, until
  enough photos are selected for them: one for "Randomize", two for "Make same". Many photos that change together, here, with "Make same" and in
  the properties of several photos, are drawn one after another from the top, while the desktop
  keeps answering the mouse.
- The Crop Board, with a grid by the rule of thirds or the golden ratio.
- New photos are never too long and narrow to see or to take hold of: one side is at most four times
  as long as the other. A longer picture is not added, with the reason in the list of errors, and
  the Crop Board does not apply such a selection, so that you can change it.
- Backups of all the photos and settings in a Zip archive.
- `--no-sounds` on the command line, with which the messages of the program make no sound.
- Protection against losing photos and settings:
  - If they cannot be saved, for example because the disk is full, Polar Pins keeps trying and says
    why. No picture is deleted while the saved list still needs it. When you close the program, it
    asks before any changes are lost.
  - If they cannot be read when the program starts, Polar Pins waits and then asks what to do. It
    never replaces a list that it could not read or that is damaged.
  - A profile saved by a newer version is not opened, so an older version cannot damage it.
  - A photo keeps its picture when changes are applied quickly one after another in the Crop Board.
  - A photo that is being added when Polar Pins closes is not lost. If its picture is in the
    profile by then, the photo is on the desktop at the next start. A file that Polar Pins has
    not come to yet is not added, and stays where it is.
  - A picture that is turned, flipped or replaced in the Crop Board, or pasted, is written to
    the disk before it takes the place of the old one. If the power fails right after that, the
    photo still has a picture: the new one, or the one that it had.
  - When Windows shuts down, Polar Pins saves the photos and the settings once and then leaves
    them alone. Before, OK in the "Settings" window, pressed in that last moment, could save a
    list without the photos.
  - New and restored photos, and changes made in the Crop Board, do not replace pictures that are
    still in the profile folder but no longer in the list, for example because the list has been
    deleted. The Photo Manager then shows the new photos, not old thumbnails left in the folder.
  - The Photo Manager shows the new thumbnail of a new, restored or changed photo also when another
    program, such as a virus scanner, has the old thumbnail open at that moment.
- Polar Pins shows, changes and deletes only the pictures in its own profile folder. A list of
  photos that names a file somewhere else, as a list that someone else has made can, gets no such
  file: its photo stays in the list as one whose picture cannot be read. The same goes for a
  name that Windows keeps for a device, such as `NUL`, or `COM1` for a serial port: neither a
  list of photos nor the settings nor a backup makes Polar Pins open a device in place of a
  picture or of a language file.
- A restored backup brings no file into the profile folder under the name of a program. A backup
  that someone else has made can name any file as the picture of a photo. Its restored picture
  now keeps its extension only if it is one of a picture, such as `.jpg` or `.png`. A picture
  with another extension, which a photo added from "All files" can have, is restored without it
  and is shown as before.
- A list of photos with a size or a monitor that no photo has, as a damaged list or one that
  someone else has made can have, still shows every photo, at a size that its monitor allows.
  Its pictures take no more memory than those of any other list. A photo whose monitor in the
  list could be no screen, such as one of a single pixel or with a display scale of a billion,
  stays where the list has it, on the monitor that it lies on. Before, it could go to a corner
  of its monitor or far beyond every screen.
- A language file, a list of photos or settings with tens of thousands of lines in one section,
  as a file that someone else has made can have, is read in a moment. Polar Pins and the desktop
  do not stand still for it.
- A picture too large for the memory of the computer does not close Polar Pins. If such a
  picture cannot be added, turned or flipped, the program says that there is not enough memory
  for a picture this large, leaves what was there as it was and goes on. One that cannot even
  be taken from the clipboard is not pasted, and the program says that it cannot paste it.
- If Polar Pins meets a fault that it has no answer to, it closes at once and writes what the
  fault was to `PolarPins.log` beside the program. The list of photos and the settings are then
  as they were last saved, which is at most a moment before.
- The desktop does not wait while Polar Pins writes to `PolarPins.log`. Before, the mouse and
  the keyboard of the desktop stood still for as long as the disk of the program took for each
  line. That is next to nothing on most disks, but not on a network drive that has stopped
  answering.
- Polar Pins takes far less memory while its photos come onto the desktop: about 20 MB at most
  with 153 photos, at the start and after Explorer has started again. Before, it kept the
  pictures of all of them for some ten seconds after the last one had come, 225 MB for those
  photos, and it read the pictures much faster than it could show them. On some computers the
  photos also come much sooner now.
- The pointer of the mouse keeps its shape while the photos come onto the desktop. Before, when
  Polar Pins was started from Explorer, it flickered between the arrow and the arrow with a ring
  with nearly every photo, over the windows of other programs too.
- A window that opens is seen at its place only. Before, on Windows 11, its empty frame and
  its shadow now and then flashed in the top left corner of the screen first, as with the Crop Board
  or the properties of a photo.
- A drop-down list changes its choice with the mouse wheel only when it has the focus. Otherwise
  the wheel scrolls the window around it, as in the settings.
- The colored dot on the round knob of a slider lies in its middle at every display scale: at rest,
  under the pointer and while the slider is dragged, in the windows of the program, in the color
  chooser and in the status bar of the Photo Manager. Before, at some scales, such as 125%, it lay
  half a pixel aside, and the white ring around it was wider on two sides.
- The name of a field that cannot be used, such as Text in the properties of several photos and
  in the default style, is written in smooth gray letters, as the buttons of a toolbar that
  cannot be used are. Before, its letters had rough edges and a white copy a pixel lower.
- The list of fonts in the properties of a photo shows each name in its own font, and whole, also
  in fonts with tall letters such as Segoe Print.
- The properties of a photo open at once on a computer with thousands of fonts. Before, Polar
  Pins and the desktop stood still each time they opened: for about half a second with a few
  thousand fonts installed.
- The list of fonts opens and scrolls sooner. Before, Polar Pins and the desktop stood still for
  every font that the list showed for the first time: for a tenth of a second at each page of
  the list, and for several times as long on a slow computer. In turn, the letters of a name in
  the list stand one after another as the font has them, without the kerning and the ligatures
  that a caption in that font has.
- The icon in the notification area is drawn for the color of the taskbar, light or dark. It and
  the icons of the windows, on their title bars and on the taskbar, stay sharp when the display
  scale changes while Polar Pins is running.
- Menus, windows and the help in English, Chinese (Simplified), Czech, French, German, Italian,
  Japanese, Korean, Polish, Portuguese as in Brazil and as in Portugal, Russian, Spanish and
  Ukrainian. The help of each language shows the windows and menus in that language. The
  translations other than the Russian one have not been read by native speakers yet. At its first
  start Polar Pins takes
  the language that Windows shows its own texts in, if it has it, and the first photos have their
  captions in it. After that the language is a setting like any other. `--language=NAME` on the
  command line starts a new profile in the language of that name instead. In every language, no
  two items of one menu have the same underlined letter, so pressing the letter of an item in an
  open menu chooses it.
- Room for other languages. A window and its buttons are as wide as their texts need, so the
  longer words of a translation are not cut off, also in a language that you add as a file. In
  the settings, the lists of the language, of the mouse wheel and of the grid are as wide as each
  other, whichever of them has the longest line in a language. Such a file can name the font for
  the windows of the program, with `Font=` under `[Main]`, for a language that the font of
  Windows does not suit, such as Japanese on an English Windows.
- The help stands on the desktop that the program is made for. In a wide or maximized help window
  the text is a sheet in the middle, with the wallpaper at both sides of it. Keys look like keys,
  the first steps are numbered, and what cannot be undone is marked. Nothing flashes under the
  search box while the help window is resized. Asked for again while its window is still
  opening, the help opens once, at what was asked for last. Before, it came back after it had
  been closed.
- The program draws its help itself, with what every Windows has: it needs no Microsoft Edge
  WebView2 Runtime, and the help window opens with its page at once, where a browser took two
  seconds and more. The wheel, the arrow keys, Page Up, Page Down, Home and End move the page,
  Tab goes through its links and Enter follows one, and the search finds words in capital and in
  small letters. When the language of the program changes, the help stays at the same place of
  the page in the other language. A screen reader, such as Narrator, gets the page as its
  headings with their levels, paragraphs, lists, pictures, which it reads as what they show, and
  links, which it can follow. It reads the page as text as well: letter by letter, word by word,
  line by line as the window shows the lines, or all of it in one go.
- A portable copy, which keeps its photos and settings beside the program, in the folder `Data`, so
  that they go wherever the program goes. The Zip archive has this folder, and any other copy
  becomes a portable one if you make an empty folder `Data` beside `PolarPins.exe`. It does not
  start with Windows, and that check box cannot be used there.
- An installer, in the languages of the program. Setup is light or dark as
  Windows is, with the picture of Polar Pins in both, and shows Japanese and Chinese in the same
  fonts as the program.
- The source code is free software under the GNU General Public License, version 3 only, with the
  additional terms in `NOTICE.txt`.
