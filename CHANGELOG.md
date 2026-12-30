# Changelog

What a user can notice in each version. The format is that of
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the versions follow
[Semantic Versioning](https://semver.org/). The text under a version becomes the notes of its
release.

## [Unreleased]

### Added

- The help shows the version of Polar Pins, beside the name at its top. Until now it was only in
  the properties of the program file.

## [1.0.1] - 2026-12-29

Version 1.0.1 does what 1.0.0 does, with one fix: the buttons of its windows on the taskbar always
have the icon of Polar Pins. The package for the Microsoft Store is made of this version: Polar Pins
is not in the Store yet. The installer updates every version since 0.6.0 and keeps its photos and
settings. The files are not signed yet, so Windows warns about them when they are first started: in
"Windows protected your PC", click "More info", and then "Run anyway". Microsoft Edge may also hold
the installer back after downloading it, as a file that "isn't commonly downloaded": keep it in the
list of downloads.

### Changed

- The package for the Microsoft Store is for Windows 10 from version 1809 on, and for Windows 11:
  the Store takes no package for an older one. The installer and the portable copy run on
  Windows 10 from version 1703 on, as before.

### Fixed

- Now and then the button of the Photo Manager on the taskbar had the icon that Windows gives a
  program without one, in place of the icon of Polar Pins, until the window was closed. The buttons
  of the other windows could have it, too.

## [1.0.0] - 2026-12-29

Version 1.0.0 does what 0.8.1 does, and two things more: its windows open with everything in them,
and the help says where to write to the author. Please do, when something goes wrong, when you miss
something, or when a text reads badly in your language: most of the translations have not been read
by a native speaker yet. The installer updates every version since 0.6.0 and keeps its photos and
settings. The files are not signed yet, so Windows warns about them when they are first started: in
"Windows protected your PC", click "More info", and then "Run anyway". Microsoft Edge may also hold
the installer back after downloading it, as a file that "isn't commonly downloaded": keep it in the
list of downloads.

### Added

- The help says where to write to the author when something goes wrong, when you miss something,
  or when a text reads badly in your language: see "Feedback" under "About the program".

### Fixed

- The windows open with everything in them. On some computers the settings, the properties of a
  photo, the Crop Board and the other windows could be seen with white boxes for a moment, in the
  places of their buttons, sliders and lists, most of all with dark colors.

## [0.8.1] - 2026-12-28

Better texts in Chinese, Italian, Japanese, Korean, Polish, Russian and Ukrainian. The program does
what 0.8.0 does, and in the other languages its texts are the same. The installer updates every
version since 0.6.0 and keeps its photos and settings. The files are not signed yet, so Windows
warns about them when they are first started: in "Windows protected your PC", click "More info",
and then "Run anyway". Microsoft Edge may also hold the installer back after downloading it, as a
file that "isn't commonly downloaded": keep it in the list of downloads.

### Changed

- The Chinese, Japanese and Korean texts and help pages read better in 47 lines. Two more AI
  models, Qwen and DeepSeek, read them, and what held up when it was checked went in. The
  Chinese help no longer says that pictures are "uninstalled" from memory, the Korean help no
  longer moves a photo with a word that also means "turn it off", and the Japanese messages
  name the long and the short side of a picture. Still no native speaker has read these
  translations.
- The Ukrainian texts read better in eleven places. Two messages no longer say that a photo may not
  be added when it could not be added, and eight sentences of the help are clearer. A native
  speaker has now read the Ukrainian translation.
- The same two messages in Russian say that a photo could not be added, too.
- The help reads better in four sentences, in Italian, Korean and Polish, and Setup in one, in
  Portuguese as in Portugal.

## [0.8.0] - 2026-12-27

Polar Pins in the dark. While Windows has its applications dark, the windows, the menus and the
help are dark as well. The program now draws the pictures of its help itself, in your language and
sharp at every display scale, and its file is less than half as large as before. The toolbars have
new icons, and with two monitors at different display scales the windows open where they should.
The installer updates versions 0.6.0, 0.6.1 and 0.7.0 and keeps their photos and settings. The
files are not signed yet, so Windows warns about them when they are first started: in "Windows
protected your PC", click "More info", and then "Run anyway". Microsoft Edge may also hold the
installer back after downloading it, as a file that "isn't commonly downloaded": keep it in the
list of downloads.

### Added

- A dark look. The windows of the program are dark while Windows has its applications dark
  (Settings > Personalization > Colors > Choose your mode), in the tones of a dark window of
  Windows 11, with dark title bars, menus and scroll bars, and they change when that choice
  does, on Windows 10 with the title bar of the window that you are working in as well. The help
  has a dark page, and its pictures show the windows dark as well. `--theme=dark` or
  `--theme=light` on the command line names one whatever Windows has.

### Changed

- The pictures of the help show Polar Pins as it is on your screen: in the language that it
  has, light or dark as its windows are, in the colors of a contrast theme, and sharp at every
  display scale. Polar Pins draws them itself now, when the help shows them. They were 130
  ready pictures made at a scale of 200%, a little soft at other scales and always light, and
  without them the file of the program has 4.6 MB, where that of 0.7.0 had 10.4 MB.
- The page of the help no longer stands still before a picture while it is scrolled, also when
  it is scrolled on and on. The pictures near it are made ready beside the page while it
  moves, and no longer only while it rests.
- The toolbars and the contents of the help have new icons, drawn for Polar Pins. They are
  sharp at every display scale that Windows offers from 100% to 400%, where the icons of before
  were a little soft at 125% and at 150%, and they show as well on dark bars as on light ones.
  In the dark look, the button of a toolbar that cannot be used now shows its icon in gray,
  where it showed a gray shape.
- The search box of the help looks like the text fields of the other windows: a quiet outline
  with a line along the bottom, which is blue while you type in it.
- Two messages for rare errors are windows of Polar Pins now, as its other messages are: that
  the folder of the profile cannot be created, and the question whether to try again when the
  latest changes cannot be saved as the program closes. They were message boxes of Windows,
  light also in the dark look, and with buttons in the language of Windows. The question now
  has "Try again" and "Cancel" in the language of Polar Pins.

### Fixed

- A menu that is opened while the photos still come, as that of the icon in the notification
  area right after the start, shows its items at once. It was an empty light rectangle until
  the photos were there, which showed most in the dark look. So was a menu that was opened
  while many photos were drawn again, after "Randomize" or "Make same" in the Photo Manager.
- With monitors at different display scales, the Crop Board that is opened from the Photo Manager
  stands in the middle of the screen also when the photo lies on another monitor. It stood beside
  the middle and could be smaller than it should be. Opened from a photo close to the edge between
  the monitors, it now stands right beside the photo, where it left a gap.
- The same is true of the other windows. The Photo Manager, the help, the settings and the messages
  stand in the middle of the screen also when they are opened with the pointer close to the edge
  between the monitors, and Properties and the question before photos are deleted right beside a
  photo that lies there. A Photo Manager or a help window that was left larger than the monitor it
  opens on now fills that monitor. It could be smaller, and beside the middle.
- The pictures of the help no longer have a dark line along their sides. It ended before the round
  corners, and showed most on the snow and on the northern lights. In a narrow help window, the
  sky above a tall photo no longer has a step.

## [0.7.0] - 2026-12-25

Polar Pins on a touch screen. Two fingers resize, turn and move a photo, and zoom and move the
picture of the Crop Board. A finger no longer has to hit the grip of a photo or a handle of the
Crop Board as exactly as the pointer of a mouse does. The setting of the mouse wheel of the Crop
Board is gone: the wheel zooms. The installer updates versions 0.6.0 and 0.6.1 and keeps their
photos and settings. The files are not signed yet, so Windows warns about them when they are
first started: in "Windows protected your PC", click "More info", and then "Run anyway".
Microsoft Edge may also hold the installer back after downloading it, as a file that "isn't
commonly downloaded": keep it in the list of downloads.

### Added

- On a touch screen, two fingers on a photo change it as they would a photo on a table: it gets
  larger or smaller as they spread or pinch, turns as they turn, and goes where they go, all at
  once. A locked photo stays as it is. Before, two fingers that spread turned the photo, in
  steps.

### Changed

- The mouse wheel of the Crop Board always zooms. The setting "Mouse wheel action", which could
  make the wheel scroll the picture up and down or left and right instead, is gone from the
  "Options" menu of the Crop Board and from the Settings window. The scroll bars move the picture.

### Fixed

- A right click on the toolbar or the status bar of the Crop Board no longer opens the "Edit"
  menu, which is that of the picture, and neither does a finger held there on a touch screen. A
  right click on the title bar of the Crop Board opens the menu of the window, as on any other
  window. It opened the "Edit" menu, too.
- On a touch screen, two fingers on the picture of the Crop Board zoom it when they spread or
  pinch, around the place between them, and move it when they move. One finger selects, as the
  mouse does. Before, two fingers zoomed only while the wheel was set to zoom, and one finger
  scrolled a picture that was larger than the window, so that nothing could be selected there.
- The page of the help stands still less often before a picture that it shows for the first
  time, which showed when the page was scrolled fast, as with a finger. While the page rests,
  the help now gets the pictures ready that are near what it shows, up to two heights of its
  window above and below. A page that is scrolled farther than that in one go still waits for
  the pictures beyond.
- On a touch screen, a finger takes a handle of the selection on the Crop Board also when it
  comes down beside it, and the edge then goes with the finger without jumping under it. Before,
  a finger had to hit a handle as exactly as the pointer of a mouse, and more often moved the
  whole selection, or began a new one.
- On a touch screen, a finger takes the grip of a photo also when it comes down beside it.
  Before, a finger that missed the small disc of the grip moved the photo.
- On a touch screen, what a finger has touched no longer stays marked as if the pointer of the
  mouse were over it: buttons and check boxes, the buttons of the toolbars, the tiles of the
  Photo Manager, sliders, the handles of the Crop Board, the grip of a photo and the links of the
  help. It stayed marked until a mouse was moved.

## [0.6.1] - 2026-12-24

Mostly fixes, and the texts of all fourteen languages read through again. The installer updates
version 0.6.0 and keeps its photos and settings. The files are not signed yet, so Windows warns
about them when they are first started: in "Windows protected your PC", click "More info", and then
"Run anyway". Microsoft Edge may also hold the installer back after downloading it, as a file that
"isn't commonly downloaded": keep it in the list of downloads.

### Added

- Polar Pins can run from a package of the Microsoft Store. That copy keeps its photos and settings
  in a folder of its own, which Windows deletes when it is uninstalled. The help says how to move
  photos there and back.

### Changed

- Starting Polar Pins while it is already running opens the Photo Manager. Before, nothing
  happened, and the icon in the notification area, which Windows may hide, was the only way to it.
- The log, `PolarPins.log`, is now in the folder of the profile, and no longer beside the program,
  which may lie where it cannot write.
- The help no longer begins by saying that Polar Pins need not be installed and is started as
  `PolarPins.exe`, which holds for the portable copy alone.
- The item that ends the program, the last one in the menu of the icon, is "Exit" and no longer
  "Close", in every language with the word that its programs have for it. "Close" is what closes
  a window.
- In the eleven languages that had their word for options there, the window of the settings and
  its item in the menu of the icon have the word that Windows has for its settings, such as
  "Einstellungen" or "Paramètres". English had "Settings" already. The "Options" menus of the
  Photo Manager and of the Crop Board keep their name.

### Fixed

- On Windows 10 the photos stay on the screen when Win+D shows the desktop, and when a window is
  opened after it. They all disappeared and were drawn again, which took several seconds with many
  photos.
- The screen reader NVDA, asked to read the help from the cursor to the end, reads it to the end,
  and goes on from where it was stopped. It fell silent after the first four or five lines.
- The other photos are dimmed also when a window that works on a photo, such as the Crop Board,
  opened behind the window that was in use and is brought forward later. They stayed bright then.
- Some English texts read as they should: the question before a photo is deleted, the status bar
  of the Photo Manager while nothing is selected, the messages about a picture that cannot be
  pasted, was not found or has a format that is not supported, the option "Allow dropping photos
  on the desktop", and "Close Crop Board" in the menu of the Crop Board.
- The texts of all fourteen languages have been read through again: in the program, in its help,
  in Setup and for the Microsoft Store. Two AI models did it, and no native speaker has read them
  yet. Among the changes:
  - English: the help window goes "Back", not "Backward", the mouse wheel of the Crop Board is
    set to "Scrolling up and down" or "Scrolling left and right", and the help no longer speaks
    of loading the processor.
  - Russian, Ukrainian: the alignment of a caption, its two buttons for the left and the right
    edge, and the two items of the Crop Board that flip a picture have the words that Windows and
    its programs have for them, and in Ukrainian so has the option for the accent color.
  - Czech: the option "Přizpůsobovat se rozlišení obrazovky" no longer reads as if the program
    changed the resolution of the screen.
  - French: no keyboard letter of a menu has an accent, and "Tout sélectionner" has the order of
    Windows.
  - German: "Foto-Editor" is written as "Foto-Manager" is, and no keyboard letter of a menu is an
    umlaut.
  - Japanese: Setup calls the program free software, in the word for freedom, and "Natural
    shuffling" speaks of the overlap order of photos.
  - Korean: the question before a profile is restored says that this cannot be undone, and
    "Natural shuffling" speaks of the overlap order rather than mixing photos.
  - Polish: "Zmień losowo" in the Photo Manager, a command as the items around it are, and
    "Używaj koloru wiodącego systemu Windows" for the accent color.
  - Portuguese (Portugal): "Acerca de..." in the "Ajuda" menus.
  - Spanish: "mouse", as Windows in Spanish has it, in place of "ratón".
  - French, Italian: the line "... and 1 more" under a list of files is right for one file, too.
- The Crop Board shows the zoom as the language of the program writes it, such as "42,7%" in Russian
  and "42,7 %" in German. It was "42.7%" in every language.
- The icon in the notification area now comes a little later if Windows was too busy to take it
  when Polar Pins started, as it can be right after you sign in. Before, it stayed away until
  Explorer was started again.

## [0.6.0] - 2026-12-22

The first version. It runs on 64-bit Windows 10, version 1703 or later, and on Windows 11. Its
files are not signed yet, so Windows warns about them when they are first started: in "Windows
protected your PC", click "More info", and then "Run anyway". Microsoft Edge may also hold the
installer back after downloading it, as a file that "isn't commonly downloaded": keep it in the
list of downloads.

### Added

- Photos on the desktop, over the wallpaper, with a frame, a shadow and a caption. Move them with
  the mouse, turn and resize them by a grip, and lock them. They stay in place when the desktop is
  shown with Win+D. The size of a photo is that of the photo itself, whatever its shadow, and a
  photo that is not turned lies on whole pixels of the screen, so the fine lines along the edge of
  its frame look the same on every side.
- Photos of JPG, PNG, BMP, GIF and TIFF pictures, and of WebP and HEIC ones if Windows has their
  codecs. Add them from files, from the clipboard, or by dropping files on a photo. A photo that is
  added on top of another one is turned a little from it, so that the edges of the photo below can
  still be seen. Several are fanned out, and many lie around it as a heap that stays on the screen.
  A picture with one side more than four times as long as the other is not added, and the list of
  errors says why.
- Captions in the fonts of Windows, with emoji in their own colors, also those joined into one,
  such as a family or a hand with a skin tone. Windows has no flags, so a flag shows as its two
  letters, and the field where you type a caption shows emoji in black and white. Letters that the
  font does not have, such as Japanese ones in Trebuchet MS, are taken from the fonts that Windows
  has for its language. The list of fonts shows each name in its own font.
- Five photos to start with, which the program draws itself. When Polar Pins starts with neither
  photos nor settings of its own, it puts them in the middle of the main monitor and opens the
  Photo Manager below them. They are photos like any other, and those that you delete do not come
  back. `--no-welcome` on the command line starts with an empty desktop instead.
- The properties of one photo or of several: the frame, the shadow and the look of the caption. A
  default style for new photos is set with "Default style..." in the menu of the icon in the
  notification area, or in the "Options" menu of the Photo Manager, in a window that shows a
  sample photo. The "Defaults" button in the properties gives a photo this style.
- The Photo Manager, for all the photos at once. Its thumbnails come as soon as their pictures have
  been read, those in view first. A photo dragged from it to the desktop hangs from the point where
  it is dropped, and stays on the screen. Its toolbar adds photos from files or from the clipboard,
  changes the picture of one and crops it, opens the properties of the selected photos and deletes
  them. It also brings back the photos that are off the screen.
  - "Make same" gives the selected photos the angle, the size or the style of one of them, which is
    marked more strongly. A right click on another selected thumbnail makes that one the model.
  - "Randomize" turns each selected photo by 2 to 6 degrees, makes it 4 to 10 percent larger or
    smaller, or moves it by 4 to 10 percent of its size, each by its own chance, for a little
    disorder after "Make same".
  - Both are gray until enough photos are selected: one for "Randomize", two for "Make same".
- The Crop Board crops, turns and flips the picture of a photo, with a grid by the rule of thirds
  or the golden ratio. It does not apply a selection with one side more than four times as long as
  the other, so that you can change it.
- Photos on several monitors, also at different display scales. A photo moved to another monitor
  takes the size for that monitor, also when it is dragged there from the Photo Manager. Photos
  stay on their monitors when another one becomes the primary, adapt to the screen resolution if
  you want, and stay as they are while nobody is connected to the session, as after a Remote
  Desktop connection was closed.
- Your photos are kept safe:
  - If they cannot be saved, for example because the disk is full, Polar Pins keeps trying and says
    why, and asks before changes are lost when you close it. No picture is deleted while the saved
    list still needs it.
  - If they cannot be read when the program starts, it waits and then asks what to do. It never
    replaces a list that it could not read or that is damaged, and does not open a profile that a
    newer version has saved.
  - A picture that is changed in the Crop Board, or pasted, is on the disk before it takes the
    place of the old one, so after a power failure the photo has the one or the other. A photo
    that is still being added when Polar Pins closes is there at the next start, once its picture
    is in the profile.
  - When Windows shuts down, Polar Pins saves once and then leaves the photos and the settings
    alone.
  - Backups of all the photos and settings in a Zip archive, and restoring them.
  - Polar Pins shows, changes and deletes only the pictures in its own profile folder. A list of
    photos, settings or a backup that someone else has made cannot make it open a file elsewhere,
    or a device such as `NUL`, and a restored picture keeps its extension only if it is one of a
    picture. Such a list with odd sizes or monitors, or with tens of thousands of lines, is read in
    a moment and still shows every photo.
  - A picture too large for the memory of the computer does not close the program: it says that
    there is not enough memory for a picture this large, and leaves everything as it was.
  - If Polar Pins meets a fault that it has no answer to, it closes at once and writes what it was
    to `PolarPins.log` beside the program. The photos and the settings are then as they were last
    saved, at most a moment before.
- Light on the computer. While 153 photos come onto the desktop, Polar Pins takes about 20 MB at
  most. The desktop keeps answering the mouse while many photos change at once, while the
  properties and the list of fonts open on a computer with thousands of fonts, and while the log
  is written to a network drive that has stopped answering.
- Menus, windows and the help in English, Chinese (Simplified), Czech, French, German, Italian,
  Japanese, Korean, Polish, Portuguese as in Brazil and as in Portugal, Russian, Spanish and
  Ukrainian. The help of each language shows the windows and menus in that language. The
  translations other than the Russian one have not been read by native speakers yet. At its first
  start Polar Pins takes the language that Windows shows its own texts in, if it has it, and the
  first photos have their captions in it. `--language=NAME` on the command line starts a new
  profile in another one. No two items of a menu have the same underlined letter, in any language.
- Room for other languages: a translation as a file in the folder `languages` of the profile,
  windows and buttons as wide as their texts need, and a font of its own for the windows, with
  `Font=` under `[Main]`, for a language that the font of Windows does not suit.
- The help, which the program draws itself, with nothing to install. In a wide window its text is a
  sheet in the middle, with the wallpaper at both sides. The wheel and the keys move the page, Tab
  goes through its links and Enter follows one, and the search finds words in capital and in small
  letters. When the language changes, the help stays at the same place of the page. A screen
  reader, such as Narrator, gets its headings, paragraphs, lists, pictures and links, and reads it
  as text: letter by letter, word by word, line by line or all of it.
- The icon in the notification area is drawn for the color of the taskbar, light or dark, and the
  icons stay sharp when the display scale changes. A drop-down list changes its choice with the
  mouse wheel only when it has the focus. `--no-sounds` on the command line keeps the messages of
  the program from making sounds.
- An installer in the languages of the program, which puts it into your own account without
  administrator rights, and is light or dark as Windows is. Uninstalling leaves the profile with
  your photos.
- A portable copy, which keeps its photos and settings in the folder `Data` beside the program. The
  Zip archive has this folder, and any copy becomes a portable one with an empty folder `Data`
  beside `PolarPins.exe`. It does not start with Windows.
- The source code is free software under the GNU General Public License, version 3 only, with the
  additional terms in `NOTICE.txt`.
