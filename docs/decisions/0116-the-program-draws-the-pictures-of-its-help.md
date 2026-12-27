# 0116. The program draws the pictures of its help, on windows that are never shown

Accepted, 2026-12. The owner asked on 2026-12-26 whether the help could make its pictures
itself, on one condition: from windows that are hidden, not on a hidden desktop. After the
measurements below he chose it as a whole, with the title bar and the menus drawn by the
program from a table of measurements. It replaces
[decision 0086](0086-the-pictures-of-the-help-are-png-and-jpeg-xr-files.md) but for the
wallpaper and the logo, what [decision 0020](0020-the-pictures-of-the-help-are-webp-files.md)
says of the pictures in the program, and what
[decision 0112](0112-a-dark-palette-in-the-tones-of-windows-11.md) says of light pictures on a
dark page. [Decision 0024](0024-the-pictures-of-the-help-are-made-in-windows-sandbox.md) holds
for the pictures of the site.

## Context

The help showed 130 pictures of the program: 13 scenes, most of them once for each of the 14
languages. A tool made them in Windows Sandbox at a scale of 200%, from real windows on a
hidden desktop, and they were built into the program as PNG and JPEG XR files of 6.96 MB, two
thirds of its 10.6 MB.

- A screen at another scale showed them reduced, with softer letters than its windows have
  ([the roadmap](../roadmap.md#known-limits) had it as a known limit).
- They showed light windows, also on the dark page of the dark look, and with a contrast theme.
- After every change of a window somebody had to make them again and look at 130 pictures.

The owner asked whether the program could draw them when the help shows them, which would make
its file smaller and show the pictures at the scale and in the look of the screen. His
condition: the pictures come from windows that are hidden, not from a hidden desktop, as the
tool had one, and the way holds no risk that an antivirus program takes Polar Pins for
something else. Otherwise the same pictures were to be packed smaller. So the question was what
a window that is never shown can give.

Tried on 2026-12-26, on Windows 11 build 26300 and in Windows Sandbox:

- **A window that is never shown draws itself.** Sent `WM_PRINT`, each of the nine windows in
  the pictures gave its client area, its controls and its menu bar pixel for pixel as the real
  window on a hidden desktop had them at 125%, but for two things that go with the keyboard:
  the tile that is selected in the Photo Manager, and the line under the field that is typed
  in.
- **It must not get the keyboard.** With the focus set in such windows, a window of another
  thread that the user would work in lost the foreground for 0.1 to 0.2 s, in each of three
  runs at 150%. Without any activation or focus, three runs at 200% took nothing from it in
  567 to 595 looks each.
- **Its title bar and its menus have to be drawn.** DWM draws the title bar of Windows 11 for
  windows on the screen, and UxTheme has only that of Windows 7. The window of a menu lives
  inside `TrackPopupMenu` and cannot be made apart from it.
- **They can be measured.** Real windows and menus were captured in sessions of Windows
  Sandbox that began at 100, 125, 150, 175, 200, 225, 250 and 300%, light, dark and with a
  contrast theme, and every distance in them was read from the pictures.

## Decision

- **The program draws a picture when a page of the help shows it** (`ui::DrawHelpScene`): in
  the language, the palette and the contrast colors that it has then, and at the scale of the
  monitor that the help is on. The palette or the language changes, and the pictures are drawn
  again.
- **The pictures that the page is near are drawn ahead, on a thread of their own**
  (`render::HelpPicturesAhead`), up to two heights of the pane away, also while the page
  scrolls. The thread of the help draws only the picture that it has to show at once and that
  nobody has begun. The owner had seen the page stand still before a picture when he scrolled
  it: drawn on the thread of the help while the page rested, as the files had been decoded, a
  picture was not there for a page that was scrolled on without a rest.
- **A window in a picture is a window of the program that is never shown.** It is told so
  before it opens (`TopLevelWindow::KeepHidden`), made and laid out as ever, and sent
  `WM_PRINT`. It is not activated and gets no focus: it notes the control that would have the
  keyboard, and the controls draw by that note (`ui::HasKeyboard`).
- **The title bar, the corners, the line around the window and its shadow are drawn by the
  program** as Windows 11 has them, from the table in `core/window_look.cpp`:
  where the icon, the title and the three symbols are at each of the eight scales, and the
  boxes of the buttons in a contrast theme. DirectWrite writes the title, and the symbols are
  drawn by their shapes. A scale between two of the table takes the nearer row, made larger or
  smaller.
- **A menu is drawn by the program** (`ui::DrawMenu`) with the rows and the colors of Windows
  11, light, dark and in the colors of a contrast theme, from the same file, in the font that
  Windows has for menus.
- **The photos in the pictures are built in:** eight JPEG files of 1.2 MB, smaller copies of
  those in `tools/help_shots/photos`, which `tools/make_help_photos.py` makes.
- **A page says how large its pictures are,** in logical pixels:
  `<img src="scene:photo_wnds" width="669" height="315">`. A picture has that room until it is
  drawn. One that comes out otherwise, as at another scale, with other fonts or in a Windows
  with other texts, gets its own size, and the pane lays the page out again before it paints,
  with the reader where they were.
- **A picture has a size in whole logical pixels,** so that the page under it lies on the
  pixels of the screen at every scale. What is added for that is above and to the left of the
  picture: it may end with a taskbar that the page goes on with at both sides.
- **`polarpins_help_shots` has the program draw the pictures into files,** for the site and
  for the sizes that the pages say (`tools/make_screenshots.ps1`). It is no longer a second
  way to make them: the tests and the tool call the code of the program.

## Why not the alternatives

- **A hidden desktop in the program,** as the tool had. The condition of the owner.
- **The frame from UxTheme.** Its class `Window` draws the caption and the buttons of
  Windows 7, and `DWMWindow` has almost nothing. No documented function draws the title bar of
  Windows 11.
- **The pictures without title bars.** Much less to draw, and no table. But a reader finds a
  window on the screen by its title, and the help would show windows as they never look.
- **Smaller files of the same pictures.** Most pixels of a picture are the same in every
  language. Stored as the English picture and what differs from it, the 130 took 8.2 MB,
  more than now. As one picture with the languages in rows, 9.1 MB. As tiles that are found
  again where a wider window has moved them, 5.0 MB of 6.96 MB. And the pictures would stay
  light and soft at other scales.
- **A second set of pictures for the dark look,** or for 100%. Each doubles the pictures.
- **Windows that are shown where nobody sees them,** beyond the edge of the screen or cloaked
  by DWM. Not tried: the owner asked for windows that are not shown, and a shown window is one
  that DWM draws and that other programs find.

## Consequences

- The file of the program has 4.6 MB, where it had 10.6 MB.
- Nothing in this way is unusual for a program: it makes windows of its own, sends them
  `WM_PRINT` and draws. It makes no desktop, captures no screen, sets no hook and sends no
  input.
- The help shows the program as the reader has it: dark in the dark look, in the colors of a
  contrast theme, sharp at every scale, with the fonts and the accent color of their Windows.
- **The title bar and the menus in the pictures are those of Windows 11,** also on Windows 10,
  where the pictures of before showed Windows 11 as well. If Windows changes its title bar or
  its menus, the table has to be measured again. Against the real windows, the drawn title
  bars differed in at most 104 pixels by more than 16 of 255 levels and in none by more than
  64, and the drawn menus in none by more than 16, at the eight scales in the light and the
  dark palette.
- **A picture takes longer to make** than reading its file did: 3 ms for a menu, and 40 to
  60 ms for a window or the photos on the desktop, at 100% on the computer of the owner. Most
  of that is making the window. A page that scrolls does not wait for it, since the picture is
  made on another thread before the page is there. The page waits that long when a topic is
  opened whose picture was not near the last one, once for each look of the program.
  In Windows Sandbox all 35 topics, opened one after another for the first time, took 1.0 to
  1.4 s where they took 0.4 to 0.6 s, and a topic with a window in it 0.2 to 0.3 s where it
  took 0.1 to 0.2 s. The help opens as fast as before, and so does a topic that was shown
  before. [What has been tried](../tried.md#the-pictures-of-the-help-that-the-program-draws)
  has the numbers.
- About 2 MB more of memory stay with the program after the help has closed: 12 to 14 MB
  where it kept 10 to 12 MB, the same after one opening and after three. What they are was
  not looked for: the windows of the pictures use what the help did not, such as GDI+ and the
  list of fonts.
- The windows in the pictures are the real ones. A change of a window shows in the help
  without anybody making a picture, and a window that cannot be made hidden any more fails
  the tests (`test_help_scenes.cpp`).
- **Code of the program now serves the pictures:** `KeepHidden` in the toolkit, `HasKeyboard`
  in the controls, and three places where a printed window differs from a painted one
  ([lessons](../lessons.md#dwm-themes-and-contrast)). A new window that the help shows has
  to be tried hidden.
- **Windows of the program are made on three threads now,** two of them for the help. What a
  window reads that another thread changes is still only the texts and the palette, and the
  thread of the pictures gets everything else as copies. A window that begins to share
  anything else, or to send a message to a window of another thread, can no longer be in a
  picture: the thread of the help waits for a picture that is being made, and takes no
  message meanwhile.
- The picture of the Crop Board has its button Paste as the clipboard of the reader has it,
  and the pictures have the accent color of the reader. They are no longer the same for
  everybody.
- The sizes on the pages are those at 200%, and need not be exact. After a change of the size
  of a window or a menu, `tools/make_screenshots.ps1` writes them again, and a test says when
  a picture is more than a tenth off its size on a page.
- What Windows 11 has and Windows 10 lacks has to be asked for, such as its font of symbols. On
  2026-12-26 a trial on Windows 10 found
  [three faults](../tried.md#the-pictures-of-the-help-that-the-program-draws), which are fixed.
- Not tried: a touch screen, and a person's look at the help in each language.
