# What has been tried

What has been tried, on what and how, and what was seen: by the tests, by a model that looked at
pictures or drove a desktop, and by the owner at a real desktop. It says nothing about any other
Windows, screen or language. What nobody has tried is in the
[roadmap](roadmap.md#not-tried-yet), under the same titles.

Each part begins with a line in italics that says when its trials were, on which Windows, on
which screens and at which display scales, and by whom, so that nobody has to read the whole
part to learn that. For a part about the site it names the browsers and the devices in place of
the Windows. The line has only what the part below it says, and "not written down" in it means
that the part does not say it. It names all the trials of the part together: the text says which
of them was on which Windows and screen, and what was seen.

A sentence in brackets that begins with "Since then" was added later, where a later trial, in the
same part or in another one, settles or undoes what stands before it. The older words are left as
they were written.

The groups are in the order of the roadmap. The last one,
[What the program no longer has](#what-the-program-no-longer-has), is not in the roadmap: its
parts are about something that has been taken out of the program since they were written.

Write a new trial down in its part, with its date, the Windows and the display scale, or give it
a part of its own. Then bring the first line of that part up to date: a new part gets one, with
the same four fields in the same order. If it settles something that the roadmap has as not
tried, take that out there.

## Windows

### Windows 10 before version 22H2

*When: 2026-12-08 · Windows: 10 Pro 22H2, build 19045.3803, in English, without its updates
· Screen: 100%, then 125% and 200% and back while the program ran · By: the owner.*

No version before 22H2 has been tried. The nearest to one is a 22H2 as it is installed, without
its updates.

The installer and the README promise version 1703 and later, which is what the program asks of
Windows ([decision 0038](decisions/0038-windows-10-from-version-1703.md)). On 2026-12-08 the owner
tried the program on a Windows 10 Pro 22H2, build 19045.3803, in English, that had just been
installed and had none of its updates. He built `main` at `ff45969` and started `PolarPins.exe`
without Setup, at 100%. The first start showed its five photos with the Photo Manager below them.
The Photo Manager, the Crop Board, the properties of a photo, the default style and the options
worked in English and in Chinese (Simplified), and so did the help window in both. Emoji in captions
came out in their colors, as Segoe UI Emoji of Windows 10 draws them. He found two faults: after the
scale was changed to 125% and 200% while the program ran, and back to 100%, its icons in the
notification area and on the taskbar were blurred; and in the field of the font list in the
properties, the names of some fonts were cut at the bottom at every scale. The icons have been fixed
since, see [the icons after a change of the display scale on Windows
10](#the-icons-after-a-change-of-the-display-scale-on-windows-10). (Since then the names of the
fonts are no longer cut either: see [the names of fonts in the field of the font
list](#the-names-of-fonts-in-the-field-of-the-font-list).)

### Windows 10 22H2 with two monitors

*When: 2026-12-24 · Windows: 10 Pro 22H2, build 19045.6466, in English, in VMware · Screen: two
monitors, 2560 x 1440 and 1920 x 1080, at 100%, the second also at 150% and 175%; the tests at 100%
to 225% · By: the tests and a model that drove the desktop.*

On 2026-12-24 a model drove the desktop of a Windows 10 Pro 22H2, build 19045.6466 in English, in
VMware on the owner's computer, as the owner had asked: four processors of an Intel Core i9-9900K,
a monitor of 2560 x 1440 and one of 1920 x 1080 on its left, both at 100% unless something else is
said. The clicks and the keys were real ones. Programs that sent nothing to the desktop noted the
order of the windows some thousand times a second, and compared a part of the screen with what it
had shown at first, 9 to 18 times a second. They were not kept in the repository. The
program was that of `main` at `601e917`, with a profile of seven photos, and with 170 more, 22 of
all on the second monitor. Two faults were found:

- **Every Win+D drew all the photos again.** It has been fixed since, see
  [Win+D on Windows 10](#wind-on-windows-10). This Windows moves the icons of the desktop from
  `Progman` into a `WorkerW` when Win+D shows the desktop, and back when a window is opened again.
  Each time `PhotoDesk::EnsureAttached` found another owner within two seconds and gave every photo
  a new window, as when Explorer has started again: the log had `Attached 177 photo(s) to desktop`
  for each. With 177 photos the heap began to go 1.7 seconds after Win+D, was gone from the screen
  after 4 seconds and all there again after 8.4, and another time after 9.8. With seven photos they
  were gone or incomplete for 0.2 to 0.4 seconds. On Windows 11 the icons stay in `Progman`.
- **NVDA stopped reading the help after its first lines.** It has been fixed since. The cause was in
  the page, and not in this Windows: see
  [the help for screen readers](#the-help-for-screen-readers).

What worked:

- **Setup**, at 100% in the light theme. A silent update of 0.6.0-rc1 to the installer of `main`
  closed the program that ran and started the new one, and no line of the profile changed. In each
  of the fourteen languages a script went through an update while the program ran, a removal while
  it ran, and a new installation. Each removal left no folder, no shortcut and no entry among the
  installed apps, and the profile as it was. The model looked at the license, the folder, Ready to
  Install and the last page in every language, and at the question of the uninstaller: no text was
  cut, and Japanese and Chinese were in smooth fonts.
- **A second start**, by a double click on a shortcut on the desktop: the Photo Manager came to the
  front when none was open, when it lay behind another window and when it was minimized, 0.3 to 0.5
  seconds after the desktop had taken the foreground. There was one copy of the program throughout.
- **The start with 177 photos**, three times, from a program that starts it as Explorer does: the
  pointer changed twice and had the ring for 31 to 37 ms, as with an empty profile. All the photos
  were there after 5.2 to 6.0 seconds. The most private working set was 234 MB and 5 MB at the end.
  The pictures were the reason, of which 47 have more than 10 megapixels and the largest 40: with
  the same pictures reduced to 1000 pixels it was 11 MB.
- **Photos added on top of another one**, with the message that Explorer sends for dropped files,
  and not by a drag from Explorer. One lay turned by 3 degrees. Of 148 on a photo of the first
  monitor and 21 on one of the second, none was further from upright than 11.9 degrees or beyond
  the work area of its monitor.
- **The buttons of the Photo Manager** "Properties" and "Change picture and crop", for one photo and
  for three. The disabled label "Text" was in smooth gray letters.
- **The shade.** With the properties of a photo from the bottom of the 177, five clicks on the
  desktop and three on another program took the shade away each time, and the photo went back to its
  place: the notes had two orders of the photos and no third. It covered the photos of both
  monitors, also with the second one at 150%, and a click on the desktop of either took it away.
- **An editor that opens in the background.** The Crop Board, the properties and the question before
  a deletion had the others dimmed 72 to 90 ms after a click on their title, and the Crop Board also
  after one on its button on the taskbar. After a click on the desktop instead, the Crop Board had
  the foreground for 21 ms, and the layer was never visible.
- **A large heap.** The question before a deletion opened and was answered with No three times over
  the 177 photos. No picture of the screen lacked one, and the notes had two orders.
- **The second monitor at 150% and 175%**, which is the most that Windows offers there: a photo kept
  its place and the size of its picture, and had both again at 100%.
- **The second monitor above the first one**, at 150%: the photos kept their monitors, places and
  sizes after a new start, with the upper monitor as the primary one, and after the lower one had
  become it again while the program was closed. Without the upper monitor its photo came to the
  other one and stayed there. With the first monitor at 1920 x 1080 the photos had smaller places
  and sizes, and the old ones, to the pixel, at 2560 x 1440. A photo dragged with the mouse from the
  lower to the upper monitor and back was seen on both on its way, changed its size once each time,
  when its center crossed the edge, and came back with the size that it had had.
- **The help moved between monitors** at 100% and 150% with Win+Shift+Left and back: its page was
  laid out for each scale, and its window and the indent of its contents were as before in the end.
- **The icon on the taskbar of the monitor at 150%**, with the windows of the program on the one at
  100%: a little softer than on the other taskbar, and not blurred.
- **The frame of a window**: nothing showed in the corner of the screen in 150 openings of the Crop
  Board and the properties. With nine pictures a second a flash of one picture can be missed.
- **Names of devices.** `COM1.jpg`, `con.ini`, `nul .txt` and `LPT1.ini` in a folder were the
  devices to this Windows. Of a list with `Picture=COM1.jpg` and `Picture=NUL.png` the program
  showed the other five photos, wrote that the two could not be loaded, and kept all seven in the
  list.
- **The protections of the program file**: Control Flow Guard was on. The processor has no shadow
  stacks, and the program ran without them.
- **The properties of a photo, Win+D, and the properties chosen again on the taskbar**: once the
  photos were back, the photo lay over the others, and they were dimmed.

**The tests** ran there on hidden desktops, in a session at the computer itself. The 516 unit tests
passed, and at 100% the 79 smoke tests, none of them skipped. Of the 687 integration tests, one
failed on this Windows at every scale, and six more at 225%. All the others passed at 100%, 150%
and 175%, once `ErrorsShareOneWindowUntilItIsClosed` was not started hidden
([lessons](lessons.md#testing)). On the same day a model looked into the seven. The program was
right in all of them, and the tests were changed:

- `EmojiInACaptionHasItsOwnColorsAndNoBox` wanted no dark pixel in the caption, and the emoji of
  Windows 10 have black outlines. The heart itself is red, as on the desktop. The text of the test
  is green now, and nothing green may be seen.
- `CropBoardHandleShowsThatItIsHeld` and `CropBoardWheelZoomsOrScrollsAsTheMenuSays` had a window of
  900 pixels at most, whose canvas was 343 pixels high at 225%. The handles covered the edges of the
  small selection, and the selection was not in view after the picture had been scrolled.
- `HelpPaneTellsScreenReadersWhereItsPartsAre` and `HelpPaneFindsThePartUnderAPointOfTheScreen` had
  a pane 700 pixels high, which is 311 logical ones at 225%. The first paragraph with a link begins
  328 logical pixels down the page, and the first picture did not fit with the room around it.
- `SegmentsShareOneOutlineRoundedAtItsEnds` took the color of the face from a pixel that the rounded
  corner reaches at 225%.
- `MessageWindowLaysTheTextBesideTheIcon` wanted the buttons at the same pixel of their strip in a
  window of any height. Each edge is rounded for the scale by itself, so at 225% they were 26 or 27
  pixels below its top.

With that all the 695 integration tests that there were by then passed at 100%, 125%, 150%, 175%,
200% and 225% on the monitor of 2560 x 1440, and each of the seven failed when the code that it is
about was broken on purpose.

Not tried there: the Start menu and a button pinned to the taskbar, a drag from Explorer, Remote
Desktop, a package for the Microsoft Store, which needs an administrator to
trust its certificate, and a Windows in another language.

### Win+D on Windows 10

*When: 2026-12-24 · Windows: 10, on "the computer of the part before this one"; 11, whose build is
not written down · Screen: two monitors at 100% on Windows 10; not written down for Windows 11 · By:
a model and the owner.*

[Decision 0108](decisions/0108-the-photos-follow-the-icons-into-another-window-of-the-desktop.md).
On 2026-12-24 a model tried the change on the computer of the part before this one, at 100% on both
monitors, with the same seven photos and with the 170 photos of a folder besides, 22 of all on the
second monitor. Win+D and the clicks on the taskbar were real input. A program noted the order of
the windows some 60 times a second, kept the pictures that Windows gives the screen (Desktop
Duplication), and counted in them the pixels of the photos that showed the bare wallpaper. It was
not kept in the repository.

| | Before (`601e917`) | Now |
| --- | --- | --- |
| 7 photos, Win+D pressed six times: photos gone for | 1.8 s together | 0 |
| 177 photos, Win+D pressed once: photos gone for | 6.6 s | 0 |
| Windows made anew for each Win+D and each return | one for every photo, unless it was over before the timer came | none |
| The photos were over the raised desktop after the key | when the timer had come, up to 2 s | after 0.02 to 0.28 s |

- **No picture lacked a photo** with the change as it is now, in 7 trials with Win+D pressed 48
  times: with the window of another program open, with no window at all, with the animation of
  minimized windows turned off, and with 0.4 seconds between two of them. Windows put up to 62
  pictures of a trial together with the next one, and those were not seen.
- **The properties of a photo from the bottom of the heap**, opened, then Win+D and a click on their
  button on the taskbar, with 7 and with 177 photos: during Win+D no photo was dimmed, and after the
  click the photo lay over the others, and those of both monitors were dimmed. After a click on the
  button of another program the photo was back at the bottom. When the shade went, one picture had
  the photo still over the others.
- **The order of the photos** was the same after every Win+D and every return, and they lay under the
  windows of all programs after each return. None became a topmost window.
- **Photos in a wrong order for one picture** were seen three times with builds on the way to this
  one: once when they came up from the lowest one, once when Windows seems to have brought them up
  itself, and once for a reason that was not settled, with a third of the area of the 177 photos. The
  48 times with the last build did not show it.
- **The desktop lay over the photos** for 12 to 114 ms after 18 of 26 times that it was raised, and
  once for 258 ms, before they were up. The programs that measured made Windows slower. No picture of
  the screen showed it.

Explorer was not ended there: that the photos get new windows for a new one is what the tests say
(`DeskMakesItsWindowsAgainWhenExplorerHasStartedAgain`).

**On Windows 11**, where the icons stay in `Progman`, the code that puts the photos in order and over
the desktop has changed with it. On 2026-12-24 the owner was asked to press Win+D there and to open a
window from the taskbar after it. He tried the change and said that it worked well. He also pressed
Win+D twice in a row, and everything was good. Not noted: the build of Windows, the monitors and
their scale, and how many photos there were.

### The protections of the program file

*When: 2026-12-08 · Windows: 11 build 26300; the owner also on a Windows 10, whose version is not
written down · Screen: 125% · By: the tests and the owner.*

[Decision 0040](decisions/0040-the-program-file-asks-windows-for-its-protections.md). On 2026-12-08
the tests passed with them on Windows 11 build 26300 with an Intel Core i7-1360P at 125%, where
Windows turned on both Control Flow Guard and shadow stacks, and the real help window showed its
page on a hidden desktop. The same day the owner tried the build of the branch and its Setup, as he
had been asked to (photos on the real desktop, adding photos from files, the help, the Crop Board),
and said that everything worked, on Windows 10 too.

### The frame of a window in the corner of the screen

*When: 2026-12-17 · Windows: 11 build 26300; Windows Sandbox, build 26100 · Screen: 1920 x 1080 at
125% in the sandbox, through Remote Desktop; not written down for the owner · By: a model and the
owner.*

[Decision 0077](decisions/0077-a-window-has-no-frame-while-it-is-shown.md). On 2026-12-17 the owner,
on Windows 11 build 26300, saw the frame of a window flash in another place now and then before the
window showed, most of all with the Crop Board opened from the Photo Manager.

**Recorded** on the same day in Windows Sandbox, build 26100, 1920 x 1080 at 125%, through Remote
Desktop: the pictures of the screen while windows opened, as Desktop Duplication hands them over.
A flash is a picture with the bare border and the shadow of the window at the top left corner of
the screen. The program that recorded was outside the repository then, and is
`tools/probe_in_sandbox.ps1 -Probe opening-frame` since 2027-01,
[tried again](#the-probes-of-a-window-that-opens-kept-as-tools). Found in 2027-01, in the logs
of these recordings: at 60 pictures a second, about one picture in four came together with the
one before it and was not seen alone with the animations, and one in eight without them.

In the first recordings the windows had no shadows, because the session had them turned off, and only
the border was seen. A window that was placed and shown by one call flashed in 6 of 160 openings
there, and one that was made at its place in 4 of 160. Without its border for 70 ms
(`DWMWA_BORDER_COLOR`) none of 160 did, nor did the Crop Board and the properties of a photo, in 160
openings. **The owner** tried that on his desktop: it flashed much less often, and what flashed was
the shadow.

With shadows, a test program showed windows of its own, with the animations of Windows on and off, in
part at 60 pictures a second:

| How the window was shown | Flashes | The blue frame, or the movement |
| --- | --- | --- |
| Placed while it was hidden, then shown, as the program did it | 28 of 1061 | |
| Without its border for 70 ms | 12 of 339 | |
| Transparent for 40 ms | 19 of 339 | |
| Shown without becoming the active window | 20 of 297 | |
| Hidden from the desktop (`DWMWA_CLOAK`) for 40 ms | 0 of 339 | It does not move as it opens |
| Shown hidden in that way, taken away, then shown | 0 of 764 | It does not move as it opens |
| No frame for 40 ms | 0 of 871 | The blue frame is seen if the animations are off |
| No frame until it is shown | 0 of 297 | |

Found in 2027-01, in the logs of these runs: of some openings no picture came but the one from
before the window, and those say nothing. In the order of the lines, they are 13 of the 1061, 5
and none of the two 339, 12 of the 297, 1 of the 339, none of the 764, 27 of the 871 and 11 of the
297. With the animations, some more have fewer than ten pictures where most have a dozen.

Then Polar Pins itself, with the commands of the Photo Manager, with and without animations:

| | Before | Since |
| --- | --- | --- |
| Crop Board | 10 of 120 | 0 of 130 |
| Properties of a photo | 5 of 120 | 0 of 130 |

None of the pictures since has the blue frame. Twelve windows that had opened were compared pixel by
pixel, before and since, and eight more with a contrast theme: they are the same, but for the
blinking cursor in the caption of the properties. In one opening of 180 without animations, the
title bar was white for one picture before it had its text.

**The owner** tried the program with the last change on his desktop on the same day, on build 26300.
He was asked to open and close the Crop Board and the properties of a photo some thirty times from
the Photo Manager, and to watch the top left corner of the screen. He found that all is well now.

### The white boxes of a window that opens

*When: 2026-12-28 · Windows: Windows Sandbox, build 26100; not written down for the computers of the
owner · Screen: 1920 x 1080 at 125% in the sandbox, through Remote Desktop; not written down for the
owner · By: a model and the owner.*

[Decision 0122](decisions/0122-a-window-opens-with-a-picture-of-itself.md). On 2026-12-28 the owner
reported that on some of his computers the controls of the photo properties, the Crop Board and the
options were not there yet while the window opened, and sent a picture of the properties with white
boxes in the places of the controls, in the dark palette. Not noted: which computers, their Windows
and their display scales.

**Recorded** on the same day in Windows Sandbox, build 26100, 1920 x 1080 at 125%, through Remote
Desktop with 60 pictures a second, in the dark palette with the animations of Windows on: the
pictures of the screen while the windows opened, as Desktop Duplication hands them over. The
program ran at its own speed, and slowed down: its thread of the windows was to stand still for
6 ms after every millisecond that it ran. What it got was not measured then. The first picture of
a window came some 55 ms after it had been shown. The program that recorded was outside the
repository then, and is `tools/probe_in_sandbox.ps1 -Probe opening-paint` since 2027-01,
[tried again](#the-probes-of-a-window-that-opens-kept-as-tools).

A window of a test program, whose five controls took 30 ms each to paint, had them pure white,
picture after picture, until each had painted itself. With everything drawn over the controls when
Windows asked for the background, or right after `ShowWindow`, none of its pictures had white.

Then Polar Pins itself. A light box is a place of 16 by 8 pixels that is brighter all over than it
was before the window opened and than it is afterwards:

| Slowed down, 6 openings each | Openings with white, before | Most light boxes, before | Since |
| --- | --- | --- | --- |
| Options | 6 | 1661 | 9 |
| Default style | 6 | 2094 | 18 |
| Properties of a photo | 6 | 1224 | 11 |
| Crop Board | 6 | 3192 | 21 |
| Question before a deletion | 6 | 270 | 1 |
| Photo Manager | 3 | 1309 | 1 |

What is left since is no white of the window: the button OK and the photo of the sample, which move
with the window, and the photos on the desktop, which get lighter when another window has closed.

- **The help** has a thread of its own, which was not stopped. It was tried with the whole program on
  one processor, which three busy threads had as well: 2 of 8 openings had white before, with up to
  842 light boxes, and none of 4 since. Four more openings since were not recorded, which was
  [found in 2027-01](#the-probes-of-a-window-that-opens-kept-as-tools): they have two or three
  pictures each, and those are not of the screen. It opened as fast as before.
- **At its own speed,** with 4 openings each, the old program had white in 2 of the options, in 1 of
  the default style, in 1 of the properties and in all 4 of the Crop Board, and the new one in none.
  That was a build on the way to this one, which did not fill the borders of the window yet.
- **What it costs,** at its own speed: from the command until the window was shown, the Crop Board
  took 30 ms in place of 15, the Photo Manager 16 in place of 12, and the others no longer than
  before.
- **An earlier build** put its picture in only when Windows asked for the background.
  In one of 4 openings of the Crop Board the first picture still had the white of the window, with
  its menu bar painted already. The next build left the borders of the window white, which nobody
  sees otherwise: in the first picture of the Crop Board they were a light frame.
- **The windows that had opened** were compared pixel by pixel, before and since, all seven of them:
  they are the same, but for what lay under the pointer.

**The owner** tried the program with the change on the same day. He was asked to open the properties
of a photo, the Crop Board and the options several times, in the dark palette, on the computers
where he had seen the white boxes. He found that all is well now. Not noted: which computers, their
Windows and their display scales.

### The icon on the button of the taskbar

*When: 2026-12-29 · Windows: Windows Sandbox, build 26100; not written down for the owner · Screen:
2560 x 1440 at 200% in the sandbox, through Remote Desktop; 100%, 125%, 150% and 200% for the owner ·
By: a model and the owner.*

One of the 15 [pictures for the Store](#the-pictures-for-the-page-in-the-microsoft-store) that were
made of the Photo Manager of 1.0.0 had the icon that Windows gives a program without one on the
button of the taskbar. A probe opened windows, copied the button from the screen again and again,
and asked the thread of the program for an answer again and again. It was not kept in the
repository then, and is `tools/probe_in_sandbox.ps1 -Probe taskbar-icon` since 2027-01, when it was
[tried again](#the-probe-of-the-button-on-the-taskbar-kept-as-a-tool). It was to ask every
millisecond. Its logs show that it asked every 16 ms, as was found in 2027-01: a pause of the
thread that was shorter could pass between two questions.

**What the taskbar does** was seen with a window of a test program that has an icon of its own,
another one in its file, and on request a third one for its class:

- The taskbar asks for the icon (`WM_GETICON` with `ICON_BIG`) 10 to 21 ms after the window is shown,
  and waits half a second. A window that was busy for up to 400 ms got its own icon in 21 of 21
  openings, and one that was busy for 500 to 800 ms got the icon of Windows in 12 of 12.
- The taskbar does not take the icon of the file then, only that of the class, if there is one: it
  did in 6 of 6. A window that did answer, but that it has no icon, got the one of the file.
- The wrong icon stays. It was still there after 30 seconds, when the window had long been idle.
- If the taskbar has the icon already and a later question is not answered, the icon stays, too.

**Polar Pins, held up on purpose** for 600 ms, by a hook from outside, so that the released program
could be tried. The program with the change gives the classes of its windows an icon:

| Held up | Program | Openings | Wrong icon | Wrong until the window closed |
| --- | --- | --- | --- | --- |
| at the question of the taskbar | 1.0.0, Photo Manager | 10 | 10 | 6 |
| | 1.0.0, Crop Board | 6 | 6 | 4 |
| | 1.0.0, properties | 6 | 6 | 6 |
| | with the change, the same three | 32 | 0 | 0 |
| as soon as the window can be seen | 1.0.0, Photo Manager and Crop Board | 16 | 16 | 0 |
| | 0.8.1, Photo Manager | 6 | 6 | 0 |
| | with the change, Photo Manager | 10 | 0 | 0 |

So it has nothing to do with the picture that a window opens with since
[decision 0122](decisions/0122-a-window-opens-with-a-picture-of-itself.md), which 0.8.1 does not have.
How often the wrong icon stays until the window closes is not the same from day to day: in
2027-01 it stayed only in the first opening of each run of the probe, which was also the first
after the start of the program, since the taskbar asked a second time in the others.

**What holds the program up by itself.** The Photo Manager was opened 746 times without a hook that
holds it up, with 1.0.0, 0.8.1, a build of `main` and one that had only the icons of the classes. It
was opened as the script for the pictures does and without its clicks, after a start and again and
again, with 8 photos and with 160, while these still came, on a first start, and beside threads that
kept the processors busy. The wrong icon was not seen in any of them. But twice the program answered
nothing for half a second, from the moment on when the taskbar asks: 507 and 511 ms. The first time
the class had its icon, and the button was right. The second time the stack of the thread was saved,
and the button was not looked at for long enough. The thread stood in `GetPixel`, with which the
window looked for the line that Windows draws under its menu bar. It has done so since 0.8.0.

- **What reading a pixel costs** was measured with a window that does only that. In 597 of 600
  openings the longest of its reads took 10 to 50 ms, and never half a second. Without reading, 411 of
  450 windows were shown in less than 10 ms, and all of them in less than 50. In the sessions of
  2027-01, 18 to 33 of 300 such windows took 0.43 to 0.53 s to be shown, with and without reading.
- **The program with both changes** reads no pixel of a window that has the display scale at which the
  program was started. In 126 openings of the Photo Manager and 25 of the Crop Board, the thread never
  stood still for half a second. That says little, for it was rare before. The windows do not open
  faster: the Photo Manager answered again 63 ms after the command in place of 65, the median of 120
  openings each.
- **What held up the program in the picture for the Store was not seen.** Known is only that such a
  pause gives that picture, and that one can come by itself.

**The owner** tried the program with both changes on the same day, at 100%, 125%, 150% and 200%, in
the light and in the dark theme. He had been asked to open the Photo Manager, the Crop Board and the
properties several times, and the Photo Manager on a monitor with another scale. The icon was right,
and there was no light line under the menu bar. Not noted: his Windows, which of the windows he
opened, and whether he changed the scale while the program ran or had a second monitor.

### A second start of the program

*When: 2026-12-22 · Windows: Windows Sandbox, Windows 11 build 26100.10251; the owner's Windows 11
· Screen: 125% in the sandbox; not written down for the owner · By: the tests, a model and the
owner.*

[Decision 0101](decisions/0101-a-second-start-shows-the-photo-manager-of-the-copy-that-runs.md).
On 2026-12-22, in Windows Sandbox, whose Windows 11 said that it is build 26100.10251, at 125%:

- **The tests** started the program twice on a hidden desktop. The second copy ended, and the first
  one opened its Photo Manager. Started a third time, it kept that one window. A second copy on
  another hidden desktop left the first alone. With the program of `main` the first of these tests
  failed, and with the second copy put on the desktop of the first, the other one did.
- **On the desktop of Explorer there,** a script did what a person does. With the program running
  and a window of Explorer in the foreground after a real click, it pressed Win+R, typed the path
  of the program with the keys, and pressed Enter. Each time the Photo Manager was the window in
  the foreground afterwards: when none was open, when it lay behind the window of Explorer, when it
  was minimized, and after it had been closed. There was one copy of the program throughout.
- **A copy built without the call that passes the foreground on** (`AllowSetForegroundWindow`)
  went through the same steps. Its Photo Manager opened, and the desktop had the foreground. Behind
  the window of Explorer it stayed there. Only the minimized one came to the foreground. So the
  call is what brings the window forward: Windows there kept the foreground locked
  (`SPI_GETFOREGROUNDLOCKTIMEOUT` gave 2147483647 ms).

That copy was not kept. The script is the step `start` of `tools/desk_in_sandbox.ps1` since
2027-01: see
[the trials on a real desktop, kept as tools](#the-trials-on-a-real-desktop-kept-as-tools).

**The owner** started the program again on his desktop on the same day, on Windows 11, and the
Photo Manager opened. Not noted: from where he started it, and whether the window had been open
before.

### The dark palette

*When: 2026-12-25 to 2026-12-26 · Windows: 11 build 26300; Windows Sandbox, build 26100; 10 Pro
22H2, build 19045.6466, in VMware; a Windows 10 of the owner, whose version is not written down
· Screen: 125%; the owner also at 100%, 150%, 175% and 200% · By: the tests, a model and the owner.*

[Decision 0112](decisions/0112-a-dark-palette-in-the-tones-of-windows-11.md). On 2026-12-25, on
Windows 11 build 26300 at 125%, where Windows had its applications light and its taskbar dark,
and in Windows Sandbox, build 26100, with its applications light and then dark.

**What Windows darkens, and with which calls.** A program made for it showed a window with a
list, a tree, fields, lists that open, a progress bar and scroll bars on a hidden desktop, and
opened a menu, a hint, a message box of Windows and the dialog for files. It captured them, and
measured their colors, once for every set of calls:

- The title bar is dark with `DWMWA_USE_IMMERSIVE_DARK_MODE`: 32, 32, 32 on both builds.
- Scroll bars, a hint, a tree, a list and a field are dark with `SetWindowTheme` and the class
  names `DarkMode_Explorer` and `DarkMode_CFD` alone. The function is documented, the names are
  not. The dark scroll bars of a plain window have a lighter square where they meet.
- A menu is dark only with `SetPreferredAppMode`, number 135 of `uxtheme.dll`, which is not
  documented: with 2 always, with 1 when the applications of Windows are dark, and light when
  they are light. Before the first window, 135 alone is enough. After it, the menus stay light
  until number 136 (`FlushMenuThemes`) or 104 is called as well. The ground of a dark menu is
  43, 43, 43. Number 133, for single windows, was not needed for anything.
- The dialog for files follows Windows, not the program: dark while the applications of Windows
  are dark, also for a program that has asked for nothing, and light while they are light, also
  with 135 at 2.
- A message box of Windows was light in every run.
- A progress bar with `DarkMode_Explorer` has a white bar on a dark ground. With
  `DarkMode_DarkTheme`, which build 26300 has, it is green on dark. Which builds have that class
  was not looked up.
- The menu bar that Windows draws stays light. Under a menu bar, in the row above the client
  area, Windows draws a line of 240, 240, 240, which is a bright stripe on dark bars.
- A checked box of Windows in the dark is 96, 205, 255.

**Pictures of the windows** in the dark palette were made from a copy of the sources by
`polarpins_help_shots`, in English: the Photo Manager, the Crop Board, the properties of a
photo, the default style, the Settings and the menus, and the help window. The owner saw them
beside the light ones, and beside a bluish palette, and chose the neutral one.

**Of the branch that added the palette:** the same pictures made with the palette turned off are
the same, byte for byte, as those of the code before it, 17 of them. Tests look at the numbers
of the palette, at the contrast of its texts, at a plain button, the main button, a check box,
the thumb of a slider and the focus ring in it, at the list of the Photo Manager and at a field
of the properties window while the palette changes. Eleven colors and rules broken on purpose
made twelve of them fail.

**The owner** started the build of that branch with `--theme=dark` on the same day, on Windows
11 with its applications light, and then dark. The Photo Manager, the help, the Crop Board, the
properties of a photo with the color chooser, and the default style were dark where the program
draws. The title bars and the menus were light in both modes of Windows, and so were the
scroll bars. He found the menu too harsh, beside Total Commander in its dark mode. Measured on
his pictures: white text on 32 in the menu bar, below a title bar of 243 and above the line of
Windows, with a menu of 249 opening from it. Total Commander has text of 220 on 32, a dark
title bar and a line of 126.

**After that** the title bars, the menus, the scroll bars and the hints were made dark, and the
line covered. Pictures by `polarpins_help_shots` show a dark title bar, a dark menu of a photo
and of the icon in the notification area, and no line. Tests open a real menu of the Photo
Manager and look at its ground, at what DWM shows of the window for the line, at the title bar
as DWM reports it, and at the scroll bar of the list as it prints itself, with the palette
light, dark and light again. Four breaks on purpose made all three fail.

**The program following the mode of Windows** was tried in Windows Sandbox on the same day,
build 26100 at 125%, with a build of the branch and a new profile, which opens the Photo
Manager. A script set the applications of Windows to dark and to light again as Settings does
it, with `AppsUseLightTheme` and the message that tells of it, and after every step asked DWM
for the title bar of the Photo Manager and looked at the color of its menu bar:

| Step | Title bar | Menu bar |
| --- | --- | --- |
| Started on a light Windows | light | 243 |
| Windows went dark while it ran | dark | 32 |
| Windows went light again | light | 243 |
| Started on a dark Windows | dark | 32 |
| Started with `--theme=light` on a dark Windows | light | 243 |

The profile of the trial lay inside the sandbox. In a first run it was to lie in the folder that
the sandbox shares with the computer, and no profile was there afterwards. That run also failed
to find the window for a reason of its own, so whether the program showed one was not seen, and
why no profile was written was not looked into.

**The owner** then started the build of the branch without a switch, on the same day, on his
Windows 11. He changed Windows from light to dark and back while the program ran, and every
window of the program followed it. He turned on a light and a dark contrast theme, each of
them while Windows was light and while it was dark, and the windows took the colors of the
theme every time. He opened the color chooser and a message window, the question before a
photo is deleted, in the light and the dark palette and in both contrast themes, found them
right, and sent a picture of each. In the dark palette they have a dark title bar and ground,
and the main button in the light blue of the palette with dark text. The progress window is in
none of his pictures.

He found one fault, which he says was always there and shows much more in the dark. The menu of
the icon in the notification area, opened right after the start while the photos still load, is
a plain light rectangle for a moment. A screenshot did not catch it, so he recorded the screen.
In his recording, of 30 frames a second, the menu is a rectangle of 240, 240, 240 without its
items for eight frames, about a quarter of a second, and then dark with its items. A light menu
is 249, so there the rectangle differs little from what follows it. He left it for later, and
it was fixed after the rest of the dark look: see
[a menu that is opened while the photos come](#a-menu-that-is-opened-while-the-photos-come).

**The page of the help and the progress bar** were made dark after that, on the same day.
Pictures by `polarpins_help_shots` on build 26300 at 125%, in English, show the help with the
dark palette at seven of its topics, in a window too narrow for the desktop beside its sheet
and in one wide enough for it, with what a search has found and with the list of its earlier
searches open, and the progress window before the first photo and after the fourth of ten.
The sheet, the contents, the search box and the scroll bars are dark, the notes, the keys and
the rows of options have the colors of the dark sheet, the cover, the desktop and the
pictures are as before, and the bar is green on a dark field. The list of the earlier
searches has a gray line of Windows around it, 122, 122, 122, and its chosen line in the blue
that Windows has for one.

The same pictures with the palette light are the same, byte for byte, as those of the code
before, 27 of them, among them the help in all these windows and the progress window, whose
bar Windows draws there.

Tests look at the sheet of the page, its letters, its keys, notes and warnings in the dark,
at the pane and its scroll bar, at the tree, the search box and the page of the help window
while the palette changes, and at the bar of the progress window as it follows the work.
Ten breaks on purpose, in three builds, made each of the five tests fail at what was broken:
the colors of the sheet, its letters, the scroll bar, the tree, the field and the list of the
search box, the bar and how far it is filled, the way back to the light palette, and the
contrast theme going before the dark sheet.

**The owner** tried that build on his Windows 11 on the same day and found the dark help and
the progress window well, but for the search box of the help, of which he sent a picture
beside a list of the Settings. The box had the theme that Windows has for it in the dark then,
`DarkMode_CFD`. Measured on his pictures: a frame of 155 around a band of 56, with the field
of 25 inside, on bars of 32, and square corners. A list of the Settings has an edge of 74 on a
body of 55. What else he did with the help and the progress window he did not say.

**The search box** is drawn by the program in the dark palette since then: the field of 25
with an outline of 46, round corners and a line of 137 along the bottom, which is the blue of
the palette with the keyboard, and a chevron. The owner tried that on his Windows 11 on the
same day and found it better, but the button of the list too small. Measured on his picture,
at 125%: under the pointer the arrow had a tone of 13 by 20 pixels, close around the chevron.
Windows has the arrow, which takes a press for the list, at 19 by 26 pixels there, four pixels
right of the field. The tone covers that end of the box at its whole height since then, 20 by
28 pixels with the outline over it.

While Windows still drew the light box, the light pictures were made again from `main` and
from the branch, one right after the other: 26 of 27 were the same, byte for byte, and after
the tone had grown, an hour later, all 27. The progress window after the fourth photo came
with a wider margin in some runs of either, 615 by 155 pixels in place of 595 by 150, and has
the same bytes from both at each size. Six of the pictures differed from those that the same
code gave some hours before, by one level in the letters that Windows smooths in a menu and
in a list. Why was not looked into.

**The owner** tried the larger tone on the same day and found the dark look well. He looked
at it at 100%, 150%, 175% and 200% as well, and at the same scales on a Windows 10, and found
no fault. His picture of the Windows 10 at 100% shows the default style, the Photo Manager,
the help, the color chooser, the properties of a photo and the Settings, all dark, with dark
title bars. Which version of Windows 10 it was, which windows he looked at for each scale, and
whether he changed the scale while the program ran, he did not say. He asked for the light
search box to look as the dark one does.

**In the light palette** the program draws the search box too since then, as it draws its
light text fields: white with an outline of 232 on bars of 243, a line of 131 along the
bottom, which is the blue of the palette with the keyboard, and a tone of 229 for the arrow
under the pointer. Only a contrast theme leaves the box to Windows. Pictures by
`polarpins_help_shots` on build 26300 at 125% show the box in both palettes at rest, with the
keyboard in it, with its list open and with its arrow under the pointer, for which the tool
set the mark of the pointer by hand. Of the light pictures, 15 are the same, byte for byte, as
those of `main` from two hours before. The eleven of the help window differ in the 248 by 28
pixels of the box alone, and the one of the Crop Board in its button Paste, which follows the
clipboard.

A test looks at all of these in the light palette, in the dark one and in the light one
again, at the screen as well as at what the box prints, and another at the frame of a field
with a part in another color. Eight breaks on purpose made them fail at what was broken, and
for the palette that it was broken in: the tone of the arrow, its size, a frame that fills no
part, the line after the field has lost the keyboard, a light box left to Windows, what shows
around the corners in the light palette and in both, and the text of the field, which the box
painted over.

**The owner** tried the light box on the same day and found it well, and the contrast themes
as they should be. On which Windows and at which scale, and which of the contrast themes, he
did not say.

**The arrow under the pointer.** On 2026-12-26 the owner found that the arrow lit up over the
frame of the box and the line along its bottom, and not over its text. A plain box of Windows on
a hidden desktop, on build 26300 at 125%, was sent a press at nine places: only those on the
arrow opened the list, and one on the frame or in the gap before the arrow gave the keyboard to
the field. The owner chose the tone for the arrow alone, tried it on the same day and found it
well. In which look and at which scale, he did not say.

**The title bar of the active window on Windows 10.** On 2026-12-26, on a Windows 10 Pro 22H2,
build 19045.6466 in VMware, at 125%, the title bar of the window in the foreground kept its color
when Windows changed its mode, until another window came to the front. A script started the
program with a new profile, set `AppsUseLightTheme` and told of it with `WM_SETTINGCHANGE`, and
read the title bar of the Photo Manager from the screen all the while:

| Who was told | `main`: to light, to dark | With the fix: to light, to dark |
| --- | --- | --- |
| The program alone | stays black, stays white | right, right |
| Every window, without waiting for it | stays black, stays white | right, right |
| Every window, waiting up to 60 ms for each | right, right | right, right |

In the last row the bar of `main` followed 0.3 seconds after DWM had the new value, and in another
run it stayed black in one of four changes. Something of Windows draws the frames anew after such
a message, before the program has changed its bar or after it, so one right change says little.
With the fix the bar changed together with the value. The frame down to the toolbar was the same
then, pixel for pixel, as after another window had been in front, and with `main` 28,758 of its
68,310 pixels differed.

Of the ways to have the bar drawn anew, tried on a plain window in the foreground, only
`WM_NCACTIVATE` with `FALSE` and then `TRUE` worked, in both directions, with `lParam` 0 or -1.
`SWP_FRAMECHANGED`, `RDW_FRAME`, a new title and `WM_NCACTIVATE` with `TRUE` alone changed
nothing. In 60 changes of that window no color was seen between the two. In one change of the
Photo Manager to dark, while no window of the program was in the foreground, the bar had the 43 of
an inactive dark one for 38 ms on its way from white to black.

A test looks at the bar of an active Photo Manager on a hidden desktop as the palette changes. It
failed four times out of four without the fix. Not looked at: the other windows of the program,
which change their bars with the same function, the choice in the Settings of Windows itself, title
bars in the accent color, and Windows 11, where the fix does nothing.

Not looked at: the help in the dark palette in any language but English, the hint of a title that is
longer than the contents are wide, and a page whose pictures cannot be read. (Since then the help
was looked at in the dark look in Japanese and in Russian, and its pictures are no files that could
fail to be read: see [the pictures of the help that the program
draws](#the-pictures-of-the-help-that-the-program-draws).)

The probe, the copy of the sources, the pictures and the recording were not kept in the
repository.

## The profile, and files from elsewhere

### Backups, profiles and language files that nobody thought of

*When: 2026-12-08 to 2026-12-13 · Windows: 11 build 26300; Windows Sandbox · Screen: two monitors in
a Remote Desktop session, 2560 x 1440 at 125% and 1920 x 1080 at 100%; one of 2560 x 1440 at 125% in
the sandbox · By: the tests, a model and the owner.*

[Decision 0041](decisions/0041-the-readers-of-files-from-elsewhere-are-fuzzed.md). On 2026-12-08
`tools/fuzz.ps1` ran each of its five targets for five minutes, twice, and `profile` once more after
the second round. The three faults that they found are fixed (see the decision). The fuzz targets
reach only `core` and the decoding of text, not the windows, so on 2026-12-11 the program itself was
given numbers that are read but that no photo has. On a hidden desktop it started with a profile of
twelve photos that had their thumbnails, and whose list had by hand sides of -500, -1,000,000,000, 0
and 1,000,000,000, monitors with a scale of 1,000,000,000, of 1e-40 and of -2 or with 1,000,000,000
pixels each way, places a billion pixels away, and several of these at once.

- Before the change of that day, the four photos with a side below zero were not loaded: the
  Photo Manager did not list them, the log said that a picture could not be loaded, and the
  list that the program saved still had their sides. The decoder had refused a side below
  zero. The program did not end, and the other eight were loaded. With a side of
  1,000,000,000 and no monitor in the list, eight pictures of 24 megapixels were decoded
  whole: the program took 741 megabytes, and 14 with the same pictures and the usual sides.
- Since then all twelve are loaded, and the list that the program saves has sides from 72
  logical pixels to the largest that the monitor allows, on a monitor that there is. The eight
  large pictures take 12 to 13 megabytes. Both are tests now
  (`ProgramLoadsPhotosWhoseNumbersNoScreenHas`,
  `ProgramDecodesPicturesForTheScreenWhateverSideTheListGives`), and the fuzz target `profile`
  has the rule that a picture is decoded for a side that a screen can show.
- A photo that keeps a monitor which no screen is, as every photo keeps its monitor while
  nobody is connected to the session, was tried with a window of the test on a hidden desktop
  and six such monitors (`PhotoOnAMonitorThatIsNoneTakesARealOneWhenThereIsOne`). Nothing
  failed. With a scale of 1,000,000,000 the layout of the photo had -2,147,483,648 pixels
  each way, which is what the processor makes of a number too large; with a scale of 500 it
  had 61,928 by 59,026 pixels, and the photo asked for a picture of 27,576. Whether Windows
  made such windows was not looked at. With a real monitor each photo had a size for it again
  and was shown.
- Known: a photo whose place is far from every screen stays there. "Return to screen" in the
  Photo Manager is for such photos, and was not tried with these. Until 2026-12-13, with
  "adapt to resolution", a monitor of one pixel in the list moved the place of a photo to
  -2,560,000,000,000, and the program saved that. A number above 1,000,000,000 counts as
  missing when it is read, so at the next start such a photo should lie at the corner of the
  main display, which nobody has looked at.
- On 2026-12-11 the owner started a Release build of the change on the real desktop, with
  `--profile` and the folder of his own profile, whose list is as the program has saved it. He
  had been asked to see that the photos lie where they lay, at the size that they had, and
  said that all was well. Which photos he looked at is not written down.
- Since 2026-12-13 a monitor of the list that no screen could be counts as none when the
  list is read, and the photo takes the monitor that it lies on
  ([decision 0054](decisions/0054-a-monitor-of-the-list-that-no-screen-could-be-counts-as-none.md)).
  On that day the program was started on a hidden desktop of a Remote Desktop session with
  two monitors, on Windows 11 build 26300: one of 2560 x 1440 at 125% and, on its left, one
  of 1920 x 1080 at 100%. Its list had six photos near the middle of each monitor, each with
  that monitor but for one kind of numbers: a scale of 1,000,000,000, of 1e-40 or of 500, a
  size of 1 by 1 or of 1,000,000,000 each way, or an origin a billion pixels away. The list
  that the program saved had every photo at its place and its size, with the monitor that
  it lay on. With the rule switched off, all twelve had another size or another place: a
  scale that no screen has gave them the largest or the smallest size that there is, and
  such a size or origin of the monitor another place.
  `ProgramLeavesAPhotoAsItIsWhenItsMonitorCouldBeNoScreen` does that with the monitors that
  the session has. The same day `tools/tests_in_sandbox.ps1 -Disconnected` ran the three
  test programs in Windows Sandbox, in a session with one monitor of 2560 x 1440 at 125%:
  432, 492 and 54 tests passed while it was connected, and again while nobody was. There the
  one monitor was `WinDisc`, and the program, started with such a list, gave each photo
  that stand-in and left it at its place and its size. The fuzz target `profile` ran for 60
  and for 30 seconds with its new rule, and stopped on it when the rule of the program was
  switched off.

- On 2026-12-13 the owner also closed the connection of his session with those two monitors,
  which then had one `WinDisc` of 4480 x 1440 at 125%. The program was started there on a
  hidden desktop with a list of five photos: three at places of the primary monitor and two
  at places of the one on its left, as far as 960 pixels left of the stand-in, each with a
  monitor that no screen could be. The list that it saved had every photo at its place and
  its size, with the stand-in for its monitor. On a hidden desktop a photo has no window,
  so no window was seen there. When he had opened the connection again, the monitors were
  `\\.\DISPLAY49` and `\\.\DISPLAY50`, and the program was started with that list once
  more, with "adapt to resolution" on, as a new profile has it. Every photo took the
  primary monitor, whose origin the stand-in has, and its place was reckoned from the 4480
  pixels of the stand-in to the 2560 of that monitor: 640 became 366, 2000 became 1143 and
  -960 became -549. Heights and sizes stayed. The two photos at places of the left monitor
  still lay on it, with the primary one for their monitor in the list.
- Known: that is what
  [decision 0030](decisions/0030-photos-keep-their-monitors-while-nobody-is-connected.md)
  has for every photo that has no monitor while nobody is connected, as a photo of a list
  without monitors or one made meanwhile. With one monitor the stand-in is like the monitor,
  and nothing moves. With two it is as wide as both, so such a photo is moved sideways when
  they come back. The five of that day stayed on the screen. A photo that has a monitor
  keeps it and is not moved.

### A portable copy

*When: 2026-12-16 · Windows: 11 build 26300; not written down for the other computer of the owner
· Screen: 125% · By: the tests, a model and the owner.*

Since 2026-12-16 a folder `Data` beside the program is its profile
([decision 0071](decisions/0071-a-folder-data-beside-the-program-is-its-profile.md)). Tried on that
day, on Windows 11 build 26300 at 125%, on hidden desktops:

- The archive of `tools/make_portable_copy.ps1`, unpacked by `Expand-Archive`, by `tar`, by 7-Zip
  and by Explorer through its scripting interface, has the empty folder each time. Unpacked by each
  of them over a copy that has photos, it leaves the list and the pictures as they were.
- The program from that archive, in a folder with a space in its name and with another `%APPDATA%`:
  the first start put its five photos, the settings and 9.6 MB of data of the help browser into
  `Data`, and nothing anywhere else but the log beside the program. (Since then the help has no
  browser and the log is in the folder of the profile, so neither is as it was: see [the help
  without a browser](#the-help-without-a-browser).) The help opened. The check box "Start with
  Windows" was gray in a picture of the Settings window, and the startup entry stayed as it was.
  With the whole folder moved to another place, the program found its five photos, and the help
  opened again.
- A folder `Data` with the files of something else, among them `options.ini` and a folder `restore`:
  the program left them alone and used `%APPDATA%\PolarPins`
  (`CopyBesideAFolderOfSomethingElseHasTheProfileOfTheAccount`).
- Before the change, all the tests for it failed but those that ask for what was so already.

- The owner tried the archive from a USB stick on that day. Another computer showed the same photos.
  The stick was pulled out while the program ran from it, and a photo was changed then. The program
  ran on and said that it could not save the list of photos or the settings, because it could not
  write to the disk. With the stick back in, the message closed by itself, as it does once
  everything is saved. Which Windows the other computer has, the file system of the stick, and
  whether the help was opened there are not written down.

### Pictures too large for the memory of the computer, and exceptions that nobody has thought of

*When: 2026-12-11 to 2026-12-15 · Windows: 11 build 26300 · Screen: not written down · By: the
tests, a model and the owner.*

[Decision 0049](decisions/0049-an-exception-that-cannot-go-on-ends-the-program-with-a-line-in-the-log.md).
No computer was short of memory for this: on 2026-12-11 memory was refused on purpose, on Windows 11
build 26300.

- In the tests, each larger piece of memory that the code asks for was refused in turn, by an
  `operator new` of the test program: while a picture is decoded whole, turned by what the
  camera wrote and cut; while a JPEG and a PNG are saved; while a picture is turned by the
  loader; while the pixels of a bitmap are read as for a paste; and while a backup is written
  and read. Before the change, only the first refusal while decoding was an error. The others
  were thrown out of the code: to the test where the test had called it, and on a thread of
  the loader, as with a background task whose work threw, they ended the program of the tests
  with 0xC0000409. Now each gives the error of its action, the old file stays, and the loader
  does its next task.
- A PNG of 32768 by 32768 pixels, read whole, is refused without any memory being asked for.
  Before, 4 GB were asked for first. At the size of a photo it was not read: that takes WIC
  through a billion pixels.
- The program itself was started on a hidden desktop, in a job of Windows that gave it 480
  megabytes, with one photo of 8000 by 8000 pixels, which takes 244 megabytes each time its
  pixels are held. The picture was turned on the Crop Board and applied. The program said
  "Sorry, cannot change the picture. The file is unreadable.", its log had what was thrown,
  the picture and the list were as before, and it then opened the Photo Manager and closed
  when it was told to (`ProgramGoesOnAfterAPictureWasTooLargeForItsMemoryToTurn`). With the
  change taken out of the loader for a moment, the same start ended with
  `Exception, the program ends: bad allocation (class std::bad_alloc)` in the log.
- On 2026-12-12 a picture that is refused memory got an error of its own
  (`ImageError::TooLarge`) and words of its own, since its file is in order. The same start
  in the job of 480 megabytes now says "Sorry, cannot change the picture. There is not enough
  memory for a picture this large." In the tests, each piece of memory refused in turn gives
  that error: while a picture is decoded, while the loader turns it, while a JPEG and a PNG
  are saved, while a pasted picture is stored as a new photo, and while one takes the place
  of the picture that a photo has. A picture whose pixels take more bytes than WIC counts
  has the same error. Each place was broken on purpose once, and a test failed each time. The
  words in the thirteen languages are those of an AI model, as all the translations are.
- On the same day a small program outside the repository measured what WIC itself asks for,
  on Windows 11 build 26300. It stood in for the functions through which `windowscodecs.dll`
  asks for memory and read pictures of 6000 by 4000 pixels as `ImageCodec::Decode` does, at
  the size of a photo and whole. For a JPEG, a PNG, a TIFF and a BMP, no piece was larger than
  288 000 bytes: WIC reads them some rows at a time. An interlaced PNG it held whole, in one
  piece of 36 megabytes, and one of 1200 by 800 pixels in a single color, a file of 6
  kilobytes, in one of 1.4 megabytes. Refused that piece, `CopyPixels` gave `E_OUTOFMEMORY`,
  which the program took for a picture of an unsupported format. Now that is a picture too
  large as well (`DecodeSaysWhenWicWasRefusedItsMemory`, which refuses WIC its memory in the
  same way). Refused a piece of 120 kilobytes, the JPEG decoder gave
  `WINCODEC_ERR_BADIMAGE` and wrote "Insufficient memory (case 4)" to the standard error
  output, which stays an unsupported format.
- A window of the test that throws in its procedure: a copy of the test program ended with the
  exit code 70 and that line in its log. Without the change it ended with 0xC0000409 and no
  line. A thread started as the program starts its threads, whose work throws, came to the
  same handler.
- The same 40 pictures of 12 megapixels took the loader of `main` 600, 610 and 618 ms and the
  loader of the change 607, 613 and 613 ms, as photos of a profile, each number the median of
  eight rounds.
- No test touched the clipboard then, which belongs to the person at the computer, and the code
  that pastes and copies was changed. So on the same day the owner started a Release build of
  the change on the real desktop with his own profile. He had been asked to see that the
  photos lie where they lay, to paste a picture of the screen as a photo, to paste a picture
  into the Crop Board, copy from it, turn a picture there and apply it, to open the help and
  to save a backup, and said that all was well. Which of these he did is not written down.
- On 2026-12-15 the start in the job of 480 megabytes was measured again, on Windows 11 build
  26300, because its test failed now and then: in 3 of 100 starts that another session counted,
  the most memory that the program had was 253 megabytes and not 287, and the test asked for 256.
  That number was wrong. The megabytes of the limit and of the most memory are of 1024 times
  1024 bytes, and the pixels of the picture take 256 million bytes, which are 244 of
  them: the item above said 256 megabytes until that day. The rest is the program itself, 8
  megabytes, and the picture of the Crop Board, 3000 by 3000 pixels and 34 megabytes, if the
  board still has it when the loader asks for the whole picture. The board closes with Apply
  and is removed by a message to the main window, on the thread of the windows, while a thread
  of the loader opens the file. A copy of the program that noted the moments, not in the
  repository, was started 800 times. The loader asked about 0.3 ms after Apply. The removal of
  the board began at about that moment, in four of ten starts before the loader asked, and the
  board gave its picture back only when its window had been destroyed, about 2 ms after Apply.
  So the loader was first each time: by 1.2 to 5.7 ms, and by 3.4 to 17 ms with every
  processor busy, and the most memory was 284 to 287 megabytes. With the removal put off by
  100 ms, 20 of 20 starts had 286 or 287 megabytes. With the change of the picture put off by
  100 ms, 20 of 20 had 252, and the test failed each time. What made the loader that late in
  the three starts was not found: a busy processor, a busy disk and a build beside the test
  did not, and with 40 starts of the program as it is, none of 840 starts in that session had
  the lower number by itself. The test now asks what its comment says, that the pixels were
  held once and not twice: at least 244 megabytes and less than 488. It passed in both orders,
  20 times each, and 250 times in a row with the program as it is. With the whole picture
  refused at once, in the copy, the most memory was 75 megabytes and that check failed, 5
  times of 5.

Known: turning, copying or applying a picture that was pasted into the Crop Board asks for the
memory of the whole picture on the thread of the windows, where being refused ends the program with
the line in the log. A bitmap of the clipboard that is refused its memory is one that cannot be
pasted, without a word of memory, and on the Crop Board nothing happens then. A pasted picture that
is refused memory while it is stored is named by the file that it would have had in the profile,
such as `00012.png`. The Crop Board says the same of every picture that it cannot show, whatever the
reason. When WIC is refused one of its small pieces, for some rows, the picture is still said to
have an unsupported format. A computer that short of memory refuses the program its small pieces
too, which ends it by decision 0049.

### Lists and language files with far more lines than the program writes

*When: 2026-12-11 to 2026-12-12 · Windows: 11 build 26300 · Screen: not written down · By: the tests
and a model.*

[Decision 0002](decisions/0002-nothing-slow-on-the-ui-thread.md). They are read on the thread that
the desktop waits for, and anyone can make one. Each key was looked for among all the others of its
section, and since 2026-12-11 a section with more than 32 keys has an index of them. Tried on that
day, on Windows 11 build 26300, in Release:

- A bench read the same texts with the `IniDocument` of `main` and with that of the change.
  One section with keys of one length: 1000 keys took 35 ms and 0.55 ms, 16 000 keys 5.0 s
  and 9 ms, and 64 000 keys, a text of 1.8 million characters, 127 s and 45 ms.
- The 13 language files of the program, each read and asked for its name, as the options do
  for their list, took 0.97 ms before and 1.75 ms with the change, in three runs of each. One
  file read and asked for every text of the program, as a change of the language does, took
  0.22 ms and 0.27 ms. For 209 keys of many lengths the index costs more than it saves, see
  "Time a search with real names" in [lessons.md](lessons.md#speed-in-a-test).
- A list of 1000 photos was saved in 7.9 ms and 7.6 ms, read as a text in 5.5 ms and 4.7 ms,
  and its photos were read from that in 8.8 ms and 9.1 ms. The settings were saved in 12 us by
  both, and read in 23 us and 20 us.
- The program itself was started on a hidden desktop with a new profile, `--language=long`
  and a language file of 50 000 texts that the program does not have, and its options were
  opened, which read that file once more (`ProgramStartsInALanguageWithFarMoreTextsThanItHas`).
  That takes half a second. The program built from `main` had not read its profile after 20
  seconds, showed no options, and did not close when it was told to.
- Each key that a file lists is found with its own value: the fuzz targets `language` and
  `profile` have that rule, and ran for 30 seconds each.
- Since 2026-12-12 two names are compared without `towlower`, which changed only the letters
  A to Z and took nearly half of the time. The same bench, with the `IniDocument` before and
  after, each kept on a fast core of an i7-1360P, three rounds in turns, the middle one of
  each: a list of 1000 photos was saved in 8.0 ms and 6.1 ms, read as a text in 4.8 ms and
  3.2 ms, and its photos were read from that in 9.6 ms and 3.7 ms, 22.5 ms and 12.9 ms in all.
  On a slow core that was 35.8 ms and 20.0 ms. The 13 language files took 1.84 ms and 1.11 ms,
  a change of the language 0.27 ms and 0.18 ms. The settings were saved in 13 us and 9 us, and
  read in 21 us and 11 us. Two tests try every character that a name can have, in a section
  that is searched and in one with an index, and passed before the change as well.

Known: a language file is still read quicker without the index: with a section searched up to 256
keys, the 13 files took 0.61 ms in the bench. The index stays for a file that someone else has made.
The largest text file that the program reads has 64 MB. With 8.5 million keys in it, as many as fit,
the change read it in 4.9 s as one section and in 6.2 s as sections of 32 keys, in the bench. The
program was not started with such a file, and would stand still for that long each time it reads it.

### Names of devices in a list of photos, in the settings and in a backup

*When: 2026-12-11 · Windows: 11 build 26300 · Screen: not written down · By: the tests and a model.*

Windows keeps names such as `NUL`, `CON`, `COM1` and `LPT1` for devices, and since 2026-12-11 a
picture or a language with such a name is none (`core::IsPlainFileName`). Tried on that day, on
Windows 11 build 26300:

- Windows was asked for the full path of 33 names in a folder (`GetFullPathNameW`). `NUL`,
  `nul`, `NUL.` and `NUL:` were the device, `\\.\NUL`. `NUL.jpg`, `NUL .jpg`, `COM1`,
  `com1.jpg`, `CON`, `con.ini`, `PRN.ini`, `AUX.ini`, `LPT1.ini`, `CONIN$` and the ports with a
  digit written above the line were files of the folder. Points and spaces at the end of a
  name were dropped: `a.jpg.` and `a.jpg. .` were `a.jpg`.
- A program built before the change was started on a hidden desktop with a list of two
  photos, one of them with `Picture=NUL`, and with `--backup`. Its log said that the picture
  of that photo could not be loaded, and that the backup had 2 photos and 0 left out: the
  device had been read as a picture of no bytes. With the change the backup has 1 photo and 1
  left out, and the list still has both photos (`ProgramTakesNoDeviceForThePictureOfAPhoto`).
- An archive with `languages/NUL.ini` and `languages/nul .INI`, and with a photo whose picture
  is `NUL`: before the change, that photo was not counted as lost, and more languages were
  unpacked than the one other that the archive has. Now only that language and the other
  photo are unpacked (`BackupCannotNameDevices`). A language file `nul.ini` in the folder was
  listed and could be chosen, and now it is no language (`LanguageNamedAfterADeviceIsNone`).
- The names that the program makes from the name of a picture, for a restored photo and for a
  changed picture, are names of files again. The fuzz target `profile` has that rule beside
  the one for the names that are read, and it and `zip` ran for 30 seconds each. Each of the
  three rules was seen to stop the target, with the code broken for it and a list written for
  it.
- A list of 1000 photos was read in 8.5 to 8.9 ms before the change and in 8.8 to 9.3 ms with
  it, in six runs of each in the bench. The text of the list, which the change does not
  touch, was read in 4.2 to 4.4 ms and in 4.3 to 4.5 ms in the same runs.

Known: a name that ends in a point or a space is still the name of a file to the program, while
Windows drops them, so `Picture=00002.jpg.` is the picture `00002.jpg`. No harm of that is known: a
list can name the picture of another photo outright as well.

### The extension of a restored picture

*When: 2026-12-11 · Windows: 11 build 26300 · Screen: not written down · By: the tests and a model.*

[Decision 0050](decisions/0050-a-restored-picture-keeps-only-the-extension-of-a-picture.md). Since
2026-12-11 it is kept only if it is one of a picture format that the program knows, and the photo is
restored either way. Tried on that day, on Windows 11 build 26300:

- The decoder was given a PNG and a JPEG, each under a name without an extension, under the
  extension of the other format, and under `.picture` and `.txt`. It read all of them
  (`DecodeGoesByTheBytesOfAFileAndNotByItsName`).
- A profile of two photos, a JPEG and a PNG, whose pictures were renamed to `00001.exe` and
  `00002.JXL`, was saved with `--backup` and restored into a new profile with `--restore`, on
  a hidden desktop. The program as it was before the change failed the test at the names of
  the restored pictures, after it had made the thumbnails of both: it had read them under those
  extensions. With the change the pictures are `00001` and `00002`, their thumbnails have the
  sizes of the two pictures, and the log names no picture that cannot be loaded
  (`ProgramRestoresNoPictureUnderAnExtensionThatIsNotOfAPicture`).
- An archive with `images/00001.exe`, `images/00002.JXL` and `images/00003.PNG` was unpacked,
  planned and put in place beside the three pictures of a profile. Before the change the
  first two were not there as `00010` and `00011`. Now they are, with the bytes of the
  archive, and the third is `00012.png`
  (`RestoredPictureIsPutInPlaceWithoutAnExtensionThatIsNotOfAPicture`).
- The fuzz target `profile` has the rule that a restored picture gets the extension of a
  picture, or none. With the code as it was before, two lists written for it stopped the
  target at that rule. The target then ran for 60 seconds with the change.
- Planning the restore of 1000 photos took 0.32 to 0.37 ms before the change and 0.35 to
  0.57 ms with it, and of 10,000 photos 2.1 to 4.0 ms and 3.9 to 6.1 ms, in three runs of
  each in a bench. Unpacking their pictures takes far longer.

### A new picture is on disk before it gets its name

*When: 2026-12-12 · Windows: 11 build 26300, on an SSD with NTFS · Screen: not written down · By:
the tests and a model.*

Since 2026-12-12 a picture that the program writes, or copies in place of another, is flushed before
the move that gives it its name, and that move is written through, as the lists of the profile
always were. Tried on that day, on Windows 11 build 26300, on an SSD with NTFS:

- No test can cut the power, and nothing tells from outside how much of a file Windows has
  written down. So the tests note what the code asks of Windows (`test::DiskCalls`). For a
  JPEG and a PNG that the codec saves, new and in place of one; for a picture that is turned
  or flipped under its name, turned under another name, replaced by a pasted picture, and
  replaced by another file under another name and under that of the old one; and for a new
  photo from pasted pixels and from a drawing: each file was flushed before the move that
  named it, and the move was asked to be written through
  (`SavedPictureIsOnDiskBeforeItGetsItsName`, `ChangedPictureIsOnDiskBeforeItGetsItsName`,
  `PastedPhotoIsOnDiskBeforeItGetsItsName`). The program as it was before the change failed
  the three tests at every one of these pictures. No thumbnail was flushed, then or now.
- With the flush left out, with the move not written through, with the copied picture moved
  as before, and with the thumbnails waited for as well, each on purpose, the tests failed.
- The time, as medians of nine runs, in two rounds of the program before the change and with
  it in turns: saving a JPEG of 6000 by 4000 pixels (11.5 MB) took 126 to 127 ms before and
  130 to 133 ms with it, and a PNG of 3840 by 2160 pixels (0.5 MB) 84 to 85 and 87 to 89 ms.
  Through the loader, turning that JPEG took 584 and 597 ms, replacing a picture by that
  file 310 and 319 to 321 ms, and a new photo from pasted pixels of 3840 by 2160 117 to 118
  and 120 ms. A new photo from a file, which is not waited for, took 115 and 117 ms.
- The step alone, for a file written through the cache and then moved, 25 times each way in
  turns: 0.5 ms for the move as it was and 2.9 ms with the wait for a file of 64 KB, 0.6 and
  3.5 ms for 0.5 MB, 1.4 and 11.8 ms for 11.5 MB, 3.5 and 24.4 ms for 40 MB. A thumbnail is
  such a file of 64 KB, which is why it is not waited for: a restore makes one for every
  photo.

Known: a file that is being added is copied without waiting, since whoever added it still has it.
After a power failure within seconds of that, the photo can be in the list with a picture that
cannot be read. A thumbnail that such a failure leaves broken is not made again: the Photo Manager
reads the picture in its place each time.

A `.tmp` file that a failure leaves in `images` stays there, and on 2026-12-12 the owner chose
to leave it so. The code removes such a file when writing or moving it fails, so one is left
mostly by a program that is ended between the write and the move. The next write of the same
picture takes its place: in a small program on that day, both the stream of WIC and
`CopyFileW` wrote over a file that was left behind. One whose picture is never written again
stays for good and takes its room on the disk. A backup does not have it. Looking for such
files at the start and removing them was not done, for three reasons. Files are removed only
by an explicit list of records ([decision 0004](decisions/0004-ini-profile-and-zip-backups.md)
and [0010](decisions/0010-a-profile-that-cannot-be-read-or-saved.md)). The name does not tell
them from pictures: a file `x.tmp` that is added becomes the picture `00012.tmp`, which is
also the name of the temporary file of a picture `00012` without an extension. And what is
left of a pasted picture can be its only copy. Known: a file left behind with the read-only
flag would be in the way, since the stream and `CopyFileW` both fail on it with error 5, and
`CopyFileW` on a hidden one too. The program gives no file that flag. A copy of a read-only
file has it for the moment before the program takes it away
(`SetFileAttributesW` in `photo_loader.cpp`).

### The list of the photos put together in core

*When: 2026-12-14 · Windows: 11 build 26300; not written down for the owner · Screen: 125%, in a
Remote Desktop session; not written down for the owner · By: the tests, a model and the owner.*

Since 2026-12-14 `core::PhotoList` has the order of the Photo Manager and the photos without a
window, which `PhotoDesk` and `PhotoIntake` had before
([decision 0063](decisions/0063-what-the-list-of-the-photos-has-besides-the-windows-is-in-core.md)).
The program is to do what it did. Tried on that day, on Windows 11 build 26300 at 125%, in a
session with somebody connected through Remote Desktop:

- A program outside the repository has the lines of `PhotoDesk`, `PhotoIntake` and `Application`
  from before the change and calls them beside the class, as `Application` calls it now: a
  profile is read, pictures are read, photos are deleted, moved in the list and kept while the
  program closes, and a backup replaces them all. After every step it compares the order, the
  count and the list that would be saved. In 50,000 random runs with 1,026,196 steps and
  9,846,651 records, nothing differed. With the class broken on purpose in three ways, it found
  differences in tens of thousands of steps each time. It makes only what the program can do: no
  photo both has a window and waits for one. For such a photo `Remove` would differ, which now
  takes the photo out of the waiting ones too.
- The class broken on purpose in 14 places, one at a time: the unit tests failed for all.
- The calls of the class in `Application` broken in 12 places. The smoke tests noticed 6. Three
  new ones (`ProgramKeepsTheOrderOfThePhotoManagerBesideThatOfTheDesktop`,
  `PhotoManagerShowsThePhotosInTheOrderOfTheList`, `RestoredPhotosKeepTheOrderOfThePhotoManager`)
  notice three more: until then no test would have seen the order of the Photo Manager lost at a
  start or at a restore, or shown the other way round. Three are still not noticed. A deleted
  photo that stays in the order changes nothing that is saved or shown. No test moves photos in
  the Photo Manager, so none sees that a move is saved. And none reads the number of photos in
  the question before a restore.
- `DeletedPhotoLeavesTheListAndItsFilesLeaveTheFolder` deletes a photo, which no test had done.
  With the save of the list, the removal of the files or the news for the Photo Manager taken
  out of `RemovePhotos`, one at a time, it failed.
- On the same day the owner tried the build of the branch on a real desktop, as he had been
  asked to, each time with a start of the program after it: the photos in the Photo Manager in
  their order, a photo dragged to another place in the Photo Manager, a photo deleted, and a
  backup restored. He found all of it working. On which Windows and at which display scale was
  not said.

### Every record in the list of the photos

*When: 2026-12-14 · Windows: 11 build 26300; Windows Sandbox; not written down for the owner
· Screen: 125%, in a Remote Desktop session; 2560 x 1440 at 125% in the sandbox; not written down
for the owner · By: the tests, a model and the owner.*

Since 2026-12-14 `core::PhotoList` has the record of every photo and the order on the desktop,
and a photo window writes to the record of the list
([decision 0064](decisions/0064-every-photo-has-its-record-in-the-list-and-its-window-writes-to-it.md)).
The program is to do what it did. Tried on that day, on Windows 11 build 26300 at 125%, in a
session with somebody connected through Remote Desktop:

- A program outside the repository has the class from before the change, with the records in
  the windows and the stack in the desk as `PhotoDesk` had them, and calls it beside the new
  class: a profile is read, pictures are read, photos are deleted, moved in the list, brought to
  the front and sent to the back, dragged and shuffled, written to as a window writes, kept while
  the program closes, and replaced by a backup. After every step it compares the list that would
  be saved, the records of the photos with a window, the record and the look of one photo, both
  orders, the count and what a deleted photo gives back. In 50,000 random runs with 1,516,131
  steps and 14,695,184 records, nothing differed. With the class broken on purpose in three
  ways, it found differences in tens of thousands of steps each time.
- Putting the list of 1000 photos with a window together took 520 microseconds before and 516
  after, and 2.7 ms for 3000 both times, in the same program.
- The class broken on purpose in 23 places, one at a time: the unit tests failed for 21, and
  for all once `ListOfARestoredProfileForgetsThePhotosOfBefore` reset a list that has photos
  with a window.
- The changed parts of `PhotoDesk` broken in 7 places: the tests of the desk failed for 5, and
  for 6 with a new check that the desk does not take away a photo that has no window. The one
  left tells the list the outline of a photo again after its pixels have come, which changes
  nothing: the outline does not depend on the pixels.
- The calls of the list in `Application` broken in 8 places: the smoke tests failed for 6. Not
  noticed: the places of the other photos that are given for the place of a new one, and the
  number of photos in the question before a restore, as before.
- The 18 tests of the desk thirty times in a row: none failed. In Windows Sandbox at 125% on
  2560 x 1440 all the tests passed, both while the session was connected and after its
  connection was closed (`tools/tests_in_sandbox.ps1 -Disconnected`).
- On the same day the owner tried the build of the branch on a real desktop, as he had been
  asked to: a photo dragged, and turned and resized with the wheel and with the grip; a photo
  pulled out from under another and pushed back, which then lay on it; to the front and to the
  back; locked photos; the others dimmed while the properties of a photo were open; the commands
  of the Photo Manager for the same angle, size and look; a photo added, cropped and deleted;
  Win+D; Explorer started again; a photo dragged to another monitor; the program closed and
  started again, with everything where it was; and the photos of a profile coming at a start
  without lying in a wrong order on the way. He found all of it well. On which Windows and at
  which display scale was not said.

## Closing, saving and the log

### Closing while photos are being added

*When: 2026-12-12 · Windows: 11 build 26300 · Screen: not written down · By: the tests, a model and
the owner.*

[Decision 0051](decisions/0051-photos-that-are-being-added-when-the-program-closes-are-kept.md).
Since 2026-12-12 a new photo that the loader has finished when the program closes is put into the
list. Tried on that day, on Windows 11 build 26300, on hidden desktops:

- The program as it was: six pictures of 2400 by 1600 pixels were dropped on the Photo Manager
  of a profile with one photo, and `WM_CLOSE` was posted right after them. In three runs the
  list had that one photo, and the folders had the pictures and thumbnails of two to four
  more.
- With the change, eight pictures of 4000 by 3000 pixels are dropped, and `WM_CLOSE` is posted
  as soon as the first of them is in `images`. The list and the folder then say the same, the
  new photos lie on top of the old one with the default style and a place on a monitor, and
  the next start reads their pictures: with the thumbnails removed, it makes them again
  (`PhotosAddedWhileTheProgramClosesAreKept`). With the new handling switched off, the list
  had only the old photo, and four pictures and thumbnails lay in the folders without one.
- A new profile is closed as soon as the first picture of its five photos is being written.
  The photos that are in the list then have their pictures, no picture is without a photo,
  and the next start shows them and adds none
  (`FirstPhotosThatAreMadeWhenTheProgramClosesAreKept`). With the new handling switched off,
  the list was empty and the pictures lay in the folder.
- A profile of six photos with pictures of 4000 by 3000 pixels is closed as soon as its list
  has been read, while the loader is at work on them. The list has them as before, in their
  order, and none counts as added (`PhotosThatAreLoadingWhenTheProgramClosesStayAsTheyWere`).
  With the photos of the profile taken for new ones on purpose, the test failed.
- Twelve photos are given to the loader, which is stopped at once: there is a result for
  every picture and thumbnail that it has stored, in the order of the photos, and nothing of
  the others (`StopLeavesAResultForEveryPhotoThatItHasStored`). This was so before the change.
- Closing costs nothing more unless there is such a photo. Then it looks through the records
  once, to find the order on top of them: 0.015 ms for 45 photos, 0.6 ms for 1000 and 8.4 ms
  for 10,000 in a bench, three runs of each, where the text of the list that closing saves
  anyway took 0.39, 8.7 and 96 ms.

- The owner tried the build of the branch on that day: a picture pasted from the clipboard,
  which no test may touch, and closing the program while large photos were being added. He
  found all well. How many photos there were, and on which monitors, is not written down.

Known: a batch that is cut off is added in part, and no message says which files are missing. A
program that is ended, not closed, still leaves pictures without photos.

### Closing inside a menu, and saving after closing

*When: 2026-12-12 · Windows: 11 build 26300 · Screen: not written down · By: the tests and the
owner.*

Since 2026-12-12 the menu of a photo is shown from the main window, not from the message handler of
the photo's window, which closing destroys, and nothing is saved once closing has saved for the last
time. Tried on that day, on Windows 11 build 26300, on hidden desktops:

- The program as it was: with the Options window open, the main window was sent
  `WM_ENDSESSION`, as Windows does when it shuts down. The program saved the two photos of
  the profile and ran on. OK in the Options window then wrote a list with no photo in it.
  With the change the list stays as closing saved it
  (`NothingIsSavedOnceClosingHasSavedTheProfile`).
- With the menu of a photo or that of the icon open, and a list that cannot be replaced, the
  program is told to close. It asks whether to try again, the menu is gone by then, and after
  "Try again" it has saved both photos and ended (`ProgramClosesWhileOneOfItsMenusIsOpen`).
  With the menu of the icon this went well before the change, too. The menu of a photo could
  not be opened on a hidden desktop before: no photo has a window there. Now the test posts
  the request that the window of a photo posts.
- With either menu open, the main window is sent `WM_ENDSESSION`. The program saves both
  photos, closes the menu and runs on
  (`ProgramSavesWhileOneOfItsMenusIsOpenWhenWindowsShutsDown`). Before the change the menu
  of the icon stayed open.
- A request for the menu of a photo that is not there, as one that was deleted before the
  request had its turn, opens no menu (`PhotoThatIsNotThereGetsNoMenu`).
- With saving allowed again after the last save, with the menu left open, and with a menu
  for a photo that is not there, each on purpose, the tests failed.

- The owner tried the build of the branch on that day, on his desktop, where a photo has a
  window. A right click on a photo opened the menu at the pointer, its commands did what
  they say, and a click beside it closed it. With the menu of a photo open,
  `PolarPins.exe --quit`, started five seconds before from a terminal, closed the program,
  and the photos were there at the next start. With two icons of the desktop selected, their
  selection was not shown while the menu of a photo was open, and was back once the menu had
  closed, with a command or without one: the menu takes the foreground while it is open and
  gives it back (`ui::ShowPhotoMenu`, which the change did not touch). He found all as it
  should be. On which monitors and at which scale is not written down.

Known: when Windows shuts down, what is chosen in the Settings window after the program has saved
is not saved. The time that the request for a menu waits in the queue was not measured: it is one
message more.

### The messages that were boxes of Windows

*When: 2026-12-25 · Windows: 11 build 26300; Windows Sandbox, build 26100; not written down for the
owner · Screen: 125%; 2560 x 1440 at 125% in the sandbox; not written down for the owner · By: the
tests, a model and the owner.*

Since 2026-12-25 the program shows no message box of Windows: a folder of the profile that
cannot be made has a message of the program, and so has the question whether to try again when
the profile cannot be saved as the program closes
([decision 0114](decisions/0114-a-message-of-the-program-can-wait-for-its-answer.md)). Tried on
that day, on Windows 11 build 26300 at 125%, on hidden desktops, and in Windows Sandbox, build
26100:

- A program whose list cannot be replaced is told to close. It asks in a window of its own
  with the buttons "Try again" and "Cancel", and says that another program may be using the
  file. After "Try again", with the list free again, it has saved and ended. After "Cancel" it
  has ended and the list is as it was (`ProgramSaysThatItCannotSaveUntilItCan`,
  `ProgramCanBeClosedWithoutSaving`, `NewPhotosDoNotReplaceOneThatCouldNotBeSaved`). With a
  menu of the program open, the menu is gone when the question is there
  (`ProgramClosesWhileOneOfItsMenusIsOpen`).
- While the question is there, the Settings window that was open before is still shown and is
  disabled, and a second `--quit` and a command of the menu do nothing.
- While the question is there, the main window is told that Windows needs the files of the
  program, as when it updates a package. The program ends by itself, with "Exit" as the last
  line of its log, and the list is as it was
  (`ProgramThatAsksAboutSavingEndsWhenWindowsNeedsItsFiles`).
- A profile whose folder would lie under a file: the message names the folder, in English, and
  has OK alone. The program ends with exit code 1 after OK, and when the message is closed as
  the cross in its title bar closes it (`ProgramEndsIfItCannotMakeItsFolders`).
- In the test program, a message that waits disables a window of the thread that is shown and
  one that is hidden, leaves one that was disabled before as it is, and enables the first two
  again once it is answered. Enter answers it as its filled button does. A `WM_QUIT` ends the
  wait and comes again for the loop after it. The question about saving takes the place of the
  window that says the program keeps trying, and a window of errors that is open stays, and
  cannot be used before the answer. When Windows makes no window, nothing waits, and the log
  says so.
- The buttons of a message are 75 logical pixels wide in English, and wider for a longer
  caption. With every built-in language and the made-up one of the tests, the captions of all
  three kinds of messages have their room
  (`MessageWindowsHaveRoomForTheirTextsInEveryLanguage`).
- Pictures of both messages in the light and in the dark palette, in the 14 languages, made
  with the tool for the pictures of the help and two scenes added to it for the moment. The
  model that wrote the code looked at the English ones, and at the question in Russian, German
  and Japanese, and the owner was sent those on one sheet.
- The first run in the sandbox failed in one test: the program disabled its windows after the
  question had shown, and the test, which looks from another process, found the Settings
  window still enabled. The windows are disabled first now. The test passed three times after
  that on a hidden desktop, and in the run of all the tests in the sandbox.
- Broken on purpose, one at a time, in the test program: the windows not disabled, not enabled
  again, or disabled only once the message shows, the keys of a dialog not read in the wait,
  the `WM_QUIT` kept by the wait, buttons of 75 logical pixels whatever their captions, the
  window about saving left beside the question, "Yes" or "No" on the buttons, one button
  where there should be two, and nothing in the log when the question cannot be shown. Each
  of the eleven failed at least one test.
- Broken on purpose and run in the sandbox with all the tests: the wait keeping the `WM_QUIT`,
  the windows not disabled, and exit code 0 for the folder that cannot be made, in one run,
  and a program that never asks in another. The smoke tests named above failed for each. With
  the windows not disabled, the menu stayed beside the question.
- Restoring the error of Windows after the windows are enabled again, for the line in the log,
  was taken out: without it the test still read the right error.
- All the tests in Windows Sandbox, in a session of 2560 x 1440 at 125%, after the last change
  to the sources: 537 unit tests, 751 integration tests and 83 smoke tests, none failed and
  none skipped.

- The owner tried both messages on a real desktop on the same day and found all well. He had
  been asked to start the program with a profile whose folder would lie under a file: a
  message with the sound of an error, dark while Windows is, and the program ends after OK.
  And to make `photos.ini` of a profile read-only, move a photo and exit from the menu of the
  icon: the question comes in front of the other windows, on the monitor of the pointer, "Try
  again" asks again while the file cannot be replaced and saves and ends once it can,
  "Cancel" ends without saving, and the Photo Manager and the Settings window do not answer
  meanwhile. On which Windows, in which look and at which display scale he tried them, he
  did not say.

Not tried: see [the roadmap](roadmap.md).

### The log off the thread of the photo windows

*When: 2026-12-12 · Windows: 11 build 26300 · Screen: not written down · By: the tests, a model and
the owner.*

Since 2026-12-12 the log writes its file on a thread of its own
([decision 0052](decisions/0052-the-log-is-written-on-a-thread-of-its-own.md)). Tried on that day,
on Windows 11 build 26300:

- How long a line keeps the thread that asks for it, measured by a small program with the
  old and the new log in turns, 200 lines 5 ms apart. On an SSD: 18 to 43 microseconds
  before (the medians of ten runs; the slowest line of a run 0.1 to 1.8 ms), 15 to 50 after
  (seven runs; 0.07 to 0.4 ms). The runs of one program differed more than the two programs
  did. Through a network share of the same computer: 61 to 66 before, 71 to 73 after, in
  two runs each. 2000 lines without a pause: 2.2 microseconds each before, 0.4 after.
  Making the log: 230 to 490 microseconds before, and once 4.5 ms, 30 after. So nothing is
  quicker on a disk that answers.
- With what is written to the file of the log held, as by a disk that does not answer
  (`test::HeldWrites`): the old log wrote on the thread that asked for the line, and
  `LineOfTheLogDoesNotWaitForTheDisk` failed. With the new one, three lines are asked for
  while nothing reaches the file, and all three are there, in their order, once the disk
  lets go. `Flush` gives up after the time that it is given, and says so
  (`LogIsWaitedForUntilItsLinesAreInTheFileButNoLongerThanAsked`). A line that waited
  150 ms for the disk has the time when it was asked for
  (`LineOfTheLogHasTheTimeItWasAskedFor`). A log that ends writes what is left
  (`LogWritesWhatIsLeftWhenItEnds`), 1000 lines of four threads are all there, each
  thread's in its order, and a log whose folder is missing takes its lines and makes no
  file.
- The program that an exception ends, with a disk that takes 200 ms each time: its log has
  both of its lines. With a disk that never answers it ends after two seconds, with the same
  exit code and an empty log (`ExceptionEndsTheProgramThoughTheDiskOfItsLogNeverAnswers`).
- With the log ending without writing what is left, a line given its time when it is
  written, a wait that does not count the line being written, a wait without an end, and
  no wait before the program ends, each on purpose, the tests failed.
- The smoke tests, which wait for lines in the log of the real program and ask that its
  last line is "Exit" once it has ended, pass as before.

- The owner started the build of the branch on that day, on his desktop, added 72 photos to
  the 73 of the profile and closed the program. The log had four lines, in their order and
  each with its time: the icon for the taskbar, `Profile has 73 photo(s)`,
  `Batch finished: 0 of 72 failed` and `Exit`. That is every line that such a run writes.
  A photo is attached to the desktop when its window is made, without a line:
  `Attached N photo(s)` comes only when photos are attached again, as after Explorer has
  started anew.

Known: a line asked for a moment before the program is ended from outside, or by a fault that is no
C++ exception, may be missing from the file.

## The help

### The help asked for again while it opens

*When: 2026-12-12 · Windows: 11 build 26300 · Screen: not written down · By: the tests and the
owner.*

Since 2026-12-12 a window of the help that is opening takes what was asked for meanwhile as soon as
it is open. Tried on that day, on Windows 11 build 26300, on hidden desktops:

- The program as it was, with a profile of its own and the real browser: the help was asked
  for as its menus ask, and again when the frame of its window was there, 0 to 1900 ms
  later. Closed, the help came back in 16 of 17 tries, and stayed closed when it was closed
  again. The one time it did not was the first window of its program, asked again after
  1.5 s. Asked again 2.2 s and later, in 3 tries, it came once: the window was open by then.
  With the change it came once in all 12 tries, 0 to 1900 ms. That test is not kept: a
  program that `tools/coverage.ps1` has instrumented cannot start the browser.
- `HelpHost` without the browser, in the program of the tests started again on a hidden
  desktop, with the thread of the help held where it has made its window
  (`HelpAskedForAgainWhileItOpensComesOnceWithTheLatestTopic`): the window goes to the topic
  that was asked for last, and after it is closed no other opens. Before the change the
  window kept the first topic and a second one was made. An open window goes to a topic, the
  help opens again after it has closed, the program gets the size of the closed window once,
  and a window that is opening when the program closes is closed
  (`OpenHelpGoesToTheTopicAskedForAndOpensAgainOnceItHasClosed`,
  `HelpThatIsOpeningWhenTheProgramClosesIsClosed`). Until then no test had run `HelpHost`.
- With the topic shown but left to open the help again, with a window that opens while the
  program closes left open, and with the browser started without a folder for its data,
  each on purpose, the tests failed.

- The owner tried the build of the branch on that day, on his desktop, with the real browser.
  He was asked for two things: F1 pressed twice as quickly as he could in the Photo Manager
  or on the Crop Board, after which the help must open once and stay closed when it is
  closed, and F1 on the Crop Board while the help is open, which must bring the same window
  to the topic of the Crop Board. He found that all works as it should. Which of the two he
  did is not written down.

### The help without a browser

*When: 2026-12-19 · Windows: 11 build 26300; Windows Sandbox, Windows 11 build 26100; a Windows 10
in VMware; CI · Screen: 100%, 125% and 200%; the owner also on a display of 360 Hz and over two
monitors · By: the tests, a model and the owner.*

Since 2026-12-19 the program reads, lays out and draws the page of its help itself, and has no
browser ([decision 0083](decisions/0083-the-program-reads-the-pages-of-its-help-itself.md),
[decision 0084](decisions/0084-direct2d-and-directwrite-draw-the-page-of-the-help.md),
[decision 0085](decisions/0085-the-help-shows-its-page-without-a-browser.md)). Tried on that
day, on Windows 11 build 26300 at 125% unless something else is said:

- A prototype outside the repository, with the reader, the layout and the drawing that the
  program now has, was compared with headless Edge at panes of 1000, 700 and 440 px: decision
  0084 has the numbers. The owner tried its window at 125% and at 100% over Remote Desktop, and on
  a computer with a display of 360 Hz, and found that it scrolls more smoothly than the help in
  WebView2. He also opened it beside the real help on a Windows 10 with its updates that had
  just been installed, in VMware, and found the same page. In his picture of the two windows the
  sheets were equally wide, and the title and the four lines that were measured equally long.
  Two lines broke at another word, because the two panes were not equally wide.
- All the tests ran in Windows Sandbox, a Windows 11 build 26100 without the programs of the Store:
  496 unit tests, 637 integration tests and 75 smoke tests, none failed and none skipped. They read,
  lay out and draw every page of every language, and decode every picture of the program
  (`WindowsReadsEveryPictureOfTheHelp`). They have the pane with the real page in a window on a
  hidden desktop: it is scrolled with keys, wheel and bar, its links are followed with the mouse and
  the keyboard, words are found in English and in Russian, and it stays at its place in a narrower
  pane and in the German page (`test_help_pane.cpp`). They open the help window, follow a link,
  search from its box and change its language (`test_help_window.cpp`), and start the program, which
  opens its help and removes the data that a browser left (`tests/smoke/test_help.cpp`). (Since then
  that code and its test are gone: see below.)
- With the code broken on purpose in 22 places, first in 19 at once and then in three more, 6
  unit tests, 21 integration tests and 3 smoke tests failed: at least one for every break.
- The program was started on a hidden desktop with a profile of its own, four times. The help
  window was shown with its page laid out 63 ms after it was asked for, each time, and the
  program then had 21 to 22 MB of its own, in one process. Pictures of the window were looked
  at: the first topic under the name of the program, a menu on its wallpaper, the frame around
  the link that the keyboard is on, and the marks of a search with the one that it stands on in
  the middle of the pane.
- A profile in which the real WebView2 had left 10.7 MB in 179 files was given to the program:
  the folder was gone after the start, the log said so, and the photos and the settings were
  as before. The owner had that code taken out again on the same day, with its tests, because no
  version with WebView2 was ever released
  ([decision 0090](decisions/0090-nothing-removes-what-webview2-left.md)).
- The owner tried the help in the program itself on the same day, built from the branch: on
  Windows 11, in a Remote Desktop session of a Windows 11, and on a Windows 10 in a virtual
  machine. He scrolled with the wheel, the bar and the keys, followed links with the mouse and
  with Tab and Enter, went back and forward, searched, changed the language with the help
  open, looked at the pictures with photos at 100% and at 200%, tried a contrast theme, and
  stretched the window over two monitors. He found it very good, and three things. Which of
  them he saw on which of the three is not written down.
  - **The pane was empty while Windows let the window appear,** and the page came after that.
    Measured in the tests' window on a hidden desktop at 125%: the window was shown 31 to 57 ms
    after it was asked for, and its page was painted 118 to 138 ms later, 100 ms of that for
    the wallpaper. The page is drawn before the window is shown now: the window was shown after
    146 to 184 ms, and painted again in 9 to 26 ms, also when it opens maximized. In both ways
    one opening in four took 0.4 to 1 s longer before the window was shown, for a reason that
    was not looked for. The program itself, started five times on a hidden desktop, showed its
    help window 156 to 172 ms after it was asked for.
  - **The contents had large indents after the scale went from 200% to 100%.** The test cannot
    change the scale: it leaves the tree twice its indent, tells the window of a new scale,
    and finds the indent that the window began with, 23 px at 125%
    (`HelpContentsHaveTheIndentOfTheirScaleAfterALargerOne`). The window has had its contents
    since the first help, so this was there with the browser as well.
  - **The letters had steps along their edges at 200%, and looked unusual at 125%.** In a
    paragraph of three lines, drawn by the view, the letters had 17 shades at 100% and at
    125% and 5 at 200%. They have 110, 117 and 127 now, still gray, and as much ink as the same
    lines in headless Edge within half a percent, where they had 2 to 6 percent more. Pictures
    of the lines before, now and in Edge were looked at, enlarged four times.
  After the three changes all the tests ran in Windows Sandbox again: 496 unit tests, 641
  integration tests and 75 smoke tests, none failed and none skipped. Each of the four new
  tests failed without its change. The owner then tried the program again, on Windows 11 and
  on Windows 10, at 100%, 125% and 200%, and found all three gone. He sent a picture of the
  maximized window on Windows 10.
- CI, which runs the tests at 100%, found that every pane of the tests opened 10 px below the
  top of its page there: see [the lessons](lessons.md#the-help-and-its-pages). After the fix
  all the tests ran in Windows Sandbox at 100% and at 125%, with 497 unit tests, 641
  integration tests and 75 smoke tests each time, none failed and none skipped.

### The help for screen readers

*When: 2026-12-19 to 2026-12-24 · Windows: 11 build 26300; Windows Sandbox, build 26100; 10 22H2
· Screen: 100% and 125%; on Windows 10 also 150% · By: the tests, a model and the owner.*

Since 2026-12-19 screen readers get the page of the help as a tree of UI Automation
([decision 0087](decisions/0087-screen-readers-get-the-help-page-as-a-tree-of-ui-automation.md)).
Tried on that day, on Windows 11 build 26300 and in Windows Sandbox, build 26100:

- Unit tests of the tree (`tests/unit/test_help_access.cpp`), and integration tests that ask the
  pane with the real English and German pages on a hidden desktop
  (`tests/integration/test_help_pane_access.cpp`): every part in the order of the page with its
  kind, name, level and place in its list, where each is on the screen and whether it is in the
  pane, the last heading brought into the pane, a link clicked and given the keyboard, Tab
  moving it on, the part under a point of the screen, the page of another language, and a pane
  that is gone. One test reads the page with a client of UI Automation, on another thread,
  through the window of the pane: the document, its name, all its links and a heading by its id.
  All the tests ran in Windows Sandbox at 125% and at 100%: 503 unit tests, 648 integration
  tests and 75 smoke tests each time, none failed and none skipped.
- With the code broken on purpose in 16 places, in three runs, 3 unit tests and all 7 new
  integration tests failed, at least one for every break.

- The owner tried it with Narrator on Windows 11 that day, while the page still called itself a
  document. Narrator went to the windows under the maximized help: it framed an item of a menu,
  and then a thumbnail of the Photo Manager, through the help window. He found it too erratic to
  try more, and sent pictures of both frames.
- A smoke test then started the program on a hidden desktop in Windows Sandbox and read its help
  through UI Automation from the process of the test, as a screen reader does from its own: the
  page had all its 252 parts, each in its place. A document has to give its text, which the
  page did not yet: since then the page is a pane that takes the keyboard
  (`ProgramGivesThePageOfItsHelpToScreenReaders`). That test and the test of the parts failed
  with the document of before. After the change all the tests ran in Windows Sandbox again,
  at 125% and at 100%: 503 unit tests, 648 integration tests and 76 smoke tests each time, none
  failed and none skipped.

- The owner tried Narrator again on Windows 11 with the page as a pane: the frame of Narrator
  stayed on the parts of the page, and he sent a picture of it around the page itself.

Since the same day screen readers read the page as text as well, and the page is a document
again ([decision 0088](decisions/0088-screen-readers-read-the-help-page-as-text.md)). Tried on
that day, on Windows 11 build 26300 and in Windows Sandbox, build 26100:

- Unit tests of the text (`tests/unit/test_help_reading.cpp`): the text, where every unit
  begins, moving as far as the text goes, the lines of a layout, the look of a letter, a letter
  that UTF-16 writes in two, and an empty page. Integration tests of where the lines of a block
  begin and of the letter under a point (`tests/integration/test_help_page_view.cpp`), and of
  the text as a screen reader asks for it (`tests/integration/test_help_pane_access.cpp`): the
  whole text and its look, paragraphs, words and lines as the pane shows them and again in a
  narrower pane, the ends of the text, the visible text, the letter under a point, a link and
  the text around it, the innermost part that holds the text of every part, a search for words
  and for a look, and a page that is gone. The client of UI Automation in the tests, and the
  smoke test from another process, read the text of the page.
- With the code broken on purpose in 17 places, 4 unit tests, 2 tests of the layout, the 5 new
  tests of the pane, the test with the client of UI Automation and the smoke test failed, at
  least one for every break. One break was not caught at first: of a list of one item, whose
  text is that of its item, the list was said to hold the text of the item. The code was
  wrong there, and a test finds it now.
- A layout of the English page took 7.5 to 8.2 ms without a screen reader, the median of 5
  rounds of 20, three times. With the lines of the text read at every layout it took 14.6 to
  16.9 ms. Since they are read when a screen reader asks for the text, it takes 7.2 to 7.5 ms,
  and the first text read after a layout about 6 ms.
- All the tests ran in Windows Sandbox at 125% and at 100%: 510 unit tests, 654 integration
  tests and 76 smoke tests each time, none failed and none skipped.
- The owner tried the reading of Narrator that day: it read the page. When he stopped it with
  Alt and then scrolled the help, the frame of Narrator stayed where it was on the screen, and
  he sent a picture of it.
- A probe in Windows Sandbox did the same, with Narrator in the help and in Microsoft Edge with
  the English page as a web page. In both the frame stayed where it was when the page scrolled,
  and where the page had been before its window was maximized. It stayed also when the help
  raised, after a scroll, three of the events that Narrator listens for on the page (layout
  invalidated, text changed, active text position changed), alone or with the property of the
  bounding rectangle of every part, the scroll position, and the WinEvents of a scroll and of a
  moved place. It is Narrator, and the help leaves it so. Not tried: the event of a moved
  selection, which would move where Narrator reads.

On 2026-12-24 a model tried both on
[Windows 10 22H2](#windows-10-22h2-with-two-monitors), with a portable copy of NVDA 2026.3.3 that
wrote down what it said:

- **NVDA** called the page a document with its title, said the topic that was chosen in the contents
  with its level and its place, the paragraph under the pointer, a heading with its level, a
  picture by what it shows ("graphic, The photo properties window"), and at Tab the paragraph
  and then the link in it.
- **NVDA did not read on.** Asked to read from the cursor to the end, it said the first four or five
  lines and stopped, with the voice eSpeak. At each line it reaches it puts the cursor there with
  `ITextRangeProvider::Select`, which the page refuses with `UIA_E_INVALIDOPERATION`, as [decision
  0088](decisions/0088-screen-readers-read-the-help-page-as-text.md) has it. Its log has that error
  in the function that would ask for the next line. (Since then it reads on: see "NVDA read the
  whole page in one go" below.)
- **NVDA had no key for the next heading** there: its browse mode did not turn on for the page.
- **Narrator** had its frame around the page, and at Tab around the link that got the keyboard, also
  after the page had scrolled to it. What it said was not heard.

Since the same day the page takes the place where a screen reader puts the reader
([decision 0109](decisions/0109-a-screen-reader-puts-the-reader-at-a-place-of-the-help.md)). Tried
then on the same Windows 10 22H2 at 100%, with the same NVDA and the English page in a pane of 446
by 436 pixels:

- **NVDA read the whole page in one go.** Its log had all the 20,084 letters of the page in their
  order, from "Help" to "menu of the Crop Board." and the end of the reading, after one press of
  the key and without an error. The voice was eSpeak at its fastest and at volume 0, and it was
  through in less than half a minute. The page followed to its end.
- **Stopped with Ctrl** three times, NVDA said with its key for the current line the one that its
  voice had reached, and asked to read on again, twice, it went on with that line. After Home it
  began with the first line of the page, and after the wheel with what the pane showed. In one trial
  it broke off by itself after two seconds to announce the taskbar ("Running applications"), and
  went on from there when it was asked. That did not come again in two more trials, and why it came
  is not known.
- **Narrator** had its frame in the same places with the program from before the change: around the
  page, around three links that Tab went to, and at eight moments while it read on, with the page
  scrolled as far.
- 516 unit tests and 80 smoke tests, none failed and none skipped. Of the 695 integration tests one
  failed, `EmojiInACaptionHasItsOwnColorsAndNoBox`, as
  [before on this Windows](#windows-10-22h2-with-two-monitors). The 29 tests of the pane ran at
  125% and at 150%, too, and none failed. There is no Windows Sandbox on that computer.
- With the code broken on purpose in nine places, in two builds, five tests failed, at least one for
  every break.

Not tried: a person who listens to NVDA reading to the end, at a usual speed. A braille display,
which NVDA moves when a program tells it that its cursor has moved: the page tells nothing. What
Narrator reads part by part and of the text, by lines, words and letters and in
its scan mode, and its keys for headings and links, on Windows 11 and on Windows 10. NVDA on
Windows 11. That screen readers are told when Tab takes the keyboard to another link, when the
page changes its language and when its text changes: no test listens for these events.

### The pictures of the help that the program draws

*When: 2026-12-26 to 2026-12-27 · Windows: 11 build 26300; Windows Sandbox of the same build; 10,
build 19045.6466, in English, in VMware · Screen: 100% and 125%; eight scales from 100% to 300% in
the sandbox; two monitors and 100% to 225% on Windows 10; the owner at several scales, not all of
them written down · By: the tests, a model and the owner.*

[Decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md). Tried on
2026-12-26, on Windows 11 build 26300, on the computer that it was written on at 100% and
125%, and in Windows Sandbox of the same build, in sessions that began at each scale. The
owner looked at the help with these pictures on a real desktop the same day: see "On a real
desktop, by the owner" below.

- **Windows that are never shown, before anything was written.** A copy of the tool for the
  pictures sent `WM_PRINT` to windows of the program that it never showed. At 125% the client
  area and the menu bar of all nine windows were the pictures that the tool took of the real
  windows on a hidden desktop, pixel for pixel, but for the tile that is selected in the Photo
  Manager and the line under the field that is typed in, which go with the keyboard. In
  Windows Sandbox a window of a second thread was in the foreground meanwhile, with the
  keyboard and the mouse captured, and was asked every few milliseconds what it still had.
  At 150%, with the focus set in the hidden windows: in each of three runs it lost its active
  title, the keyboard and the capture once, and was not the foreground window in 15 to 17 of
  516 to 537 looks. At 200%, with nothing activated or focused: nothing lost and no look
  elsewhere, in 567 to 595 looks of each of three runs. The program does it the second way.
- **The table of a title bar and of a menu.** The tool as it was took the real pictures in
  sessions that began at 100, 125, 150, 175, 200, 225, 250 and 300%, in the light and the dark
  palette and with a contrast theme, the dark one that Windows 11 turned on when the script
  asked for high contrast, and scripts read the places from them.
- **The drawn pictures against the real ones.** `polarpins_help_shots` of the branch drew the
  13 English pictures in sessions of the same eight scales, three ways each. All 312 have the
  size of the real picture. In the light and the dark palette the title bars differ from the
  real ones in at most 104 pixels by more than 16 of 255 levels, and in none by more than 64:
  the edges of the letters and of the three symbols. The menus differ in none by more than 16.
  The rest of a window is the window itself. With the contrast theme the menus and the windows
  agree but for two things in the title bar. Its text is black here, in the color that Windows
  names for it, and white in the real pictures: the tool gave its windows a color for that text,
  which the program does not. And the three symbols are within a pixel of the real ones. Nobody
  has compared a title bar with that of a window of the program on a real desktop with a
  contrast theme. (Since then a model has, on Windows 10: see "On Windows 10, by a model"
  below.)
- **At 200%, in all 14 languages.** `tools/make_screenshots.ps1 -Scale 200` had the program
  draw the 130 pictures in Windows Sandbox. Their sizes in logical pixels were those of the
  real pictures of 2026-12-26 in twelve languages, and the Korean and the Chinese menus came
  out one pixel narrower. A model looked at the pictures of the Crop Board, the Photo Manager,
  a Japanese, a Chinese and a Korean menu and the Russian Settings window. The six copies for
  the site were made from them: the picture of the menu of the icon differs from the one that
  the site had in no pixel by more than 16 levels.
- **The real help window.** The program was started on a hidden desktop in Windows Sandbox
  at 125%, with a profile of its own and a maximized help, with `--theme=light` and with
  `--theme=dark`, and every one of its 35 topics was opened and a picture of the window taken.
  Each picture of the program is in its place, the taskbar goes on at both sides of the menu
  of the icon in both looks, and in the dark look the windows and the menus in the pictures
  are dark. A model looked at all 70 as small pictures and at four of them closely, and did
  not see that the taskbar of that picture began four pixels above the one beside it: the
  owner did, see "On a real desktop, by the owner" below.
- **How long the help takes.** A program opened the help of the real program on a hidden
  desktop in Windows Sandbox, and then every topic, one after another, each as soon as the
  pane had painted the one before, so that no picture was made ahead. Three times each, the
  program of `main` and that of the branch in turn:

  | | `main` | The branch |
  | --- | --- | --- |
  | The help opens, the first time | 199 to 231 ms | 162 to 217 ms |
  | All 35 topics, each for the first time, at 125% | 425 to 624 ms | 1151 to 1428 ms |
  | The topic that takes longest, at 125% | 100 to 155 ms | 283 to 314 ms |
  | All 35 topics once more, at 125% | 67 to 87 ms | 51 to 89 ms |
  | All 35 topics, each for the first time, at 200% | 379 to 442 ms | 1026 to 1338 ms |
  | The topic that takes longest, at 200% | 120 to 170 ms | 180 to 219 ms |
  | Private memory with every topic shown, at 125% | 66 to 68 MB | 70 to 73 MB |
  | The same at 200% | 90 to 92 MB | 91 to 99 MB |
  | Private memory five seconds after the help has closed | 10.3 to 11.9 MB | 12.0 to 14.2 MB, once 16.8 MB |

  So the help opens as fast as before, a topic that was shown before comes as fast, and the
  13 pictures together take 0.7 s longer the first time, in the sandbox: 50 to 60 ms each, and
  a topic with a window in it 0.2 to 0.3 s where it took 0.1 to 0.2 s. A page that rests makes
  the pictures near it ahead, as it read them ahead before, so a reader who scrolls waits for
  none of this, and one who jumps to a topic far away waits once. About 2 MB more stay with
  the program after the help has closed, the same after one opening and after three: what
  they are was not looked for. A second opening of the help took about 2.2 s in both, as a
  window on a new thread does on a hidden desktop.

  On the computer itself, at 100%, the tool drew a menu in 3 ms, the menu of the icon on its
  taskbar in 16 ms, a window in 37 to 57 ms and the four photos on the desktop in 57 to 60 ms:
  385 ms for all 13. Up to a third of the time of a window was its shadow, until that was made
  for a small window and drawn out: for 80 windows of every size and scale, 0.6 s where it
  took 3.1 s, with no pixel changed. In the sandbox the topics came only a tenth sooner for
  it. What is left is mostly making the window and its controls.
- **The tests** run in Windows Sandbox at 125%: 567 unit tests, 773 integration tests and 83
  smoke tests passed, none was skipped. They have every picture drawn in both palettes, with a
  window of their own in the foreground that counts what it loses, and with Windows telling
  of every window that is shown: none was. With the code broken on purpose in nine places,
  among them a window that is shown after all, a title bar with another symbol, a menu
  without its mark, and a page that names a picture which is not drawn, every test that is
  about the place failed.
- **On a real desktop, by the owner,** on Windows 11 at several display scales, on
  2026-12-26. Everything was as it should be but the taskbar under the menu of the notification
  icon at 125%, 175% and 225%: in the picture it began a few pixels above the taskbar that the
  page draws on at both sides. The picture ended with rows of nothing, which made its size
  whole in logical pixels, and the page measured its taskbar from the bottom of the box, which
  is not at a whole pixel at these scales. The rows of nothing are above the picture now, and
  the page measures from the last row of the picture. Pictures of the real help window, taken
  as in the item above at 125, 150, 175, 225 and 250% in both looks, were measured by a
  script: the two taskbars begin in the same row, with the wallpaper right above it, where
  the program of before had a step of four pixels at 125%. The owner looked again, and it was
  right. The three tests about it each failed with the old code. He did not say which scales
  he looked at besides the three, nor in which languages and looks.
- **On Windows 10, by a model,** on 2026-12-26, on the desktop of
  [the computer with two monitors](#windows-10-22h2-with-two-monitors): build 19045.6466 in
  English, in VMware, at 125% and 100%. Three faults were found and fixed. Each has a test that
  failed with the old code. The second one was there on Windows 11 as well, by what the code did,
  and whether the third was has not been tried:
  - The network and the volume on the taskbar under the menu of the icon were two empty boxes.
    They were written in Segoe Fluent Icons, a font that Windows 10 does not have.
  - With a light contrast theme ("High Contrast White") the icon of the program on that taskbar
    was white on white.
  - With a contrast theme the strip below the selected tiles, under "Working with several
    photos", was white on a black list and black on a white one.

  With them fixed, in the real help window:
  - Every topic with a picture was opened in English in the dark look, that of the icon also in
    the light one, and those of the Photo Manager and of the icon in Japanese. The first of the
    two was opened in Russian, too, in a window whose text is narrower than the picture.
    `polarpins_help_shots` drew all 130 pictures light and dark, and the model looked at every
    scene with a text in all 14 languages, each in one of the two looks: no text was cut, and
    Japanese, Chinese and Korean had their letters.
  - Windows was changed from dark to light and back and to a contrast theme while the help was
    open: its pictures were drawn again in the new colors each time. The 13 English pictures were
    looked at in "High Contrast Black" and "High Contrast White", and three of them in "High
    Contrast #1" and "#2". In "High Contrast Black" the title bar of the picture has the colors
    of the real one beside it, 55, 0, 110 with white letters.
  - The scale of the main monitor was changed from 100% to 225% in its six steps while the topic
    of the icon was open. A script measured pictures of the window: the taskbar of the picture
    and the one beside it begin in the same row at every scale.
  - The help was put on the second monitor, at 100, 150 and 175% beside the first one at 125%, by
    a program and not with the mouse, and back: the taskbars met there as well, and the window
    that came back was the same as before, pixel for pixel.
  - The tool drew a menu in 10 to 12 ms, a window in 95 to 141 ms and the four photos in 122 to
    125 ms, in three runs with nothing else to do. While two copies of it drew all the languages
    at the same time, a window took up to 0.8 s.

  The tests passed there at 125%: 567 unit tests, 776 integration tests and 83 smoke tests, none
  of them skipped. They ran in parts side by side, as
  [the lessons](lessons.md#real-windows-on-a-hidden-desktop) say. Those with "Help" or "Picture"
  in their names ran at 100, 175 and 225% too, where two tests failed at first,
  `HelpPaneReadiesThePicturesNearItWhileThePageRests` from 150% on and
  `HelpPaneGivesAPictureOfTheProgramItsOwnSizeAndStaysWhereItIs` at 225%: their pane of 800 pixels
  was too low there for a picture to be as near as they expect. The program was right, and their
  pane has a size in logical pixels now. Both pass at all six scales.

  Seen beside it, and not in the pictures: Windows was changed from dark to light while the help
  was the active window, and its own title bar stayed black until another window was active. It
  has been fixed since, see [the dark palette](#the-dark-palette).
- **On Windows 10, by the owner,** on the same computer and day, in the dark look. He found three
  faults, and a model saw the same on the screen and fixed them:
  - The round corners of a menu were darker than its sides: 0.83 to 0.86 of the light of a side, as
    a test measures it, and the corners of the windows 0.83 to 0.95. The line that a menu draws
    itself was square, and the corner cut it off. Both are within 3% of the sides now.
  - At 175% and 200% a light line lay between the menu bar and the tools, in the pictures and in
    the windows themselves, in these at 200% only once they had lost the keyboard and got it back.
  - At 200% the same line lay under the title bar of the dialogs in the pictures.

  The model saw the same with a program that was started at 125%, and the scale changed while it
  ran. [The lessons](lessons.md#dwm-themes-and-contrast) have where Windows 10 draws that line
  then. A script started the program at each of the six scales from 100% to 225% and changed it to
  each of the six, in the dark look: with the fix, no light pixel was left in the rows around the
  line, from end to end, nor at the ends of the menu bar, in any of the 36 pairs. The first fix,
  which looked for the line in the last column alone, had left it in two of them. In the light look
  the same row was dark, and in the pictures of a light contrast theme black, which the owner had
  not written of: both are fixed, too. The windows and the pictures of the Photo Manager in them
  were looked at in the dark and the light look and in "High Contrast White", at 175% and at 200%.
  All the tests passed: 568 unit, 779 integration and 83 smoke tests.
- **A page that is scrolled without a rest,** on 2026-12-27. The owner had seen the page stand
  still for a moment before a picture when he scrolled it: the program drew each picture on the
  thread of the help when the page came to it, and got those near the page ready only while it
  rested. They are made on another thread now, while the page moves
  ([decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md)). A probe that
  was not kept then, and is `tools/probe_in_sandbox.ps1 -Probe help-scroll` since 2027-01,
  opened the help of the real program, maximized, on a hidden desktop in Windows
  Sandbox, turned the wheel a notch every 50 ms from the beginning of the page to its end, back
  and down again, and asked the thread of the pane for an answer every few milliseconds
  ([the lessons](lessons.md#the-help-and-its-pages) say how). What counts is the first time
  down, when no picture has been shown yet. Two runs each, the program of before and the
  changed one in turn in one session, with the answers that took over 20 ms:

  | The first time down the page | Before: how many | over 40 ms | the longest | all together | Now: how many | over 40 ms | the longest | all together |
  | --- | --- | --- | --- | --- | --- | --- | --- | --- |
  | At 125%, the wheel 0.3 s after the help was there | 11 | 6 | 174 to 183 ms | 0.63 to 0.64 s | 1 to 2 | 0 | 22 to 24 ms | 22 to 45 ms |
  | At 125%, after 3 s | 10 to 12 | 6 to 7 | 181 ms, once 483 ms | 0.55 to 1.06 s | 2 to 3 | 0 | 22 to 26 ms | 43 to 73 ms |
  | At 125%, 0.3 s after, a notch every 25 ms | 10 to 11 | 6 to 8 | 163 to 167 ms | 0.61 to 0.70 s | 0 to 1 | 0 | 25 ms | 0 to 25 ms |
  | At 125%, the wheel at once | 11 to 14 | 7 to 8 | 195 ms, once 439 ms | 0.85 to 1.31 s | 2 to 4 | 1 | 91 to 93 ms | 0.12 to 0.17 s |
  | At 200%, 0.3 s after | 10 to 12 | 8 to 10 | 165 to 174 ms | 0.82 to 0.83 s | 0 | 0 | none | 0 |
  | At 200%, after 3 s | 11 | 9 to 10 | 167 to 176 ms | 0.85 to 0.86 s | 0 | 0 | none | 0 |

  The second and the third time over the page, with every picture shown before, no answer
  took over 26 ms in either program.

  Not counted anywhere above: the first steps of a scroll after a rest, within a notch of
  where the page stood, which took up to 0.5 s now and then in both programs, at the
  beginning of the page or at its end, where no picture is. A copy of the program that wrote
  down where its long messages spent their time, made for these runs alone, told what they
  were: Windows itself, drawing to the screen. Copying the finished page to the window
  (`BitBlt`) took 0.47 to 0.49 s three times in six runs, after the page had been drawn in
  13 to 17 ms, and `SetScrollInfo`, in which Windows draws the scroll bar, 0.07 to 0.32 s.
  Nobody has said that a real desktop has this: the desktop of the probe is a hidden one in
  a session of Remote Desktop. The title of a window that cannot come to the foreground
  flashed there as well, half a second a turn, and the probe stops that.

  What is left with the changed program: at 125% a drawing takes 15 to 17 ms there, and one
  that takes a picture and lays the page out for its size 20 to 26 ms. At 200% the pictures
  have the sizes that the pages say, nothing is laid out again, and the longest answer of a
  whole pass was 16 to 19 ms. A wheel that is turned in
  the moment in which the help appears still finds the second picture of the page not made,
  once, with 0.09 s: the page waits for the rest of it, while a thread that has just begun
  draws its first pictures more slowly. The pane was 2179 by 1245 pixels at 125% and 1950 by 1130 at 200%. On the
  way to this, the wallpaper under a picture had still cost 0.4 to 0.5 s there once or twice
  in a page, and the second picture 0.1 s while the thread was busy with the wallpaper under
  the first.

  With eight openings of the help in a row, each with every topic opened twice, the changed
  program held what the one before held: 68 to 78 MB of private memory with every topic
  shown, 393 to 396 handles, 64 GDI objects and 43 to 44 windows and menus after each closing,
  in both. With the help open it has three handles more. Opening all 35 topics one after
  another for the first time took 0.8 to 1.3 s where it took 1.2 to 2.2 s. Pictures of the
  help window at each of its 35 topics, light and dark at 125%, were taken with both programs:
  64 of the 70 are the same pixel for pixel, and the other six differ in the title bar of the
  help window alone, which flashes on a hidden desktop.
  The tests ran in Windows Sandbox at 125%: 568 unit tests, 793 integration tests and 83 smoke
  tests passed, none was skipped. Each of the new tests failed with the code broken in the
  place that it is about, in 14 places.
  The owner tried the changed program on a real desktop the same day, where he had seen the
  waits: the page scrolled as it should. He did not say at which scale or on which Windows,
  nor how he scrolled it. Not tried: a computer with one processor, and a touch screen.
- **The edges of the pictures.** On 2026-12-27 the owner saw a dark line along the sides of
  some of the pictures, which ended before the round corners. In his pictures of the help at
  125% it was 10, 21, 67, the color that lies under the wallpaper, which ended one logical pixel
  before the box: the pages had a border there that only a contrast theme showed, and the program
  had kept its place. In a help window of 640 logical pixels in Windows Sandbox, the wallpaper under a
  tall photo also ended below the top of the box. Pictures of the window before and after the
  change, at every topic in the light look at 125%, 1946 and 800 pixels wide: in nine topics from
  the start of the pictures, no line of that color is left. The owner looked at 100%, 125% and
  200%, and all was well.
- **The taskbar in the dark look.** On that day he saw that the picture with the taskbar had no
  lower edge there: the taskbar had the color of the sheet, and so had the ground of the pieces of
  the Photo Manager. In a picture of the help at 125% in Windows Sandbox, the new color is apart
  from the sheet in both, and the taskbar has no step beside the picture. The owner looked at the
  help again on Windows 11 and found it well. He did not say at which scales.

Not tried: see [the roadmap](roadmap.md#the-help).

### The help on the desktop

*When: 2026-12-04, and on or after 2026-12-05 · Windows: not written down · Screen: 125%; panes from
200 to 2545 px wide in headless Edge · By: a model and the owner.*

[Decision 0018](decisions/0018-the-help-stands-on-the-desktop.md), and
[decision 0025](decisions/0025-the-text-of-the-help-stays-in-the-middle.md) for a wide pane. On
2026-12-04, with the pictures beside the text of a wide pane, its pages were looked at in headless
Edge and in the real help window on a hidden desktop at 125%, and the owner tried the help on the
real desktop, also in a maximized window with a light and a dark contrast theme of Windows. On
2026-12-05 the text moved to the middle of a wide pane. Since then:

- Both pages were measured in headless Edge, the English one in panes of 16 widths from 200 to
  2545 px: no page is wider than its pane, every picture is loaded, the sheet has the same
  room at both sides, and from 863 px the pictures are as large as they were made. Every topic
  opens with the text of its heading 22 to 24 px below the top, which is where `main` opened
  it at 447, 759, 900 and 1759 px. At 447 and 759 px every number is that of `main`.
- The program was started on a hidden desktop at 125%, and pictures of its real help window
  were taken: maximized, with a pane of 1759 px, in Russian, at the start and at five topics,
  and as it opens, with a pane of about 447 px, in English.
- In Edge with `--force-high-contrast` a wide pane shows the text in the middle of a plain
  page. Without it, the search marks a key in the sheet and brings it into view.
- The owner tried the help in the program on the real desktop and found it good.

## Fonts and captions

### The list of fonts with thousands of them

*When: 2026-12-12 · Windows: 11 build 26300; Windows Sandbox, Windows 11 build 26100; a Windows 10
in VMware · Screen: the owner at 125% on Windows 11 and at 100% on Windows 10 · By: the tests, a
model and the owner.*

The properties of a photo list the fonts whenever they open, on the thread of the windows. Since
2026-12-12 `win::ListFontFaces` takes what DirectWrite keeps about all fonts
(`IDWriteFactory3::GetSystemFontSet`) and no longer asks for each font by itself, for which
DirectWrite opened its file. Tried on that day:

- On the computer, Windows 11 build 26300, with the fonts of Windows and those of Windows
  Terminal: 132 names for GDI, 260 faces, 79 lines in the list. The old and the new list in turns, five
  processes of each: 7 to 9 ms for the first list of a process and 0.9 ms for a later one
  before, 2 to 5.5 ms and 1.6 ms now. The properties, on a hidden desktop: 13.5 to 14.6 ms
  before and 13.2 to 15 ms now, and the first time in a process 19 to 27 ms before and 22 to
  32 ms now. So a computer like this one gains nothing. A later list takes 0.7 ms more, for
  asking GDI about the faces of every name. Once in 15 processes the first opening took
  540 ms with the new list. Why is not known, and it did not come again.
- With 5000 font files added for the measuring program alone (`AddFontResourceExW` with
  `FR_PRIVATE`; 1250 families of four faces, copies of JetBrains Mono under other names):
  GDI lists them in 6 to 9 ms, 1382 names in all, the families are made in 2 ms and the
  list is filled in 9 ms. The properties opened in 35 ms. DirectWrite does not see such
  fonts, so that says nothing about its part.
- In Windows Sandbox, Windows 11 build 26100, without a window and as System, with the same
  fonts installed there. The first list of a process and a later one, in milliseconds:

  | Fonts installed besides those of Windows | Before | Now |
  | --- | --- | --- |
  | None | 5 and 1.1 to 1.3 | 2.9 to 3.6 and 1.6 |
  | 1000 | 252 to 265 and 3.5 to 3.7 | 20 to 21 and 5.7 to 5.9 |
  | 2500 | 476 to 538 and 361 to 435 | 51 to 55 and 14 to 21 |
  | 5000 | 834 to 906 and 699 to 753 | 98 to 109 and 25 to 59 |

  Three processes of the new list and two of the old one at each step, and the later
  list is the median of a process. For the old list of a process DirectWrite opened 1062
  font files with 1000 fonts, 2558 with 2500 and 5057 with 5000, and for the new one none.
  Two first lists are left out of the table. Without more fonts, the first process of
  all that asked for the old list took 176 ms. And at the last step, the first process
  after the fonts were installed took 0.8 and 0.9 s with the new list, in two runs of the
  sandbox, and 2.1 s with the old one.
- The tests of the list ran in that sandbox at every step, and passed:
  `FontFacesAreWhatEveryFontSaysOfItself`, which compares the list with what every font
  says when DirectWrite is asked for it by itself, 5236 faces at the last step,
  `ListingTheFontsOpensNoneOfTheirFiles` and `FontWeightsAreFacesThatTheSystemHas`.
- With the old list put back, `ListingTheFontsOpensNoneOfTheirFiles` failed on the
  computer: the four files of Cascadia Code and Cascadia Mono, which Windows Terminal
  brings, were opened 24 times. With every face asking for its own weight, with the names
  not cut as GDI cuts them, and with the faces that the set has twice left in, each on
  purpose, the tests failed.
- The owner tried the build of the branch on that day, on Windows 11 at 125% and on a
  Windows 10 in VMware at 100%. He opened the properties of a photo, the list of fonts and
  the weights of Candara, and found the fonts shown well. His pictures show Light, Regular
  and Bold for Candara on both, a caption in Candara Light, and no line of its own for a
  weight in the list, so the set of fonts answers on that Windows 10 as well. On Windows 11
  he noticed no delay. On the Windows 10 the list of fonts opened after a small delay, and
  when he scrolled it for the first time its lines did not come at once.

### The open list of fonts

*When: 2026-12-12 to 2026-12-13 · Windows: 11 build 26300, on a laptop and on a desktop computer; 10
22H2 in VMware · Screen: 125% on Windows 11, and 200% there for the owner; 100% on Windows 10 · By:
a model and the owner.*

It shows each name in its own font, thirty lines at a time, and `DrawTextW` took milliseconds for
every font that the program had not written in before. Since 2026-12-13 a name is written letter
after letter as its font has them, without kerning and ligatures, unless it needs more than that
([decision 0053](decisions/0053-the-names-in-the-lists-of-fonts-are-written-letter-after-letter.md)).
Tried:

- On 2026-12-12 a measuring program, which is not in the repository, wrote the names of the
  installed fonts into a list like that of the program in five ways, each in five processes
  of its own, on a hidden desktop and on the screen, which gave the same numbers. The owner
  ran it on a laptop with Windows 11 build 26300 through Remote Desktop at 125%, with 79
  fonts and the effects of Windows off, on a desktop computer with the same Windows at 125%,
  203 fonts and the effects on, and in a Windows 10 22H2 in VMware on that computer at 100%,
  with 71 fonts and the effects on. No process of the 150 lost its list. In milliseconds, on
  the screen, for the three computers in that order:

  | | As it was | As it is, with a flag that the program does not use | All lines in one font |
  | --- | --- | --- | --- |
  | The list opens for the first time | 95, 267, 631 | 21, 209, 309 | 13, 203, 226 |
  | The first page down | 75, 387, 701 | 33, 340, 467 | 10, 325, 389 |
  | A page of fonts shown before | 28, 37, 109 | 10, 39, 62 | 10, 17, 51 |

  The last column is what Windows itself takes. Where its effects are on, it slides a list
  open in 0.2 s and scrolls the first page for 0.33 to 0.39 s. That is half of the delay
  that the owner had seen on that Windows 10, where the list opened late and its lines came
  late at the first scrolling. The flag is `ETO_IGNORELANGUAGE`, which saved 0.2 ms for a
  font new to the process on the laptop and 0.7 ms on that Windows 10.
- The names looked different from before for 14, 17 and 8 fonts on the three computers:
  wider by a pixel or two between some letters, and Segoe Script less joined. The pictures
  of all other names were the same to the pixel. That was with the flag. Without it, as the
  program writes, the laptop gave the same 14 names, and the other two were not asked.
- On 2026-12-13 the program itself, on the laptop, on a hidden desktop, the old and the new
  one in turns and six processes of each: the list of the properties opened for the first
  time in 18 to 25 ms in place of 92 to 115, its next page came in 33 to 38 ms, and once
  54, in place of 70 to 78, and the last page in 22 to 31 ms, and once 43, in place of 74
  to 82. Opened again, it took 13 to 17 ms either way.
- On 2026-12-13 the owner opened and scrolled the list of the program itself on the real
  desktops of the three computers. On both with Windows 11 it opened and scrolled at once.
  On that Windows 10 there was still a small delay before the list slid open, and at the
  first scrolling its lines did not come at once. By the numbers above, most of what is
  left there is Windows itself and the measuring of the letters, and he found it not worth
  more work, the more so in a virtual machine. At 200% on Windows 11 the names stood well,
  and the list came through a change of the scale.

Known: the letters of every line are measured so that none is cut, with `GetGlyphOutlineW` for each
letter. That took 25 ms for the whole list on the laptop, about 100 ms on the desktop computer and
117 ms on that Windows 10, in every way that was measured, and on that Windows 10 it is most of what
a page of fonts shown before takes. On the desktop computer, with its 203 fonts, choosing a font and
asking for its measures took 0.25 ms every time, against 0.01 ms on the other two, and why is not
known. The names of fonts that lack letters of them, two or three fonts of icons on each computer,
are written by `DrawTextW` as before. With copies of JetBrains Mono under 1250 names the old list
took 350 ms to open and 370 to 590 ms a page; the new one was not measured with them.

### The names of fonts in the field of the font list

*When: 2026-12-08 · Windows: 10 22H2; 11 build 26300; Windows Sandbox, Windows 11 build 26100
· Screen: 125% on Windows 11; 100% and 200% in the sandbox; 100% in the owner's picture of Windows
10 · By: the tests, a model and the owner.*

On 2026-12-08 the owner saw on Windows 10 22H2 that the field in the properties of a photo cut the
names of some fonts at the bottom, at every scale. Each name is in its own font, and the field put
the cell of that font in its middle, which in fonts such as Segoe Print is higher than the field.
Since then a name stands where it stood unless its letters would be cut, and then moves only as far
as they need. The tests compare, for every installed font, the rows of ink of its name in the field
with those of the same name drawn where nothing cuts it: at 125% on Windows 11 build 26300, and in
Windows Sandbox (Windows 11 build 26100) at 100% and 200%, with the session connected and
disconnected. Of twelve fonts pictured at 125% before and after the change, Segoe Print and Sans
Serif Collection were whole after it, Cascadia Code stood one row higher, and nine did not move by a
pixel. On the same day the owner chose fonts in that field on the same Windows 10 and found every
name whole; his picture shows Segoe Print at 100%.

### Captions laid out by DirectWrite, with emoji in their colors

*When: 2026-12-07 to 2026-12-08 · Windows: 11 in English (en-US); Windows Sandbox; 10 22H2 · Screen:
125%; 200% for a bench and for the pictures of the help; 100% on Windows 10 · By: the tests, a model
and the owner.*

[Decision 0037](decisions/0037-captions-are-laid-out-by-directwrite.md). On 2026-12-07, on a Windows
11 in English (`en-US`):

- The integration tests drew captions on a hidden desktop at 125%. A red heart with the sign
  that asks for its color came out red, without a box, and a smiling face beyond the first
  65,536 code points came out yellow: both tests failed with the code before. A letter with a
  separate accent came out as the composed letter, pixel for pixel, which failed before the
  text was composed. A caption that ends in half of a pair of code units was drawn. A light
  face made bold was thicker than the light face and much thinner than the real bold one, and
  underlining and striking out crossed the whole caption: these failed when the code was
  broken on purpose. The tests of the core cut long captions between whole emoji, flags and
  letters with their marks.
- On the same day the owner tried a build of the first version on the real desktop: a heart, a check
  mark and a fire came out in their colors. He compared a caption with the one that GDI+ drew and
  found GDI+ a little blacker. A bench showed that the letters were the same, pixel for pixel, in
  three fonts, and that GDI+ set them 3% further apart. On 2026-12-08 the captions got the places of
  GDI+, see the decision. (Since then, on the same day, they stand where their font puts them,
  without the room that GDI+ gave them: see [the letters of a caption where its font puts
  them](#the-letters-of-a-caption-where-its-font-puts-them).) A test now compares the outlines with
  those of GDI+: Latin letters in Trebuchet MS and Arial, a mark, Arabic and Hebrew with their vowel
  marks, an underline and a line through. All but the mark were seen to fail before the change that
  they test, and the places of Thai and Devanagari matched on a bench.
- A bench drew 15 captions under a photo of 267 logical pixels at 125%, with the code before
  and after, and the model looked at them side by side: Latin, Cyrillic, Japanese, Chinese,
  Korean, Arabic, Hebrew and Thai letters, five fonts with bold, italic and underlining, and
  emoji. What changed is under the consequences of the decision. Another bench showed a family,
  skin tones and a flag, and the time to draw a photo at 125% and 200%.
- The pictures of the help were made again in Windows Sandbox at 200%, see the decision: two
  of them changed.

On 2026-12-08 the owner saw a heart, a check mark, a fire, eyes, a framed picture and a tree in
captions on Windows 10 22H2 at 100%, in their colors, see
[Windows 10 before version 22H2](#windows-10-before-version-22h2).

### The letters of a caption where its font puts them

*When: 2026-12-08 · Windows: 11 in English (en-US); Windows Sandbox · Screen: 125%; 200% for the
pictures of the help · By: the tests, a model and the owner.*

[Decision 0039](decisions/0039-the-letters-of-a-caption-stand-where-its-font-puts-them.md). On
2026-12-08, on a Windows 11 in English (`en-US`) at 125%:

- The owner showed three photos on the real desktop, with captions in Ink Free and Segoe UI,
  whose letters seemed to stand a little unnaturally. A bench drew the same captions with the
  renderer of the program, and the widths of their letters and the gaps between them were
  those of his screenshot. It laid out five texts in ten fonts with DirectWrite: in every one
  the program had put the letters where the font does, times 1.03, with the kerning of the
  font. Microsoft Edge gave the 128 letters of four texts in four fonts the widths of the
  font, to a thousandth of the font size.
- A test compares the outlines of a caption with those that GDI+ lays out in its typographic
  format: Latin and Cyrillic letters in Trebuchet MS and Arial, a mark, Arabic and Hebrew with
  their vowel marks, an underline and a line through. Every one of its thirteen captions
  failed with the code before.
- The model looked at five captions drawn both ways, three times enlarged and in their real
  size, at 125%: in Ink Free, Segoe UI and Trebuchet MS, one with three emoji. The owner chose
  the places of the font from that sheet.
- The pictures of the help were made again in Windows Sandbox at 200%. The 16 that show a
  caption changed, and the model looked at two of them, one with a caption in Russian. The
  other 114 came out as they were.

- On the same day the owner tried a build with the change on the real desktop and found that
  the text of the captions looks fine. Which captions he looked at is not written down.

## Languages

### Room for the texts of other languages than English and Russian

*When: 2026-12-06 to 2026-12-07 · Windows: not written down · Screen: 100% and 125% for the tests;
200% for the pictures of the help · By: the tests, a model and the owner.*

[Decision 0028](decisions/0028-windows-take-their-widths-from-their-texts.md).
[The ten translations of the interface](#the-ten-translations-of-the-interface) says what was tried
with the translations that came after it. On 2026-12-06 the tests opened the message windows, the
question before deleting, the properties of a photo and of the default style, the color chooser, the
options and the progress window on a hidden desktop at 100%, in a made-up language with every text
made longer and in Russian, and changed the language while they were open. No label, push button or
check box was cut, covered or outside its window. With `Font=Courier New` in the language, a message
window, the Photo Manager with its toolbar and its list, and the progress window had that font, and
the font of Windows again after the language was changed back. Pictures of the windows and menus in
the made-up language were looked at, also with `Font=Yu Gothic UI`: the properties, the default
style, the options, the Crop Board and the Photo Manager with its status bar. The 22 pictures of the
help's tool in English and in Russian are the same pixel for pixel as from the code before. On the
same day the owner looked at the windows and the dialogs of the program on the real desktop, in
English and in Russian, and found them good. On 2026-12-07 the lists of the language, the mouse
wheel and the grid in the options were made as wide as each other. At 125% the tests opened the
options in the made-up language and in every built-in one: the three lists begin at one line, and
each has room for every line of its own. The 14 pictures of the options for the help were made again
at 200%, and the model looked at five of them. The owner opened the options of a build of that
change on the real desktop and found them good.

### The ten translations of the interface

*When: 2026-12-06 to 2026-12-07, and 2026-12-28 for the Ukrainian texts · Windows: 11 in English
(en-US) · Screen: 125% · By: the tests, a model and the owner.*

[Decision 0031](decisions/0031-ten-more-languages-of-the-interface.md): Chinese (Simplified),
French, German, Italian, Japanese, Korean, Portuguese as in Brazil and as in Portugal, Spanish and
Ukrainian. **An AI model wrote them, and no native speaker has read any of them but the Ukrainian
one, which the owner read on 2026-12-28.** A word may be wrong, unusual or too formal, and nobody
here would see it. On 2026-12-06, on a Windows 11 in English (`en-US`) at 125%:

- The tests compared every text of each file with `strings.inc`: none is missing or unknown,
  and each has the placeholders and the number of keyboard letters of the English one. A
  script that is not in the repository found no letter twice in one menu. On 2026-12-07 the
  tests began to walk the real menu bars of the three windows in every language: none of the
  ten has a letter twice in one level of a menu. Russian had two such pairs in the "Photo"
  menu of the Photo Manager, and English one, with the item that returns a lost photo to the
  screen; they were given other letters. The owner then pressed the new letters on a keyboard
  in a build of that change, in Russian and in English, with a lost photo selected so that
  "Return to screen" was there: each chose its item.
- The tests opened the message windows, the question before deleting, the properties of a
  photo and of the default style, the color chooser, the options and the progress window in
  each language. No label, push button or check box was cut, covered or outside its window.
- The catalog was asked for 33 names that Windows has for languages, such as `de-AT`,
  `pt-AO`, `zh-Hans-CN` and `zh-TW`. Each got its file, and Traditional Chinese got English.
- The model looked at pictures of nine windows and menus in each language, made on a hidden
  desktop: the menu of the icon, the menu of a photo, the properties, the default style, the
  options, the Crop Board and the Photo Manager. Nothing was cut in a toolbar, a status bar or
  a menu, and the Crop Board was wider where its toolbar is longer, as in Spanish.
- Japanese, Chinese and Korean were pictured with and without a font of their own, which is
  how the fonts of decision 0031 were chosen.
- The installer was compiled with its twelve languages. Its pages were looked at on 2026-12-07, see
  [Setup in the twelve languages](#setup-in-the-twelve-languages).
- The owner started the program on the real desktop and looked at it, in Japanese, Chinese and
  Korean at least, and changed the language while it ran. He found the windows right, and two things
  about the fonts of the menus and of the list of the Photo Manager, which are under
  [Known limits](roadmap.md#known-limits). A script then drew every letter of the menus as Windows
  draws a menu, at the sizes of five display scales, and counted its colors: two mean a letter that
  is not smoothed. After that Korean got its font, for the Japanese captions in its list. The same
  count found them smoothed in that font, and the nine pictures of the Korean windows were made
  again. The owner then looked at the real list again and found the captions better: in his two
  screenshots they have 2 colors before and 50 after.

### The help in the ten new languages

*When: 2026-12-07, and 2026-12-28 for the Ukrainian page · Windows: 11 in English (en-US); Windows
Sandbox · Screen: 100%; 200% for the pictures made in the sandbox; "another display scale" of the
owner, which is not named · By: the tests, a model and the owner.*

[Decision 0032](decisions/0032-the-help-in-every-language-of-the-interface.md). **An AI model wrote
the pages, and no native speaker has read any of them but the Ukrainian one, which the owner read on
2026-12-28.** On 2026-12-07, on a Windows 11 in English (`en-US`):

- The tests compared each page with the English one: the same topics, anchors, links and
  pictures, each picture in the language of its page and built into the program. They found
  on every page the names of more than sixty menus, buttons and options that the English page
  quotes, as the language file of the page has them, and the `lang` of every page among the
  names that its language file gives for Windows. Each of the three new tests was seen to
  fail once: with a page without its signature, with a wrong `lang`, and with one name that
  the language file does not have.
- The 112 pictures were made in Windows Sandbox at 200%, and the model looked at each of
  the nine windows and menus in the twelve languages side by side. No text was cut or
  covered. The first run had rows of empty boxes for the Japanese and Chinese menus, and
  the Japanese caption of the sample in the default style window was tiny: the sandbox
  lacks two lists of fonts, see [lessons.md](lessons.md#windows-sandbox-and-remote-desktop).
  Three later runs gave the same files, but for that sample in Japanese, Chinese and Korean,
  which changed with each list that the sandbox got. With both, the three captions are the
  same as in pictures made on the computer at 100%.
- The headings of the Japanese, Chinese and Korean pages were looked at in headless Edge,
  before and after they got the font of the text.
- The program was started on a hidden desktop at 100%, with a profile of its own, in
  Japanese, Chinese, German and Korean, and pictures of its real help window were taken: the
  cover and a few topics of each. The list of topics, the text and the pictures were those of
  the language. Two small things were seen. In German, the longest title in the list of
  topics, the one about applying and discarding changes, is cut at the width of the list, as
  any title that long would be. On the Chinese page the quotation marks around a name are
  narrow, from a Latin font.
- On the same day the owner opened the help of a build of this change on the real desktop. The
  search found a Japanese word, also inside a longer one, and a Chinese phrase, and marked them on
  the page. In a light and in a dark contrast theme the Chinese page and its marked text looked
  right to him. So did the help at another display scale: his screenshot of it shows the German
  page. He then went through the pages of the other languages, most of which he does not read, and
  named two things. In the Korean pictures some letters run together a little at 100% and 125%: see
  [Known limits](roadmap.md#known-limits). The French page has a space after an opening quotation
  mark and before a closing one. That is how French is written, and how the French language file has
  its messages.

### Setup in the twelve languages

*When: 2026-12-07 · Windows: Windows Sandbox, Windows 11 build 26100, in English (en-US) · Screen:
100% and 125% in the light theme, 200% in the dark one · By: a model.*

[Decision 0031](decisions/0031-ten-more-languages-of-the-interface.md). **An AI model wrote the four
texts of Polar Pins in `polarpins.iss`, and no native speaker has read them;** the other texts are
those of Inno Setup 7.1.0. On 2026-12-07 a script that is not in the repository went through Setup
and the uninstaller in each language, with `/LANG=`, in Windows Sandbox (Windows 11 build 26100 in
English, `en-US`, with the lists of fonts of the computer), at 100% and at 125% in the light theme
and at 200% in the dark one. It took a picture of every page and message: the language dialog with
its list, the license with `NOTICE.txt`, the question before leaving, the folder, Ready to Install,
Preparing to Install with the text about the running program (another process held the mutex of the
program), the last page, and in the uninstaller the same text, the question, the progress window and
the last message. In each language Setup installed the program, started it from the last page, and
the uninstaller removed the folder. The model looked at every picture:

- The four texts are in their places in every language, and no text is cut, covered or made
  of empty boxes. No English text is among the translated ones, but for one thing: in the
  light theme the message boxes are those of Windows, and their buttons, such as Yes and No,
  were in English in every language. In the dark theme Inno Setup draws them itself, in the
  language of Setup.
- On this Windows, which has no Meiryo UI, the Japanese text and most Chinese characters came
  from MS UI Gothic, which is not smoothed at 100%. At 125% some Japanese words had gaps where
  their letters came from two fonts, and in Chinese the characters of one word came from two
  fonts at every scale, with a gap in a heading. So `[LangOptions]` now names Yu Gothic UI for
  Japanese and Microsoft YaHei UI for Chinese, as the language files of the program do
  ([decision 0034](decisions/0034-setup-names-fonts-and-a-dark-picture.md)). Pictured again
  on the same day, at 100% and 125% and at 200% in the dark theme, every Japanese and Chinese
  letter is in that font and smoothed. The Chinese window is larger at 100%, 678 by 522 pixels
  instead of 598 by 464, as large at 125%, and a little smaller at 200%. In Japanese the
  backslashes of a path are yen signs, as Japanese fonts draw them. The message boxes of the
  light theme are drawn by Windows and keep its font. Korean looked right without a font.
- At 100% the texts of two buttons of Inno Setup touch their edges: Install in Japanese, also
  in Yu Gothic UI, and Browse in Korean. At 125% they have room.
- At 125% the Japanese text of the license page breaks its line before the long vowel mark at
  the end of the word for folder, which Japanese does not do, also in Yu Gothic UI. At 100% the
  line breaks elsewhere.
- At 100% the Russian heading of the last page breaks the name between Polar and Pins.
- In Korean the message boxes break lines inside words, in the texts of Inno Setup and in that
  of Polar Pins about the running program. Whether a Korean reader minds is not known.
- In the dark theme the small picture at the top right of the pages was that of Inno Setup, a
  box with a disc, and not that of Polar Pins, because `polarpins.iss` named no
  `WizardSmallImageFileDynamicDark`. Now it names `wizard.png`, and the pictures of the dark
  theme in English, Japanese, Korean and Chinese, made again, show it in Setup and in the
  uninstaller. The large picture of the last page is that of Inno Setup in both themes.

### Polish

*When: 2026-12-07 · Windows: 11 in English (en-US); Windows Sandbox · Screen: 125%; in the sandbox
200% for the pictures of the help and 100% for Setup · By: the tests, a model and the owner.*

[Decision 0035](decisions/0035-polish-is-built-in.md). Polish came after the languages of the parts
above. **An AI model wrote the language file, the help page and the four texts in Setup, and no
native speaker has read them.** On 2026-12-07, on a Windows 11 in English (`en-US`) at 125%:

- The tests took the file and the page as they take the others: every text with its
  placeholders and its number of keyboard letters, the windows and dialogs in the language,
  the letters of the real menu bars, the page against the English one and against the
  language file, and `pl-PL` in the catalog. They were seen to fail once: with a file that
  named Czech for Windows, with two items of the "Photo" menu of the Photo Manager that had
  one letter, and with a name on the page that the language file does not have.
- The nine pictures were made in Windows Sandbox at 200%, with the 112 others, which came
  out as they were. The model looked at each of the nine: no text is cut or covered, and
  every Polish letter is there, in the font of Windows.
- The program was started on a hidden desktop, with a profile of its own, in Polish, and
  pictures of its real help window were taken: the cover and five topics. The list of
  topics, the text and the pictures were Polish, and no title in the list of topics is cut.
- The installer was compiled with its thirteen languages. The script of
  [Setup in the twelve languages](#setup-in-the-twelve-languages) went through Setup and the
  uninstaller in Polish, in Windows Sandbox at 100% in the light theme, and the model looked at
  every picture. The list of the language dialog has "Polski". The four texts are in their places,
  and no text is cut or covered. Setup installed the program and started it from the last page, and
  the uninstaller removed the folder. As in the other languages, the Yes and No of the message boxes
  were in English.
- On the same day the owner started a build of this change on the real desktop, with
  `--language=polish` and a profile of its own, and found everything good. He did not say
  which windows he opened or which keys he pressed.

### Czech

*When: 2026-12-07 · Windows: 11 in English (en-US); Windows Sandbox · Screen: 125%; in the sandbox
200% for the pictures of the help and 100% for Setup · By: the tests, a model and the owner.*

[Decision 0036](decisions/0036-czech-is-built-in.md). Czech came after Polish. **An AI model wrote
the language file, the help page and the four texts in Setup, and no native speaker has read them.**
On 2026-12-07, on a Windows 11 in English (`en-US`) at 125%:

- The tests took the file and the page as they take the others: every text with its
  placeholders and its number of keyboard letters, the windows and dialogs in the language,
  the letters of the real menu bars, the page against the English one and against the
  language file, and `cs-CZ` in the catalog. They were seen to fail once: with a file that
  named Slovak for Windows, with two items of the "Photo" menu of the Photo Manager that had
  one letter, with a name on the page that the language file does not have, and with the
  file left out of the list of the built-in languages.
- The nine pictures were made in Windows Sandbox at 200%, with the 121 others, which came
  out as they were. The model looked at each of the nine: no text is cut or covered, and
  every Czech letter is there, in the font of Windows.
- The program was started on a hidden desktop, with a profile of its own, in Czech, and
  pictures of its real help window were taken: the cover and five topics. The model looked
  at the cover and at three of the topics: the list of topics, the text and the pictures
  were Czech, and no title in the list of topics is cut.
- The installer was compiled with its fourteen languages. The script of
  [Setup in the twelve languages](#setup-in-the-twelve-languages) went through Setup and the
  uninstaller in Czech, in Windows Sandbox at 100% in the light theme, and the model looked at every
  picture. The list of the language dialog has "Čeština", as its first name. The four texts are in
  their places, and no text is cut or covered. Setup installed the program and started it from the
  last page, and the uninstaller removed the folder. As in the other languages, the Yes and No of
  the message boxes were in English.
- On the same day the owner started a build of this change on the real desktop, with
  `--language=czech` and a profile of its own, and found everything good. He did not say
  which windows he opened or which keys he pressed.

### The texts of every language, read again

*When: 2026-12-23 to 2026-12-27, and 2026-12-28 for the Ukrainian texts · Windows: 11 in English
(en-US); Windows Sandbox · Screen: 125%; 200% for the pictures of the help; 100% for the texts that
were measured · By: the tests, several models and the owner.*

[Decision 0103](decisions/0103-a-model-read-the-texts-of-every-language-again.md). On 2026-12-23
the owner asked for the translations, the English texts and the help pages to be gone through.
**A model read them, and no native speaker had read any but the Russian ones then. The owner read
the Ukrainian ones on 2026-12-28.** On a
Windows 11 in English (`en-US`) at 125%:

- For each of the twelve languages other than English and Russian, a model of its own read the
  whole language file, the whole help page, the text for the Store and the four texts of Setup
  against the English ones, and wrote a list of edits with a reason for each: 251 edits in all.
  The model of the session read every edit and its reason. It took 247 of them, 90 of these only
  when the owner had chosen the word of Windows for the window of the settings, which decision
  0062 had left to a speaker of each language. It refused 4: 2 for a longer text on the Polish
  toolbar, and 2 for the Ukrainian status bar. It read the English and the Russian texts itself
  and made 58 edits more: 8 in the English texts, 18 in the Russian ones, 2 in the Ukrainian ones
  that follow the Russian, and 30 for "Exit" in the fourteen languages, with the words that the
  reviews had named.
- A script applied the lists, and after each list another script repeated in Python what the
  tests ask of the language files and the pages: the keys, the placeholders, the keyboard
  letters and that no menu has one twice, the names that the help quotes, the tags of every
  line against the English page and against the page as it was, the signature and the line
  ends. It found nothing. Neither script is in the repository.
- The two new tests were each seen to fail once: `EnglishHelpQuotesTheInterfaceAndLittleElse`
  with the page that named the option "Allow dropping photos to desktop", and
  `ItemThatEndsTheProgramIsNotNamedAsOneThatClosesAWindow` with a Russian file that had the word
  for "Close" again.
- The 130 pictures of the help were made again in Windows Sandbox at 200%, and 51 came out
  different: the menu of the icon, twice, and the Settings window in each of the fourteen
  languages, the properties in Russian and Spanish, the default style in German, Russian,
  Spanish and Chinese, the Crop Board in German and in the Portuguese of Portugal, and the Photo
  Manager in Japanese. The picture of the menu that the site shows changed with them. The model
  looked at nine: the menu of the icon in English, Russian and German, the
  Settings window in English, Russian and Japanese, the properties in Russian and Spanish, and
  the Photo Manager in Japanese. No text is cut or covered. The English Settings window is 12
  logical pixels wider than before, because the list of what the mouse wheel does has a longer
  line, and the Spanish one 8. No menu changed its width.
- All the tests ran in Windows Sandbox at 125%, with nobody disconnected: 515 of
  `polarpins_tests`, 682 of `polarpins_integration_tests` and 79 of `polarpins_smoke_tests`,
  with no failed check and none skipped. `tools/check_repo.py` found nothing, and it counts the
  characters of the texts for the Store.
- The installer was compiled with the nine texts of Setup that changed. It was not run.

[Decision 0104](decisions/0104-a-second-model-read-the-texts-of-every-language.md). Later on
2026-12-23 another model read the C++ code that formats the messages, all fourteen language files
and help pages, the texts of Setup and those for the Microsoft Store, and checked the names of the
Windows 11 accent color and Startup apps page on the support pages of Microsoft in Ukrainian,
Polish, European Portuguese and Korean. After the owner approved its report, 144 edits went in
across 39 files, in all fourteen languages:

- `MenuAccessLettersHaveNoMarks`, which requires every keyboard letter of a menu to be plain `A` to
  `Z`, was seen to fail before the edit on `&Édition` and `Propri&étés...` in `french.ini`.
- The 130 pictures of the help were made again in Windows Sandbox at 200%, and only the four
  Settings windows whose option labels changed came out different: `options_wnd_ja.png`,
  `options_wnd_ko.png`, `options_wnd_pl.png` and `options_wnd_uk.png`. The model looked at all
  four: no text is cut or covered, and none of the four windows changed its width.
- All the tests ran in Windows Sandbox at 125%, with nobody disconnected: 515 of
  `polarpins_tests`, 683 of `polarpins_integration_tests` and 79 of `polarpins_smoke_tests`, with
  no failed check and none skipped. `tools/check_repo.py` and `tools/format.py --check` passed.
- The installer was compiled with Inno Setup 7 after nine `CloseProgram` texts changed. It was not
  run.

[Decision 0117](decisions/0117-two-more-models-read-the-chinese-japanese-and-korean-texts.md). On
2026-12-27 the owner asked for the Chinese, Japanese and Korean language files and help pages to
be checked by two models of Chinese makers, Qwen4 Max and DeepSeek V4 Pro, through OpenRouter. On
a Windows 11 in English (`en-US`):

- Each model answered two requests for each language, with its reasoning at the high setting: the
  texts of the interface beside the English ones, and the help page line by line beside the
  English page. The twelve answers had 90 edits, 63 of Qwen and 27 of DeepSeek. The model of the
  session read each against the files, the code and the earlier records, and took 44: 15 in
  Chinese, 12 in Japanese and 17 in Korean, in 47 lines of the six files. The texts for the Store
  and those of Setup were not sent, and none of them has a sentence that changed.
- What a proposal said about the words of Microsoft was looked up. The page "Change color contrast
  in Windows" in Chinese has the name of the contrast themes as the help has it 13 times, and the
  name that Qwen asked for not once. The page of Office in Korean about rotating and flipping has
  the two words of the language file for flipping, where Qwen named others.
- The script of decision 0103 applied the three lists, and its companion repeated what the tests
  ask of the language files and the pages. It reported only the keys of the menu of the mouse
  wheel, which [decision 0110](decisions/0110-the-wheel-of-the-crop-board-always-zooms.md) removed
  and the script still asks for.
- The gray texts of the caption field were measured at 100% in the fonts that the language files
  name. The longest, the Korean one for several photos, is 224 pixels wide, as the text before it
  was, and the field is 248.
- All the tests ran in Windows Sandbox at 125%, with nobody disconnected: 568 of
  `polarpins_tests`, 797 of `polarpins_integration_tests` and 83 of `polarpins_smoke_tests`, with
  no failed check and none skipped. The program that they ran was seen to hold the new texts.
  `tools/check_repo.py` and `tools/format.py --check` passed.
- Nobody looked at a window or at the help in one of the three languages after the edits.

Not tried: see [roadmap.md](roadmap.md#languages).

### A first start on a Windows that is not in English

*When: 2026-12-06 to 2026-12-22 · Windows: 11 in English (en-US); Windows Sandbox, build
26100.10251, with English and Russian · Screen: not written down · By: the tests and the owner; not
written down for 2026-12-22.*

[Decision 0029](decisions/0029-a-new-profile-starts-in-the-language-of-windows.md). On 2026-12-06,
on a Windows 11 in English (`en-US`), the tests started the program with new profiles on hidden
desktops. With a language file in the profile that names the language of that Windows, the program
took it without being told and kept it. With `--language=RUSSIAN` the Photo Manager had its Russian
title, the two captions of the first photos were Russian, and the profile kept Russian at a later
start with `--language=english`. Which language belongs to which names of Windows was tried with
made-up lists: countries, scripts, the order of the user, and English among them. On the same day
the owner started the program on the real desktop with a new profile in a temporary folder and
`--language=russian`: it opened in Russian.

On 2026-12-22, in Windows Sandbox on build 26100.10251, Windows had two display languages, English
and Russian. With the list of languages of the user set to `pt-PT`, `ru-RU`, `en-US`, Windows
showed itself in Russian after a new sign-in, named `ru-RU, en-US` to the program, and a new profile
took the built-in Russian without being told. With Windows in English it took English. A language
that is only in that list, without Windows showing itself in it, was not named to the program. The
same holds in a package, see [a package for the Microsoft Store](#a-package-for-the-microsoft-store).
Only the log was read: no window was looked at.

### Where to write to the author

*When: 2026-12-29, and 2026-12-23 for the mail · Windows: Windows Sandbox for the tests; Edge 159
on Windows 11 for the site · Screen: 125% in the sandbox; windows from 320 to 1920 px for the site
· By: the tests and two models; the owner for the mail.*

On 2026-12-29 the help got the topic "Feedback" under "About the program", in each of its fourteen
pages, and the home page of the site a row of that name under "Good to know", in each of its
fourteen languages. Both name `support@polarpins.com` and the forms of the repository at GitHub.
Version 1.0.0 is to bring remarks and wishes, and until then neither the help nor the site said
where to send them.

- **The texts.** A model wrote the English ones and the thirteen others, each as its page speaks
  to its reader, with the words that the privacy page of the language has for the author, the
  account and the form. Another copy of the model, which was given the changed lines and the pages
  and nothing of how they were written, read the thirteen against the English ones. It found no
  mistake of grammar, spelling or punctuation, and 21 edits went in after it: the Polish sentence
  about the account, which read as "to this account" at first, and the Polish title, which read as
  "reviews"; a stiff turn and the word for "everyone" in Japanese; "something" where Spanish,
  French, Italian, Japanese, Korean and both kinds of Portuguese had "a feature" for what a reader
  misses; and the same words on both sides of a colon in Chinese. It said that it can judge
  Korean, Japanese and Chinese least. **No native speaker has read any of these texts,** the
  Russian and the Ukrainian ones among them.
- **The new test was seen to fail once.** `HelpPagesSayWhereToWriteToTheAuthor` named
  `help_de.htm` and the address when the German page had lost it.
- **All the tests ran in Windows Sandbox at 125%:** 568 of `polarpins_tests`, 800 of
  `polarpins_integration_tests` and 83 of `polarpins_smoke_tests`, with no failed check and none
  skipped. `HelpPageViewFindsEveryLinkWhereItStands` counts the links of a page, which are 48 now,
  and found the new one where it stands on every page, in a pane of 440 and of 1000 pixels. The
  program that they ran was seen to hold the new texts. `tools/check_repo.py` and
  `tools/format.py --check` passed.
- **The site.** `tools/site_widths.py` passed for the 57 pages in Edge 159 on Windows 11, with
  letters of 16 and of 24 px, and once more with Verdana in place of the three fonts of the style
  sheet. A model looked at the row in a preview of the site: in English, Russian, Polish and
  Japanese in a window of 776 px, and in Ukrainian in one of 375 px. Its title stands beside the
  text, or over it in the narrow window, as those of the other rows do, and its two links lead to
  the address and to the forms.
- **Nobody looked at the topic in the help window.** The tests read the pages and lay them out,
  and no picture of the window was taken.
- **Mail.** On 2026-12-23 the owner said that a trial letter to `support@polarpins.com` had come to
  his inbox. Nothing was sent to the address on 2026-12-29.

Not tried: see [roadmap.md](roadmap.md#languages).

## Monitors and display scales

### Several monitors with different display scales, and moving photos between them

*When: 2026-12-05 to 2026-12-27 · Windows: 11 build 26300 on 2026-12-27; not written down for
2026-12-05 · Screen: two monitors, 2560 x 1440 at 125% and 1920 x 1080 at 125% and at 100%; the
owner through Remote Desktop and without it · By: the tests and the owner.*

On 2026-12-05 they were tried with a primary monitor of 2560 x 1440 at 125% and one of 1920 x 1080
on its left, first at 125% and then at 100%. All the tests passed with both. Temporary tests on a
hidden desktop, not committed, put photo windows on each monitor and moved them across the edge a
pixel at a time and back, as a drag moves them and as a drop from the Photo Manager does. A dragged
photo takes the other monitor exactly when its center crosses the edge, its window then has the
scale of that monitor, and no `WM_DPICHANGED` reached the desk. A turned photo dropped near the
edge, within some 20 px for one of 300 turned by 30 degrees, stood on one monitor with the size and
the scale of the other, and kept that monitor in the profile. Since then it stays on the monitor
that it has the size for, a few pixels aside if need be. The program loaded a profile with photos on
both monitors and on one that is not there, and saved them where they were, the last on the primary
monitor. On the same day, at 125% and 100%, the owner dragged photos across the edge: they change
their size without jumping or flickering, and one on both monitors is seen whole. They stay in place
after a restart and with Win+D, a photo dragged from the Photo Manager to the other monitor appears
there, and when a monitor is unplugged its photos come to the primary one and stay there when it is
plugged in again. When the owner made the other monitor the primary one, the photos of the old
primary monitor moved to the new one, which then lay at (0, 0), where the old one had. Since then a
photo knows its monitor by its name
([decision 0022](decisions/0022-a-photo-knows-its-monitor-by-its-name.md)). A temporary test on a
hidden desktop wrote a profile as if the monitor on the left had been the primary one: the program
put the photos of both monitors back on them, at the same places and sizes, with "adapt to
resolution" on and off. Without the names, the photo of the left monitor came to the primary one.
Then the owner made the other monitor the primary one and back while the program ran, and again
while it was closed, and put the monitor on the left to the right of the primary one in the display
settings and back. Each time the photos stayed on their monitors, at their places. A photo that lay
across the edge between the monitors kept its place on its own monitor, and the part that had shown
on the other one then lay beyond the outer edge of the screen. The owner also saw a turned photo,
dropped from the Photo Manager near the top left corner of a monitor, lie almost wholly beyond the
screen. Since then it moves onto the screen
([decision 0023](decisions/0023-a-dropped-photo-moves-onto-the-screen.md)). A temporary test on a
hidden desktop dropped photos, turned seven ways, at the corners and the outer edges of both
monitors: each one lay inside the work area of its monitor, at the size and the scale of it. Dropped
at the top of the edge between the monitors, a photo stayed on both, and dropped lower there, where
the monitor on the left ends, it moved wholly onto the primary one. The owner then tried it by hand:
a photo turned by about 160 degrees, dropped near the top left corner of each monitor, near the
bottom, at the top of the edge between them, low at that edge and in the middle, lay as the test had
shown. So it did with the taskbar on the left and at the top. With a taskbar that hides itself, the
photo can lie where the taskbar shows, and with the monitors above one another, the taskbar of the
upper one keeps a dropped photo off the edge between them; the owner found both right.

On 2026-12-27 a temporary test on a hidden desktop opened the Crop Board with the same two monitors,
of 2560 x 1440 at 125% and on its left of 1920 x 1080 at 100%, on Windows 11 build 26300. Centered on
one monitor for a photo in the middle of the other, as the Photo Manager opens it, the board stood 82
pixels beside the middle and 67 to 103 above or below it, and for an upright picture it had 654 x 733
pixels at 100% instead of 656 x 827. Beside a photo whose center was 100 or 200 pixels left of the
edge between the monitors it had that wrong size, too, and stood 164 pixels away from the photo.
Since then it is made on the monitor that it opens on: in the same test it stood in the middle, to a
pixel, and right beside the photo, with the same size wherever the photo was. On the same day the
owner tried both by hand, the Crop Board opened from the Photo Manager for a photo on the other
monitor, and from the menu of a photo close to the edge between them, and found both right.

On the same day and with the same monitors, a temporary test on a hidden desktop opened the other
windows from twelve places on both sides of the edge, with the pointer or a photo there. From close
to the edge on its left, all but two of them came out wrong. The Photo Manager stood 100 pixels
beside the middle and 75 above it from 300 pixels on, the help 94 and 70, a message 51 and 18 from
200 pixels on, and the settings 42 and 88 from 100 pixels on. Properties left a gap of 91 pixels to
its photo, a message beside a photo one of 102, and the window for a color stood 35 and 45 pixels
off the middle of Properties. A Photo Manager of 3900 x 1300 logical pixels had 1536 x 826 pixels
wherever it was opened on the left monitor, instead of the whole 1920 x 1032 of its work area. The
window of the default style and the progress window were right. Since then every window is made in
the corner of the work area that it opens in, and no larger than it: in the same test all of them
had the size and the place that they have far from the edge. One case is left. A window that opens
in the middle of another one, as Properties does in the Photo Manager, is up to 52 pixels beside
that middle if the other one lies across the edge, with its middle at the very pixel of the edge, or
near the edge and close to the end of the shorter monitor. Its size is right then, too.

On the same day the owner tried them by hand. Properties stood right beside a photo close to the
edge. The Photo Manager and the help open from the notification area, so he made the monitor on the
left the primary one. He works over Remote Desktop, where that is done on the computer in front of
him: the session was closed and connected again while the program ran. A build that wrote down the
places, not kept, had the pointer 201 and 229 pixels from the edge between the monitors, and both
windows in the middle of the work area, to a pixel. In a session without Remote Desktop he found all
of it right, too. Later that day he opened the settings, again on the monitor on the left that he had
made the primary one while the program ran, and found them right as well.

Before that, both windows had once opened on the monitor that had been the primary one until then,
each the first time only. The client of Remote Desktop had hung when the primary monitor was
changed, and had been started again. That did not come back, without a hang and with the places
written down, and why it happened is not known.

### A Remote Desktop session that is closed and opened again

*When: 2026-12-06 to 2026-12-17 · Windows: Windows Sandbox, Windows 11 build 26100; 11 build 26300
· Screen: one monitor of 2560 x 1440 at 125% in the sandbox, once 1280 x 720 at 100%, and 200% for
one test; the owner's two monitors, 2560 x 1440 at 125% and 1920 x 1080 at 100% · By: the tests, a
model and the owner.*

[Decision 0030](decisions/0030-photos-keep-their-monitors-while-nobody-is-connected.md). On
2026-12-06 it was tried in Windows Sandbox, on Windows 11 build 26100, in a Remote Desktop session
with one monitor of 2560 x 1440 at 125%. A copy of `tools/sandbox_session`, changed for that day and
not committed, closed the connection and opened it again, while a small program in the session wrote
down the monitors, the state of the session and the messages that came. The monitor became
`WinDisc`, with the same place, size and scale, and no `WM_DISPLAYCHANGE` came. It came back as
`\\.\DISPLAY17`, having been `\\.\DISPLAY1`. The program as it was before ran through this with
nothing to see, and only the name of the monitor was new in its list of photos. Started and closed
while nobody was connected, with a list that had two photos on a monitor on the left, it wrote
`WinDisc` as the monitor of every photo, and moved those two to the one monitor, at another size.
The program as it is now left the same list as it was, byte for byte, and its photo windows where
they were. When the connection was there again, without a monitor on the left, those two photos came
to the one that there was, as when a monitor is unplugged. A session that came back at 1280 x 720
and 100% gave the photos the places and the sizes for that screen. Windows itself then moved a
window with a title bar and left a window like that of a photo alone. The three test programs ran in
that session while it was connected and again while it was not: 395, 381 and 36 tests passed both
times, and `EveryMonitorHasItsOwnName` printed that it met `WinDisc`. Since then
`tools/tests_in_sandbox.ps1 -Disconnected` makes that run whenever it is wanted. On the same day, on
the same build 26100 with the same screen, it passed with the same three numbers in both states, in
three and a half minutes. By `WTSQuerySessionInformationW` the session was active before and after
each program of the first run, and disconnected before and after each one of the second; it counted
as disconnected less than a second after the file that asked for it was written. On the same day the
owner tried it in his own Remote Desktop session, on Windows 11 build 26300 with a monitor of 2560 x
1440 at 125% and one of 1920 x 1080 at 100% on its left. He started the program with a new profile
in a temporary folder and moved two of its five photos to the monitor on the left. He closed the
connection and opened it again while the program ran, and then had the program start while the
connection was closed. Both times the photos were on their monitors, at their places and sizes, and
the lists that the program saved name no `WinDisc`. Both monitors had new names after a connection,
`\\.\DISPLAY65` and `\\.\DISPLAY66` and then `\\.\DISPLAY81` and `\\.\DISPLAY82`, and the photos
found theirs by its origin. After a connection with one monitor, of 2560 x 1440 at 125%, the two
photos of the monitor on the left were on that one, at the place and the size for it, as when a
monitor is unplugged. On 2026-12-13 the owner closed the connection of that session again, with the
same two monitors, and what Windows lists then was looked at: one monitor, `WinDisc`, at (0, 0), of
4480 x 1440 at 125% and with a work area of 4480 x 1380. That is as wide as both monitors side by
side and as high as the taller one, with the scale of the primary one, and it begins at 0 where the
monitor on the left had begun at -1920. The three test programs passed there, with 432, 492 and 54
tests, and the session counted as disconnected before and after. On 2026-12-17
`tools/tests_in_sandbox.ps1 -Disconnected` ran again with one monitor of 2560 x 1440 at 125%: 464,
595 and 71 tests passed in both states, once the test of a heap named the monitor as the program
finds it ([lessons](lessons.md#profiles-and-starts-of-the-program)). That test passed in both states at 200% as well.

### The tray icon after a change of the display scale

*When: 2026-12-04 to 2026-12-05 · Windows: not written down · Screen: 100% to 300% in the tests; the
owner at 100%, 125%, 150% and 200%, and with two monitors at 125% and 100% · By: the tests and the
owner.*

On 2026-12-04 the tests loaded its glyph for scales from 100% to 300%, and again after changes from
125% to 150% and to 100%, with the sizes of a small icon at those scales. On the same day the owner
changed the scale of the screen while the program ran, from 125% to 100%, 150%, 200% and back to
125%: the icon was sharp each time, and the log showed a new picture at 96, 144, 192 and 120 DPI. On
2026-12-05 the owner tried it with two monitors at 125% and 100%, also after making the one at 100%
the primary one, which takes the notification area there: the icon was always sharp.

### An icon that the notification area refused at first

*When: 2026-12-22 · Windows: Windows Sandbox, Windows 11 build 26100.10251 · Screen: 125% · By: the
tests.*

No Explorer that refuses an icon was at hand, so this was tried with the tests alone, on
2026-12-22 in Windows Sandbox (Windows 11, build 26100.10251) at 125%. Their notification area
refused the icon when it was shown. Offered again, it was asked nothing while the taskbar of the
test did not answer, was asked and refused once more, and then took the icon, with the picture for
its scale and the version of its messages. The log had one line for that. An icon that the
notification area had taken although it said otherwise was not added a second time, and was told
the version. Nothing was asked once the icon was there, before it was shown, or after the program
had hidden it. With `OfferAgain` doing nothing, and with `Restore` as it was, these tests failed.
Whether a taskbar answers was asked with windows of the test in its place, on a hidden desktop:
none, one that answers, and one on a thread that takes no messages, which a function that only
looks for the window took for one that answers. The copies of the smoke tests, on desktops without
a taskbar, ran as before.

### The icons after a change of the display scale on Windows 10

*When: 2026-12-08 · Windows: 10 22H2, build 19045.3803; 11 build 26300 · Screen: 100%, 125% and 200%
on Windows 10; 100%, 125%, 150% and 200% on Windows 11, with a second monitor at 100% · By: the
tests and the owner.*

On 2026-12-08 the owner started the program at 100% on Windows 10 22H2 (build 19045.3803) and
changed the scale to 125% and 200%: the icon in the notification area and the one of the Photo
Manager on the taskbar were blurry, and more so back at 100%. Explorer of Windows 10 sends
`TaskbarCreated` also after a change of the scale, with the icon still there. Adding it again
failed, the program took the icon for gone and gave it no more pictures, and the taskbar stretched
what it had. The windows had the icons for the scale at which the program started. Since then the
tray gets the picture again on `TaskbarCreated`, and every window gets new icons for its scale on
`WM_DPICHANGED` and on `TaskbarCreated`. On the same day the owner tried that on the same Windows
10, from 100% to 125%, 200% and 100%, and on Windows 11 build 26300, from 125% to 100%, 150%, 200%
and 125%, also with the Photo Manager on his second monitor at 100%: the icon beside the clock and
the icons of the Photo Manager, on its title bar and on the taskbar, were sharp every time. The log
of Windows 10 showed `TaskbarCreated` about 1.2 seconds after each new picture of the tray, with the
icon still there; that of Windows 11 showed none. The tests check this with a notification area of
their own, and with a shell of their own on a hidden desktop, which showed on Windows 11 that a
window that gets the picture it has tells the taskbar nothing.

### The dot of a slider's thumb at every display scale

*When: 2026-12-15 · Windows: Windows Sandbox for two pictures; otherwise not written down · Screen:
125%; every scale from 96 to 480 DPI in the tests · By: the tests and a model; the owner saw the
fault.*

On 2026-12-15 the owner saw at 125% that the dot of a thumb lay half a pixel aside: in the
properties of a photo while a slider was pressed, and in the status bar of the Photo Manager at
rest. Since then the dot is placed in the middle of its disc in fractions of a pixel. The tests
draw the thumb of a dialog and that of the status bar at every scale from 96 to 480 DPI in steps
of 4, with each of the three dots, and compare the middle of the dot with that of the disc: with
the old code they were half a pixel apart in 296 of 582 cases, with the new one 0.03 pixels at
most. On the same day `tools\make_screenshots.ps1 -Scale 125 -Preview` made the properties and the
Photo Manager in Windows Sandbox at 125%, and the dot of the status bar had a ring of the same
width on every side. A pressed slider on a real screen, and the other scales on a real screen,
were not looked at.

## Photos and the Photo Manager

### The mark of the photo that leads a selection in the Photo Manager

*When: 2026-12-04 · Windows: 11, whose build is not written down · Screen: 125% · By: the tests and
the owner.*

[Decision 0019](decisions/0019-the-lead-of-a-selection-has-a-denser-tile.md). On 2026-12-04 the
tests looked at the tiles of a real list on a hidden desktop at 125%, with the blue accent: with and
without the focus, under the pointer, at four sizes of the thumbnails, and after clicks, clicks with
Ctrl or Shift, right clicks and frames that were sent to the list as messages. On the same day the
owner tried it with a mouse on the real desktop and found it well, except in the contrast themes
"Desert" and "Night sky" of Windows 11: there the ring of the lead ran across the caption. The ring
now goes around the cell of the thumbnail, and its thick line has another color. The owner tried
that ring in both themes, with the Photo Manager as the window in use, and found it good. The
picture of the help was made with a scale of 200% that was pretended on a screen at 125%.

### The buttons of the Photo Manager for the selected photos

*When: 2026-12-16 to 2026-12-24 · Windows: 11 build 26300; Windows Sandbox; 10 22H2, in another part
· Screen: 125%; 200% for pictures made in the sandbox; texts measured at six scales from 100% to
225% · By: the tests, a model and the owner.*

On 2026-12-16 the toolbar got the buttons "Properties" and "Change picture and crop". The tests
clicked them on a hidden desktop, on Windows 11 build 26300 at 125%, by messages to the toolbar.
Pictures of the window were looked at in all 14 languages at 125%, and in English, German, Russian
and Japanese at 200%, as Windows Sandbox made them for the help. They are 520 logical pixels wide,
and there the buttons need two rows in German, Russian and Ukrainian. At the first size of the
window, 620, one row has room for them in every language: a test says so at the scale that it runs
at, and the widths of the texts, measured at six scales from 100% to 225%, were the largest at
125%. Known: in a contrast theme only the shapes of the two icons were looked at, drawn by a script
on black.

**The owner** was asked on the same day to select one photo and then several on the real desktop, to
click both buttons, and to see the windows open over the Photo Manager. The answer was that
everything is excellent. On Windows 10 a model tried them on 2026-12-24, see
[Windows 10 22H2 with two monitors](#windows-10-22h2-with-two-monitors).

On 2026-12-17, as the owner asked, "Change picture and crop" came before "Properties", in the order
that the menus of the Photo Manager and of a photo have. A test compares the buttons with the menu
bar of the window, and failed with the order before. The pictures of the Photo Manager in the help
were made again at 200% in Windows Sandbox. The owner tried the new order on Windows 11 on the same
day and found it good.

### The icons of the toolbars, drawn for the program

*When: 2026-12-25 to 2026-12-26 · Windows: 11 build 26300; Windows Sandbox; a Windows 11 and a
Windows 10 of the owner, whose versions are not written down · Screen: 125% for the model; the owner
at 100% to 200%; 200% for the pictures of the help · By: the tests, a model and the owner.*

On 2026-12-25 the toolbars and the contents of the help got icons that were drawn for Polar
Pins, in place of the Fugue icons
([decision 0115](decisions/0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)).
A model drew them, with sheets by image models of Google and of OpenAI to look at for ideas:
nothing of those sheets is in the drawings.

Looked at by the model, on Windows 11 build 26300: every frame, from 16 to 64 pixels, on a bar
of the light palette and on one of the dark, beside the Fugue icons as the program made them at
the same sizes, enlarged three times and eight times. And pictures of the Photo Manager, the
Crop Board and the help by `polarpins_help_shots`, in English at 125% in both palettes, with a
change of the tool that was not committed: the icons of the buttons, of the contents of the
help, and of the disabled buttons "Paste", "Back" and "Forward". The frames are what Direct2D
drew when the program still drew them itself, but for one level in a color here and there, by
the rounding.

The tests compare each list of icons with the frame of its size, and count the rows of a level
shaft that are half covered: none in a frame whose size a grid of the drawings goes into, and
some at 28 pixels. Five breaks on purpose made them fail, one of them in the script, which was
made to take the drawing for 16 pixels for every frame.

Measured on the computer of the owner: a list of five icons of 20 pixels in 0.17 ms, and in
6 ms the first time in a process. Before the change that was 0.35 ms and 6 ms.

**The owner** looked at the icons on 2026-12-26, on a Windows 11 and on a Windows 10, at scales
from 100% to 200%, in the light look and in the dark one, and found them excellent. Which
versions of Windows they were, whether he changed the scale while the program ran, and which
windows he looked at for each scale, he did not say. His picture shows the help in the dark
look at 100%, in a window with the square corners of Windows 10. Two icons of the contents of
the help he did not like: the book was
pale, most of all beside the red roof of "Home", and the page had no bookmark, although an
entry there is a place on the page, which a bookmark marks. On the same day the book got a
stronger green, and the page a ribbon in that green over its top. A model looked at both in the
frames of 16 to 32 pixels, enlarged eight times, and in pictures of the help by
`polarpins_help_shots` at 125% in both palettes. The owner looked at the two on the same day
and found them excellent too. On which Windows and at which scale, he did not say.

The pictures of the help were made again on 2026-12-26 at 200% in Windows Sandbox, in all 14
languages. Of the 130, the 28 of the Photo Manager and of the Crop Board changed, and the other
102 packed into the same files as before. The model looked at the Photo Manager in English and
at the Crop Board in Russian. The pictures for the page in the Store, which are not in the
repository, were made again as well: see
[the pictures for the page in the Microsoft Store](#the-pictures-for-the-page-in-the-microsoft-store).

Since then the help names no Fugue icons, and its credits name the photos of its pictures: the Mona
Lisa, and that the other photos were made with image models. The model that wrote the English text
put it into the other 13 languages. Nobody who speaks them has read it. (Since then the owner has
read the Ukrainian one, with the rest of the Ukrainian help page: see [the texts of every language,
read again](#the-texts-of-every-language-read-again).)

Nobody has tried the icons in a contrast theme, where a disabled button shows the shape of its
icon, or at a scale above 200%.

### Randomize in the Photo Manager

*When: 2026-12-21 · Windows: Windows Sandbox; the owner's desktop, whose Windows is not written
down, and a Windows 10 of his · Screen: 2560 x 1440 at 125% in the sandbox; the owner at 100%, 125%,
150% and 200%, and with two monitors at different scales · By: the tests, a model and the owner.*

[Decision 0095](decisions/0095-randomize-changes-each-photo-visibly-and-a-little.md). On 2026-12-21
the unit tests drew thousands of changes from fixed seeds: every turn, resize and shift lay within
its range, both ways came about as often, and a photo at an edge of the work area, or beyond it,
came no further out. On a hidden desktop the desk turned, resized and moved photos with their
windows, and a photo at the edge of the work area stayed on it through 30 moves. A smoke test chose
the three items for two photos in the Photo Manager of the program and found the changes in the
list that it saved. A photo that only moved, or that "Make same" found alike, asked for no picture,
so it was not drawn again. With the change taken back in nine ways, one at a time, a test failed
each time. All the tests passed in Windows Sandbox at 125% on 2560 x 1440, both while the session
was connected and after its connection was closed (`tools/tests_in_sandbox.ps1 -Disconnected`).

**The owner** tried it on his desktop on the same day, at 100%, 125%, 150% and 200%, and on
Windows 10, and found all of it well. He tried photos at the edge between two monitors with
different scales and tried to make one move over to the other monitor: each stayed on its own. He
noticed that the Photo Manager hangs for a moment while many photos change, as with "Make same",
where it is less noticeable.

**Measured** on the same day in Windows Sandbox at 125% on 2560 x 1440: 150 photos of 250 logical
pixels on a hidden desktop with a stand-in for Explorer, all selected in the Photo Manager, which
was sent each command. How long the thread of the windows took for it, before and since a photo
that only moves, or keeps its angle and size, is no longer drawn again:

| | After 11 s without drawing, before | since | At once again, before | since |
| --- | --- | --- | --- | --- |
| Make same, Angle | 29 ms | 19 ms | 1441 to 1453 ms | 1 to 2 ms |
| Randomize, Angle | 31 ms | 35 ms | 1526 to 1569 ms | 1530 to 1644 ms |
| Randomize, Size | 37 ms | 36 ms | 1507 to 1516 ms | 1562 to 1570 ms |
| Randomize, Position | 20 ms | 38 ms | 1442 to 1452 ms | 36 to 38 ms |

After 10 seconds without drawing the photos have no pixels: the command only moves their windows,
and they are drawn as the loader brings their pictures, 30 ms at a time. Within those 10 seconds
every photo that the command changed was drawn at once, about 10 ms each, and the desktop waited
for all of them. Afterwards the thread never kept a message waiting for longer than 42 ms. Since
then the photos that change together are drawn a part at a time, see the next section.

Nobody who speaks the languages has read the new texts of the menus and the help. (Since then the
owner has read the Ukrainian ones: see [the texts of every language, read
again](#the-texts-of-every-language-read-again).)

### Photos that change together, drawn a part at a time

*When: 2026-12-21 · Windows: Windows Sandbox; not written down for the owner · Screen: 2560 x 1440
at 125% in the sandbox; not written down for the owner · By: the tests, a model and the owner.*

[Decision 0096](decisions/0096-photos-that-change-together-are-drawn-a-part-at-a-time.md).
**Measured** on 2026-12-21 in the same way as in the section before, with the same 150 photos:

| | After 11 s without drawing | At once again |
| --- | --- | --- |
| Make same, Angle | 1 ms | 1 ms |
| Randomize, Angle | 1 ms | 4 ms |
| Randomize, Size | 1 ms | 1 to 8 ms |
| Randomize, Position | 34 ms | 38 to 41 ms |

After each command the thread never kept a message waiting for longer than 41 ms, where it had
taken 1.4 to 1.6 seconds before. Not measured: how long it takes until the last photo is drawn.

**Tested:** on a hidden desktop, photos that change together are not drawn by the command, the
one on top is drawn first, at least one at a time, a photo drawn for its pixels needs no more,
and a photo that has gone is left out. A smoke test saw the windows of the program take their new
sizes after "Randomize", "Size". With the change taken back in five ways, one at a time, a test
failed each time. Not tested: that the program waits for the input between two parts, which only
a test of the timer could show. All the tests passed in Windows Sandbox at 125% on 2560 x 1440,
both while the session was connected and after its connection was closed.

**The owner** tried the build of this change on his desktop on the same day, with many photos, and
found that the Photo Manager no longer hangs.

### The properties of many photos, drawn a part at a time

*When: 2026-12-21 · Windows: Windows Sandbox; not written down for the owner · Screen: 2560 x 1440
at 125% in the sandbox; not written down for the owner · By: the tests, a model and the owner.*

[Decision 0098](decisions/0098-the-properties-draw-their-photos-a-part-at-a-time-too.md).
**Measured** on 2026-12-21 in the same way, with the same 150 photos, all of them in one window of
the properties, whose frame slider was set as a drag sets it. How long the thread of the windows
took for it, twice in each case but Cancel:

| | Before | Since |
| --- | --- | --- |
| A step, after 11 s without drawing | 10 to 11 ms | 2 ms |
| A step, at once again | 1465 to 1525 ms | 2 to 8 ms |
| 20 steps, one every 16 ms | 30.0 to 30.3 s, a step up to 1603 ms | 0.8 to 0.9 s, a step up to 67 ms |
| Cancel | 1514 ms | 11 ms |

Since, nothing waited longer than 43 ms after a step or Cancel. Not measured: how long it takes until
the last photo is drawn, also after a drag.

**Tested:** on a hidden desktop, a new look is not drawn by the change but later, two looks before
the drawing are drawn as the last one, and the look that a photo has, from the properties or from
"Make same", is neither drawn nor saved. A smoke test moved the shadow slider of the properties of
three photos in the program and saw their windows take their new sizes, and the new width in the
list that it saved. With the change taken back in four ways, one at a time, a test failed each
time. All the tests passed in Windows Sandbox at 125% on 2560 x 1440, both while the session was
connected and after its connection was closed.

**The owner** tried the build of this change on his desktop on the same day, with many photos, and
found that it works perfectly. Before, the slider of the properties of many photos often stuck as
if the pointer were still over it or the button still down. He tried for a long time to make it
stick again, and could not.

### A menu that is opened while the photos come

*When: 2026-12-25 · Windows: 11 build 26300; Windows Sandbox, build 26100; a Windows 10 of the
owner, which he did not name · Screen: 125%, on 2560 x 1440 in the sandbox; the owner at 100% and
125% · By: the tests, a model and the owner.*

[Decision 0113](decisions/0113-the-windows-are-painted-between-the-parts-of-long-work.md). On
2026-12-25 the owner had seen the menu of the icon in the notification area as a plain light
rectangle for a moment, when he opened it right after the start
([the dark palette](#the-dark-palette)).

**Measured** on the same day on a hidden desktop with a stand-in for Explorer, on build 26300 at
125%: a profile of 120 small photos, and the menu asked for as soon as the program had its main
window, by the message that the icon sends. A test asked Windows again and again what the menu
still had to paint (`GetUpdateRect`), and counted the windows of the photos. Three or four
starts each:

| | The menu waited to be painted for | Photos that were there by then | From the main window to the last photo |
| --- | --- | --- | --- |
| Before | 921 to 939 ms | all 120 | 938 to 955 ms |
| With the painting after each part of the work | 0 to 33 ms | 1 to 11 | 943 to 959 ms |
| With the painting before each part, as it is now | 0 to 2 ms | 0 or 1 | 936 to 955 ms |

The second row was asked every 16 ms or so, the third without a pause. The photos come as fast
as before.

**On a desktop with Explorer,** in Windows Sandbox (build 26100) at 125% on 2560 x 1440, on the
same day: the program of `main` and that of the branch in turns, three starts each, with the
dark look and a copy of the owner's profile of 225 photos, and the menu asked for in the same
way. A program copied the place of the menu from the screen about 30 times a second.

| | Pictures as they are | Pictures made small, 320 pixels |
| --- | --- | --- |
| The photos took, before | 7.0 to 7.6 s | 5.4 to 5.8 s |
| The photos took, after | 7.0 to 7.1 s | 5.4 to 5.6 s |
| The menu waited to be painted for, before | 2 to 46 ms | 5.2 to 5.4 s |
| The menu waited to be painted for, after | 24 to 50 ms | 5 to 38 ms |

With the pictures as they are, the sandbox reads them more slowly than it draws the photos,
the thread of the windows has nothing to do in between, and Windows paints the menu by itself:
nothing was wrong there before either. With the pictures made small, the photos are drawn more
slowly than their pictures are read, as on the owner's computer. Then the menu was a rectangle
of 240, 240, 240 with a dark edge in every picture of the screen until the last photo had
come, more than five seconds, and with the fix no picture of the screen shows it so: the first
one that has the menu has its items. The tens of milliseconds that are left are the time
before the first photo, while the program reads the lists of the profile: the menu was asked
for sooner than a person can click. In the trial with the pictures as they are, the Start menu
that Windows opens at the first sign-in lay over a part of the menu, so its times are what
Windows said about the painting, not what the pictures show. Not looked at: the light look,
where the rectangle differs little from a light menu.

In the owner's recording the rectangle stayed for a quarter of a second, not until the last
photo. A move of the mouse over the menu is input, and while input waits, the rest of the
results waits for a timer, which Windows lets come after the painting. Nobody has seen that
this is what ended it there.

**Tested:** two smoke tests start the program on a hidden desktop with a stand-in for Explorer
and 120 photos, ask for the menu, and see it painted before the last photo: while the photos of
the profile come, and while photos that were turned together are drawn. An integration test
opens a menu of Windows on a thread that posts itself a message again and again, finds it not
painted three messages later, and painted after `win::PaintWindowsOfThread`. Others see that
the function paints a window with its child and none that is hidden, nothing when nothing
waits, and a window that leaves itself to be painted once each time, and that `PaintPace` waits
30 ms after a painting, and not at all while no window waits.

The code was taken back or broken in nine ways, one at a time, and a test failed in eight.
The ninth was to tell a window to paint without `RDW_ALLCHILDREN`: on build 26300 Windows has
the children painted either way, also those of a window that keeps them out of its own
painting, so no test can tell there. The second smoke test did not fail at first when the
painting before the drawing of waiting photos was taken out. It had resized the photos, and
then the loader brings pixels, whose results had the menu painted: it tested what the first
one tests. It turns them twice now, and fails then
([lessons](lessons.md#painting)).

All the tests passed in Windows Sandbox (build 26100) at 125% on 2560 x 1440: 537, 746 and
82 of them, and none was skipped.

**The owner** tried the build of the branch on his desktops on the same day. He had been asked
to open the menu of the icon right after the start, with his many photos, and a menu while
many photos are drawn after "Randomize", "Angle" for the second time within ten seconds. He
tried in the light and in the dark look, on Windows 11 and on a Windows 10, at 100% and 125%,
and found all well. Which of the two menus he opened on which of them, and which Windows 10 it
was, he did not say.

**Not tried:** other display scales, from which he expects no trouble, and a menu that is
opened while the Photo Manager is open and its photos still come, where the pause of 30 ms can
keep it empty for that long.

### Submenus with nothing to choose

*When: 2026-12-21 · Windows: Windows Sandbox; not written down for the owner · Screen: 125% in the
sandbox; not written down for the owner · By: the tests and the owner.*

On 2026-12-21 a test on a hidden desktop told the Photo Manager that its "Photo" menu opens, as
Windows tells it, with no photo selected, then one, then two, then none again: "Make same" and
"Randomize" were gray exactly while nothing in them could be chosen, and the sizes of the
thumbnails in the "Options" menu never were. Without the change the test failed. No test opens a
real menu. All the tests passed in Windows Sandbox at 125% while the session was connected.

**The owner** tried the build of this change on the same day, also with contrast themes, and found
all of it well.

### The Photo Manager with many photos, while it opens

*When: 2026-12-15 · Windows: 11 build 26300 · Screen: 125% · By: the tests, a model and the owner.*

[Decision 0068](decisions/0068-the-photo-manager-is-filled-before-it-shows.md). On 2026-12-15 the
owner recorded the window with his profile of 153 photos, on Windows 11 build 26300 at 125%. What
the recording shows is in the decision.

**Measured** on the same day and the same computer, with a copy of that profile: the Release
program on a hidden desktop with a stand-in for Explorer, so that the photos had their windows.
Another program asked Windows all the time what the window still had to paint. From the command to
open the Photo Manager, six times each:

| | Before | Since |
| --- | --- | --- |
| The whole window painted for the first time | 204 to 322 ms | 19 to 89 ms |
| The last thumbnail in view painted | at the same time | 52 to 124 ms |

The time of the processor was the same, about 0.4 s in four threads. In the slowest round of each,
Windows took 70 and 110 ms longer than usual to activate the window.

**Looked at:** pictures of the window with some of its thumbnails missing, printed by the window
itself, at 125% with thumbnails of 32, 64, 96 and 256 pixels. The sign is sharp and in the middle
of each.

With the change taken back in ten ways, one at a time, at least one test failed each time.

**The owner** tried it on his desktop on the same day, in a build that also had the change for
photos that are still loading. He was asked to open the window, to look for an empty frame and for
captions over each other, and to change the size of the thumbnails. He found that all of it works
very well.

### The Photo Manager while a backup is restored

*When: 2026-12-15 · Windows: "the same computer", which the part does not name · Screen: not written
down · By: the tests, a model and the owner.*

[Decision 0069](decisions/0069-photos-have-their-tiles-while-they-are-loading.md). On 2026-12-15 a
backup of the same 153 photos, 360 MB, was restored into an empty profile with the Photo Manager
open, on the same computer and in the same way. The program wrote a line into its log for each
photo that came onto the desk and for each thumbnail, in builds made for that alone. From the
moment that the restored profile took over, two rounds each:

| | With the tiles alone | And with the results 30 ms at a time |
| --- | --- | --- |
| The last photo | 3.72 s | 3.88 and 4.02 s |
| The last thumbnail | 3.83 and 3.85 s | 3.92 and 4.06 s |
| The longest time without a new thumbnail | 1.9 and 2.0 s | 0.16 and 0.22 s |
| A thumbnail after its photo, mostly | 0.7 and 1.0 s | 0.11 and 0.12 s |
| A thumbnail after its photo, at most | 2.4 and 2.6 s | 0.20 and 0.27 s |

Before, the list had no tile at first and got its last one 3.2 to 3.3 s after the first. Without
windows for the photos, on a hidden desktop that has no stand-in for Explorer, its length changed
47 times. An ordinary start with these photos took as long as before: the last photo came after
3.37 to 3.47 s, and after 3.41 to 3.51 s without the slices, three rounds each.

With the change taken back in fourteen ways, one at a time, at least one test failed each time.
Four of them were noticed only after the smoke tests had been made stricter.

**The owner** was asked on the same day to restore a backup on his desktop with the Photo Manager
open, and to see whether the tiles stay in their places and fill steadily. He found that all of it
works very well.

### The default style and its window

*When: 2026-12-05 · Windows: not written down · Screen: 125% and 200% · By: the tests, a model and
the owner.*

[Decision 0021](decisions/0021-new-photos-take-a-default-style.md). On 2026-12-05 the tests opened
the window on a hidden desktop at 125%, looked at its sample on the screen after changes of the
style and of the picture, and ran the program there: a photo dropped into the Photo Manager took the
style of the profile, one dropped on a thumbnail took the look of that photo, and the buttons of
both windows did what the help says. A picture of the window was looked at in English and in
Russian. The tests passed at 125% and at 200%. On the same day the owner tried it on the real
desktop and found it good: the window, opened from both menus, the display scale, and the help. Then
he tried the contrast themes of Windows as well, and the pictures that he sent show the window as it
should be in a light and in a dark one, with a photo of his in the sample. The pictures of the help
were made that day on a screen at a real 200%, after signing in at that scale: the window, and the
two menus of the tray icon with their new item. The pictures of all the other windows came out as
they are in the help, but for four of the Photo Manager that were left as they were, see
[the lessons](lessons.md#dwm-themes-and-contrast). The download page of the site shows the menu with
its new item, and was looked at in windows of 1024 and 375 px.

### Disabled labels in smooth letters

*When: 2026-12-20 · Windows: 11; Windows Sandbox; 10 22H2, in another part · Screen: "the scale of
his screen" for the owner, which is not named; 200% for the pictures made in the sandbox · By: the
tests, a model and the owner.*

On 2026-12-20 the label Text in the properties of several photos was written in smooth gray
letters, as the text of a disabled toolbar button is; before, Windows embossed it. The tests print
a disabled label of the toolkit and that of the properties window, and failed without the change.
The pictures of the window of the default style were made again in Windows Sandbox at 200%, in
every language; the label there was looked at in English. On the same day the owner opened the
properties of several photos on Windows 11, at the scale of his screen, with the usual colors and
with two contrast themes, a light and a dark one, and found them all good. For Windows 10 see
[Windows 10 22H2 with two monitors](#windows-10-22h2-with-two-monitors).

### A photo added on top of another one

*When: 2026-12-15 · Windows: 11 build 26300; 10 22H2, in another part · Screen: not written down
· By: the tests, a model and the owner.*

Until 2026-12-15 only the second and the later ones of several photos that were added together were
turned from the photo below. One that was dropped or pasted alone covered that photo exactly. Copies
of the program on a hidden desktop, on Windows 11 build 26300, with a clipboard of their own, showed
it: over a photo turned by 10 degrees, a pasted bitmap and a pasted file lay at 10 degrees, and three
files at 10, 7 and 4. Since the change the first one is turned by 3 degrees too. The tests paste a
bitmap and two files over a photo, and drop one file on its tile.

**The owner** was asked on the same day to drop one file from Explorer on a photo on the real desktop,
and to paste a picture through the menu of a photo, and to see the edges of the photo below both
times. The answer was that everything works as it should. For Windows 10 see
[Windows 10 22H2 with two monitors](#windows-10-22h2-with-two-monitors).

### Many photos added on top of another one

*When: 2026-12-15 to 2026-12-18 · Windows: 11 build 26300; Windows Sandbox, build 26100; 10 22H2, in
another part · Screen: 2560 x 1440 at 125%; the owner also in a Remote Desktop session with two
monitors · By: the tests, a model and the owner.*

[Decision 0070](decisions/0070-many-photos-added-on-another-one-are-a-heap.md). On 2026-12-15 the
owner dropped very many photos at once on the real desktop and found the last ones upside down. On
the same day a copy of the program with the heap was given real photos on a hidden desktop, on
Windows 11 build 26300 with a screen of 2560 x 1440 at 125%. They were pasted over a photo in the
middle of the screen, 5, 20, 70 and 200 of them, and 70 over a photo in the bottom right corner and
over one that was turned by 60 degrees. The places and the angles that the program saved were drawn
by a script and looked at. No photo was further from upright than 12 degrees, or than the one that
lay at 60. The heap in the corner grew to the left and up. Known: the script drew the photos, not the
program.

**The owner** was asked on the same day to drop many files on a photo in the middle of the real
desktop and then on one near its edge, and to see that none lies on its side and that the heap does
not go beyond the edge. The answer was that everything is excellent. For Windows 10 see
[Windows 10 22H2 with two monitors](#windows-10-22h2-with-two-monitors).

**While nobody is connected to the session**
([decision 0080](decisions/0080-a-photo-added-while-nobody-is-connected-takes-the-monitor-of-the-others.md)).
On 2026-12-18 the program was started in Windows Sandbox, build 26100, with one monitor of 2560 x
1440 at 125% that had become `WinDisc`, and with a photo of a monitor on the left that was not
there. Six files were dropped on that photo in the Photo Manager and one on no photo. Before, all
seven had `WinDisc` for their monitor and lay beside it. Now they have the monitor of the photo and
lie on it. With that all the tests passed there, while the session was connected and while nobody
was: 467, 595 and 72.

**The owner** was asked on the same day to try the build of the branch in his Remote Desktop session
with two monitors: to drop several hundred pictures on a photo of the monitor on the left, to close
the connection while they were being added, and to open it again. The heap should lie around that
photo, with photos of its size. The answer, with a picture of the heap, was that it worked fine.

### The size of a photo without its shadow, and upright photos on whole pixels

*When: 2026-12-05 · Windows: not written down · Screen: 100%, 125%, 150% and 200% · By: the tests, a
model and the owner.*

[Decision 0026](decisions/0026-the-side-of-a-photo-does-not-count-its-shadow.md). On 2026-12-05 a
bench that was not committed drew the sample of the default style at 100%, 125%, 150% and 200% with
every width of the shadow, with the code before and after, and the pictures and the levels of the
pixels across each edge were looked at. Before, the photo went from 207 to 198 pixels at 100%, and
its light line was on two sides, on four or on none. After, the photo kept its place and its size,
and every side had the dark and the light line. A photo turned by 12 degrees looked the same before
and after, photos turned by 90, 180 and 270 degrees had the edge of an upright one at 100%, and a
photo without a frame had sharp edges where they were mixed with the background before. The tests
passed at 125%, on a hidden desktop: among them the window of the default style, whose sample keeps
the pixels of its frame while the slider of the shadow goes from one end to the other. On the same
day the owner tried it on the real desktop at 100%, 125% and 200% and found all well. He was asked
to look at the photos of his profile, which had to be as large as they were, at the slider of the
shadow in the properties and in the window of the default style, and at the edges of photos at 0 and
at 90 degrees on the wallpaper.

### The first photos of a new profile

*When: 2026-12-05 to 2026-12-08 · Windows: 10 22H2 on 2026-12-08; not written down for 2026-12-05
· Screen: 125% for the tests; not written down for the owner · By: the tests, a model and the
owner.*

[Decision 0027](decisions/0027-the-first-photos-are-drawn-by-the-program.md). On 2026-12-05 the
smoke tests started the program with an empty profile folder on a hidden desktop at 125%: it kept
five photos at the places and in the order of the layout, with pictures that were, pixel for pixel,
the ones that the code draws, and the Photo Manager opened below them with five thumbnails. A second
start added nothing, and neither did a start with an empty list and no pictures, as deleting all the
photos leaves a profile. The layout was counted for screens from 800 x 300 to 7680 x 4320 and scales
from 100% to 300%, and the pictures were looked at in sheets that a bench made, with the frames of
the program and its Photo Manager, for desktops of 1536 x 864, 1366 x 768 and 1024 x 600 logical
pixels. On the same day the owner tried a first start on the real desktop and found all well. The
owner was asked to look at the place of the photos and of the window on the main monitor, also with
a second monitor and at 100%, at the pictures in their frames and in the Photo Manager, at moving,
changing and deleting the photos, and at a second start. Not known to be tried: which of these, and
at which display scales. On 2026-12-08 the owner saw a first start on Windows 10 22H2 as well, see
[Windows 10 before version 22H2](#windows-10-before-version-22h2).

### The pointer while the photos come

*When: 2026-12-16 · Windows: 11 build 26300; Windows Sandbox, build 26100 · Screen: 125% in the
sandbox; not written down for the owner · By: the tests, a model and the owner.*

On 2026-12-16 the owner saw the pointer flicker between the arrow and the arrow with a ring while
the photos of his profile came, over the windows of all programs, on Windows 11 build 26300.

**Measured** on the same day in Windows Sandbox, build 26100 at 125%, with a copy of that profile
of 153 photos. A script had Explorer open a shortcut to the program, the pointer was moved all the
time over a window of Explorer, and another program asked for its shape every millisecond or two.
Two rounds each:

| | Before | Since |
| --- | --- | --- |
| Changes of the shape that were seen | 162 and 194 | 2 and 4 |
| The pointer had the ring | 1.3 and 1.4 s | 0.05 and 0.07 s |

What is left is the ring of the start itself, which goes before the first photo is there. On build
26300 thirty transparent windows, shown by a small program that was started with the same feedback,
changed the shape 61 times, and once with the empty window made before them.

The empty window makes the start 8 ms longer: from the first call to the first window like that of
a photo, a small program took 5.6 to 9.0 ms without it and 13.5 to 15.0 ms with it on the real
desktop. One round in eight without it and two with it took about half a second, waiting for the
window of the photo, and are not counted. In the Sandbox the first photo was there 0.3 to 0.4 s
after the start, before and since.

With the call of `win::EndStartFeedback` taken out, `PointerDoesNotFlickerWhileThePhotosCome`
failed: it counted 15 and 17 changes for 30 photos.

**The owner** tried it on his desktop on the same day. He was asked to start the program from
Explorer, and to look whether the ring comes once at the start and not again. The pointer does not
flicker any more.

### The memory while the photos come

*When: 2026-12-19 to 2026-12-20 · Windows: 11 build 26300; Windows Sandbox, build 26100 · Screen:
2560 x 1440 at 125% in the sandbox; not written down for the owner · By: the tests, a model and the
owner.*

On 2026-12-19 the owner saw Task Manager show Polar Pins with 224.5 MB right after the start with
his profile of 153 photos, and with 5.4 MB a little later, on Windows 11 build 26300.

**Measured** on the same day in Windows Sandbox, build 26100, at 2560 by 1440 and 125%, with a
copy of that profile. A small program started Polar Pins before and since
[decision 0091](decisions/0091-the-photos-of-an-opened-profile-keep-no-pixels-once-drawn.md) in
turns, three times each, and noted every 50 ms its memory, its processor time and how many photos
it showed. Private working set is the memory that Task Manager shows:

| | Before | Since |
| --- | --- | --- |
| Most private working set | 224 to 227 MB | 68 to 69 MB |
| Private working set 5 seconds after the last photo has come | 224 to 227 MB | 5 MB |
| All 153 photos shown after | 4.4 to 5.5 s | 4.4 to 4.6 s |
| Processor time of the start | 9.8 to 11.9 s | 9.8 to 10.4 s |

The decision has the other numbers. The two tests of the change were written first, and failed
without it: `DeskKeepsNoPixelsOfThePhotosOfAProfileOnceTheyHaveBeenDrawn` and
`PhotoKeepsNoPixelsOnceDrawnAsSharpAsItNeeds`.

**The owner** tried it on his desktop on 2026-12-20, with the same profile. He was asked to look at
Task Manager while the photos came, to turn on the grips of all photos right after the start, to
restore a backup, and to try a start at logon. The program took about 35 MB while the photos came,
and about 85 MB while a backup was restored. The grips come after a wait that he found acceptable.

**When Explorer starts again,** every photo is drawn again, and since 2026-12-20 none of them keeps
its pixels after that either. Measured on that day in the same way, with Explorer ended 12 seconds
after the start and started again 3 seconds later, three times each: the program took 205 to 206
MB until 10 to 13 seconds after the last photo had come back, and takes 59 to 60 MB at most now,
and 6 MB as soon as the last photo is back. All the photos were back after 6.2 to 7.0 seconds
before, and after 6.1 to 6.2 seconds since. The test of the change,
`DeskKeepsNoPixelsOfThePhotosThatItDrawsAgainForANewExplorer`, was written first, and failed
without it. The owner restarted Explorer on his desktop on the same day, with his profile: the
program took about 55 MB while the photos came back.

**What was left while the photos come** was looked into on 2026-12-20 with a build that noted every
25 ms where the pixels were, three starts in Windows Sandbox: 54 to 62 of the 69 to 78 MB were
pictures that the loader had decoded and that waited to be drawn.
[Decision 0092](decisions/0092-the-loader-works-only-a-little-ahead-of-the-photos.md) has the
numbers. Since the loader works only 16 photos ahead of those that have been handled, three starts
of each program in turns gave:

| | Before | Since |
| --- | --- | --- |
| Most private working set | 67 to 76 MB | 20 MB |
| All 153 photos shown after | 4.4 to 4.9 s | 4.4 to 4.7 s |
| Processor time of the start | 10.0 to 10.4 s | 8.5 to 9.2 s |

`LoaderWorksOnlyALittleAheadOfThePhotosThatHaveBeenHandled` was written first, and failed without
the change. The owner tried it on his desktop on the same day, with his profile: under 20 MB at
the start and about 30 MB while a backup was restored, instead of about 35 and 85 MB, and the
program starts much faster than before. Why it is faster there and not in Windows Sandbox was not
looked into.

**Since the pictures that the photo windows ask for count as well,** measured on the same day with
Explorer ended 12 seconds after the start and started again 3 seconds later, three times each: 59 to
61 MB at most before, 19 to 20 MB since, and all the photos back after 6.1 to 6.3 seconds as
before. `PicturesThatPhotoWindowsAskForCountWithThePhotos` was written first, and failed without
the change. Turning on the grips of all photos after a while was not measured: their windows ask
for their pictures in the same way. The owner tried it on his desktop on the same day, with his
profile. He was asked to restart Explorer, to turn on the grips of all photos after a while and
to turn a photo with the wheel right after: the most memory that he saw was 8.5 MB.

### The desk of the photos without Explorer

*When: 2026-12-14 · Windows: 11 build 26300; Windows Sandbox · Screen: 125%, in a Remote Desktop
session; 2560 x 1440 at 125% in the sandbox · By: the tests.*

Since 2026-12-14 the integration tests have a desk with the windows of its photos
(`test_photo_desk.cpp`). Until then no test had made one: a hidden desktop has no Explorer, so the
program finds no window there to own the photos, and the smoke tests run it without a single
photo window. These tests give their hidden desktop the two windows by which the program knows
Explorer (`StandInDesktop`), name the place of the pointer themselves (`PointerPlace`) and list
displays of their own (`StandInDisplays`). Tried on that day, on Windows 11 build 26300 at 125%,
in a session with somebody connected through Remote Desktop:

- Each new photo lies on top, in the order of the windows as Windows lists them and in the order
  that is saved. A photo that is brought to the front or sent to the back, and one that is taken
  away, leave the others in theirs.
- The dimming layer lies under the photos that are worked on and over the others. It follows a
  dimmed photo that a command moves, and it goes when all or none are worked on. A dimmed photo
  under the left button is bright until the button is released.
- Without the windows of Explorer the photos are kept as they would be saved, and the log says so
  once each time. When those windows come, the photos get theirs, in their order. When they go and
  others come, as after Explorer has started again, the photo windows, which were left without an
  owner, are made again under the new one, and the layer with them.
- A photo that is dragged out from under another and pushed back lies on it, and stays under it
  with natural shuffling turned off. The same after a command has put one photo over the other.
  The wheel turns a photo after a drag without changing the order.
- Locked photos are neither dragged nor turned, also one that comes while they are locked.
  Turning and resizing unlocks them. A double click shows and hides the grip of its photo.
- The chosen photos get the angle, the width, the height or the look of the lead one, each the
  part of the answer of `core` that is its own, also where a photo cannot be as large as the lead
  one.
- A photo that no screen shows counts as lost and is brought back. A photo that is dropped at a
  point hangs from it.
- A photo asks once for the pixels that it needs, and again after they could not be read. One
  without pixels is not shown before it has some.
- A photo whose list names another display takes the one that is there. When the display gets
  half the resolution, or twice the scale, the photos follow, and that is saved once. With the
  option turned off they keep their size, both a photo that was there when it was turned off and
  one that came later.
- With the desk broken on purpose in 63 places, one at a time, the tests failed for 59, and for
  one they never ended, where the desk went on taking the same photo away. Three were not
  noticed. Without the limit of the size that `ApplySameSize` takes from the display, nothing
  changed: a photo on the desk has that limit in its placement already. `ApplyOrder` that hangs
  windows one under another only from the third on, and `ApplyOrder` without the swap of the
  first window with the highest, gave the same order in the end. What the swap is for is the
  order on the way, which these tests do not see: [lessons](lessons.md#measuring-the-z-order)
  say how to measure it.
- The 18 tests thirty times in a row: none failed. In Windows Sandbox at 125% on 2560 x 1440 they
  passed with all the other tests, both while the session was connected and after its connection
  was closed (`tools/tests_in_sandbox.ps1 -Disconnected`).

### The shade after a click on the desktop

*When: 2026-12-15 · Windows: 11 build 26300; Windows Sandbox, build 26100 · Screen: 100%; 1920 x
1080 in the sandbox · By: the tests and a model; the owner saw the fault.*

[Decision 0066](decisions/0066-a-window-told-that-it-is-not-active-is-not-the-foreground-window.md).
On 2026-12-15 the owner saw the other photos stay dimmed after the properties of a photo had lost
the foreground, on Windows 11 build 26300, also with the window of another program in front of
them. Tried on that day:

- **A model on a hidden desktop,** on build 26300: two threads of one program, one with a window
  that owns a window of the other, as the desktop of Explorer owns the photos. A message that the
  second thread posted to itself from `WM_ACTIVATE` still saw its own window as the active one
  of the queue in 88 and in 96 of 200 rounds, after the first thread had made its window the
  active one.
- **The program with Explorer, in Windows Sandbox:** build 26100 at 100% on 1920 x 1080, in a
  Remote Desktop session that `polarpins_sandbox_session` held, with a new profile and its five
  photos. A script clicked with the mouse on the title of a window that works on photos and then
  somewhere else, and looked each time for the window in the foreground and for the dimming
  layer ([lessons](lessons.md#windows-sandbox-and-remote-desktop) say how). It ran with the
  program as it is now, and with the program built so that every window counts as active, which
  is what it did before:

  | After | Before the change | Now |
  | --- | --- | --- |
  | the properties of a photo, a click on the desktop | the shade stayed 35 times of 40 | 0 of 40 |
  | the properties, a click on the window of another program | 0 of 20 | 0 of 20 |
  | the properties, the menu of a photo opened with the right button and closed with Esc | the properties had the foreground and the shade again, 6 of 6 | the same, 6 of 6 |
  | the same menu, closed by a click on the desktop | the desktop had the foreground and the shade stayed, 10 of 10 | the desktop had it and the shade went, 10 of 10 |
  | a Crop Board, a click on the desktop | 18 of 20 | 0 of 20 |
  | the Photo Manager, set to bring forward and with one photo selected, a click on the desktop | 18 of 20 | 0 of 20 |

  Before each click away the window had the foreground and the others were dimmed, in every
  round of every row. A first run of the properties alone, with the program of the day before,
  had 33 of 40 and 19 of 20 after a click on the desktop and 0 of 40 after one on the other
  program. Three seconds later the shade was still there. Once it had stayed, a click on the
  other program left it, as the owner had seen, and a click on the properties and then on the
  other program took it away.
- In both runs before the change, one of the first 40 clicks on the desktop left the properties
  in the foreground. Why is not known. With the change none of the 40 did, which is too few to
  say that it is gone.
- **The tests:** `test_photo_editors.cpp` asks the editors about the properties, a color chooser,
  the question before a deletion and a Crop Board while another window of the thread is the
  active one. Its three tests failed before the change, and they and
  `ManagerKnowsWhenAnotherWindowHasBecomeTheActiveOne` failed with `TopLevelWindow::active`
  answering yes to everything. The three test programs passed on build 26300 at 100%, in a
  session with somebody connected through Remote Desktop, and none was skipped.

### An editor that opens in the background

*When: 2026-12-23 · Windows: Windows Sandbox, build 26100; 11 build 26300 · Screen: 2560 x 1440 at
200% in the sandbox, and 125% for the tests there; not written down for the owner · By: the tests, a
model and the owner.*

[Decision 0106](decisions/0106-a-window-tells-that-its-title-is-drawn-as-active.md). On 2026-12-23
two of three pictures for the Store showed a Crop Board in the foreground and the other photos
bright, when it was the first window after the sign-in. Tried on that day in Windows Sandbox, build
26100 at 200% on 2560 x 1440, in a session that `polarpins_sandbox_session` held, with real clicks:

- **What Windows says.** A build wrote down the messages of the window, with the foreground at each
  of them, and every answer of `UpdateShading`. With the script of the pictures for the Store, the
  Crop Board opened while Search or Start had the foreground. It heard `WM_ACTIVATEAPP` and
  `WM_ACTIVATE`, and `UpdateShading` rightly found nothing to dim, 16 ms after the window had
  appeared. The click on the title 370 ms later brought `WM_NCACTIVATE` alone, with the Crop Board
  already in the foreground, and `UpdateShading` was not asked. In that run a console window took
  the foreground for 40 ms after another 370 ms, by chance, and with that the shade came: the
  picture was right that time. So it is no race: `GetForegroundWindow` was right whenever it was
  asked.
- **Every way to the front.** A script gave the foreground to a window of Explorer, had the program
  open an editor behind it, and brought that forward. It then looked whether the dimming layer was
  visible:

  | The editor, and how it came to the front | Before the change | Now |
  | --- | --- | --- |
  | a Crop Board, a click on its title | the others stayed bright 3 times of 3 | 0 of 3 |
  | the properties of a photo, the same | 3 of 3 | 0 of 3 |
  | the question before a deletion, the same | 3 of 3 | 0 of 3 |
  | a Crop Board, a click into its picture | 2 of 2 | 0 of 2 |
  | a Crop Board, a click on its button on the taskbar | 2 of 2 | 0 of 2 |
  | a Crop Board, the window over it closed | 2 of 2 | 0 of 2 |
  | a Crop Board, Alt+Tab | 1 of 1 | 0 of 5 |

  The program was started anew for each round, but for the one of Alt+Tab before the change. Once
  one of its windows has been clicked, Windows lets it take the foreground, the next editor opens
  in front, and all is well: that is why the fault came and went. A click on another photo left
  the window of Explorer in the foreground, and nothing was dimmed, before and now.
- **A click on the desktop instead,** with the editor still behind a window of Explorer or behind
  Start: the editor had the foreground for 3 to 42 ms, in 16 cases that were written down, and
  then the desktop. A first version of the change asked at once, and the layer was visible for 4
  ms, 2 times of 2. Now it was not shown at all, 10 of 10.
- **The first Crop Board after a sign-in,** with a new user of the sandbox each time: Start opens
  by itself, the program opens the Crop Board under it, Esc closes Start, which keeps the
  foreground, and a click on the title brings the Crop Board forward. The others stayed bright 3
  times of 3 before the change, and were dimmed 10 times of 10 with it.
- **The table of [the shade after a click on the desktop](#the-shade-after-a-click-on-the-desktop)**
  once more, with the program as it is now, at 200%:

  | After | Now |
  | --- | --- |
  | the properties of a photo, a click on the desktop | the shade stayed 0 times of 20 |
  | the properties, a click on the window of Explorer | 0 of 10 |
  | the properties, the menu of a photo opened with the right button and closed with Esc | the properties had the foreground and the shade, 6 of 6 |
  | the same menu, closed by a click on the desktop | the shade went, 10 of 10 |
  | a Crop Board, a click on the desktop | 0 of 20 |
  | the Photo Manager, set to bring forward and with one photo selected, a click on the desktop | 0 of 20 |

  Before each of them the window had the foreground and the others were dimmed. A thread of the
  script looked at the layer all the time that a menu was used: it did not go and come back in
  the 6 rounds with Esc, and went once in each of the 10 others.
- **The tests:** `EveryEditorTellsWhenItComesToTheForegroundThoughItWasActiveBefore` has the
  properties, a color chooser, the question before a deletion and a Crop Board, and
  `ManagerSaysWhenItComesToTheForegroundThoughItWasActiveBefore` the Photo Manager. Both failed for
  every window without the change, and also when it asked at once. The three test programs passed
  in Windows Sandbox at 125%, 516, 687 and 79 tests, and none was skipped.
- **On a real desktop** the owner tried it on the same day, on Windows 11 build 26300, with a script
  that opens the Crop Board behind the window in use, and found nothing wrong. The display scale was
  not noted.

### The order of the photos that Windows undoes, and a heap moved one window at a time

*When: 2026-12-15 · Windows: 11 build 26300; Windows Sandbox, build 26100 · Screen: 2560 x 1440 at
100% in the sandbox; 100% for the tests; the owner through Remote Desktop, at a scale that is not
written down · By: the tests, a model and the owner.*

On 2026-12-15 the owner tried the change of
[the shade after a click on the desktop](#the-shade-after-a-click-on-the-desktop) on his desktop,
Windows 11 build 26300 through Remote Desktop, with some thirty photos that lie on one another,
and found:

1. With the properties of a photo open, after Win+D and a click on the button of the program
   on the taskbar, the other photos were not dimmed again.
2. With the properties of a photo that lies under others, a click on the desktop took the shade
   away, but the photo stayed on top: for a moment it went back under the others, then it was
   on top again.
3. Opening a Crop Board or the question before a deletion now and then made all the photos
   flash once, as if their order was built anew, once also when a Crop Board closed. Never with
   the properties, which he opened most often.
4. The same three with a selection in the Photo Manager: the first not every time, the third
   more often than with the other windows.

Tried on that day in Windows Sandbox, build 26100 at 100% on 2560 x 1440, in a Remote Desktop
session that `polarpins_sandbox_session` held: a profile with thirty photos of 300 pixels in a
heap, six by five, and a script that did the same with the mouse and the keyboard, while it
wrote down the order of the windows of the program about every millisecond and what the screen
showed of each photo about 30 times a second ([lessons](lessons.md#windows-sandbox-and-remote-desktop)
say how). With the program of that morning, and with it as it is now:

| What | Before | Now |
| --- | --- | --- |
| The properties of the bottom photo, a click on the desktop: the photo was left on top of the heap | 9 times of 9 | 0 of 8 |
| The Photo Manager, set to bring forward, with one photo selected, a click on the desktop: the same | 8 of 8 | 0 of 8 |
| The properties, Win+D, the button on the taskbar: the others were not dimmed again | 9 of 9 | 0 of 8 |
| The same with the Photo Manager | 8 of 9 | 0 of 8 |

- **What Windows did** showed in the notes each time. After Win+D and the button, the photo was
  on top with the layer under it, and 1 to 3 ms later every photo was back where it had been,
  with the layer shown under all of them. After a click on the desktop the notes had the last of
  it: the photo on top without the layer. With five photos instead of thirty, a first run had
  the photo left on top after 5 of 6 clicks, and with the Photo Manager after 3 of 4.
- **The flash of the third finding was not seen as such,** neither in the orders nor on the
  screen, while the windows were in their order before. What the notes showed after the order
  had been left wrong, and the old code of the desk says the same without it: to let one photo
  sink to its place, it moved every photo over that place, one after another, about thirty
  moves for a photo from the top of thirty. Orders on the way were noted, such as a photo
  thirteen and then twenty places down on its way from the top to the twenty-fifth place, within
  some 20 ms, and the screen showed a photo over its neighbors meanwhile. Now it is one move.
  `DeskMovesOnlyTheWindowsThatAreOutOfPlace` counts them with eight photos: at most three for
  a photo that comes forward and one for a photo that goes back, where the old way failed four
  of its checks. How long the moves take was not measured: the times in the notes differ by
  more from run to run than between the old way and the new one.
- **The properties were as likely to show it as the other windows** in these runs. Why the owner
  never saw it with them is not known.
- **One picture of the screen with two bright photos** is left. When the bright photo changes
  while the layer is shown, as when a Crop Board closes and the properties of another photo have
  the foreground again, the screen had the new photo bright where it lay, still under the
  others, and the old one bright on top: in 4 of 6 times before, in 6 of 6 once only the
  windows out of place were moved, and in 2 of 6 since the photos are moved before the layer is
  drawn anew. In the run between, the windows had been in their new order for 21 ms when the
  screen showed such a picture: in that session a new drawing of the layer was on the screen
  sooner than a new order of the windows. Whether a screen without Remote Desktop does the same
  is not known.
- **The tests:** `DeskPutsItsWindowsBackWhenWindowsHasMovedThem`,
  `DeskMovesOnlyTheWindowsThatAreOutOfPlace`, `DeskShowsTheLayerOnlyUnderThePhotoThatStaysBright`,
  `PhotoSaysWhenItHasAnotherPlaceInTheOrder` and `ManagerSaysWhenItIsBackFromBeingMinimized`
  each failed with its part of the change taken out, and `test_window_order.cpp` tries every
  order of up to seven windows. The three test programs passed on build 26300 at 100%, in a
  session with somebody connected through Remote Desktop, and none was skipped.

### All the photos of a large heap gone for a moment

*When: 2026-12-15 · Windows: 11 build 26300; Windows Sandbox, which says that it is build 26100
· Screen: 2560 x 1440 at 125%; the owner through Remote Desktop · By: the tests, a model and the
owner.*

Later on 2026-12-15 the owner tried the change above on his desktop, Windows 11 build 26300
through Remote Desktop, 2560 x 1440 at 125%, with a profile of 153 photos that lie in a heap.
The first two findings were gone. The third was not, and he had found two ways to it:

1. Another program maximized over the photos, Win+D, Delete in the menu of a photo that lies
   under others, and No in the question: the photos flashed when he answered, every time, and
   now and then when the question opened. While the Snipping Tool recorded the screen it was the
   other way round.
2. The properties of a photo, the Photo Manager with three photos selected, the properties in
   front and the Photo Manager again, the properties closed, and the Photo Manager closed: the
   photos flashed then.

**His recording** of the first way, 30 pictures a second, was read picture by picture
([lessons](lessons.md#windows-sandbox-and-remote-desktop) say how). The question fades in over
all the photos. Then two pictures, 67 ms, show 27 photos and the icons of the desktop where the
others were. By their places in `photos.ini` and the thumbnails of the profile, the ones left are
the 27 lowest of the heap, all bright, the photo of the question still under its neighbors.
Then, for some 80 ms, all the photos are there with the layer over every one of them, also over
the photo of the question. Then the picture is right.

**In Windows Sandbox,** which says that it is build 26100, at 125% on 2560 x 1440 in a session
that `polarpins_sandbox_session` held, a script did both ways with the mouse and the keyboard on
a copy of that profile, with a window of Explorer for the other program, three or four rounds of
the first way and two or three of the second in a run. It noted the order of the windows, now
with the desktop and the windows of other programs among them, and looked at the screen 16 to 32
times a second. Four runs with the program of that morning: one as it was, two with a build that
noted every question and news of Windows about the place of a window
([lessons](lessons.md#windows-sandbox-and-remote-desktop)), and one in which that build made
every such news take half a millisecond longer:

- **No photo was gone** in any of them. What the owner saw did not show there.
- **Windows moved all the windows that the desktop owns, some 20 times in a run of five
  rounds.** When the menu of the photo closed, it asked the layer and the 153 photos in under a
  millisecond, took 3 to 8 ms to move them and 8 ms to tell them, and nothing was to change. When the
  question had opened, Explorer left the desktop that Win+D had raised: its questions took 19
  to 62 ms, the longer while the program painted the layer, which took 40 ms. The photo of the
  question had come forward meanwhile, and Windows put the layer and 142 photos over it. In 12
  of 13 rounds the notes of the order had that photo back under the others with the layer shown
  over it, for 1 to 3 ms, until the desk had put it forward again. That is the last of the
  owner's pictures but one. When the question was answered, the photos were asked in 4 ms and
  told in 10 to 11 ms.
- **The desktop went down alone** when Explorer left it: the photos stayed over the minimized
  window of Explorer until the desktop was the active window again.

**With the change** ([decision 0067](decisions/0067-photos-stay-where-they-are-when-windows-moves-them-without-lifting-them.md)),
four runs of the same steps as it grew, the last one with the program as it is now:

| What | Before | Now |
| --- | --- | --- |
| The photo of the question was put back under the others while the question opened | in 12 of 13 rounds | in 0 of 12 |
| Windows that heard from Windows of another place, in a run of five rounds | 1,685 to 1,979 | 463 to 618 |
| Lines that the build noted in such a run | 11,561 to 12,697 | 6,103 to 7,606 |

- **Of 17 moves by Windows in the last run, 10 were refused.** Four of the others moved 153 or
  154 windows each: the three by Win+D, which lifts the photos over the other program, and one
  when the question was answered, after which the photos lay where they had lain. Three named
  a window over the others and moved nothing. After Win+D the photos lay over the raised
  desktop as before.
- **The desk went down by itself** each time that the question had opened after Win+D, 93 to
  223 ms after the last move by Windows had begun: 154 windows in 3.2 to 16.8 ms with one
  request, nine times, and in 50 to 65 ms one window after another in the first of the four
  runs. In the
  notes of the order, no photo lay over one that it belongs under at any moment of the first
  way.
- **The order was applied 11 times in the last run,** by a timer that every news starts again.
  With a message that the program posted to itself, in the run before, it was 469 times: once
  for nearly every window that Windows told.
- **The tests:** `DeskKeepsItsWindowsInPlaceWhenWindowsMovesThemWithoutLiftingThem`,
  `DeskLetsWindowsLiftItsWindowsOverThoseOfOtherPrograms`,
  `DeskGoesDownToTheDesktopFromItsLowestWindowUp`,
  `DeskPutsItsWindowsBackInOrderOnceWindowsHasMovedThem`, which takes the place of
  `DeskPutsItsWindowsBackWhenWindowsHasMovedThem`, and
  `PhotoAsksBeforeSomebodyElseGivesItAnotherPlaceInTheOrder`. The code was broken in nine
  places, one at a time, and each was noticed by at least one of them. The three test programs
  passed on build 26300, in a session with somebody connected through Remote Desktop, and none
  was skipped.
- **The owner's desktop.** The flash never showed in the Sandbox, so its absence there said
  nothing. On the same day the owner tried the program as it is now on his desktop, with the
  same 153 photos, in both of his ways: the flash was gone.
- **Not noted:** what Windows 26300 asks of the photos when Explorer leaves the raised desktop.
  The two pictures of the recording say that it takes them down before the desktop, and that
  is all that is known of it. The owner tried the program without the notes, so nothing was
  written down there: neither the questions of Windows nor where the desktop lay afterwards.
  The build that notes them, and a script that notes the order of the windows without touching
  anything, are what that would need. The script is `tools/watch_windows.ps1` since 2027-01. The
  build was not kept.

## Touch screens

### A touch screen

*When: 2026-12-24 · Windows: not written down for the computer with the touch screen; Windows
Sandbox, build 26100.10251; 11 build 26300 · Screen: a touch screen whose scale is not written down;
2560 x 1440 at 125% in the sandbox; 125% and 200% for a test of the help · By: the tests, a model
and the owner.*

On 2026-12-24 the owner tried version 0.6.1 on a computer with a touch screen. Which computer,
which Windows and which display scale was not written down.

- **What worked:** the grip of a photo, which followed the finger smoothly. Photos reordered in
  the Photo Manager, and dragged out of it and into it. Natural shuffling. Files dropped from
  Explorer on a photo. A part of the picture selected on the Crop Board, as it is right after it
  opens. The page of the help scrolled with one finger and with two.
- **What did not:** a finger held on the toolbar of the Crop Board opened a menu, and a right click
  of the mouse did too. What a finger had been held on stayed marked as under the pointer. Two
  fingers that spread on a photo turned it. On the Crop Board they zoomed only while the wheel was
  set to zoom, and once the picture had a scroll bar, one finger scrolled it and selected nothing.
  The page of the help, scrolled fast, waited a moment before each picture that it showed for the
  first time. And the program was light though Windows was set to dark, which is as it was decided
  ([decision 0007](decisions/0007-own-chrome-and-controls.md)). (Since then the program follows the
  mode of Windows: see [the dark palette](#the-dark-palette).)

On the same day a probe tried touches in Windows Sandbox (it was outside the repository then,
and is `tools/probes/touch` since 2027-01, run by `tools/probe_in_sandbox.ps1 -Probe touch`), build
26100.10251 at 125%, in a session that nobody saw. It injects them with `InjectTouchInput`: a tap,
a finger held for 1.6 s, one finger and two that move, two that spread, pinch or turn. It notes
what windows of its own get of them, and what the real program does with them on the desktop of
the sandbox: the lines of `photos.ini`, the scroll bars of the Crop Board, the button that a
toolbar calls hot, and pictures of the screen. No finger of a person was there.
[Lessons](lessons.md#touch-screens) has what Windows makes of the touches.

- **Version 0.6.1 did there what the owner had seen.** Two fingers that spread turned a photo
  from 358 to 318 degrees and left its size. Two that turned did nothing. A finger held on the
  toolbar, the status bar or the title bar of the Crop Board opened its "Edit" menu. One finger
  on a picture with scroll bars moved the picture by 149 pixels. With the wheel set to scroll,
  two fingers that spread zoomed nothing. A second after a finger had left it, the arrow of a
  section of the Settings window, a check box there, a tile of the Photo Manager and a button of
  a toolbar were still marked. A finger moved a photo, a held finger opened its menu, and the
  help scrolled, as for the owner.
- **The menu of the Crop Board,** with the change: a held finger opened none on the toolbar and
  on the status bar, and the menu of the window on the title bar.
- **What a finger had touched,** with the change: none of the five was marked a second later,
  and the tile was selected. The title of a menu still was, after a tap had opened its menu and
  a second one had closed it. A bare window with a menu bar showed the same, also with two ways
  around it.
- **The Crop Board,** with the change: two fingers that spread from 100 to 400 pixels apart
  zoomed from 50% to 142%, and back to 54% when they pinched to 150. Windows tells of two fingers
  once they have moved a little, so the first of the way is lost. One finger on a picture with
  scroll bars moved the selection, as the mouse does. Two fingers that moved by 150 pixels
  scrolled by 146.
- **A photo,** with the change: two fingers that spread to three times the distance made it as
  large as a photo may be on that screen, 384 from 250, and left its angle. Its list has the
  size with the shadow, 392 from 258. Two that turned by 45 degrees turned it from 358 to 43 and
  left its size. Two that pinched from 120 to 80 pixels, turned by 30 degrees the other way and
  moved by 150 and 100 made it 258 long, turned it to 13 degrees and moved it by 150 and 100.
  One finger then moved it as before, and a held finger opened its menu.
- **The pictures of the help, ready before they show.** No finger was needed for this one. A
  test that was not kept drew the English page from its beginning to its end in 260 steps of 60
  pixels, in a pane of 983 by 700, and timed every drawing, on Windows 11 build 26300. The help
  gets the pictures ready that are up to two heights of the pane away, while the page rests:

  | | Drawings over 16.7 ms | over 33.3 ms | The longest | The mean |
  | --- | --- | --- | --- | --- |
  | At 125%, as it was | 4 to 5 | 2 to 3 | 157 ms | 6.3 ms |
  | At 125%, to the end in one go | 5 | 2 | 157 ms | 6.2 ms |
  | At 125%, with a rest after every two heights of the pane | 0 | 0 | 6.6 ms | 5.2 ms |
  | At 200%, as it was | 9 | 5 | 122 ms | 11.1 ms |
  | At 200%, to the end in one go | 8 | 4 | 61 ms | 10.9 ms |
  | At 200%, with a rest after every two heights of the pane | 0 | 0 | 16.0 ms | 10.1 ms |

  So a page that rests now and then no longer waits, and one that is scrolled from its beginning to
  its end without a rest waits as before. (Since then that one does not wait either, as its pictures
  are made on another thread while it moves: see [the pictures of the help that the program
  draws](#the-pictures-of-the-help-that-the-program-draws).) With every picture of the page readied
  at once, which was tried first, that one had no long drawing either: the longest took 7 ms at 125%
  and 12 ms at 200%. It would hold the thirteen pictures of a page from the start, about 13 MB at
  125% and 33 MB at 200% by their sizes, and the owner chose the nearer ones for now
  ([roadmap](roadmap.md#ideas)). Getting all of them ready took 274 ms, the wallpaper at one more
  size alone 103 ms. Not measured: the memory of the program, and a slower computer.
- **One of about 250 injected gestures failed** in the windows of the probe: `InjectTouchInput`
  answered with a timeout (1460).

Later on 2026-12-24 the owner tried a program file with all these changes on a touch screen,
again without a note of the computer. What had not worked did now. Two things were new: a photo
shook while two fingers resized or turned it, and a handle of the selection on the Crop Board was
hard to hit, so that the finger moved the selection more often than not.

- **A photo under two fingers, steadier.** The probe now writes down every place and size that
  the window of a photo has while two fingers change it for 0.8 s: they spread from 120 to 170
  pixels apart or pinch back, turn by 40 degrees at 160 apart, or move together by 240 and 140.
  It counts how often the middle of the window, across and down, and its width and height went
  back against the way that they went as a whole:

  | | As it was | With the change |
  | --- | --- | --- |
  | Pinch, a touch every 16 ms: the middle went back | 37 and 7 times | 9 and 15 |
  | Turn, every 16 ms: the middle | 30 and 50 | 11 and 28 |
  | Turn, every 4 ms: the middle | 70 and 87 | 17 and 47 |
  | Turn, every 4 ms: the width and the height | 34 and 34 | 30 and 34 |
  | Move: the width and the height changed | not seen | never |
  | The menu of the photo opened afterwards | each time | never |

  As it was, the menu opened after every one of these gestures, which last a second, and lay
  where the next one began, so that two fingers that only moved did nothing at all. The fingers
  of the probe go by a pixel or less with every touch, so nothing was ever off by more than two
  pixels, before or after: the numbers say that a photo went back and forth, not how far it
  does under fingers that are fast, which is by half of what a finger went.

  What is left with the change is of the probe. It puts its fingers at whole pixels, and a photo
  that follows such fingers exactly gets larger and smaller with them: a sum of what whole pixels
  alone do gave the width and the height of the turn at 4 ms going back 30 and 32 times. The
  middle of a window can only be told to half a pixel, and goes back by that where the size
  changes. Windows has a screen for the fingers of the probe, of 54186 by 30480 units over 2560
  by 1440 pixels, but nothing between the pixels to tell. Not tried: whether a real touch screen
  tells where its fingers are more exactly, as the program now asks it, and how a photo looks
  under real fingers.
- **The handles of the Crop Board under a finger,** with the change, at 125%: one finger
  selected 240 by 180 pixels of the picture. A finger that came down 20 pixels inside the top
  left corner and went by 60 and 40 took that corner along by 60 and 40, and the other corner
  stayed. One that came down 20 pixels outside the bottom right corner took that one, and one in
  the middle moved the selection. As it was, the first would have moved the selection and the
  second begun a new one: a test shows that with the mouse. Not tried: a real finger.

The owner then tried these two changes on the touch screen. A photo no longer shook under two
fingers, and no finger missed a handle of the Crop Board. Which part of the change steadied the
photo is not known: both fingers taken at once, or their places taken more exactly. His finger
still missed the grip of a photo now and then, and he asked for the same there.

- **The grip of a photo under a finger,** with the change, at 125%: two taps showed the grip of
  a photo of 250 at 358 degrees. A finger that came down 19 pixels from the middle of the grip,
  on the photo, and went by 30 and 60 turned the photo to 15 degrees and made it 310 long,
  around the same middle. As it was, it would have moved the photo: a test shows that with the
  mouse. A finger that came down in the middle of the photo moved it. A window of the probe saw
  where Windows puts the button of a finger that moves: the message names the place where the
  finger came down, though it comes when the finger has gone 13 pixels, and the pointer is
  already there.

The owner then tried this change on the touch screen as well: his finger did not miss the grip
once. With that he has tried there all that changed because of his first trial. Not looked at on
its own: a finger that comes down beyond the edge of the photo, where only the rim of the grip
can be hit.

## Working on Polar Pins

### A new computer

*When: 2026-12-28 · Windows: 11 Pro build 26300, and its sandbox · Screen: not written down · By:
the tests and a model.*

On 2026-12-28 a model wrote [developing.md](developing.md) on the owner's computer, a Windows 11 Pro
build 26300 that has all the tools, and ran most of its commands in a fresh clone of `main` at
`698c411`, with PowerShell 7.6.11, Visual Studio Community 2026 18.13, CMake 4.5.2, Python 3.15.2,
Zola 0.22.1 and Inno Setup 7.1.0:

- **The program:** the Release build from nothing took 82 seconds and has 223 MB. The unit tests,
  `tools/check_repo.py` and `tools/format.py --check` passed.
- **The files of a release:** the installer, the portable copy and the package were made, and all 35
  checks of `tools/release_in_sandbox.ps1` passed.
- **The sandbox:** `tools/tests_in_sandbox.ps1 -Filter CropBoard` passed in a minute, with the build.
- **The site:** `zola serve` answered for four pages, and `tools/site_widths.py` passed in 95
  seconds.
- **The Build Tools without Visual Studio:** those of 2022, 17.14, built the program and a fuzz
  target. With warnings as errors they stopped at `tests/unit/test_photo.cpp`, with C4127.

The names of the packages were looked up with `winget show`, and which component of Visual Studio
2026 has which tool in the catalog that its installer keeps. Nothing was installed.

### The hooks of Claude Code

*When: 2026-12-31 · Windows: 11 Pro build 26300 · Screen: not written down · By: a model, and the
owner for one question.*

A model wrote `tools/claude_hooks.py` and `.claude/settings.json`
([decision 0124](decisions/0124-hooks-of-claude-code-keep-three-rules.md)) in a session of the
Claude desktop app, in its automatic mode, and tried them there and with Claude Code 2.1.341:

- **A refusal, in the session itself:** `cmake --version` in the Bash tool was refused with the
  reason of the hook, and ran in the PowerShell tool. Write was refused a file in a temporary
  folder whose path ends as that of the real profile does, and no file was made.
- **A question:** `ctest --version` in the PowerShell tool was put before the owner, although the
  session decides most things without him. He allowed it once, and it ran.
- **The end of a turn:** in a worktree with a source that no build list names and that has no
  notice of the license, a turn of `claude -p` without the tools to change files ended twice. The
  first time the agent was told what `check_repo.py` had found, and went on. The second time the
  person was told, and the turn ended.
- **The time:** 0.15 seconds before a tool. 2.6 seconds at the end of a turn when something has
  changed, and 0.3 when nothing has.
- **The self-test:** its 63 checks pass. Of 22 breaks made on purpose it noticed all, after two
  tests were made stronger.
- **After the first review,** on the same day, six faults were put right, each with tests that
  failed before. In the session, `out="$(cmake --version)"` in the Bash tool was refused. With
  `claude -p` in a worktree that had a source which the checks refuse: a turn that only answered a
  question ended at once, and the person was told what the checks had found. A turn in which the
  agent wrote a second such source was kept going once, the agent left the first source alone and
  said why it would not change its own, and then the person was told.
- **A second review, of those six,** by a subagent that was given the diff and the rules. It took
  24 minutes, tried some 250 command lines against the old and the new script, and broke the
  script in 38 places of its own. It found four faults that mattered. One was new: a command
  inside double quotes cut the command around it in two, so
  `"$(pwd)/build/Release/PolarPins.exe"` was no longer refused. The others: `cmake --workflow`
  runs the tests, `--profile=` with nothing after it is the real profile, and a prompt in a turn
  that is going on, as when a subagent reports, moved the start of the turn. The reader of
  commands and the end of a turn were written again.
- **The same subagent looked again,** for 20 minutes, with 450 command lines and 58 breaks of its
  own. The twelve commands that had lost their program had their verdicts back. One fault that
  mattered was left: what a subagent in the background makes worse after the turn of its session
  has ended counted as there before the next turn. A turn now goes on while such a subagent is at
  work. Of the smaller things, comments of cmd.exe and of PowerShell between `<#` and `#>`, a
  target after `build-t`, and the number of a line in what a check says were put right. The
  decision record names what the script still does not see.
- **A third look, at that commit alone,** took 8 minutes and 587 command lines. One fault that
  mattered was left: an end that did not keep the agent going still moved the start of the turn,
  also while a subagent was at work. A turn that ends then only waits now, and says nothing. One
  command line was worse than before, `cmd /c "bash -c 'cmake ...'"`, and is refused again. The
  self-test has 168 checks, and notices every break made on purpose: 91 before the third look, and
  23 in what changed after it.
- **The analyzer of the SonarQube connector was given the whole script** before the push, and
  found three things that the self-test cannot: a pattern with a reluctant quantifier, a function
  that returned 0 wherever it returned, and a list made to read its first item. They were put
  right, and the analyzer found nothing in the changed lines.
- **A report of a subagent is a prompt:** after the second report, the file of the script had the
  turn of the session as going on, which only a prompt writes there.
- **A script that breaks:** while the script could not start, for a name that was missing in it,
  the commands of the session ran: Claude Code took that for a hook that failed, not for a refusal.

Not tried: the end of a turn as it is now, in a session: with what the checks found when the turn
began, with a subagent at work, and after a turn that was stopped. A turn that an event of the
desktop app begins, without a prompt. A question of the hook about `cmake --build` with the target
that runs all the tests, or about a workflow, in a session. A
session that starts with the settings in place, which asks whether it trusts the
folder first. A session that the desktop app starts in a worktree of its own. The question in
another mode than the automatic one. A turn that ends with sources that are not formatted, other
than in the self-test. A computer without Python in the path, or without Git Bash. A session in the
cloud, on Linux. A settings file without the script beside it: Python then ends with 2, which is
the code that refuses.

### The first review before a pull request

*When: 2026-12-31 · Windows: 11 Pro build 26300 · Screen: not written down · By: a model.*

`/code-review medium` read the pull request of the hooks, number 98, after it was merged, in the
session that had written it
([decision 0125](decisions/0125-a-change-of-code-is-reviewed-before-its-pull-request.md)). It
found six faults in `tools/claude_hooks.py`, each tried with a made-up command, which the self-test
and the analysis had passed:

- The check at the end of a turn holds the agent to what it did not change, such as unfinished
  work of the owner in the folder.
- `cmake` inside `"$(...)"` in Bash is not seen.
- `<<` in quotes, as in `print(1 << 3)`, is taken for a text on lines of its own, and the lines
  after it are not read.
- A start with `--profile=` and the real profile is asked about, not refused.
- `cmake --build --target RUN_TESTS` runs all the tests without a question.
- `pwsh -c cmake ... /m` and `cmd //c cmake` pass in Bash, where Git Bash changes `/m` all the same.

They were put right on the same day, in pull request 99. Their fixes were reviewed as the rule asks
for, three times, by a subagent that was given the command for the diff and `AGENTS.md`, and
nothing of what the author thought of the change. It took 24, 20 and 8 minutes, compared the old
and the new script on 250, 450 and 587 command lines, and found four, one and one faults that
mattered. The first of them was a fault of a fix: it had passed 100 checks and 48 breaks made on
purpose.

Not tried: a review in a new session, a review of a change to the program itself, and a review
by another agent than Claude Code.

### The trials on a real desktop, kept as tools

*When: 2027-01-01 · Windows: Windows Sandbox, Windows 11 build 26100.10251, from Windows 11 Pro
build 26300 · Screen: 2560 x 1440 at 100% and at 125% in the sandbox · By: a model.*

The scripts that did on the desktop of Explorer what the owner had done, for
[the shade after a click on the desktop](#the-shade-after-a-click-on-the-desktop),
[the order of the photos that Windows undoes](#the-order-of-the-photos-that-windows-undoes-and-a-heap-moved-one-window-at-a-time),
[all the photos of a large heap gone for a moment](#all-the-photos-of-a-large-heap-gone-for-a-moment)
and [a second start of the program](#a-second-start-of-the-program), had been left in `out`,
which is not in the repository. They are tools now, and each was tried once more as a tool, with
the program as it was built on 2026-12-30.

- **The desktop of Explorer in Windows Sandbox** is `tools/desk_in_sandbox.ps1`: three of those
  scripts in one, with six steps that can be run alone. On a heap of thirty made-up photos, with
  three rounds of each part, all six were gone through in five and a half minutes, two of them
  for the sandbox: 1,051 lines of notes, 72 parts and 48 pictures of the screen.
- **The notes agree with the trials above.** After a click on the desktop, with the properties of
  the lowest photo open and with a photo selected in the Photo Manager, the photos lay as at the
  start and the layer was hidden, in 3 of 3 rounds each. After Win+D and the button on the
  taskbar, the window had the foreground again and the layer was shown, in 3 of 3 each. After No
  in the question before a deletion, and after the properties and the Photo Manager had been
  closed with their crosses, the photos lay as at the start, in 3 of 3 each. Started again
  through the Run dialog, the Photo Manager was shown and in the foreground each of four times,
  with one copy of the program throughout. It was so too when the script itself started the
  program, which proves nothing ([lessons](lessons.md#a-real-desktop-for-clicks-keys-and-notes)).
- **A fault shows in the notes.** The program was built once with every window counting as the
  active one, as it was before
  [decision 0066](decisions/0066-a-window-told-that-it-is-not-active-is-not-the-foreground-window.md).
  After a click on the desktop the layer was still shown, with the photo over it, in 1 of 3
  rounds with the properties and in 2 of 3 with the Photo Manager. In 2026-12 it was 35 of 40 and
  18 of 20, with five photos and another script, so how often it shows is not the same. The tool
  compares nothing: a reader has to see such lines, best beside the notes of the program of
  `main`.
- **The menus are read, not counted.** The scripts of 2026-12 pressed Up a fixed number of times
  in the menu of a photo, and posted a command of the Photo Manager by a number that they had
  from the sources of that day. The tool finds the items by their English texts in the program as
  it runs ([lessons](lessons.md#a-real-desktop-for-clicks-keys-and-notes)): the window that was
  asked for opened from the menu of a photo each of 22 times, and "Bring forward selected photos"
  was found off and turned on.
- **A copy of a profile** went into the sandbox in the place of the heap: a made-up one of twelve
  photos, in a session at 125%. Its log stayed behind, the twelve photos came, and the two steps
  that were asked for, the Photo Manager and the closing of both windows, were gone through in
  one round each.
- **Two faults of the tool itself showed in the first runs.** The Photo Manager of a new profile
  opened over the properties, so the step that closes both found no place to click in the title
  of the properties, and then none in the title of the Photo Manager: it failed in 3 of 3 rounds
  and in 2 of 2. The Photo Manager is now moved below the title of the properties, with the
  middle of its own title beside them. And that step, run alone, left "Bring forward selected
  photos" off, so that a selection changed nothing: it turns it on now, as the step before it
  does.
- **A reviewer that had not written the tool found more,** by reading it and by trying lines of
  it on made-up folders. The click "on the desktop" went to the window of Explorer in every
  second round of that step, since the script had put the window where it had found the desktop
  empty at its start: in the run above, Explorer had the foreground when the properties opened
  in such a round. The tool deleted its work folder first, and a profile or a program in that
  folder with it. Pictures of a part that failed came out under the name of the next part. A
  folder with a square bracket in its name, and under Windows PowerShell 5.1 a profile folder
  with a blank and a backslash at its end, stopped the tool when it had deleted its folder
  already. All of these were put right, with some smaller ones.
- **A second and a third reviewer read the changes,** and each found a way past the new check
  of what is in the folder that is deleted. A comparison of the paths did not hold against a
  blank or a dot at the end of a name, a short name or a link. A file with a name of its own,
  put into the folder and looked for in the others, held against eleven such ways, and not
  against a link to a folder in it. So the tool deletes nothing now that it did not make in the
  same run: each run makes a folder with a name that nothing else has, in the folder that it is
  given, and deletes that one at its end. A run of one step, with a file that had been in the
  given folder before, left the file there and took its own folder away. A made-up profile with
  the folder of a run in it, named by the short name of the profile, was copied once, and
  without that folder.
- **A fourth reviewer read that change,** tried its lines on 29 made-up cases under both shells,
  with a list of every file before and after, and found nothing gone or changed. It found that
  a blank or a dot before a backslash at the end of a path named two folders, that a folder for
  the notes which cannot be made was noticed only after the session, and four smaller things.
  They are put right: twelve ways of writing a path gave the folder that was named, six folders
  that the tool is to refuse were refused before anything was made, and one step ran again.
  Nobody has read these last lines but their writer.
- **The order of the windows on the desktop of a person** is noted by `tools/watch_windows.ps1`,
  which only looks. In the sandbox, beside the program with the five photos of a first start, it
  noted the five photos, the windows that were there by their classes, every change of the
  order while the program was started again and ended, and ended by itself when the program
  did. With no photo on the desktop it stopped after the seconds that it was given, in the
  sandbox and on this computer. It was not tried on a desktop with Polar Pins and a person.
- **The pictures of a recording** are taken out by `tools/video_frames.ps1`, and
  `tools/frame_sheets.py` reads them. Of one second of a recording of 2026-12, the 30 pictures
  were those of the script of that day, to the byte, and so were the sheet of the pictures that
  differ, with the same number of columns, and a sheet of four pictures of the trial above. For
  two pictures and a list of photos, it printed the line of the script of that day.
- **The script of the session** clicks, presses keys and signs out, so it stops at once where the
  folder of its sandbox or the user of that sandbox is missing. Its beginning, up to that check,
  was run outside a sandbox under Windows PowerShell 5.1 and PowerShell 7, with four ways of
  treating errors each, and stopped in all eight. Without the line that sets the way itself, it
  went past the check in both. Run line by line, as in a console, a script goes on after such
  a check: a copy with nothing between its checks and its end, and a text in the place of the
  sign-out, did not get to that text, and got to it with the answer of the check turned round.
  The rest of the script never ran outside a sandbox.
- **After the changes that the first two reviews asked for,** all six steps were gone through again
  on the thirty photos, in 326 seconds: 1,062 lines of notes, 72 parts and 48 pictures, and no part
  failed. The parts ended as in the run above, each of the counts there the same. In the second
  round of the step that closes both windows, the desktop had the foreground when the properties
  opened. The other three tools were changed too, and ran again. The watcher did in the sandbox
  what it had done before. The pictures of the same second of the recording were the same to the
  byte, under names of eight digits now, and the sheets of the pictures of the script of that day
  were its sheets to the byte. The beginning of the script of the session, and its copy run line by
  line, were tried as above with the script as it is now.
- Not tried: a profile of the owner, with its 153 photos. Another size of the screen than 2560 x
  1440, and a scale over 125%. The four steps that were left out at 125%. A Windows in another
  language than English, where the taskbar names the buttons otherwise. A profile that does not
  ask before a deletion, one whose Photo Manager opens maximized, and one with the smallest
  thumbnails there, where the click for the first photo may go beside it. The steps in another
  order than the usual one. A part that fails since the review: its pictures under a name of
  their own, a Run dialog that does not start the program, and a keyboard without a key for a
  letter of the path. A computer on its battery. The fourth script of those days, which opened
  a window in the background with a program that was built to note it
  ([an editor that opens in the background](#an-editor-that-opens-in-the-background)), was not
  taken over, nor was the build that notes what Windows asks of a window.

### The probes of the touches and of the help, kept as tools

*When: 2027-01-01 · Windows: Windows Sandbox, Windows 11 build 26100.10251, from Windows 11 Pro
build 26300 · Screen: 2560 x 1440 at 125% in the sandbox · By: a model.*

The program that injected the touches for [a touch screen](#a-touch-screen), and the three that
measured the help from outside, for
[the pictures of the help that the program draws](#the-pictures-of-the-help-that-the-program-draws)
and for [what the help leaves behind](lessons.md#speed-and-memory-of-the-help), had been left in
`out`, which is not in the repository. They are in `tools/probes` now
([decision 0126](decisions/0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md)),
built with the flags of the program, and `tools/probe_in_sandbox.ps1` runs one of them in Windows
Sandbox. Each was tried again there, with the program as it was built on 2026-12-30: first as it
had come from `out`, which is what the comparisons below are of, and once more after the
reviews, as it is now.

- **What the move changed in them.** They take the numbers of the messages and the commands from
  the headers of the program, where they had them written out: the numbers are the same. For the
  flags of the program, one call became another (`_wfopen_s`) and one header was added
  (`<timeapi.h>`). The one that opens and closes the help lost its way to have UMDH take the
  heaps, which had collected no stacks in the sandbox. After the reviews: a probe does nothing
  outside the session that the tool makes, the probe of the touches ends with a number of its
  own when the program, its photos or the touches did not come, the probes of the help refuse
  a profile without a name, which would be the real one, and two of them take several words
  for the command line of the program.
- **The touches, all of them,** in 3 minutes and a half: 627 lines and 20 pictures of the screen.
  They agree with the last such run of 2026-12-24, which had 623 lines, in every mark and menu,
  in the place and the size of the photo within one pixel after each gesture, and in the scroll
  bars of the Crop Board within one step. Two fingers that spread to three times the distance
  made a photo of 250 as large as it may be, 392 in its list from 258, at its 358 degrees. Two
  that turned by 45 degrees turned it to 43. Two that pinched from 120 to 80 pixels, turned by 30
  degrees the other way and moved by 150 and 100 left it at 266 in the list, 13 degrees, and 150
  and 100 from where it was. A held finger opened the menu of the photo, none on the toolbar and
  the status bar of the Crop Board, and the menu of the window on its title bar. Nothing was
  marked a second after a finger had left it, and the tile of the Photo Manager was selected.
- **No gesture failed to be injected,** of 220 in five runs. In 2026-12, 3 of 838 had, in 18
  runs, so that says little.
- **A photo under two fingers, and the handles of the Crop Board,** in two minutes. While two
  fingers turned at a touch every 4 ms, the middle of the window went back 17 and 47 times and
  its width 30 times, at 16 ms the middle 11 and 28 times, and 9 and 15 times while they
  pinched: the counts of the last run of 2026-12-24. At 8 ms some differ by a few, such as 13
  for 15. No menu opened after any of the 18 gestures, and the size did not change while they
  only moved. By the numbers in the status bar of the four pictures, a finger selected 240 by
  180 pixels of the screen, one that came down 20 pixels inside the top left corner took that
  corner along by 60 and 40, one 20 pixels outside the bottom right corner took that one, and
  one in the middle moved the selection.
- **The grip of a photo,** in a minute: a finger that came down 19 pixels from the middle of the
  grip and went by 30 and 60 left the photo at 15 degrees and 310 long, 318 in its list, in the
  same rectangles as on 2026-12-24.
- **Windows of the probe with a menu bar,** in a minute: a tap on a title opened its menu and a
  second tap closed it, in all three windows, as then. The lines differ in the numbers that
  Windows gives the touches, and in a few moves of the mouse pointer.
- **The session had a digitizer before the probe asked for one** (`SM_DIGITIZER` 0xc5, with a
  pen, and two touches), where it had none in 2026-12 (0, and 0xc1 afterwards). What the
  computer under the sandbox has of such devices was not looked up.
- **A release with the old faults shows them.** The program of 2026-12-24 before its changes,
  version 0.6.1, under the same probe: two fingers that spread turned the photo from 358 to 318
  degrees and left its size, two that turned did nothing, a held finger opened a menu on the
  toolbar and the status bar of the Crop Board, and a button of the Settings window, a tile of
  the Photo Manager and a button of a toolbar were still marked a second after the finger had
  left them. That is what the owner had seen.
- **The wheel over the page of the help,** maximized, 0.3 s after the help was there and a notch
  every 50 ms, in a minute and a half with the sandbox: the pane of 2179 by 1245 pixels. Of five
  runs, four had none or one answer of the thread over 20 ms on the first way down, the one of
  25 ms, where the table above has one or two for the program as it is now. The fifth had 0.39 s
  at the very beginning of the page, then 0.10 s a little further down, which the table does not
  have, and 25 ms. Two more runs, whose files were not kept, had two answers each, of 20 to
  25 ms.
- **The program of before of that table beside it,** each twice in turn in one session. Counted
  as the table counts, without the first steps after a rest: 9 and 10 answers over 20 ms on its
  first way down, 7 and 6 of them over 40 ms, the longest 180 and 183 ms, and 0.55 and 0.60 s
  all together. The table has 11, 6, 174 to 183 ms, and 0.63 to 0.64 s. A program of
  2026-12-26 in the morning, which still decoded its pictures from files, had 3 and 4 such
  answers, the longest 168 and 176 ms.
- **The first steps after a rest** took 0.38 to 0.45 s in four runs, at the beginning or at the
  end of the page, with the program of before and with the one of now. The record above says
  what those were in 2026-12: Windows, drawing for a hidden desktop. On the way back up, two
  runs of the program of now had five and nine answers of 20 to 44 ms near one place, where the
  record above has none over 26 ms on the second and the third time over the page. Neither was
  looked into.
- **Eight openings of the help, each with every topic opened twice,** in two minutes: 36 topics
  now, the first time through them in 0.76 to 0.91 s and the second in 0.08 to 0.13 s. With
  every topic shown the program held 73 to 79 MB of its own, 393 to 396 handles after each
  closing and 424 to 429 with the help open, as in 2026-12. It has 76 or 77 GDI objects and 47 or
  48 windows and menus after a closing now, where it had 64 and 43 or 44.
- **From the second opening on, the help took 2.2 s to be there,** and 0.2 s the first time:
  2.17 to 2.20 s in each of seven openings, though the probe waits 2.5 s after a closing before
  it asks for the help again. The logs of 2026-12-26 and 2026-12-27 have the same, 2.15 to 2.67 s
  with the program of before and the changed one, and nobody wrote it down then. One log of
  2026-12-26 does not: there the second and the third opening took 0.16 s, and the program had
  374 handles and 52 windows and menus before the first, not 247 and 17, which may mean that
  something of it was open. On 2026-12-19, 300 openings and closings took 301 s, so the wait was
  not there yet. The probes start the program on a hidden desktop in a session of Remote
  Desktop. Not known: whether a desktop that somebody sees has this wait, and what the program
  waits for ([roadmap](roadmap.md#the-help)).
- **The help opened and closed 300 times,** in 14 minutes because of that wait: 392 handles after
  ten rounds and 387 after 300, 67 GDI objects throughout, and 46, then 45 windows and menus. Of
  its own memory the program had 4.5 MB before the help, 16.6 MB after ten rounds, 27 after 100,
  29 after 290, 19 after 300, and 15.2 MB five seconds later. The program of 2026-12-19 had 225
  handles, 30 GDI objects, 13 windows and menus and 27 MB there: other numbers. None of the
  counts grows with the rounds now either.
- **A picture of the help at each topic,** with `{out}` for the folder and `--theme=dark`: 36
  pictures of the help window, 938 by 700 pixels, in the dark palette, each with its topic
  selected in the contents. Two were looked at.
- **A run that takes too long, and a program that is none.** With a limit of a minute for the
  300 rounds, the tool stopped the probe, said so, failed, kept the 24 lines that the probe had
  printed, and left the folder of the run where it said. Given `polarpins_help_shots.exe` for a
  program, by a slip in the trial, the probe of the wheel said that there was no main window, and
  the tool failed with the numbers of those two runs. The files of that trial were not kept.
- **After the reviews, each probe ran again as it is now,** on the same day. The wheel: one
  answer of 22 ms on the first way down, and none over 20 ms after it. The touches, all of them:
  628 lines, the photo in the same rectangles after each gesture and the same scroll bars as in
  the first run of the day. The grip: the same rectangles. The menu bar: the same answers. A
  photo under two fingers: no menu after any of the 18 gestures, and counts that differ from
  those of the first run by up to four in 9 of their 72 lines. In four of those lines the size
  of the photo went a pixel or two up and back while two fingers only moved, at a touch every
  8 ms and every 4 ms, where the first run and the table of 2026-12 have none: a run of
  2026-12-24 had the same at 8 ms. No gesture failed. Twenty openings and closings of the help:
  389 to 392 handles and 67 GDI objects. A picture of the help at each topic, with two words for
  the program, `--theme=dark --language=german`: 36 pictures of the help in German in the dark
  palette, of which two were looked at. With an empty word for the folder and `--theme=dark`
  after it: two rounds and no picture, with the empty word in its place in `runs.txt`. What
  changed after a second reading was tried with two more runs: the grip, with the same
  rectangles, and the wheel with `--theme=dark` as a word for the program, which had four
  answers of 21 to 30 ms on the first way down, and 0.52 s at the first step of the third pass.
- **A probe that cannot do its work says so now.** Given "nonsense" for what to do, the probe of
  the touches ended with 2, and given `polarpins_help_shots.exe` for the program, on purpose this
  time, it noted that the five photos did not come and ended with 5. The tool failed both times,
  said which run and how it had ended, and left the folder of the run where it said. Asked for
  an options.ini with the probe of the touches, the tool refused before it had made anything.
- **Outside a sandbox,** each of the four probes ended with the number that says so, and left no
  file and no folder: the three of the help with a line of why, the one of the touches without a
  word, since it has no console. The beginning of the script of the session, up to its check of
  the user and the folder, run as a file under both shells with each of four ways of treating
  errors: it stopped in all eight. A copy that cannot end a program or sign out, run line by
  line as in a console, did not get to the sign-out, and got there with the answer of the check
  turned round.
- **SonarQube Cloud leaves the C++ of the probes out,** as decision 0126 wants. In the log of
  the job "Analysis" of pull request 103, which brought them: "5 files ignored because of
  inclusion/exclusion patterns", where the two pull requests before it had 0, and both patterns
  in the line "Excluded sources". Of 279 compilation units, 128 were skipped as not indexed,
  four more than before, and 140 were analyzed, as before. Among the files of the pull
  request, SonarQube Cloud had `tools/probe_in_sandbox.ps1` and `tools/probes/session.ps1`,
  with 188 and 89 lines of code, and no file of C++ of the folder. Its gate passed with no
  new issue. CI built the four probes without a warning, in the step for the tools that the
  usual build leaves out, and the job "Repository" took their layout.
- Not tried: a scale other than 125%, where the probe of the touches has some places as numbers
  of pixels, and another size of the screen. A touch screen, and a finger of a person. The
  probes of the help on a desktop that somebody sees. A -Program built from other sources than
  the probe, whose commands have other numbers: the release of 2026-12-24 had the same. A build
  that fails, results that cannot be copied back, a program that does not start, and touches
  that Windows refuses: the probe of the touches has its numbers 4 and 6 for the last two. A
  probe of the help without a name for the profile. Two sandboxes at a time. The
  probes in C++ that were still in `out` then: the next record has two of them, and names some
  of the others.

### The probes of a window that opens, kept as tools

*When: 2027-01-01 and the first half hour of 2027-01-02 · Windows: Windows Sandbox, Windows 11
build 26100.10251, from Windows 11 Pro build 26300 · Screen: 1920 x 1080 at 125% in the sandbox,
through Remote Desktop with a picture every 15 ms · By: a model.*

The two programs that recorded the screen while a window opened, for
[the frame of a window in the corner of the screen](#the-frame-of-a-window-in-the-corner-of-the-screen)
and for [the white boxes of a window that opens](#the-white-boxes-of-a-window-that-opens), had
been outside the repository, in `out`. They are `tools/probes/opening_frame` and
`tools/probes/opening_paint` now, with what they share in `tools/probes/opening.hpp`
([decision 0126](decisions/0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md)),
and `tools/probe_in_sandbox.ps1` runs them as `-Probe opening-frame` and `-Probe opening-paint`.
Each was tried again in Windows Sandbox, with the program as it was built on 2026-12-30 and with
programs of 2026-12 that still had the faults, three times: as it was moved, after a first
review, and after a second one. The numbers are of that last time, unless an item says
otherwise. A third review changed little, and the item on it has the runs after it. Every run
has its `runs.txt`, and what the tool printed is kept beside the results for all the runs but
fifteen of the first time.

- **What the move changed in them.** They start the program themselves, as a portable copy with
  a new profile, and close it, which the scripts of their sessions had done. The one of the
  frame also puts the photos in a row from the top left corner, by changing their list, as its
  script had. They take the numbers of the messages and the commands from the headers of the
  program: the numbers are the same. They end with a number of their own when the program, its
  photos, the pictures of the screen or a window did not come. The one of the frame counts the
  flashes at the top left corner itself, which a script had done with its log, and keeps fewer
  pictures: 80 openings had left 1.8 GB. Its way of only looking at windows that somebody else
  opens, which was made for a desktop in use, was not kept: no log of such a run was found, and
  a probe does nothing outside the session of the tool.
- **What the runs and the reviews changed.** The recorder waits 30 s for its first picture, in
  place of 10. The thread that slows the program down waits with a timer of high resolution.
  The probes compare a picture with what `BitBlt` reads from the screen, before and after their
  work. They count the pictures that Windows had put together and they did not see alone, and
  do not count an opening of which too few pictures came. A picture costs the recorder one copy
  of the screen, where it had cost three passes over it. A window of the probe is not shown
  before a picture has come of the screen without the window before it. Every picture of a
  flash at the corner is kept, and only a few of the other flashes. A word that is left out is
  what the help of the tool says: the animations on, and the program slowed down by 6. The
  items below say what each of these came from.
- **What the tool got for them.** `-Theme` gives the session the dark mode of Windows for
  programs, which the program follows, or the contrast theme: the scripts of 2026-12 had set
  both. The dark one is what the probe of the white boxes gets by default. For the two probes
  the session has a picture every 15 ms, which these documents call 60 pictures a second, and
  a screen of 1920 by 1080 pixels, as it had then. The tool reads that setting back from the
  sandbox, and the probes log how far apart their pictures came while windows opened with the
  animations: 15.1 to 15.4 ms in the median of each run. A probe ends with the number for no
  pictures if it is more than 20 ms.
- **The frame, with the program of now:** the Crop Board and the properties of a photo, 40
  openings each from the Photo Manager, with the animations of Windows, in 4 minutes with the
  sandbox. No flash at the top left corner in any picture of the 80 openings, in four runs of
  the three times. In one of them, two of the 80 had 3 and 9 pictures, which the probe leaves
  out of its count now. The script of 2026-12 counts the same in each log. Without the
  animations, 40 openings each, the last two times: none at the corner either, in 4 to 9
  pictures for an opening.
- **With a program of 2026-12-17, whose windows were still shown with their frame:** a flash at
  the corner in 2 of the 39 openings of the Crop Board that were recorded, and in none of the
  40 of the properties, each of the three times, and the script counts the same. Three logs
  of then have 8 and 2, and 1 and 1 of 40 for such a program with the animations, and 1 and 2
  of 40 without. The flash is 39514 pixels in a box of 835 by 741 from the corner, for a window
  of 818 by 672, as in the logs of then. One picture was looked at: the border and the shadow
  of a window over the photos in the corner, with nothing in it.
- **The other flashes of the log are not the question.** The line of the properties says
  "flashes in 40 of 40" with the animations, for every program, and 39 of 40 without them.
  That of the Crop Board says 5 of 39 for the program of 2026-12-17, and 9 of 39 the second
  time, 2 of which are those at the corner. For the program of now it says 2 of 40, 4 of 40
  without the animations, and 0 or 1 of 40 the times before. In the two pictures of them that
  were looked at, a photo comes to the front beside the window. The one other flash of the way
  of the program of before, in the run of the twenty ways without the animations, was a console
  of another program that opened at that moment. The count at the corner is the answer.
- **One picture in ten was not seen alone.** In the run with the program of 2026-12-17, Windows
  had put together 143 pictures more than the 1544 that the probe got, and each came to the
  probe together with the next. A flash of one picture can be in such a one. 32 of the 39
  openings of the Crop Board had at least one. The first time it was more, as in the logs of
  2026-12: about a quarter of the lines of pictures say "missed", and in 21 to 24 of 80
  openings a picture at or before the first one of the window does, where five logs of 2026-12
  have 9 to 24. That count was 9 and 15 of 80 the second time, and 21 and 15 the last: fewer
  pictures are missed now, but not fewer at the moment of the flash. So "none of 80" is none
  in the pictures that were seen, and the comparison
  with 2026-12 is of like with like. The probe of the white boxes had 35 and 37 such pictures
  beside 890 and 840.
- **Windows of the probe, shown in twenty ways,** 32 times each in the 280 s that it had, without
  the animations. At the corner: none of 32 for the way of the program of before, of which the
  record above has 28 in 1061, 1 for the same in one call, 4 for a window made at its place, 4 for
  one without its border until DWM has drawn once and 1 for one whose border comes back after 70 ms,
  5 and 2 for the two that are transparent for 40 ms, 1 for one shown without becoming the active
  window and 5 for one that becomes active 40 ms later, and 1 for one that is made the active window
  before it is shown. None for the four ways that hide the window from the desktop and the five that
  leave its frame undrawn while it is shown, in 288 openings, as in the record above. The way that
  flashes on purpose had its flash in 32 of 32, at the place where the window had waited, which is
  not the corner: the probe counts 2 of them at the corner. The two times before, 27 times each: 0
  and 1, 0 and 1, 2 and 1, 2 and 3, 0 and 0, 3 and 2, 3 and 7, 1 and 2, 0 and 0, and 2 and 1 for
  those ten ways, and none for the nine. With the animations, 12 times each: 2 for the border that
  comes back, 2 and 1 for the two transparent ones, 1 for the one made active first, and none for
  the others. The way that flashes on purpose had its flash in 1 of 12 then, in 5 of 10 and 1 of 13
  the time before, and in 5 of 40 and 3 of 6 in two logs of 2026-12, none of them at the corner. In
  a shorter run with the animations, the first time, the way of the program of before flashed at the
  corner in 1 of 3: 78833 pixels in a box of 729 by 569, which are the numbers of the logs of then,
  and the window was in its place at the end in the same 467084 pixels.
- **A window of the probe began with the window before it.** Found by the second review: in
  143 of the 540 openings of the run without the animations, the picture from before the window
  still had the window of the opening before, though that one had been destroyed 130 ms
  earlier, and in 10 of 220 with the animations. The flash at the corner is looked for away
  from the place of the window, so it was still found, but in 1 of those 143 openings against
  18 of the other 397. The first time had it in 169 of 540, so the counts of the two times
  before are both of such runs. The probe now waits for a picture that is newer than the end
  of the window before: none of the 640 openings began so. The logs of 2026-12 were not
  counted for this.
- **What a window hears while it is shown without its frame,** six times. Windows said that DWM
  draws the frame as soon as it was allowed to again. The probe asked once more 0.2 to 4.2 ms
  later, in the three runs, and 0.2 to 3.9 ms in the log of 2026-12. Against that log, each of
  the six had two `WM_GETOBJECT` more, each of the three times, and one registered message
  under another number. `WM_GETICON` came three times less in the first of the six, and three
  times more in four of the others.
- **The window of the probe with five controls that take 30 ms each to paint,** shown in nine
  ways, twice each. Where nothing is drawn over the controls, 2, 10 and 6 of the pictures that
  differ have white in their places, 5, 10 and 6 the first time, 3, 10 and 6 the second, and 4,
  10 and 6 in the log of 2026-12. Where everything is drawn over them when Windows asks for the
  background, or right after `ShowWindow`, no picture in which the probe saw a change has
  white, in the six ways, then and now. This window is not weighed by its pictures, and some
  of its openings had none while it came. The 2 of the last time are of one opening: of the
  other, and of one opening of the six ways, no picture came between the one from before the
  window and the painted window, 0.35 s and 1 s later. In one opening of the six ways the
  first time, no picture came for half a second.
- **The thread of the windows was not slowed down as the probe asked.** In its first slowed
  run with the program of 2026-12-28, of before the change, that program had at most 134 light
  boxes in its options, where the record above has 1661, and its Crop Board was shown 25 ms
  after the command, in the median of six openings. The probe waited with `Sleep`, for 6 ms
  and for 1 ms, after it had asked Windows for a clock of 1 ms (`timeBeginPeriod`), as the
  probe of 2026-12 had. Measured in a run of the options alone: the thread stood still for
  15.9 ms and ran for 16.3 ms at a time, as if the clock of Windows ticked every 16 ms for the
  probe. Microsoft writes that since Windows 11 a program of whose windows none is seen is not
  promised the clock that it asked for: the probe has only hidden windows of its own. It waits
  with a timer of high resolution now, and the thread stood still for 6.3 to 6.4 ms and ran
  for 1.6 to 1.7 ms, in nine runs. The probe writes both numbers into its log. Not known:
  whether the probe of 2026-12, a program with a console, had the clock that it asked for.
- **Slowed down so, 6 openings each,** both programs in turn in one session, with the numbers
  of the record above in brackets:

  | | Openings with white, before | Most light boxes, before | Since |
  | --- | --- | --- | --- |
  | Options | 6 (6) | 1469 (1661) | 10 (9) |
  | Default style | 5 of the 5 that were recorded (6) | 2094 (2094) | 19 (18) |
  | Properties of a photo | 6 (6) | 1228 (1224) | 11 (11) |
  | Crop Board | 6 (6) | 3285 (3192) | 21 (21) |
  | Question before a deletion | 6 (6) | 286 (270) | 4 (1) |
  | Photo Manager | 3 (3) | 1936 (1309) | 1 (1) |

  One opening of the default style had 9 pictures, three of them with white, and is not in
  its count, and the 10 of the options is of 5 openings: the sixth had 3 pictures. The help,
  whose thread is not stopped, had no light box with either program, in 6 and 5 openings that
  were recorded. In three sessions of the two times before, the program of before had at most
  1268 to 1596, 2094 to 2143, 1224 to 1238, 3190 to 3287, 254 to 332 and 1590 to 1605 light
  boxes. In two sessions the program of now had 9, 18, 11 and 21 in both, 2 and 4 for the
  question, and 1 for the Photo Manager.
- **The help with the whole program on one processor, beside three busy threads,** 8 openings:
  5 of the 7 that were recorded with white, and up to 2560 light boxes, for the program of
  before, and none for the one of now. The two times before it was 1 of 7 with 1108, and 4 of 8
  with 1182, and none for the one of now. The record above has 2 of 8 and up to 842.
- **At its own speed,** the Crop Board alone, 4 openings each: the program of now had the 21
  light boxes that stay in each, and the one of before more than those in 1 of them, 139, and
  in 3 the time before, 49, 718 and 1036. The windows were shown 25 to 29 ms after the command
  with the program of now and 11 to 25 ms with the one of before, which is what the record
  above has. The probe counts an opening as one with white from 9 light boxes on, so it says 4
  of 4 for both programs. The
  first time, with all seven windows, 4 openings each: more than the 21 light boxes that stay
  for the program of before in 2 of the Crop Board, 48 and 1036, in 1 of the default style
  with 192 and in 1 of the properties with 100, and in none of the options, where the record
  has 2. The program of now had at most 21.
- **A window was often shown long after it was asked for.** The first time, at its own speed
  with all seven windows in one session, 18 of the 28 openings of the program of now took more
  than 0.3 s from the command until the window was shown, up to 0.62 s, and the others 9 to
  193 ms. So did 20 of 28 of the program of before. The logs of 2026-12 have 6 to 46 ms for the
  program since, 169 to 224 ms for its help, and 0 of 42 and 5 of 28 over 0.3 s for the one
  before. In seven runs of the other probe, all three times, the Crop Board was shown 71 to
  78 ms after it was made, in the median of 40 openings with the animations, with the program
  of now and with the one of 2026-12-17, and 122 and 136 ms without the animations. Five logs
  of then have 14 to 16 ms, and 12 to 15 without. The properties were shown 63 to 84 ms after
  they were made, and 57 to 78 ms then. Two kinds of runs had no such wait: those of the Crop
  Board alone, as the item before this one says, and the four openings with the contrast
  theme, 28 ms after the window was made. A window of the probe itself waited likewise, so the
  wait is not one of Polar Pins: `WM_ACTIVATE` came 75 to 520 ms after the call of `ShowWindow`
  in 10 of its 18 openings the last time and 214 to 517 ms in 7 of 18 the first, and within
  10 ms in all 18 the second time and in the log of 2026-12. Not looked into: what Windows
  waits for in these sessions, whose sandbox has the build of the logs of 2026-12-17
  ([roadmap](roadmap.md#windows)).
- **In the first seconds of a session, the screen cannot be recorded.** `AcquireNextFrame` of
  Desktop Duplication failed 45 to 175 times in a row before the first picture came, in the 39
  runs that began to record with their session and got a picture: mostly with
  `DXGI_ERROR_ACCESS_LOST`, of the three or four failures that each log names. With the 50 ms
  that the probe waits after each, that took 3.0 to 17.2 s: over 10 s, with 173 to 175
  failures, in three runs of the twenty ways, and 5 to 10 s again in the nine sessions after
  them. In 13 runs that began later it failed 0 to 52 times, in 1.0 to 5.4 s: the 12 second
  runs of a session, and the one with the contrast theme, for which the session waits 12 s
  more. The probe had waited 10 s, as in 2026-12, and the first
  run of these probes ended without a picture after 70 such failures. A log of 2026-12 ends so
  as well. The probe waits 30 s now, says how long it took, and ends with a number of its own
  if nothing came. The logs of 2026-12 have up to 97 such failures each, and no time.
- **In some runs, the recorder gave pictures that were not the screen.** The first time it was the
  second run of a session, with the program of now, slowed down. Every picture that was kept has
  some seven tenths of its pixels black, 68 to 79%, and the rest in broken lines. A window that
  opened had 3 to 5 pictures where there are some twenty, and the probe counted no light box
  anywhere and ended with 0, as if all had been well. It had happened once in 2026-12 as well,
  unnoticed: the second run of the help with the program since has 2 or 3 pictures for an opening,
  and the same pictures. So the "none of 8 since" of the record above was none of 4, and it says so
  now. The probes compare their last picture with what `BitBlt` reads from the screen now, before
  their work and after it, and end with the number for no pictures if more than 5% of the pixels
  differ. The last time it happened again, in the second run of a session once more: the probe of
  the frame found 92.17% of the pixels different before its work, did nothing and ended with 6, and
  the tool failed and said which run. In the 35 other runs since the check came, it was 0.00% both
  times. Of the 12 runs that were the second of their session on this day, two had such pictures,
  and none of the 40 that were the first. What makes the pictures so is not known.
- **Now and then a single opening has as few pictures, in a run whose pictures are right.**
  The first time, four openings of three runs of the probe of the white boxes had 4 or 5
  pictures and no light box, and the probe counted them as openings without white: two of the
  six of the properties in one session, so that its "4 of 6" was 4 of 4. With the animations
  an opening of the program has 12 to 25 pictures in the logs of 2027-01 and 12 to 32 in those
  of 2026-12, but for the ones with few: twelve more in 2027-01, seven of them with 3 to 5,
  four with 8 or 9 and one with 11, and in 2026-12 five with 9 to 11 and one with 3. The one
  with 11 is counted, and has one of the two flashes at the corner. The probes do not
  count an opening with fewer than ten now, say so in its line, count those apart, and end
  with the number for no pictures if none of a kind was recorded: 1 of 80, 1 of 42, 2 of 42
  and 1 of 8 openings in the runs of the last time. In three of these five, Windows had put
  together 3 or 4 pictures more than the 2 to 4 that the probe saw after the one from before
  the window, so nothing was there to record. In the other two it had put together 13 and 14
  more than the 8 and 7 that the probe saw: there the recorder was late, and one of them had
  white in three of its pictures, which the line of its window says apart. Without the animations an
  opening of the program has 4 to 9 pictures and one of the twenty ways 2 to 11, and only an
  opening with no picture but the one from before the window is left out: 5 of 540 the first
  time and 5 of 540 the second, when they were still counted, and none of 640 the last time.
- **A rule that was too strict.** The first run of the twenty ways with the animations after
  the first review ended with the number for no pictures. The six ways that hide a window or
  make it transparent before it is seen bring it at once, in 3 to 8 pictures, and the probe
  took all 78 such openings for openings that were not recorded. Those six are marked in the
  probe now, and are weighed as an opening without the animations is.
- **After a third review,** of the code alone, which found no fault that changes a number above. The
  probes take the time between two pictures only from openings with the animations, since the steps
  of a probe lie between the pictures otherwise. The log of the twenty ways ends with how long the
  screen took to come without the window before, and the next opening is not counted if that took
  over a second. The line of a window says how often no window came. And a console that another
  program opens is minimized before every opening: one was the only other flash of the way of the
  program of before in the run without the animations. Four runs after that. The frame with the
  program of now: none at the corner in 80 openings, with 142 pictures not seen alone beside 1581.
  The white boxes with the program of before alone, slowed down: white in 6 of 6 openings of the
  options, the default style, the properties and the Crop Board, in 5 of the question and 4 of the
  Photo Manager, with at most 1469, 2150, 1224, 3289, 313 and 1936 light boxes, and none for the
  help. The twenty ways, 21 times each without the animations and 9 times with them: a flash at the
  corner in 14 of the 210 openings of the ten ways of the list above, and in 12 of the 88 that were
  recorded with the animations, and in none of the 188 and 76 of the nine ways that hide the window
  or leave its frame undrawn. The way that flashes on purpose had its flash in 21 of 21 and in 1 of
  9, and one of each at the corner. The screen without the window before came within 539 and 527 ms
  at the longest. One opening without the animations had no picture but the one from before the
  window, and was left out, as were 7 of 180 with them. Two runs of the twenty ways before these are
  not counted: in them the probe minimized a console again before every opening, which makes another
  window the active one each time.
- **With `-Theme contrast`,** 4 openings each of the Crop Board and the properties, the first
  time: no flash at the corner in the 8. The one picture that was looked at has the black
  desktop and the yellow frame of a contrast theme of Windows, and the Crop Board in its
  colors. The windows were not compared pixel by pixel with those of another program, as they
  were in 2026-12.
- **A probe that cannot do its work says so.** Given "nonsense" for what to do, the probe of
  the frame ended with 2, without a log, and for a way of showing a window that it does not
  have with 2 and a line in its log. Given `polarpins_help_shots.exe` for the program, the
  probe of the white boxes noted that the five photos did not come and ended with 5. The tool
  failed each time, said which run and how it had ended, and left the folder of the run where
  it said. The wrong way and the wrong program were tried the first two times, and "nonsense"
  the first time only.
- **One run did not begin.** The sandbox could not stop its service of Remote Desktop while
  the tool set it up, once in the runs of which the lines of the tool were kept. The tool said
  so and ended, and the same run again went well.
- **Outside a sandbox,** each of the two probes, started on the computer of the owner with a
  folder for its results, ended with 9 and left no file and no folder, each of the three
  times. The last time is in the file of what the tool printed.
- Not tried: a scale other than 125%, for which the probe of the frame takes the lowest 70 pixels of
  the screen for the taskbar, and a screen of another size. The light palette with the probe of the
  white boxes, in which white is hardly lighter than what follows, the dark one with the probe of
  the frame, and the contrast theme with the probes as they are now. What a window hears in a
  contrast theme, which 2026-12 has. A desktop that somebody sees, and a screen that is no session
  of Remote Desktop: the owner saw both faults on his own computers, and that is where he found them
  gone. The busy little window beside the twenty ways, and the animations left as the session has
  them. The program of 2026-12-17 without the animations, and all seven windows at their own speed
  after the first time. An opening during which the access to the screen is lost: it was lost only
  before the first picture. The numbers for a program that did not start, for a list of photos that
  could not be changed, for a window that never came, for pictures that come too far apart and for a
  program that could not be slowed down, a log that cannot be written, a session without Desktop
  Duplication, in which the probe only looks with `BitBlt` and ends with the number for no pictures,
  and a sandbox that does not take the setting for the pictures. A flash at the corner in an
  opening that was not recorded, the first pictures of a kind kept from a later opening, and a
  wait for the screen without the window before that ran out: the probe has a way for each, and
  none happened. Whether ending the recorder in good order, or a sandbox of its own for each run,
  keeps the pictures of a second run right. Two
  sandboxes at a time. The probes in C++ that were still in `out` then: the next record has the
  one of the button on the taskbar, and names the others.

### The probe of the button on the taskbar, kept as a tool

*When: 2027-01-02 · Windows: Windows Sandbox, Windows 11 build 26100.10251, from Windows 11 Pro
build 26300 · Screen: 2560 x 1440 at 200% in the sandbox, through Remote Desktop, and at 125% for
four sessions · By: a model.*

The programs that asked in 2026-12
[which icon the taskbar shows on the button of a window](#the-icon-on-the-button-of-the-taskbar)
had been outside the repository, in `out`: a probe with a DLL, a program with a window of its
own, and one that reads a pixel of a window. They are one probe now, `tools/probes/taskbar_icon`
([decision 0126](decisions/0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md)),
with the two other programs as two of its ways, and `tools/probe_in_sandbox.ps1` runs it as
`-Probe taskbar-icon`. It was tried again in Windows Sandbox, in 70 sessions of eight series.
The first five, with 56 sessions, were 25 as it was moved, 11 after what those showed, 10 after
a review of its code, and 5 and 5 after two more changes. The numbers below are of those five
together, unless an item says otherwise, and each was counted by a script from the logs and
counted again by a reviewer with scripts of its own. The last three series, with 14 sessions
after a second review of the code, have an item of their own. A session ran the probe once for
each program that it was given: that is a run here, and the 56 sessions had 85. The program was
the one built on 2026-12-30, and the releases 1.0.0 and 0.8.1, whose window classes have no
icon. Every session has its `runs.txt`, and what the tool printed is kept beside the results.

- **What the move changed in it.** The probe of 2026-12 knew where the button is for one screen:
  2560 by 1440 pixels at 200%, with three buttons on the taskbar before it. A script named the
  icons by two pictures that had been cut from pictures for the Store. Now a window whose icons
  are of one color shows the probe where the icon of a new button is, and a window with each
  icon shows what that icon looks like there, as it is and while its button flashes. Only the
  pixels that are the same in both are compared: those of the icon, not those around it. The
  profile is a new one, with its five photos or copies of them, where it was one of the
  pictures for the Store with eight photos, and one of 160 made from it. The clicks are at
  shares of the screen, and the second one, into the window, is only for the Photo Manager.
  The probe names the icons of each opening itself, counts them, and gives the medians, which
  two scripts had done. It ends with a number of its own when it could not do its work.
- **How well it knows the icons.** In the 74 runs that got to an opening, at 200% and at 125%,
  a picture that the probe took for an icon was 0.2 of 255 from it at most. A picture that it
  took for no icon that it knows was 49 from the nearest at least, in the 7 runs that had such
  a picture. The icon of Windows and that of the program were 61 to 64 apart, in the 63 runs
  with the program. The icon that a window gets from `LoadIcon` with `IDI_APPLICATION` is what
  the taskbar shows for a window without an answer, and the icon that `ExtractIconEx` reads
  from a program file is what it shows for a window without an icon: the probe made its
  pictures of those two with such windows, and the buttons in question were no farther from
  them. The script of 2026-12 compared every pixel where the icon is, and took 12 for the
  limit: in its pictures, a button that flashed was 11.7 from the same button a moment before.
- **It was to ask every millisecond, and asked every 16 ms.** The probe of 2026-12 waited with
  `Sleep(1)` between two questions to the thread of the program, and between two looks for the
  window. Its logs show what that was worth. In three of them, `tenth\open-main`,
  `eighth\catch-none` and `second\m10-none`, each of the 245 windows was seen 15 to 23 or 31 to
  37 ms after the command. In the first two, a question that got a late answer in the first
  quarter second had been asked 0 to 1, 16 to 17, 30 to 32, 46 to 48 or 63 ms after the
  command, but for two of 282, which were asked after 126 and 172 ms. So a pause of the thread
  that was shorter than 16 ms could pass between two questions. The probe waits with a timer of
  high resolution now, as the probe of the white boxes does for the thread that slows the
  program down, and its log says how often it asked: every 1.8 to 2.4 ms in the mean of a run,
  in the 14 runs with the program of the fourth and fifth series. The Photo Manager was seen
  11 to 19 ms after the command in the median of 42 runs, 476 and 477 ms after it in the two
  runs of one session, and 58, 321 and 331 ms after it in the three that asked for it while
  photos still came.
- **What the runs and the first review changed.** One session of the first 25 showed nothing:
  every picture of the screen was black, the probe found no button, ended with 6 for both
  programs of the session, and the tool failed. The probe waits up to 30 s for a taskbar of
  more than one color now. That wait has not been seen at work: one more session showed
  nothing, in the sixth series, but only after the probe had begun.
  The window that was to say that it has no icon said so to its own first three questions,
  then to the first three from outside, after which the taskbar asked a fourth time, and says
  so to every question from outside now. In the first series the place of the button was not
  empty before one opening with 160 photos, which the probe of then only said: the button of
  the window of a first start is waited out now. With the hook, the log counts the openings
  in which the taskbar asked more than once, and the way that reads a pixel logs how long a
  window took to be shown whether it reads or not. After the review: an opening in which the
  hook saw no message or did not hold the thread up is told, and ends the probe with 8. The
  window of a first start is there before a hook can be, so that gesture takes no hold, and is
  watched from the start of the program on. A round does not begin while a window of the
  program is open or the place of the button is not empty. A hook is never set for a thread of
  0, and a dump that cannot be written ends the probe with 8. Then, for the fourth series, a
  picture of the button got the date of the end of its copying, and the log says how often
  the thread was asked. For the fifth, an opening says when the button was not looked at for
  long: the next item.
- **What the probe does not see.** It copies the button from the screen, 96 by 96 pixels at
  200%, waits 15 ms and copies again: a picture came 31 ms after the one before in the median,
  in the nine runs of the last two series, whose log says it. Now and then a copy takes about
  half a second: 0.41 to 0.63 s at the longest, in 15 of the 17 runs of the fourth and fifth
  series, and 64 ms in the other two. The probe sees nothing of the button meanwhile. In the
  fifth series, where the log says so for each opening, a copy took 0.42 to 0.54 s in 14 of the
  40 openings with a hold, which were watched for 2.5 s each, in 18 of 51 windows of the probe,
  and in 2 of 240 openings without a hold, which were watched for 0.35 s each. An icon that
  came and went in such a time was not seen, and the icon of Windows was there for 0.19 s in
  the median where the icon of the program took its place, 0.09 to 0.69 s in 158 openings. So
  "the icon of Windows in none" is "in none of the pictures that came", and the first four
  series do not say which openings had such a time. Two things go with it, and neither is shown
  to come from it.
  - In 23 of the 1120 openings without a hold, the first picture of an opening, whose copying
    began before the command was posted, already had the icon of the window that the command
    opened: 10 in the first three series, where a picture had the date of its beginning, and
    13 in the fourth and fifth, 17 to 46 ms after the window was seen. That needs no half
    second: none of the 7 of the fifth series is the end of a long copy.
  - An icon that came late, most of a second after the window and not half of one. Of the
    four in the fifth series, three came 31 to 48 ms after a time without a look was over, in
    a later picture than the one that ended it, and one did not. In 24 of the 194 openings
    that were held up when the thread had answered, the thread stood still by itself for
    another 0.19 to 0.48 s right after the hold. In the 22 of them that had a second question
    of the taskbar, it came 0.91 to 1.22 s after the command, where it comes 0.73 to 0.79 s
    after it in 147 others. One more came after 0.89 s, 0.72 s after a first question that
    was late itself. So the copy, the thread of the program and the taskbar can be held up
    at the same time, as the windows of these sessions are, in "Reading a pixel" below: in
    the fifth series, a pause of the thread lay in 4 of the 16 openings of the program with
    a long copy. Whether an icon was on the screen unseen, the logs do not say.
- **What the tool got for it.** A probe can name files of the build that it needs beside it:
  this one has its DLL. After a run, the session also ends a start of the probe itself that a
  stopped probe has left. A session took 2 min 21 s to 2 min 27 s for ten openings of a window
  with each of two programs, and about two minutes for the windows of the probe or for the
  pixels.
- **What the taskbar does,** seen with 226 windows of the probe in eleven sessions, each window
  in a program of its own. The window has a green icon, its class a blue one or none, and the
  program file the note of the probes.
  - A thread that was not busy, or busy for up to 400 ms after it had shown its window: the
    icon of the window in 84 of 84 openings, 14 of them not busy. It was 21 of 21 in 2026-12.
    Busy for 600 to 1000 ms: the icon of Windows in 47 of 47, as in 12 of 12 for 500 to 800 ms
    then. Busy for 500 ms: the icon of Windows in 4 of 6, and the icon of the window in 2.
    That the icon of Windows is still there after 30 seconds was seen once more.
  - The icon of Windows came 497 to 580 ms after the probe saw the window, for 42 of the 54
    windows with it that were busy for 500 ms or longer, and 0.69 to 1.01 s after it for the
    other 12. With an icon for the class, the button had that one in 17 of 17, after 497 to
    558 ms in 13 of them and after 0.86 to 0.99 s in 4.
  - A window that has no icon: the icon of the file in 14 of 14. A window that has one and
    tells whoever asks from outside that it has none: the icon of the file, in 10 of 10 from
    the second series on. In the first series, with that answer to the first three questions
    from outside only, a fourth came 3 to 6 ms later, and the button had the icon of the
    window in 5 of 5. So it had in the 2 windows that said so to their own first three
    questions, as the program of 2026-12 did.
  - An icon that the window gives itself after it is shown: on the button in 14 of 14. After
    a busy second: the icon of Windows in 3 of 3.
  - An answer that takes longer, to every question from outside: the icon of the window, with
    50, 150 and 400 ms, 3 of 3 each, and with only the first or only the second answer 400 ms
    late, 3 of 3 each. Only the first answer 700 ms late: the icon of Windows in 3 of 3. Only
    the second 700 ms late: the icon of the window stays, in 6 of 6, with an icon for the
    class and without.
  - The first question for the icon was answered 9 to 39 ms after the window began to show
    itself, right after that call had returned, for 301 windows that were neither busy nor
    slow, and after 51 and 60 ms for the two of the session whose screen was black. It was 10
    to 21 ms in 2026-12. Ten more were answered 0.22 to 0.54 s after it: the call that shows
    the window took that long.
- **The program, held up on purpose** for 600 ms, and its button watched for 2.5 s. In brackets,
  2026-12:

  | Held up | Program, window | Openings | Icon of Windows | Still at the end |
  | --- | --- | --- | --- | --- |
  | when it has answered the taskbar | 1.0.0, Photo Manager | 70 (10) | 70 (10) | 7 (6) |
  | | 1.0.0, Crop Board | 12 (6) | 12 (6) | 2 (4) |
  | | 1.0.0, properties | 12 (6) | 11 (6) | 2 (6) |
  | | of 2026-12-30, the same three | 100 (32) | 0 (0) | 0 (0) |
  | as soon as the window can be seen | 1.0.0, Photo Manager and Crop Board | 46 (16) | 46 (16) | 0 (0) |
  | | 0.8.1, Photo Manager | 30 (6) | 30 (6) | 0 (0) |
  | | of 2026-12-30, Photo Manager and Crop Board | 52 (10) | 0 (0) | 0 (0) |

  Of the Photo Manager held up at its answer, 20 openings of each program were at 125%, and
  6 of the program of 2026-12-30 were asked for while 40 photos still came. Of its Photo
  Manager held up as soon as it can be seen, 6 openings are of the two runs in which dumps
  were written. In its two rows, the brackets are of the build with the change of
  2026-12-29, and in the last row of its Photo Manager alone.
  - With the program of 2026-12-30, the button has no icon until the half second of the
    taskbar is over, and then the icon of the program, which is that of the class: 0.50 to
    0.59 s after the window was seen in 135 of 152 openings, and 0.96 to 1.95 s after it in the
    other 17, four of them with a dump.
  - With the releases, the icon of Windows comes at the same moment, 0.50 to 0.59 s after the
    window was seen in 150 of 169 openings, and 0.79 to 1.05 s after it in 19. The icon of the
    program takes its place 0.71 to 0.79 s after the window was seen in 138 of 158, and 0.90 to
    1.21 s after it in 20.
  - Held up when it has answered: the taskbar asked a second time in every opening but the
    first of a run of the probe, in 22 of the 23 runs, and in all but the first and the
    seventh in the other. It did so with one start of the program, and in the one run with a
    start before each opening, where every opening is the first after a start. With 1.0.0,
    the first opening of a run is the one that kept the icon of Windows, in all 11 runs. In
    2026-12 the second question came in 4 of 10 openings of such a run, the sixth to the
    ninth.
  - The one opening of the properties of 1.0.0 without the icon of Windows had no picture
    with an icon until 0.98 s after the window was seen, and then the icon of the program.
    Its thread had stood still for another 0.35 s after the hold, and the second question
    came after 1.01 s. Whether the icon of Windows was on the screen before, the log does not
    say.
  - Held up as soon as the window can be seen: in the 8 runs without dumps from the second
    series on, the window got one question from outside in each of the 80 openings, 0.72 to
    0.77 s after the command in 72 of them and 1.06 to 1.19 s after it in the other 8, and no
    question earlier than that.
- **The program as it is,** without a hook or with one that only takes notes: 1120 openings of
  the Photo Manager, and the icon of Windows on the button in none of the pictures of them.
  528 of them are with 1.0.0, which is the one that could show it, and 592 with the program
  of 2026-12-30, whose classes have an icon. 960 are after one start, 120 at a time, four
  times with each of the two programs. The others: with clicks as the script for the pictures
  of the Store does them, after a start each time (30 with each program), and on a first
  start (18 with each). With the program of 2026-12-30 only: with the menu of the notification
  area before (16), with 160 photos while these still came (24), beside six threads that kept
  the processor of the program busy (12), and with a click on the title of the window (12).
  In 2026-12 it was 746 openings with none.
- **Pauses that came by themselves.** In the 120 openings after one start, the thread answered
  again 36 to 39 ms after the command with the program of 2026-12-30, and 16 to 43 ms after it
  with 1.0.0, in the median of each of four runs. The 63 and 65 ms of 2026-12 were of a profile
  with eight photos, and of a probe that asked every 16 ms. The longest pause of an opening
  was 11 to 12 ms in the median. The longest of a run was 25 to 33 ms in five of the eight, 73
  ms in one, and 428 and 433 ms in two, each in the first opening of the run.
  - The first opening of a run was seen 0.38 to 0.55 s after the command in 11 runs with one
    start, 4 of them with 1.0.0.
  - Of the 16 openings with the menu and a hook that takes notes, three of one session: the
    thread did not answer for 437, 220 and 194 ms. The time passed between two
    `WM_WINDOWPOSCHANGING` while the window was shown, and the window was seen when it was
    over.
  - In one session, with a start of the program before each opening, 21 of the 30 Photo
    Managers of the two programs were seen 0.32 to 0.51 s after the command, and the other 9
    after 15 to 23 ms. The longest pause without a hold is of that session: 650 ms, beginning
    0.78 s after the command, while the probe clicked.

  Where the program was not held up on purpose, the button had the icon of the program in
  all of these. The four first openings with 1.0.0 were held up, and had the icon of Windows
  as the other openings of their runs. It is what the windows of the probe do in these
  sessions: "Reading a pixel" below, and [the roadmap](roadmap.md#windows).
- **Dumps.** With two dumps asked for and the thread held up for 600 ms, twice: the probe
  wrote two dumps of the program each time, of 0.2 MB in 0.13 to 0.19 s, and two of Explorer,
  of 1.1 MB in 0.96 to 1.45 s, 91 to 95 ms after the thread had stopped answering, and copied
  13 libraries of that Windows beside them. Explorer stands still while its dump is written:
  the button of those openings came 1.2 to 1.9 s after the window. The dumps were not read
  with a debugger.
- **Reading a pixel.** With a window that paints a row over its frame and reads three pixels
  beside it, 300 windows a session, in one of the three sessions shown while Windows draws no
  frame for it: the longest read of a window took 10 to 50 ms in 895 of 900 windows, and 50 to
  53 ms in 5. It was 597 of 600 in 2026-12. Not as then: without reading, 27 and 18 of 300
  windows took 0.43 to 0.49 s to be shown, and with reading 25 of 300 took 0.47 to 0.53 s,
  where 411 of 450 had taken less than 10 ms then, and all less than 50. For the 43 of the
  second series, whose log says so, all of it was in the call that shows the window. So did 13
  of the 480 other windows of the probe take 0.22 to 0.54 s.
- **Runs that have to fail:** a word for what to do that the probe does not know, a case of a
  window that is none, and a first start with a hold: the probe ended with 2 each time. A
  program file that is none: with 5. The tool failed each time and said which run. Outside a
  sandbox, started by hand with each of its four words for what to do, the probe as it is at
  the end ended with 9 and left no file.
- **The reviews.** A reviewer that did not write the probe read its code while the second
  series ran, with the rules of the repository and not with what its author thought of it.
  It found no fault that had given a wrong number in a run, and one that could have: a hold
  that did not happen would have looked like a program that needs none. Four more: the hold
  with the window of a first start, a round that begins with a window or a button of the one
  before, a hook for every thread of the desktop if the main window has gone, and smaller
  things. All were put right before the third series. A second reviewer read what the third
  to fifth series had changed: the next item. A third checked this record against the logs,
  with scripts of its own: it confirmed the counts and found ten statements that the logs
  did not bear out, most of them in "What the probe does not see" and in the smaller changes
  to other records, and as many that said more than the logs or left something out. They are
  as the logs have them now. A fourth reviewer checked what was written anew after that, with
  the item on the last three series: one sentence was wrong, two numbers in other records
  were behind the last series, and six sentences said more than the logs or had the edge of
  a range wrong. Those are put right, and were read by nobody but their author since.
- **After the second review of the code.** It found no fault that had given a wrong number
  either. What it found: the time without a look was that of one long copy, counted also
  before the command and after the watching, and not from one picture to the next. A picture
  from after the watching could be the taskbar without the button of a window of the probe,
  which closes 300 ms later. The check for an open window came before the start of the
  program, and a round that did not begin was counted as a window that did not come. These
  were put right, and then two things that the runs showed: the log has the time from one
  picture to the next, and the first picture of an opening counts from the start of the
  watching. What was changed after that review was read by nobody but its author. Three more
  series, with 8, 4 and 2 sessions:
  - Held up when it has answered: the icon of Windows in 30 of 30 openings of the Photo
    Manager of 1.0.0, still at the end in 3, the first of each run, and in none of 30 of the
    program of 2026-12-30. Held up as soon as the window can be seen: in 10 of 10, with none
    at the end, and in none of 10. The thread was held up in all 80, as the log says now,
    and the taskbar asked a second time in 9 of 10 openings of each of the six runs held up
    at the answer.
  - Without a hold: 520 openings of the Photo Manager, 136 of them with 1.0.0, and the icon
    of Windows in none of the pictures. The windows of the probe, 36 in two sessions: as
    before.
  - A picture of the button came 31 ms after the one before in the median, and within 32 ms
    in nine of ten, in each of the nine runs of the last two series. In the first of the
    three, no copy took longer than 75 ms in ten runs, and no opening had 100 ms between two
    pictures. In the other two, the longest copy took 0.39 to 0.54 s in each of the nine
    runs, 12 of 8028 pictures came more than 100 ms after the one before, and the log tells
    8 openings and 3 windows with such a time. So the half seconds come and go within the
    hour. The very last series counts the first picture of an opening, too, and tells 3
    more for it: in its three runs the first opening was seen 0.39 to 0.43 s after the
    command, at the end of that first copy. The series before it does not tell that: the
    first openings of two of its runs were seen after 0.39 and 0.40 s, with a longest copy
    of as much. In that series, 10 of the 20 Photo Managers after a start of the program
    were seen 0.29 to 0.51 s after the command, as 21 of 30 were in the fourth.
  - One session of the sixth series showed nothing after the probe had made its pictures of
    the icons. The place of the button was 226 of 255 from what it had been, in every round,
    which is what a black picture gives: none was kept. Each of the ten rounds was told and
    not begun, and the probe ended with 6. Such a round says now that the session shows
    nothing.
  - Reading a pixel, once more: the longest read took 10 to 50 ms in 300 of 300 windows, and
    33 of 300 took 0.44 to 0.50 s to be shown, in the very series in which no copy of the
    button took long.
- **Not tried.** What only a desktop that somebody sees can show: the owner saw the wrong icon
  on a picture for the Store, and tried the program with the change on his own computers in
  2026-12. Whether the half second without a picture of the button is one in which the screen
  does not change either. Windows 10, and another build of Windows 11. Another size of the
  screen, a display scale other than 200% and 125%, the dark mode of Windows and the contrast
  theme. A taskbar at another edge of the screen, or with its buttons at the left. A window at
  another scale than the one at which the program was started, which still reads pixels. Without
  a hold: the Crop Board and the properties, and 1.0.0 with the menu, with 160 photos, beside
  busy threads and with a click on the title. With a hold: 0.8.1 other than its Photo Manager
  held up as soon as it can be seen, 1.0.0 with a start before each opening, busy threads, and
  the clicks with another window than the Photo Manager. The dumps with a debugger. What the
  probe does when a thread is not held up, when the hook sees no message, when a window is open
  before a round, when the screen shows nothing for a while and then something, and when a dump
  cannot be written: it has a way for each, and none happened. The way for a place of the button
  that is not empty before a round ran for the black screen of the sixth series, and for no
  button. The numbers 4, 7, 8 and 9 for its end. Two sandboxes at a time. The probes in C++ that
  are still in `out`: of the dark parts of Windows, of the list of fonts, of the Photo Manager
  with many photos, of what the tests do to the session, and the two that are sources for the
  program of the integration tests.

## Releases

### The files of a release, which are not signed

*When: 2026-12-20 to 2026-12-29 · Windows: Windows Sandbox, Windows 11 build 26100 and 26100.10251;
10 22H2 in a virtual machine; the owner's Windows 11, build 26300, where Defender was asked and
where he tried the files of 1.0.0 and of 1.0.1 by hand; the runners of GitHub · Screen: 125% in the
sandbox; not written down for the owner · By: the tests, a model and the owner.*

On 2026-12-20 the owner rehearsed a release in the private repository, as
[releasing.md](releasing.md#making-a-release) says: the tag `v0.6.0-rc1` on `main` at `29c7ffc`.
`release.yml` checked the tag, built and tested the program in 10 minutes, and made a draft that was
marked as a pre-release, with the installer, the portable copy, `sha256sums.txt`, and the notes of
`[Unreleased]` under a line that called it a rehearsal. It did not attest the files, as a private
repository cannot.

- `tools/release_in_sandbox.ps1`, then not yet in the repository, downloaded the files of the draft
  with `gh`, checked them against `sha256sums.txt`, and tried them in Windows Sandbox, on Windows 11
  build 26100 at 125%, in a session that it signed in to through Remote Desktop, as
  `tools/tests_in_sandbox.ps1` does. All its 35 checks passed:
  - The archive had the program of version 0.6.0, the changelog, `LICENSE.txt`, `NOTICE.txt` and
    the empty folder `Data`. The first start put five photos into `Data`, and nothing into
    `%APPDATA%` or `%LOCALAPPDATA%`. With the folder moved, the same photos came back. While this copy
    ran and nothing was installed, Setup refused, with the exit code 7, and installed nothing.
  - Setup, silent and for the current user, installed the files, the same program as in the
    archive, the shortcut in the Start menu, and the entry among the installed apps with the version
    `0.6.0-rc1` and the publisher. It did not start the program. The program made its five photos in
    `%APPDATA%\PolarPins`, quit, came back with the same ones, and made its startup entry once
    `AutoStart=1` was in `options.ini`.
  - Setup again, while the program ran: it closed the program and started it again, as another
    process, and the photos and the startup entry stayed.
  - The uninstaller, while the program ran: it closed the program, and removed its folder with the
    log, the shortcut, the entry among the installed apps and the startup entry. The profile with its
    five photos stayed.
- The owner downloaded the files from the draft on a Windows 10 22H2 in a virtual machine, in
  Firefox and in Microsoft Edge:
  - Firefox downloaded both without a word. Edge downloaded the archive without one, but held the
    installer back: "polarpins-0.6.0-rc1-x64-setup (1).exe isn't commonly downloaded. Make sure you
    trust polarpins-0.6.0-rc1-x64-setup (1).exe before you open it." The owner kept it. Explorer
    unpacked the archive without a word.
  - The first start of the installer, and of `PolarPins.exe` from the archive, brought "Windows
    protected your PC" of Microsoft Defender SmartScreen, from either browser: "Microsoft Defender
    SmartScreen prevented an unrecognized app from starting. Running this app might put your PC at
    risk." It had only "Don't run" until "More info" showed the name of the file, "Unknown publisher"
    and "Run anyway".
  - After "Run anyway", Setup installed the program, and the program showed its five photos with
    the Photo Manager below them and ran as it should. Setup started again from the same file, and
    installed over the program, without a word of SmartScreen, and the program ran as before.
  - Not written down: how the portable copy ran after "Run anyway", whether a photo was added and
    the help opened, and the steps of Edge after it held the installer back.
- Files that `gh` downloads have no mark of the internet, so SmartScreen said nothing in the
  sandbox. What it says is seen only with files from a browser.
- The same day, once in the repository, `tools/release_in_sandbox.ps1` passed its 35 checks on files
  made from `main` at `f4020c7` by `tools/make_installer.ps1` and `tools/make_portable_copy.ps1`,
  both as 0.6.0 and as 0.6.0-rc1, on Windows build 26100.10251 at 125%, in about 75 seconds a run.
  It failed, as it should, on the files of 0.6.0 renamed as those of 0.6.0-rc1, whose entry among
  the installed apps had the version 0.6.0, and on a `sha256sums.txt` with a wrong hash. With no
  draft to download, a function in the place of `gh` copied the files of 0.6.0-rc1 from `dist` for
  `-Tag`: the real download was not tried again.

On 2026-12-21 the owner rehearsed once more, in the public repository: the tag `v0.6.0-rc2` on
`main` at `438103b`. `release.yml` took 7 minutes, as the runners of a public repository have four
processors, and made a draft marked as a pre-release, with the same three files.

- The files were attested. One attestation, of the kind SLSA provenance v1, names all three with
  their SHA-256, `release.yml` at the tag as the workflow that built them, the commit, and the
  repository as public, and is entered in the public log of Sigstore, `rekor.sigstore.dev`.
  `gh attestation verify FILE --repo vshylov/polarpins` passed for each file. It printed nothing
  but its exit code 0, and the details only with `--format json`. A copy of the installer with
  one more byte failed, as GitHub has no attestation of it.
- `tools/release_in_sandbox.ps1 -Tag v0.6.0-rc2` downloaded the draft with `gh`, the first real
  download, and all its 35 checks passed in 85 seconds, on Windows build 26100.10251. The entry
  among the installed apps had the version `0.6.0-rc2`.
- The owner downloaded the files on Windows 11, where Smart App Control was off:
  - Chrome downloaded both without a word. The first start of the installer, and of
    `PolarPins.exe` from the archive, brought SmartScreen, as with the other browsers.
  - Edge held the installer back again, and it was kept with "Keep".
  - Setup installed the program, installed it again over the same version, and uninstalled it
    without a problem.
  - A photo added to the portable copy was there again after a new start. The help opened in
    English and in another language.
- `gh release delete v0.6.0-rc2 --cleanup-tag` deleted the draft and the tag, while the ruleset of
  the release tags was on: it leaves out tags with a hyphen.
- Not tried: Smart App Control, and an update from an older version, as there is none yet. (Since
  then every release was tried as an update from the one before it: see below.)

On 2026-12-22 the owner released 0.6.0: the tag `v0.6.0` on `main` at `d158c03`. `release.yml` took
7 minutes, and made a draft that was not marked as a pre-release, with the notes of `[0.6.0]`.

- The SHA-256 of the three files were those of `sha256sums.txt` and of GitHub. They were attested
  as those of the rehearsal, with `release.yml` at the tag and the commit `d158c03`, and a copy of
  the installer with its last byte changed failed.
- `tools/release_in_sandbox.ps1 -Tag v0.6.0` passed all its 35 checks, on Windows build
  26100.10251. The entry among the installed apps had the version `0.6.0`.
- Nobody tried the files by hand again. Since the rehearsal, only the documents had changed, among
  them the changelog that the archive has.
- Once the owner had published the release, the two links that the site has to its files, built
  with `release = "0.6.0"`, were opened without signing in to GitHub. Each one led to its file,
  with the same SHA-256.
- Not tried: Smart App Control, and an update from an older version, as there is none yet. (Since
  then every release was tried as an update from the one before it: see below.)

On 2026-12-24 the owner released 0.6.1, the first version with one before it: the tag `v0.6.1` on
`main` at `e07f8a9`. `release.yml` took 9 minutes, and made a draft with the notes of `[0.6.1]`.

- The SHA-256 of the files were those of `sha256sums.txt` and of GitHub. All three were attested,
  with `release.yml` at the tag and the commit `e07f8a9`, and a copy of the installer with one more
  byte failed.
- `tools/release_in_sandbox.ps1 -Tag v0.6.1` passed all its 35 checks, on Windows build
  26100.10251.
- **An update from 0.6.0** passed there as well, once the release was published. A copy of the
  script installed the published 0.6.0 first, and then 0.6.1 over it, silently and while the program
  ran. Setup closed 0.6.0 and started 0.6.1. `photos.ini` and `options.ini` were the same to the
  letter, and the startup entry stayed. The entry among the installed apps had the version `0.6.1`,
  the log beside the program was gone, and the new one was in the profile. The profile had only the
  five photos of a first start.
- The two links of the site, built with `release = "0.6.1"`, were opened without signing in to
  GitHub. Each one led to its file, with the same SHA-256.
- Not tried: Smart App Control. Not known to be tried: the pages of Setup in this update, with a
  person at the mouse, and the files downloaded in browsers.

On 2026-12-25 the owner released 0.7.0, the version with two fingers on a touch screen: the tag
`v0.7.0` on `main` at `e74bedd`. `release.yml` took 7 minutes, and made a draft with the notes of
`[0.7.0]`.

- Before the tag, the installer and the portable copy that were made from the branch passed the
  35 checks of `tools/release_in_sandbox.ps1`, and an update from the published 0.6.1 passed too.
- The SHA-256 of the files of the draft were those of `sha256sums.txt` and of GitHub. All three
  were attested, with `release.yml` at the tag and the commit `e74bedd`, and a copy of the
  installer with one more byte failed.
- `tools/release_in_sandbox.ps1 -Tag v0.7.0` passed all its 35 checks, on Windows build
  26100.10251.
- **An update from 0.6.1** passed there with the files of the draft, all 40 checks of a copy of
  the script that installs the published 0.6.1 first: Setup closed 0.6.1 and started 0.7.0,
  silently and while the program ran. `photos.ini` and `options.ini` were the same to the letter,
  and the startup entry stayed. The options still had the line `MouseWheelAction` of 0.6.1, which
  0.7.0 does not read. The profile had only the five photos of a first start.
- Once the owner had published the release, the two links of the site, built with
  `release = "0.7.0"`, were opened without signing in to GitHub. Each one led to its file, with
  the same SHA-256.
- Not tried: Smart App Control. Not known to be tried: the pages of Setup with a person at the
  mouse, and the files downloaded in browsers.

On 2026-12-27 a model asked VirusTotal what antivirus programs say about the files, as the owner
had asked, with the owner's key for its public API and the Python package `vt-py`. The scripts were
not kept in the repository. [Since then the look-up is `tools/virustotal.py`, without that
package: see [the trials of a release, kept as tools](#the-trials-of-a-release-kept-as-tools).]
None of the files is signed.

- **A build of `main` at `6b25226`,** a `PolarPins.exe` of 4 576 256 bytes that the owner had
  uploaded six minutes after it was built, with the SHA-256
  `5f2fbd42de19a1da914b86de7c7c5834268a676940229ef71d92b25dde9f467c`: 2 of the 70 engines that take
  such a file called it malicious. Microsoft said `Trojan:Win32/Wacatac.C!ml`, where `!ml` is its
  mark for the verdict of a machine learning model, and SecureAge, which the API calls `APEX`, said
  `Malicious` and no name. The other 68 found nothing, among them Kaspersky, ESET, BitDefender,
  CrowdStrike, SentinelOne and Sophos. No YARA, Sigma or IDS rule matched, and no sandbox gave a
  verdict.
- **The sandbox CAPE started that build.** The program made its profile in `%APPDATA%\PolarPins`,
  with the five photos of a first start and the log. The report has no network traffic, no value
  set in the registry and no process that the program started. Of its 21 signatures, 5 named
  processes of Windows and not the program. Two had the severity "medium": "possible ransomware or
  wiper file modification", for the thumbnails that are written as a `.tmp` file which then
  replaces the old one, and an entry point far into `.text`. The others were "low" or "info": the
  entropy of `.rsrc`, 7.72, where the pictures are, the section `.fptable`, which it does not
  know, TLS callbacks, the keyboard layout and the locale, `UIAutomationCore.dll`, and some for
  what the sources do not have: memory of another process read and written,
  `SPI_GETSCREENSAVERRUNNING`, memory made `PAGE_NOACCESS`, and the FIPS policy. The program
  imports none of `ReadProcessMemory`, `WriteProcessMemory` and `OpenProcess`, so a library of
  Windows does this inside the process. Which one was not found.
- **The files of 0.7.0,** downloaded with `gh`, with the SHA-256 of `sha256sums.txt`. VirusTotal
  did not know them, and the model uploaded them, as the owner had said.
  - The archive: none of the 68 engines that take an archive found anything. SecureAge is not one
    of them. The program inside was listed as a part of the archive, with no analysis of its own.
    [Since then it has one, made four seconds after that of the installer: asked about on
    2026-12-31, 1 of 70 engines, SecureAge, called the program malicious.]
  - The installer: 2 of 70. SecureAge said `Malicious` again, and CrowdStrike
    `win/malicious_confidence_60% (D)`. Microsoft found nothing in either file.
  - The sandbox Jujubox got as far as "Select Setup Language". CAPE installed the program and
    started it. Its report has no network traffic, and in the registry only the entry among the
    installed apps and values of Windows itself. Its signatures were those of an installer made
    with Inno Setup, which unpacks a copy of itself, starts it and deletes it, and has 7.6 million
    bytes of packed data after its last section. Several of the severity "medium" named
    `explorer.exe`, among them "Steals private information from local Internet browsers", and the
    page of the file shows them. For the program of 0.7.0 it had the same write to the memory of
    another process, `PAGE_NOACCESS` and `.tmp` files as for the build of `main`, so they do not
    come from the pictures that the program draws for its help
    ([decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md)). Two more
    sandboxes, Zenbox and CAPA, had not finished when the model stopped asking.
- **Microsoft Defender on the owner's computer,** Windows 11 build 26300, with the product
  4.18.26110.10, the engine 1.1.26110.10 and the definitions 1.467.186.0 of 2026-12-26, a day older
  than those of VirusTotal. Protection in real time and from the cloud was on, with the blocking
  by the cloud at its default level. `MpCmdRun.exe -Scan -ScanType 3 -File` with
  `-DisableRemediation`, which reports and does nothing to the file, found no threats in the same
  build of `main`, in two older builds, in the installer and in the archive. The history of
  detections, as a user who is no administrator sees it, was empty.
- No two of the three files had the same engines against them. Microsoft marks its verdict as that
  of a model, CrowdStrike gave a confidence of 60%, and SecureAge gave no name.
- Not tried: the files downloaded in a browser and started, with an antivirus program other than
  Microsoft Defender. Defender with a higher level of blocking by the cloud. The program of 0.7.0
  at VirusTotal by itself. [Since then VirusTotal was asked about it, see the archive above.]
  Whether a report of a false positive to Microsoft, SecureAge or CrowdStrike changes what they
  say.

On 2026-12-27 the owner released 0.8.0, the version with the dark look and with pictures of the
help that the program draws: the tag `v0.8.0` on `main` at `760ccc6`. `release.yml` took nine and a
half minutes, and made a draft with the notes of `[0.8.0]`. The program has 4 576 256 bytes, where
that of 0.7.0 had 10 371 584, the installer 5.9 MB after 9.0, and the archive 2.9 MB after 8.2.

- Before the tag, the installer and the portable copy that were made from the branch passed the
  35 checks of `tools/release_in_sandbox.ps1`, and an update from the published 0.7.0 passed too.
- The SHA-256 of the files of the draft were those of `sha256sums.txt` and of GitHub. All three
  were attested, with `release.yml` at the tag and the commit `760ccc6`, and a copy of the
  installer with one more byte failed.
- `tools/release_in_sandbox.ps1 -Tag v0.8.0` passed all its 35 checks, on Windows build
  26100.10251.
- **An update from 0.7.0** passed there with the files of the draft, all 40 checks of a copy of
  the script that installs the published 0.7.0 first: Setup closed 0.7.0 and started 0.8.0,
  silently and while the program ran. `photos.ini` and `options.ini` were the same to the letter,
  and the startup entry stayed. The profile had only the five photos of a first start.
- Once the owner had published the release, the two links of the site, built with
  `release = "0.8.0"`, were opened without signing in to GitHub. Each one led to its file, with
  the same SHA-256.
- Not tried: an update from 0.6.0 or 0.6.1 to this version, and Smart App Control. Not known to be
  tried: the pages of Setup with a person at the mouse, and the files downloaded in browsers.

On 2026-12-28 the owner released 0.8.1, the version with better texts in seven languages: the tag
`v0.8.1` on `main` at `aebb5ef`. `release.yml` took six and a half minutes, and made a draft with
the notes of `[0.8.1]`. The program has 4 576 256 bytes, as many as that of 0.8.0.

- Before the tag, the installer and the portable copy that were made from the branch passed the
  35 checks of `tools/release_in_sandbox.ps1`, and updates from the published 0.8.0 and 0.7.0
  passed too.
- The SHA-256 of the files of the draft were those of `sha256sums.txt` and of GitHub. All three
  were attested, with `release.yml` at the tag and the commit `aebb5ef`, and a copy of the
  installer with one more byte failed.
- `tools/release_in_sandbox.ps1 -Tag v0.8.1` passed all its 35 checks, on Windows build
  26100.10251.
- **Updates from every version before it,** 0.6.0, 0.6.1, 0.7.0 and 0.8.0, passed there with the
  files of the draft, all 40 checks each of a copy of the script that installs the published older
  version first: Setup closed it and started 0.8.1, silently and while the program ran.
  `photos.ini` and `options.ini` were the same to the letter, and the startup entry stayed. The
  profile had only the five photos of a first start.
- Once the owner had published the release, the two links of the site, built with
  `release = "0.8.1"`, were opened without signing in to GitHub. Each one led to its file, with
  the same SHA-256. The home page and the page for downloading have these two and no others, in
  all fourteen languages.
- Not tried: Smart App Control. Not known to be tried: the pages of Setup with a person at the
  mouse, and the files downloaded in browsers.

On 2026-12-29 the owner released 1.0.0, the version that is to go to the Microsoft Store: the tag
`v1.0.0` on `main` at `8cdaa25`. `release.yml` took six minutes, and made a draft with the notes of
`[1.0.0]`. The program has 4 584 960 bytes, 8 704 more than that of 0.8.1.

- Before the tag, the installer and the portable copy that were made from the branch passed the
  35 checks of `tools/release_in_sandbox.ps1`, and updates from the published 0.6.0, 0.6.1, 0.7.0,
  0.8.0 and 0.8.1 passed too.
- The SHA-256 of the files of the draft were those of `sha256sums.txt` and of GitHub. All three
  were attested, with `release.yml` at the tag and the commit `8cdaa25`, and a copy of the archive
  with one more byte failed.
- `tools/release_in_sandbox.ps1 -Tag v1.0.0` passed all its 35 checks, on Windows build
  26100.10251.
- **Updates from every version before it,** 0.6.0, 0.6.1, 0.7.0, 0.8.0 and 0.8.1, passed there with
  the files of the draft, all 40 checks each of a copy of the script that installs the published
  older version first: Setup closed it and started 1.0.0, silently and while the program ran.
  `photos.ini` and `options.ini` were the same to the letter, and the startup entry stayed. The
  profile had only the five photos of a first start.
- **The owner tried the files of the draft by hand,** on his Windows 11, build 26300.10251, as
  [releasing.md](releasing.md#making-a-release) asks for:
  - The installer from Chrome and from Firefox brought "Windows protected your PC" of Microsoft
    Defender SmartScreen at its first start, with the name of the file, "Unknown publisher", "Run
    anyway" and "Don't run", as before.
  - Edge held the installer back: "polarpins-1.0.0-x64-setup.exe isn't commonly downloaded. Make
    sure you trust polarpins-1.0.0-x64-setup.exe before you open it." Behind "See more" it said
    that Microsoft Defender SmartScreen could not verify whether the file is safe, and "Keep
    anyway" was in the list that the arrow beside "Delete" opens. On 2026-12-21 the button was
    "Keep".
  - `PolarPins.exe` of the archive started without a word of SmartScreen. The owner had unpacked
    the archive with 7-Zip 25.01, which hands the mark of the internet on to the files only if it
    is told to: the archive in his folder of downloads had the mark, and none of the four unpacked
    files did. Explorer hands it on, and the program then brought SmartScreen on 2026-12-20 and
    2026-12-21. Explorer was not tried this time.
  - He went through the pages of Setup, and installed 1.0.0 over the version before it. A photo
    that he added by hand was there again after the program was closed and started. He opened the
    help in English, Russian, Ukrainian and Spanish.
  - Not written down: what Chrome and Firefox said while they downloaded the files, in which of
    the two copies the photo was added and the help was opened, and whether the older version ran
    while Setup installed over it.
- Once the owner had published the release, the two links of the site, built with
  `release = "1.0.0"`, were opened without signing in to GitHub. Each one led to its file, with
  the same SHA-256. The home page and the page for downloading have these two and no others, in
  all fourteen languages.
- Not tried: Smart App Control.

On the same day the owner released 1.0.1, the version whose package is to go to the Microsoft Store
([decision 0123](decisions/0123-the-copy-in-the-store-needs-windows-10-version-1809.md)): the tag
`v1.0.1` on `main` at `e7db41c`. `release.yml` took eight minutes, and made a draft with the notes
of `[1.0.1]`. The program has 4 585 472 bytes, 512 more than that of 1.0.0.

- Before the tag, the installer and the portable copy that were made from the branch passed the
  35 checks of `tools/release_in_sandbox.ps1`, and updates from the published 0.6.0, 0.6.1, 0.7.0,
  0.8.0, 0.8.1 and 1.0.0 passed too.
- The SHA-256 of the files of the draft were those of `sha256sums.txt` and of GitHub. All three
  were attested, with `release.yml` at the tag and the commit `e7db41c`, and a copy of the archive
  with one more byte failed.
- `tools/release_in_sandbox.ps1 -Tag v1.0.1` passed all its 35 checks, on Windows build
  26100.10251.
- **Updates from every version before it,** 0.6.0, 0.6.1, 0.7.0, 0.8.0, 0.8.1 and 1.0.0, passed
  there with the files of the draft, all 40 checks each of the copy of the script that installs
  the published older version first: Setup closed it and started 1.0.1, silently and while the
  program ran. `photos.ini` and `options.ini` were the same to the letter, and the startup entry
  stayed. The profile had only the five photos of a first start.
- **The owner tried the files of the draft by hand** again, and said that nothing had changed
  since 1.0.0. Which of the steps of [releasing.md](releasing.md#making-a-release) he went through
  this time, and in which browsers, is not written down.
- Once the owner had published the release, the two links of the site, built with
  `release = "1.0.1"`, were opened without signing in to GitHub. Each one led to its file, with
  the same SHA-256. The home page and the page for downloading have these two and no others, in
  all fourteen languages.
- Not tried: Smart App Control.

### A package for the Microsoft Store

*When: 2026-12-22 and 2026-12-29 · Windows: Windows Sandbox, build 26100.10251 · Screen: 125% · By:
the tests and a model.*

On 2026-12-22 the program of 0.6.0, unchanged, was packed as an MSIX package with `makeappx`, signed
in Windows Sandbox with a certificate made there, and installed there for a user who is no
administrator, on Windows build 26100.10251 at 125%. The scripts were not kept in the repository.
(Since then the program has what a package needs: the second list below says where its profile is,
how it starts with Windows and how it is updated now.)

- **The desktop.** The five first photos were visible, with `Progman` as their owner, and a picture
  of the screen showed them on the wallpaper. With the package running, the usual program ended at
  once, as a second copy does.
- **The profile of a new user** was in the private folder of the package, `LocalCache\Roaming`, and
  nothing in `%APPDATA%`. Removing the package deleted it, with the photos.
- **With a profile of the usual program in `%APPDATA%`,** the package used that one, wrote new files
  into it, too, and left it there when it was removed.
- **With a profile in both places,** made by the package first and the usual program after it, the
  package saw a mixture: of two files with one name its own, and those that only `%APPDATA%` had as
  well. New files went into the private folder.
- **"Start with Windows"** did nothing. The program wrote its entry into a registry that only the
  package sees, and did not run 72 seconds after the next sign-in. With a `StartupTask` in the
  manifest, enabled through its API by a script in the package, it ran after the sign-in.
- **An update while the program ran** was refused (`0x80073D02`). With `-ForceApplicationShutdown`
  it took 34 seconds, the profile stayed, and the program was not started again. Removing the
  package while the program ran took as long. Why was not looked into.
- **With `desktop6:FileSystemWriteVirtualization` and `desktop6:RegistryWriteVirtualization`
  disabled,** which need the restricted capability `unvirtualizedResources` and Windows 10 version
  2004, the profile was in `%APPDATA%` and stayed when the package was removed. So did the startup
  entry, which then named a file that was gone.

The same day the program got what a package needs
([decision 0099](decisions/0099-the-package-for-the-store-has-a-profile-of-its-own.md)), and the
package of `tools/make_package.ps1` was tried in the same way:

- Its profile was in `LocalState\PolarPins`. A profile of four photos in
  `%APPDATA%` stayed as it was, and the package did not see it.
- The package saved a backup through the dialog of Windows, and restored one of the usual program:
  four photos, their pictures and an added language file, also after a new start. The usual program
  restored the backup of the package, with its five photos.
- With "smart autorun" the startup task was on while the program ran and off after it had been
  closed. With the program running at the sign-out, Windows started it at the next sign-in. With the
  state of the task set in the registry as when the user turns it off in Windows, the settings
  of the program showed "Start with Windows" as off.
- An update while the program ran took less than a second, and Windows started the program again.
  Removing the package while it ran took about a second, and deleted its profile. The one in
  `%APPDATA%` stayed.

**What Windows may not do for a package.** Two things that the program does then were tried with
the tests alone, on 2026-12-22 in Windows Sandbox on build 26100.10251, since no package there
could be brought to them. If Windows does not name the folder of the package, the program has no
profile, where it took that of the account before, and ends with 1: `FindProfile` was asked with
such a package, with a folder `Data` beside the program. And an exception on the thread of the
startup task now ends the program with a line in the log, as on every other thread: a task whose
report throws gave what was thrown to the reaction of the test. Before, the test program ended
there without a word, with `0xC0000409`.

**The languages that the manifest names.** The Store shows them as the languages of the program.
Whether they also decide which languages Windows names to the program in a package, and so the
language of a new profile, was tried on 2026-12-22 in Windows Sandbox, on build 26100.10251 at
125%, where Windows had English (`en-US`) and Russian (`ru-RU`) as display languages. The program
was started with a new profile outside a package, in a package whose manifest names `en-US` alone,
and in one whose manifest names the fourteen languages. Each package was installed for its start
and removed after it. The log says which languages Windows named and which one the program took.

- With Windows in English, all three were told `en-US` and took English.
- With `de-AT`, `zh-Hans-CN`, `ja-JP` or `nl-NL` first in the list of languages of the user, which
  Windows there cannot show itself in, all three were still told `en-US` alone, in the same session
  and after a new sign-in.
- With `pt-PT`, `ru-RU` and `en-US` in that list, Windows showed itself in Russian after a new
  sign-in. All three were told `ru-RU, en-US` and took Russian.

So the program in a package is told the display languages of Windows, as outside one, whatever its
manifest names. `makepri` and `makeappx` made the package with the fourteen languages, which has
no texts or pictures of its own for them, and Windows installed and started it each time. The
Windows App Certification Kit went over that package the same day, as described below, with the
same result as before: `PASS`, 23 of 24 tests, among them "Resource Packages" and "App resources".
The scripts were not kept in the repository.

**The Windows App Certification Kit,** 10.0.26100.9457, went over that package of `main` in Windows
Sandbox on 2026-12-22, with the identity to try it. Its result was `PASS`: 23 of its 24 tests
passed, among them all 13 that it does not call optional. It looked at the files of the package and
started nothing. The optional test "Blocked executables", which is about Windows in S mode, failed:

- It names `ShellExecuteW`, with which the help opens its links in the browser.
- It names `cmd`, `reg`, `cdb`, `csi` and `dnx`, which the program does not start. Every place
  where the file of the program has these letters is inside a compressed picture of the help, so the
  list can change with each new picture.

**The identity from Partner Center.** Later that day the owner reserved the name, and a package of
0.6.0 with this identity was tried in Windows Sandbox on the same build of Windows. It was signed
there with a certificate that names the same publisher. The kit gave the same result, `PASS` with 23
of 24 tests, and the same names in "Blocked executables". Then the package was installed and started
from the list of apps. Windows called it
`VladimirShylov.PolarPins_0.6.0.0_x64__db22ytv0tsc94`, its profile with the five first photos was in
`LocalState\PolarPins`, and nothing was in `%APPDATA%`. Removing the package deleted the profile.
The Store itself has not seen the package.

**The package of 1.0.0.** On 2026-12-29 the package for the Store was made at the tag `v1.0.0`, of
the portable copy of the published release, as
[releasing.md](releasing.md#the-package-for-the-microsoft-store) says. `gh attestation verify` took
that copy for one that `release.yml` had made at `refs/tags/v1.0.0`. The program, the changelog, the
license and `NOTICE.txt` of the package were the files of the release byte for byte, and its
manifest had the identity from Partner Center and the version 1.0.0.0. It was tried in Windows
Sandbox on build 26100.10251 at 125%, signed there with a certificate that names the same
publisher. The scripts were not kept in the repository. [Since then they are
`tools/package_in_sandbox.ps1`: see
[the trials of a release, kept as tools](#the-trials-of-a-release-kept-as-tools).]

- **The Windows App Certification Kit,** 10.0.26100.9457, gave `PASS` again, with 23 of its 24
  tests and all 13 that it does not call optional. "Blocked executables" names two things now:
  `ShellExecuteW`, which the sources call in one place, for the links of the help, and `cmd`. The
  file of the program has these three letters once, as `CmD`, inside the compressed wallpaper that
  the pictures of the help show, `wallpaper.jxr`. The kit no longer names `reg`, `cdb`, `csi` and
  `dnx`, which were in pictures of the help: the program has drawn those itself since
  [decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md). The letters `reg`
  are in the file 71 times, each time inside a word of a text, such as "Agregar".
- **Installed for a user who is no administrator,** it was
  `VladimirShylov.PolarPins_1.0.0.0_x64__db22ytv0tsc94` to Windows, and "Polar Pins" in the list of
  apps. Started from there, the program of the package ran, with the five first photos, whose owner
  was `Progman`, and the Photo Manager. Its profile was in `LocalState\PolarPins`, nothing was in
  `%APPDATA%`, and Windows kept settings for its icon near the clock. Windows had the startup task
  as off, and so had the settings of the program.
- **Started again from the list while it ran,** with the Photo Manager closed before, it stayed one
  process, and the Photo Manager was open again.
- **"Start with Windows" was turned on in the settings,** by a message to the switch and to "OK",
  not by a click. Windows had the startup task as on, also after the program was closed. After a
  sign-out and a new sign-in Windows started the program by itself, with the five photos and
  without the Photo Manager.
- **With the state of the task set in the registry as when the user turns it off in Windows,** the
  settings of the program showed "Start with Windows" as off, and as on again with the state that
  it had before.
- **Removed while it ran,** the package was gone in a second, with its profile and its process, and
  the list of apps no longer had it.

The pictures of the screen that the script took show little of this: the window of the script and
the Start menu of a first sign-in covered the Photo Manager and all photos but one. A backup, and
an update of one package by another, were not tried again with this package.

**Partner Center refused that package** the same day, when the owner uploaded it: "You cannot
upload msix/msixbundle/msixupload packages that targets Windows MinVersion <= 10.0.17134.0". Its
manifest named build 15063, version 1703, and the kit had said nothing against that. With build
17763 there
([decision 0123](decisions/0123-the-copy-in-the-store-needs-windows-10-version-1809.md)), the
package was made again of the same program, on the branch of that change and not at the tag.
Unpacked, it differed from the refused one in the manifest and in the block map, which has the
hash of the manifest, and in no other file. The kit gave the same result with the same two names,
and the package did all of the above again, installed and used in the same way. Partner Center
also warned that `runFullTrust` needs approval, as it had been expected to.

Partner Center took the new package the same day, with that warning alone. It checked "Windows
10/11 Desktop" for it by itself, and no other device family. The owner did not send it for
certification: the first package for the Store is to be that of 1.0.1, made at its tag.

**The package of 1.0.1.** The same day, once 1.0.1 was published, its package was made at the tag
`v1.0.1`, of the portable copy of that release, which `gh attestation verify` took for one that
`release.yml` had made at `refs/tags/v1.0.1`. The program, the changelog, the license and
`NOTICE.txt` of the package were the files of the release byte for byte. Its manifest had the
version 1.0.1.0, and differed in nothing else from that of the package that Partner Center had
taken. The 23 pictures of the tiles differed from those of that package in eight bytes each, and
in no pixel: a picture records the resolution of the screen on which the script ran, 96 dots to
the inch this time and 120 before. The package has 3 332 436 bytes.

- **The Windows App Certification Kit** gave `PASS` once more, with 23 of its 24 tests and all 13
  that it does not call optional, and "Blocked executables" named the same two things. The file of
  the program still has `CmD` once, inside `wallpaper.jxr`, and the sources still call
  `ShellExecuteW` in one place.
- **Installed and used as the package of 1.0.0 had been,** by the same scripts, it was
  `VladimirShylov.PolarPins_1.0.1.0_x64__db22ytv0tsc94` to Windows. The two logs of the trial had
  the lines of that one, all of them, but for the times, the numbers of the processes and the
  version.
- Not tried: a backup, and an update of one package by another, as of the package of 1.0.0 by this
  one. Partner Center had not seen this package when this was written. [Since then it has: the
  same evening Partner Center took it in place of that of 1.0.0 and showed it as "Validated", and
  the page of the submission named this package alone.]

### The trials of a release, kept as tools

*When: 2026-12-31 · Windows: Windows Sandbox, Windows 11 build 26100.10251, from Windows 11 Pro
build 26300 · Screen: 100%, 125% and 150% in the sandbox · By: a model.*

The scripts of the trials above had been written for one release each and left in `out`, which
is not in the repository, so the next release began with a search for them. Those that are run
again are tools now. Each was tried once more as a tool, with the files of 1.0.1 in `dist`.

- **An update of a published version** is `tools/release_in_sandbox.ps1 -From`, in the place of a
  script that made a changed copy of that tool for each version. Over the published 1.0.0 all its
  40 checks passed. Without `-From` it has 40 checks too, five more than before: the files of the
  profile to the letter, and the version of the program and of the entry among the installed apps
  after Setup has run again. They passed. With the installer of 1.0.1 under the name of a version
  0.0.1 it failed, as it should, on the program of the version before and on the entry among the
  installed apps, and a Setup that was not the one of the `sha256sums.txt` beside it was refused
  before the sandbox started.
- **The package for the Store** is tried by `tools/package_in_sandbox.ps1`. The package of 1.0.1
  passed all 28 checks of its two sign-ins, and the Windows App Certification Kit,
  10.0.26100.9457, gave `PASS`, with 23 of its 24 tests, "Blocked executables" being the one.
  Each of the two took about two minutes. The logs of the trials above only said what was seen.
  Now the lines that have to be so are checks, and the script fails on one: it did at once, on a
  mistake of the check itself ([lessons.md](lessons.md#git-bash-and-powershell)). It takes the
  name and the publisher from the manifest of the package, and the numbers of the command and of
  the switch from the sources.
- **Setup in every language** is `tools/setup_in_sandbox.ps1`. In English, Czech and Japanese at
  100% it brought back 32 pictures: two of the dialog of the languages, and ten for each
  language. A language took 38 seconds. In Japanese and Ukrainian at 150%, with Windows in the
  dark mode, it brought back nine for each: the window that shows the progress of the uninstaller
  was gone before its picture, as it was for one of two languages in one more run at 100%. A
  run in English alone into the folder of the first one left the 11 pictures of that run there,
  and none of the other two languages. What stays of an earlier run was tried only with the
  lines of the script on made-up folders. When the session brings no picture, the earlier
  pictures and sheets all stay, and `log.txt` is the log of the new session, if that wrote one.
  When another program holds one of the earlier files, all of the earlier run stays, also if
  that program would have let the file go: the script only looks whether anything else has it
  open. A language that the installer does not have was refused before the sandbox started. Of
  the sheets of `tools/setup_shots/sheets.py`, a page at 100% and a message in the dark were
  looked at.
- **The listings of the Store** are filled and checked by the five scripts of
  `tools/store_listings`. On the file that Partner Center had exported on 2026-12-29, they wrote
  and printed what the scripts of that day do, to the byte: the file with everything, the file of
  the texts alone, the 15 folders of the small steps, and the folder with the icon. A changed
  text and a changed picture were noticed by the scripts that check.
- **VirusTotal** is asked by `tools/virustotal.py`, which needs no package of Python now: it
  talks to the API itself. For the published installer of 0.7.0 it printed the two engines of
  2026-12-27, and saved the four reports. A file that VirusTotal has never seen came back as
  `NotFoundError`. What it prints of the saved reports is what the scripts of that day print, to
  the letter, but for the report of the program inside the archive, which has no analysis of its
  own: the script of that day stopped there with an error. It uploads nothing: the script that
  uploaded files was not taken over. Neither were two that printed the imports of the program
  and the matches of chosen signatures, for one question of that day. Two files of one name are
  refused, since their reports would have one name, and a file that is known without an analysis
  of its own counts as not known: that was tried with the saved report in the place of an answer.
- **The scripts of the sessions** install, uninstall and sign out, so each one stops at once
  where the folder of its sandbox is missing. The beginning of each, up to that check, was run
  outside a sandbox, under Windows PowerShell 5.1 and PowerShell 7 and with each way of treating
  errors, and stopped. The rest of them never ran there.
- Not tried: `-From` with a version whose Setup `gh` has to download first, and with a draft.
  The package tried with `-Program` of a release. The kit when it does not say `PASS`. Setup in
  the other ten languages as a tool, and a language in which it fails. The scripts of the
  listings on an export that has texts, pictures or "What's new in this version" already.
  VirusTotal over its quota. Nothing was imported into Partner Center, and nothing was uploaded
  to VirusTotal.

### The pictures for the page in the Microsoft Store

*When: 2026-12-23 to 2026-12-29 · Windows: Windows Sandbox, build 26100 · Screen: not written down
· By: a model.*

On 2026-12-23 `tools/make_store_screenshots.ps1` made the six pictures in all 14 languages, 84 PNG
files, in Windows Sandbox on build 26100, with the program as it was after
[decision 0104](decisions/0104-a-second-model-read-the-texts-of-every-language.md).

- **They were compared with a set that had been looked at.** A first form of the script, which was
  not kept, had made the same 84 an hour before from the same profiles, and the model that wrote it
  had looked at each. No text was cut off, no letter was an empty box, and nothing lay on the menu.
  The owner got the six in Russian and in English of that set.
- **The two sets are the same** but for the clock, the blinking caret in the properties and single
  pixels. One photo was a little less sharp in the first, where the program still showed it from a
  smaller copy of its picture: nobody would see it.
- **A run that cannot work says so.** With another program in place of Polar Pins the script failed
  with "0 photos of 8". A language without a table in `captions.toml` and an unknown language or
  scene stop it before the sandbox starts.

A caption is fitted into its frame by the height of its letters, marks and all, so the Czech word
for October came out half as large as the German one at the same size of the font. The script now
gives each word a size at which the letters are equally large.

On 2026-12-26 the 84 were made again, with the toolbar icons that the program has had since
[decision 0115](decisions/0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md). A model
looked at them all: the pictures 1 and 2 whole, eight to a sheet, and of the others every window at
its full size in every language, which is the title, the menu, the toolbar and the status bar of
the Crop Board and of the Photo Manager, the window of the properties and the menu of the icon. All
28 toolbars had the new icons and every button, no text was cut off, and no letter was an empty
box. What the words say was not read again.

- **Four of the 14 pictures of the properties had the caret** in the field of the caption, and the
  other ten did not. The owner asked for none to have it. The script now saves a picture without
  the caret, see [the lessons](lessons.md#windows-sandbox-and-remote-desktop). In a run that kept
  what it passed over, each of the 11 pictures that the script had refused for the caret did show
  it, and each of the 14 that it saved did not.
- **All 84 were then made once more,** with the program as it is after the names of the icons
  changed, and compared with those that had been looked at. 18 were the same pixel for pixel. The
  56 that show the taskbar differed in the clock only. Two of the properties differed in the caret
  and nothing else: 32 pixels, one above the other. Eight of the grip differed in the photo that
  the grip had turned, five in 2 to 12 pixels and three all over its picture, by 6 of 255 in a
  color at the most.

The owner has not seen this set.

On 2026-12-29 the 84 were made once more, at the tag `v1.0.0` and with the program of the published
release, which `-Program` named, in two runs of seven languages each. They were compared with the
set of 2026-12-26, pixel for pixel:

- **19 were the same:** all 14 of the properties, and five of the grip.
- **The 56 that show the taskbar differed in the clock.** The 28 of the Crop Board and of the Photo
  Manager differed in one row of pixels besides: the line under the menu bar, which the windows no
  longer have. It was 240 of 255 in each color, and the bar is 243.
- **Nine of the grip differed in the photo that the grip had turned,** by 11 of 255 in a color at
  the most, but for six pixels of the French one, which differed by up to 36.
- **One picture was wrong.** In the Italian picture of the Photo Manager, the button of the taskbar
  had the icon that Windows gives a program that has none, while the title bar of the window had
  the icon of Polar Pins. Made again alone, the picture had the right icon, and differed from the
  older one as the other 13 do. Why the taskbar took the other icon was not looked into. [Since
  then it was: see [the icon on the button of the taskbar](#the-icon-on-the-button-of-the-taskbar).]

A model looked at the six English pictures of the new set as a whole, and at the parts that
differed. Nobody looked at the rest again: they are the pictures of 2026-12-26 but for these parts.
The owner has not seen this set either.

The same day, once 1.0.1 was published, the 84 were made with the program of that release, in two
runs of seven languages again, and compared with the set made of 1.0.0, pixel for pixel:

- **20 were the same:** all 14 of the properties, and six of the grip.
- **The 56 that show the taskbar differed in the clock,** and in nothing else.
- **Eight of the grip differed in the photo that the grip had turned,** by 11 of 255 in a color at
  the most, but for six pixels of the French one, which differed by up to 36, as they had in the
  set before.
- **The button of the Photo Manager on the taskbar had the icon of Polar Pins** in all 14 pictures
  of that window.

A model looked at the parts that differed, and at the taskbars of the 14 pictures of the Photo
Manager on one sheet. Nobody looked at the rest again: they are the pictures of 2026-12-26 but for
the parts named here and above. The owner has not seen this set either. [Since then Partner Center
took all 84, and the owner saw those of two languages there, small: see
[the listings imported into Partner Center](#the-listings-imported-into-partner-center).]

### The listings imported into Partner Center

*When: 2026-12-29 · Windows: the owner's Windows 11, in Chrome · Screen: not written down · By: the
owner and a model.*

The owner exported the listings of the submission as a CSV file. It had the 14 languages as
columns, and nothing in them but the name of the program. A model filled it in by a script, from
`packaging/store/listing` and [submission.md](../packaging/store/submission.md#store-listings),
and compared the result with these sources by another script, which reads the parts of a listing
as `tools/check_repo.py` does. The scripts were not kept in the repository. [Since then they are
in `tools/store_listings`: see
[the trials of a release, kept as tools](#the-trials-of-a-release-kept-as-tools).]

- **A folder with the file and all 84 pictures, 143 MB, was not taken.** After "Import folder" the
  page showed "Importing" and a bar that stopped at about a third, while the console of the
  browser filled with answers 403. Loaded again, the site answered every request, even the one for
  its icon, with "Access Denied" and a reference to `errors.edgesuite.net`: that is Akamai, the
  network in front of the site. Signing in again changed nothing. From another address the site
  opened, so it was the owner's address that was refused. It was taken again the same evening,
  less than two hours later. What had set the refusal off was not found out. The many files at
  once are the likely cause, since everything that was in the file went in afterwards.
- **The texts went in alone:** one file of 92 KB with "Import .csv", without the pictures, their
  captions and the terms of the license.
- **The pictures went in a language at a time:** 14 folders of 10 MB, each with a file and six
  pictures, with "Import folder", English first. The file of a folder had the texts as they had
  gone in, the pictures of its language, and the captions of its language and of those before it.
- **The terms of the license went in last,** in a file with every caption once more. They have an
  address in angle brackets, which a filter of such a network might take for an attack. It did
  not.
- **An export after that was compared with the sources.** All 448 cells of text of the 14
  languages were the same to the letter, line ends and angle brackets too. Each language had six
  pictures, and the 84 had 84 addresses in Partner Center. The pictures themselves were not
  fetched and compared. That each is in its place follows from the files that named them, and the
  owner saw the English and the Russian listing: six pictures in their order, each over its
  caption.
- **The icon went in with one more import:** the export with the row `StoreLogo300x300` filled in
  for every language, all 14 cells naming one file of 57 KB beside it. The owner saw the icon in
  the listings of several languages.
- Not tried: "What's new in this version" by an import, a file with rows or columns removed, and
  the column "default". Nobody has seen how the Store shows the listings, and the submission had
  not been sent for certification when this was written. [Since then the owner sent it, late on
  2026-12-29, when Partner Center showed all six pages of the submission as complete. What the
  certification says is not known yet.]

## The site

### The site open to everyone

*When: 2026-12-22 · Windows: servers outside the network of the owner, and the owner's computer; no
browser is named · Screen: not written down · By: not written down.*

The owner opened the site on 2026-12-22, with an empty `AllowedIps`. Then, over IPv4:

- From servers outside the network of the owner, the home page, the page for downloading and the
  privacy page came as they are, without "This site is not open yet". The home page and the page
  for downloading lead to the installer and the portable copy of 0.6.0, and say nothing of "Coming
  soon".
- From the computer of the owner, `https://www.polarpins.com/` and `http://polarpins.com/` gave 301
  to `https://polarpins.com/`, and the old domain 301 to the same page of this one. A page that is
  not there gave 404. The home page came with the content security policy,
  `Strict-Transport-Security` and `X-Content-Type-Options: nosniff`.

The domain has its IPv6 addresses again, but nothing was opened over IPv6: that computer has none.

### The site outside Edge

*When: not written down · Windows: Edge and Chrome on Windows; Chrome on the Linux of a GitHub
runner · Screen: 27 widths from 320 to 1920 px, in windows 800 px high · By: a model.*

Its pages were looked at in Edge on Windows, at several widths, in both themes and with the policy
of the real site. `tools/site_widths.py` measures them in Edge and Chrome on Windows, and for a pull
request in Chrome on the Linux of a GitHub runner, at 27 widths from 320 to 1920 px, in windows 800
px high.

### The photos of the first screen that change places

*When: 2026-12-16 · Windows: Edge and Chrome on Windows; Firefox; the browser of a Galaxy S26 Ultra
· Screen: windows from 390 to 1920 px wide; 100% and 125% · By: a model and the owner.*

On 2026-12-16, in Edge and in Chrome on Windows, without a window, with the policy of the real site.
The pointer went between the Mona Lisa and the dog every 60 to 700 ms, and over all the photos at
random for most of a minute, with 60 frames a second. In every frame the corners of the photos and
their order were read from the page. In each browser two photos changed their order more than 900
times, and never while they touched. In a copy in which the order changes too early, the same check
found such changes. The dog was looked at in eight moments of its way from under the Mona Lisa, and
from under the Mona Lisa and the houses at once. The dog and the Mona Lisa were also looked at half
way in windows 390, 820, 993, 1000, 1094 and 1920 px wide: they do not reach the words beside them.
With less motion the order changes at once and stays. At rest, the first screen looks as before, at
100% and 125%.

On the same day the owner tried it on the published site, in Firefox and with a finger in the
browser of a Galaxy S26 Ultra, and found the motion right in both.

### The captions of the site as pictures

*When: 2026-12-16 · Windows: Edge and Chrome on Windows; a Galaxy S26 Ultra · Screen: 100%, 125% and
200%; a window 412 px wide · By: a model and the owner.*

On 2026-12-16, in Edge on Windows, without a window and with the policy of the real site. All seven
captions of the home page and the page for downloading were put beside those of the old pages, at
100%, 125% and 200%, and three parts of the home page in a window 412 px wide. The letters have the
same shapes and stand within 0.6 px of where they were. Those on the dark frame are a little
thinner. In Chrome, with the pictures held back, the `alt` texts stood in their places. While the
Mona Lisa and the dog change places, a frame takes as long as before: in Edge with graphics in
software, five times each, 7.3 ms in the middle run and 7.8 ms with the old pages.

On the same day the owner looked at the published site on a Galaxy S26 Ultra: "Summer" and
"October" are in the two handwritings that they have on Windows.

### The clock of the site

*When: 2026-12-23 to 2026-12-24 · Windows: the browser of the Claude desktop app, which is Chromium
156, and Edge 159, on Windows 11 · Screen: 125%; windows from 320 to 1440 px wide · By: a model and
the owner.*

On 2026-12-23, on Windows 11 at 125%, in the browser of the Claude desktop app, which is Chromium
156 and names American English and Russian as its languages. A model tried it, and no person has
looked at it yet. (Since then the owner has seen it on the published site: see 2026-12-24 below.)

- **The time.** With `zola serve`, the home page and the page for downloading showed `11:38 PM` and
  `12/23/2026`, the time of the computer, in two lines. The text changed once, 3 ms after the next
  minute had begun. A clock that was given another text had the time again after
  `visibilitychange`, and after `pageshow`.
- **Other languages.** The script was run again in the same page, each time with another list in
  place of `navigator.languages`. It wrote `23:42` and `23.12.2026` for German, Russian and
  Ukrainian, `23/12/2026` for British English and French, `23-12-2026` for Dutch, `2026-12-23` for
  Swedish, `2026/12/23` for Japanese, the word for the afternoon before `11:42` and then
  `2026. 12. 23.` for Korean, the digits of Arabic for Egypt, the year 1405 of the Persian
  calendar for Iran and the year 2569 for Thailand. With a first language that the browser does
  not know it took the next one, and with an empty list or none the language of the browser.
- **The policy.** The built site was served at `127.0.0.1` with the policy of the stack. First a
  page that breaks it on purpose: the script and the `style` attribute that were written into it
  were refused, `clock.js` ran, and a second script of the site was refused its `fetch`, to the
  site and to another one, and what it sent with `sendBeacon`. Then the five pages of the site:
  nothing was refused, the two pages with a taskbar loaded one script, and the privacy page, the
  credits and the page for an address that is not there loaded none. With the policy that the
  stack had before, the script was refused, and the clock said `12:00` and `01/12/2026` in two
  lines, as the published site does.
- **The room.** For 83 languages that this browser can write, of 129 that it was asked for, the
  clock of the home page was given the text of four moments, in windows 320, 360, 375, 412, 576,
  577, 993 and 1440 px wide. It always had two lines, no page was wider than its window, and the
  icon of the program was never closer than 13.6 px to the plain icons. The clock is 59 px wide
  with the text of the template and in English, 62 to 64 px with the longer dates of Bulgarian,
  Croatian, Hungarian, Korean, Marathi and Serbian, and 79 px in Bengali. From 412 px on the
  plain icons are in the middle in every language. At 375 px only Bengali moved them, by 10.7 px.
  At 360 px nine languages did, Bulgarian by 3.5 px. At 320 px every language did, with 330 of
  the 332 texts: by 19 px with the text of the template, and by up to 38 px, in Bengali. Before
  the change the icon of the program lay 5 px over the last plain icon there, with the text of
  the template, and 25 px with that of Bengali. The page for downloading was looked at in a
  window of 320 px: its menu still stands over the icon of the program, also in Bengali.
- **The checks.** `python tools/check_repo.py --self-test` fails if the rule about scripts is
  taken out: a script without `src`, and one whose `src` names nothing, are no longer found.
  `python tools/site_widths.py` passed in Edge 159 on the same computer, with letters of 16, 24
  and 9 px: it opens the pages with their script, and the clock in American English.

On 2026-12-24 the owner had deployed the stack and merged the change, and saw the time and the date
of his computer on the published site. Then, from the same computer and in the same browser of
the Claude desktop app:

- The site sends the policy with `script-src 'self'`. The home page and the page for downloading
  name `clock.js`, and the privacy page and the credits name no script.
- `clock.js` comes as `text/javascript`, with `X-Content-Type-Options: nosniff`, and is the file
  of the repository, byte for byte.
- Both pages showed `12:37 AM` and `12/24/2026`, the time of the computer, and the console of the
  browser had nothing to say.

### The note under the buttons of the site

*When: 2026-12-24 · Windows: the browser of the Claude desktop app, which is Chromium 156, and Edge
159, on Windows 11; a Galaxy S26 Ultra, whose browser is not written down; the runner of GitHub
· Screen: 125% on Windows; a window taken to be 412 px wide on the phone · By: a model and the
owner.*

The note "Version 0.6.0, for 64-bit Windows 10 and 11" stands under the buttons at the top of the
home page and in its last card. On 2026-12-24 the owner looked at the published site on a Galaxy
S26 Ultra: the note of the last card had "11" alone in its second line. From the picture of that
screen, the window was taken to be 412 px wide. A phone has no Segoe UI, and the font that stood
in for it was a little wider.

On the same day a model tried the change, on Windows 11 at 125%, with `zola serve` in the browser
of the Claude desktop app, which is Chromium 156. This computer has no font of a phone, and at
412 px the note has one line here. So the column of the note in the last card was made narrower
instead, one pixel at a time from 340 to 90 px, and its lines were read back:

- **Before the change**, in Segoe UI, the note had one line from 285 px on. "11" was alone in the
  second line at 269 to 284 px, "and 11" at 240 to 268 px, and "10 and 11" at 222 to 239 px.
- **After it**, the note has two lines from 156 to 284 px: "Version 0.6.0, for 64-bit" and
  "Windows 10 and 11". From 112 to 155 px it has three, "Version 0.6.0, for", "64-bit Windows" and
  "10 and 11", and below that four. No last line held one word, and the text was never wider than
  its column.
- **Other fonts.** With Arial, Times New Roman and Verdana in place of Segoe UI, two lines were
  the same two: at 158 to 293 px, at 147 to 270 px, and from 185 to 420 px, the widest that was
  tried. With Consolas, in which all letters are equally wide, they were "Version 0.6.0, for" and
  "64-bit Windows 10 and 11".
- **The other texts.** The note of the state before a release has the lines "For 64-bit" and
  "Windows 10 and 11" from 126 to 195 px. With a version "1.10.0" the two lines end where they do
  with "0.6.0", from 159 to 287 px.
- **Without the word joiner** the lines were "Version 0.6.0, for 64-" and "bit Windows 10 and 11",
  from 150 px, the narrowest that was tried, to 284 px.
- **Windows.** In a window 360 px wide the note at the top had one line, in a column of 320 px,
  and the note of the last card the two lines, in a column of 269 px.
- **The checks.** `python tools/site_widths.py` passed in Edge 159 on the same computer, with
  letters of 16 and 24 px, and on the runner of GitHub for the pull request. It does not look at
  where a line ends.

After the change was published, on the same day, the owner looked at the home page on the same
phone: the note at the top fits into one line, and the note of the last card has two lines of
about the same length. The browser was not written down.

### The site in the fonts of other systems

*When: not written down · Windows: a browser on Windows that is not named; Chrome on Linux on the
runner of GitHub · Screen: 27 widths from 320 to 1920 px · By: not written down.*

The pages ask for Segoe UI and Sitka, which only Windows has. With Arial, Tahoma, Verdana, Georgia,
Courier New, Lucida Sans Unicode and Comic Sans MS in place of Segoe UI, on Windows, no text leaves
its window or lies over another at 27 widths from 320 to 1920 px, and no page is wider than its
window. The same holds on the runner of GitHub, where Chrome on Linux sets the pages in DejaVu Sans.

### The site with larger letters

*When: not written down · Windows: Edge on Windows; the runner of GitHub · Screen: 27 widths from
320 px on, with letters of 16 to 32 px · By: a model.*

A reader can set the size of the letters in the browser: 16 px as it comes, up to 24 px in the
settings of Chrome and Edge. With 18, 20, 24 and 32 px, in Edge on Windows, no text leaves its
window or lies over another at 27 widths from 320 px on, no page is wider than its window, and no
column beside a picture is too narrow for its sentences. With 24 px the same holds with the seven
fonts of [the part above](#the-site-in-the-fonts-of-other-systems), Arial Black and Palatino
Linotype in place of Segoe UI. The pages were also looked at with 24 px, the home page at seven
widths. With the usual 16 px they are as before: of 133 pictures at 19 widths, 122 are the same
pixel for pixel, and the others differ in a photo as two pictures of one page do. For a pull request
the check measures 16 and 24 px on the runner of GitHub, too. Known: with 24 px or more in a window
of 320 px, a sentence can have a word or two in a line, because such a window has room for about
twenty letters. With 20 px and Courier New for all texts, the home page is 1 px wider than a window
of 414 px.

### The site with smaller letters

*When: not written down · Windows: Edge on Windows · Screen: 27 widths, with letters of 6 to 15 px;
pages looked at from 320 to 1920 px wide · By: a model.*

The same settings go down to 12 px, "Small", and 9 px, "Very small". With every size from 6 to 15
px, in Edge on Windows, the check finds nothing at its 27 widths, and with 9 and 12 px the same
holds with Arial, Tahoma, Verdana, Georgia, Courier New and Comic Sans MS in place of Segoe UI. With
9 px the home page, the page for downloading and the page that is not there were looked at, at 18
widths from 320 to 1920 px, among them both sides of 324 and 558 px, where the pages change with
such letters, and the two pages of text at five widths. With 12 px the first three were looked at,
at 12 widths. With 9 px these three were also put beside those of a window sixteen ninths as large
with the usual letters, made smaller, at six widths from 324 to 1440 px: they show the same, but for
the lines of 1 px, which stay as thin as they are. With the usual 16 px and with 24 px the pages are
as before: of 266 pictures at 19 widths, 233 were the same pixel for pixel at once. The others
differed in a photo or in the drawing of the layers, as two pictures of one page do, and each was
the same when both were taken again. The check for a pull request does not measure smaller letters:
`python tools/site_widths.py --letters 9` does.

### Pictures and words of the site in each other's way

*When: 2026-12-04 · Windows: Edge on Windows · Screen: widths from 320 to 5120 px, with letters of 9
to 24 px · By: a model.*

The check compares texts with texts, and a picture that has to be seen whole with the boxes around
it. It does not see a photo over a text, or a text over a bright part of the wallpaper. For those
the home page was looked at on 2026-12-04, in Edge on Windows. The Photo Manager: 13 widths from 390
to 640 px with the usual letters, and 13 more with letters of 9, 12, 18 and 20 px, where its tile is
under the others. The words of the first screen beside its first photo: 15 widths from 992 to 1100
px, in windows 800 and 1100 px high, and where the two columns begin with letters of 9, 12, 17, 18,
20 and 24 px. Where these two fixes change nothing, the pages are as before. The boxes of all
elements and the lines of all texts were compared between the old pages and the new ones: the home
page at every width from 320 to 1200 px and at every tenth up to 2600 px, the other pages at 106
widths each, and the home page with letters of 9, 12, 17, 18, 20 and 24 px, 4,514 widths in all.
With the usual letters they differ from 482 to 576 px and from 993 to 1094 px, on the home page
only, and with letters of 24 px nowhere. Of 136 pairs of pictures, 22 are at widths that the fixes
change, and the other 114 are the same pixel for pixel: 68 at once, the rest when both were taken
again. Five long pages with letters of 24 px had a screenful that was not drawn, and were taken
again in parts. The words of the first screen over the wallpaper: since that day the first screen
shows it without its two small peaks where the words stand beside the photos, and lets it sink in
very wide windows, see
[decision 0016](decisions/0016-no-small-peaks-behind-the-words-of-the-first-screen.md). What is
behind the letters was counted in 239 windows. With the usual letters: 16 widths from 993 to 5120 px
in windows 600 to 1440 px high, 18 windows after a release, and 8 where the photos are under the
words. With letters of 9, 12, 20 and 24 px: 69 windows. Before, 104 of the 239 had a very light part
of the wallpaper behind more than 20 pixels of the letters, and now none has. The first screen was
looked at before and after in 22 windows up to 5120 x 1300 px, 9 of them with letters of 9, 20 and
24 px and 4 after a release. The change moves no box at the same 4,514 widths. To see that it paints
nothing else anew, the home page was taken from its top to its end, in parts of four screenfuls, at
11 widths where the photos are under the words and at 14 where they are beside them, there with the
first screen shown without its wallpaper. All 61 pairs are the same pixel for pixel, 46 at once and
the rest when both were taken again. Known: in windows about 175rem wide and from 54rem high, 2880 x
864 px with the usual letters, a soft ribbon of the northern lights is behind the comma that ends
the first line of the title. It is light, not white, and the title can be read.

### The site in every language

*When: 2026-12-27 to 2026-12-28 · Windows: Edge 159 and Chrome 159 on Windows 11; the browser of the
Claude desktop app, which is Chromium; Windows Sandbox for the tests of the program · Screen: 20 and
27 widths from 320 to 1920 px; 125% in the sandbox · By: the tests, several models and the owner.*

On 2026-12-27 a model, Claude Fable 5.2, gave the site a part for each of the thirteen other
languages of the program ([decision 0118](decisions/0118-the-site-is-in-every-language-of-the-program.md)),
on Windows 11 with Zola 0.22.1 and Edge 159. It wrote the Russian texts itself, and one copy of
the same model wrote each of the other twelve, from the English files, with the language file,
the help page and the texts for the Store of its language beside them.

- **The English pages.** They were built from `main` and from the branch and opened side by
  side, at 20 widths from 320 to 1920 px and with letters of 16 and 24 px. With the one sentence
  of "Good to know" that the branch changed put back, every box of the pages and of their
  footers was where it had been, 7,940 boxes for each size of the letters. Only the bar at the
  top differs: it has the menu of the languages, and in a window of 320 px, or up to 480 px with
  the large letters, the name beside the icon is not shown.
- **The checks.** `python tools/check_repo.py` compares the texts, the pages and the captions of
  every language with the English ones, and passed. Its self-test has made-up files with every
  fault that it looks for. `zola check` found every link between the pages of a language.
- **The widths.** `python tools/site_widths.py` measured all 57 pages in both states of the
  site, at 27 widths, with letters of 16 and 24 px, and once with 9 px: nothing left a window
  or lay over anything. With Verdana in place of all three fonts of the site, which is about
  as wide as the fonts of a Linux computer, it found the same. Before that, with Georgia in
  place of Sitka, eight titles of one long word had left the windows up to 375 px, and three
  long words of other texts the window of 320 px with the large letters: the style sheet now
  makes such a title smaller and breaks such a word.
- **The policy.** Every one of the 57 built pages was served with the content security policy
  of the stack and opened in Edge without a window: nothing was refused. A page that broke the
  policy on purpose in three ways had three refusals.
- **By eye**, in the browser of the Claude desktop app, which is Chromium. In a window 375 px
  wide: the first screen in German, Ukrainian, Japanese, Korean, Italian and Russian, the page
  for downloading in French, the Russian credits, and the menu of the languages open on the
  Polish privacy page, with its fourteen names in one column. In a wide window: the home page
  in Russian and Chinese, the page for downloading in German, and the menu open there, with
  the names in two columns. The lines of the Japanese title end between phrases, and those of
  the Korean one at blanks. The other pages and languages were measured, and not looked at.
- **The words of Windows.** What Windows shows when the installer starts, and the name of its
  page "Diagnostics & feedback", were looked up for each language on pages that quote the
  windows, mostly not Microsoft's own. Where no page had the words, the text describes the
  thing: the message of Microsoft Edge in German, Italian, Polish, Portuguese as in Portugal,
  Russian and Ukrainian, and the title of the SmartScreen window in Italian, for which two
  wordings were found.

No native speaker has read any of the twelve languages, and the owner had not yet read the Russian
pages when this was written. (Since then the owner has read the Russian and the Ukrainian pages: see
below.)

On 2026-12-28 the same model put the pictures of the windows of the program on the pages in the
language of each, on the same computer.

- **The pictures.** `tools/make_screenshots.ps1 -Scale 200 -Preview` had the program draw all
  130 pictures of its help in Windows Sandbox, and `tools/pack_site_pictures.py` kept 58 copies:
  the six of the README and of the English pages, and the four that have words for each of the
  thirteen other languages. The six English ones changed with it, in all of their pixels but
  for the properties: the site had those of 2026-12-26, and the program has drawn the windows
  and menus of its pictures a little differently since.
- **The English pages** were compared with those of `main` again, at 20 widths and with letters
  of 16, 24 and 9 px: every one of 7,940 boxes was where it had been, the menu of the icon
  among them, which is now a picture without its lower edge and no longer one that the page
  cuts.
- **The checks.** `python tools/check_repo.py` passed, and failed when a picture of one language
  was given another name. `python tools/site_widths.py` passed with letters of 16, 24 and 9 px
  and with Verdana in place of the fonts of the site: the menu of the icon is among the
  pictures that it wants whole, and no stage cut it off, in any language at any width.
- **By eye**, in the same browser: the menu of the icon in Russian, in windows 320 and 942 px
  wide, and in French at 600 px. The Photo Manager and the Crop Board in Japanese and in
  Portuguese as in Portugal, whose Crop Board is the widest. In a window of 320 px the Russian
  menu, the widest, is shown at three quarters of its size and lies over the lower part of
  the photo beside it, as the English one does.

On the same day, after both steps were published, the model looked at polarpins.com from outside.

- **Every page and file.** All 56 addresses of the sitemap answered 200, each with the language
  of its part in its `lang`, with its address in 14 languages and the English one once more
  for everyone else, and with the content security policy of the stack. All 270 pictures, the
  style sheet and the script that the pages name answered 200. An address without a page
  answered 404 with the page that says so.
- **In the browser** of the Claude desktop app: the German home page and the Russian page for
  downloading loaded all their pictures, the menu of the icon in Russian among them, the clock
  showed the time of the computer, and the console had no message.
- **A fault that the checks had not found:** in the thirteen other languages, the title of every
  page but the home page had lost the name of the program. The page for downloading had its
  word for "Download", a hyphen and nothing after it, and the name of the site was empty for
  the card of a link. The name came from a setting that Zola
  keeps for each language. It now comes from one that all share, and the workflow checks the
  title of every built page: on the pages as they were published, that check names 39.

Later on 2026-12-28, after the owner had read the Russian and Ukrainian pages and found their
wording too close to the English sentences, another model, Gemini 4 Carbon, reworded the texts
of `site/texts` and the pages of `site/content` in all thirteen translated languages
([decision 0119](decisions/0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md)).

- **The checks.** `python tools/check_repo.py` and `zola --root site check --skip-external-links`
  passed, and every built page had `Polar Pins` in its `<title>`.
- **The widths.** Measured with `tools/site_widths.py` in Chrome 159 on Windows (with a larger
  virtual-time budget so that all 3,078 frames finish before the browser prints the page): all
  57 pages in both states passed at 27 widths from 320 to 1920 px with letters of 16, 24 and
  9 px, and with Verdana in place of all three fonts of the site at 16 and 24 px, after one
  long single-word French eyebrow (*Personnalisation*, 28 px too wide at 320 px with 24 px
  letters in Verdana) was shortened to *Sur mesure*.

Later still on 2026-12-28, the owner had a model made for Ukrainian, MamayLM Gemma 3 12B IT v2.0,
consulted about the Ukrainian texts of the site, the help and the interface
([decision 0120](decisions/0120-a-ukrainian-model-read-the-ukrainian-texts.md)). It ran on another
computer of the owner, in llama.cpp.

- **The model itself** chose the right phrase in all 25 pairs of a right one and a common mistake,
  asked in both orders. About words it contradicted itself and the pages of Microsoft, so those
  were looked up there.
- **The reading.** It read 530 texts four times beside the English ones and made 1,038 proposals,
  and it translated the site from English anew for comparison. 45 changes went in, 34 on the site,
  8 in the help and 3 in the interface.
- **The checks.** `python tools/check_repo.py` and `zola --root site check --skip-external-links`
  passed, and so did `tools/site_widths.py` in Edge 159 on Windows, with letters of 16 and 24 px.
  It was not run with Verdana in place of the fonts of the site.
- All the tests ran in Windows Sandbox at 125%, with nobody disconnected: 568 of
  `polarpins_tests`, 798 of `polarpins_integration_tests` and 83 of `polarpins_smoke_tests`, with
  no failed check and none skipped. The program that they ran was seen to hold the new texts.
- One sentence of the home page was corrected after that in English and eleven more languages, and
  `tools/check_repo.py`, the check of Zola and `tools/site_widths.py` were run again and passed, as
  before.
- The owner, a native speaker of Ukrainian, read the texts after the changes on the same day and
  found them good. The site in every language, the README, `CONTRIBUTING.md` and the descriptions
  for the Microsoft Store say so since then.
  The owner read the Ukrainian text for the Store as well, which the model had not been given, and
  found nothing to change. Nobody opened the three changed messages in the program by hand.

On the same day the owner asked for these changes to be looked at, and for every text to be read
once more: the language files, the help pages, the texts and pages of the site, the texts for the
Microsoft Store and those of Setup
([decision 0121](decisions/0121-a-translated-privacy-page-promises-what-the-english-one-promises.md)).

- **The reading.** Claude Fable 5.2 read the English, Russian and Ukrainian texts, and a copy of
  it read each of the eleven other languages beside the English ones. The interface, the help,
  the texts for the Store and those of Setup had no difference in meaning in any language, and
  every name that the site quotes was that of its language file. The privacy page had changed its
  meaning in all thirteen translated languages, in the same sentences, and the other texts of the
  site had some twenty plain mistakes.
- **The corrections.** The same copies corrected their privacy pages, from the sentences as they
  were before the rewording, and the model of the session the Russian and the Ukrainian one. 36
  files changed, all of them texts of the site and documents. Nothing of the program changed, so
  its tests were not run again.
- **The checks.** `python tools/check_repo.py` and `zola --root site check --skip-external-links`
  passed, and so did `tools/site_widths.py` in Edge 159 on Windows, for 57 pages in both states of
  the site with letters of 16 and 24 px. It was not run with Verdana in place of the fonts of the
  site.
- **Not tried.** Nobody who speaks one of the eleven languages has read the corrections, and the
  owner had not yet read the Russian and Ukrainian ones when this was written. About two hundred
  remarks came back in all, and those on terms and on taste were left as they are.
- **Two Russian messages** were changed after that, as the Ukrainian ones had been: they say that
  a photo could not be added, where they said that it may not be. The tests with `Language` in
  their names ran in Windows Sandbox at 125%, 6 of `polarpins_tests`, 40 of
  `polarpins_integration_tests` and 3 of `polarpins_smoke_tests`, and passed. Nobody opened the
  two messages in the program.
- **The other remarks** were corrected then, at the owner's word, by the same copies: the
  mistakes that were left on the site, its words where they were not those of the help, four
  sentences of the help, four of the texts for the Microsoft Store and one of Setup. The English
  privacy page got the captions and the looks of the photos, and every translation with it.
  Left were what only someone who speaks the language can judge, see the record, and matters of
  taste.
- **The checks after that.** All the tests ran in Windows Sandbox at 125%, with nobody
  disconnected: 568 of `polarpins_tests`, 798 of `polarpins_integration_tests` and 83 of
  `polarpins_smoke_tests`, with no failed check and none skipped. `python tools/check_repo.py`,
  `zola --root site check --skip-external-links` and `tools/site_widths.py` passed again, the
  last in Edge 159 with letters of 16 and 24 px. Setup was not compiled: no Inno Setup was at
  hand, and one sentence of its Portuguese text changed.

### The menu of the languages closed from beside its list

*When: 2026-12-30 · Browsers: Edge 159 without a window, with made-up touches, and the browser of
the Claude desktop app, on Windows 11 · Screen: windows of 360 x 420, 412 x 892, 1024 x 768 and
1280 x 800 px; the owner's not written down · By: a model, Claude Opus 5.6, and the owner.*

Until then the menu closed only with a click on its button. The owner asked for it to close with a
click or a tap beside it.

- **With the mouse**, on the English privacy page in a window of 1280 x 800 px: a click on the text
  of the page, on an empty place of the bar and on "Download" closed the menu, and "Download" did
  not open. So did a click on the button. A click between the two columns of the list left it
  open, and one on the Russian name led to the Russian page. The wheel scrolled the page with the
  menu open. Enter opened and closed it, with the blue ring around the button only.
- **With made-up touches**, on the home page, the German privacy page and the Russian page for
  downloading, in the three other windows, with the content security policy of the stack: a tap
  beside the list closed the menu at the top of the page and at its end, and opened nothing. A
  finger that moved scrolled the page and left the menu open. On the pages as they were before,
  the same taps left the menu open or opened a link under it.
- **Nothing else moved.** No point of the window but the list and the button was left without the
  sheet that closes the menu, and an open menu made no page longer or wider. On four pages, each in
  another language, at 11 widths from 320 to 1920 px, everything in the bar, the list and the
  footer had the same places and sizes as before, with the menu closed and open.
- **The checks.** `python tools/check_repo.py`, `zola --root site check --skip-external-links` and
  `tools/site_widths.py` in Edge 159, with letters of 16 and 24 px, passed.
- **The owner** tried it in a desktop browser on the same day, and it worked. Which browser it was
  is not written down.

## What the program no longer has

What these parts are about is no longer in the program: the help had a browser, WebView2, until
2026-12-19, and its pictures of the program were files until the program began to draw them
itself. The parts are kept because they say what was tried before the change, and because a
decision record may link to one of them.

### A browser of the help that does not take a handler

*When: 2026-12-13 · Windows: 11 build 26300 · Screen: 125% · By: the tests, in a test that is not
kept.*

Since 2026-12-13 the help closes a browser that refuses the filter or one of the seven handlers that
it gets when it is ready, and shows the text that it has for a missing browser
([decision 0057](decisions/0057-a-help-browser-that-does-not-take-a-handler-is-closed.md)). Nobody
has seen a browser refuse one, so the refusal was made up. Tried on that day, on Windows 11 build
26300 at 125%, on hidden desktops, with the program itself, a profile of its own and the real
browser:

- The program as it was, built without the filter and the handler that give the browser its
  page: the help window showed the page of the browser about `polarpins-help.example`, a site
  whose address could not be found.
- With the change, and `E_FAIL` in the place of the same two calls: the help window had no
  window of the browser any more, and showed the text. "Home" was gray. The program ran on and
  closed as usual.
- With the change and nothing made up: the page was there, as before.

That test is not kept, for the reason in
[the help asked for again while it opens](#the-help-asked-for-again-while-it-opens): the tests had
the help without its browser. Since 2026-12-19 the help has no browser, and none of this code: see
[the help without a browser](#the-help-without-a-browser).

### The pictures of the help as PNG and JPEG XR files

*When: 2026-12-19 · Windows: Windows Sandbox · Screen: pictures made at 200%, and looked at in the
help at 125%; the owner at 100% and 200% · By: the tests, a model and the owner.*

[Decision 0086](decisions/0086-the-pictures-of-the-help-are-png-and-jpeg-xr-files.md). On
2026-12-19 the 130 pictures were packed again from the PNG files of 2026-12-17, made at 200%:
60 became JPEG XR files and 70 stayed PNG files, the same that WebP had packed with losses and
without. The six WebP copies for the site and the README were the files that the help had
before, byte for byte. In Windows Sandbox the tests decoded every one of the 130, and the
wallpaper and the logo. In pictures of the help window at 125%, a menu, which is a PNG file, and
the photos on the desktop, a JPEG XR file, looked as before.
On the same day `tools/make_screenshots.ps1 -Scale 200` made all the pictures again in Windows
Sandbox and packed them: the same 60 and 70, 7198 KB as before, no page changed, and the six
copies for the site were again the files that the help had. Zola 0.22.1 built the site from
them, after `tools/site_assets.py`.
The owner looked at the pictures with photos at 100% and at 200% that day, when he tried
[the help without a browser](#the-help-without-a-browser), and had nothing to say against
them.

### The pictures of the help as WebP files

*When: 2026-12-04 · Windows: not written down · Screen: 200% on a hidden desktop; the owner at 100%
and 200% · By: a model and the owner.*

[Decision 0020](decisions/0020-the-pictures-of-the-help-are-webp-files.md). On 2026-12-04 the real
help window on a hidden desktop at 200% loaded all 20 of them, on both pages, at their full sizes.
Pieces of the Crop Board and the Photo Manager with text were compared with the PNG files at one
pixel to one, and Zola built the site from the WebP files. On the same day the owner looked at the
pictures in the help window on a real screen, at 100% and at 200%, in a wide and in a narrow pane,
and found them good. The published site was the same as a build of `main`, file by file. Since
2026-12-19 the help has other files: see
[the pictures of the help as PNG and JPEG XR files](#the-pictures-of-the-help-as-png-and-jpeg-xr-files).
