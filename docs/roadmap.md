# Roadmap

## Not tried yet

Do not say that these work. What has been tried, on what and how, is in [tried.md](tried.md), and
the title of an item leads to its part there. That part also says where a single trial left a
detail open. When something of an item has been tried, write it down there and take it out of the
item here.

### Windows

- **A window that is shown long after it was asked for, in a session in Windows Sandbox**
  ([tried](tried.md#the-probes-of-a-window-that-opens-kept-as-tools)). In one session of a
  probe in 2027-01, 18 and 20 of 28 windows were shown 0.3 to 0.6 s after the command, with the
  program of now and with one of 2026-12-28. The logs of then have 6 to 46 ms for the program
  since, except for its help, which took 169 to 224 ms, and 0 of 42 and 5 of 28 over 0.3 s for
  that one of before. With the other probe, in seven runs, the Crop Board was shown 71 to
  78 ms after it was made, in the median of 40 openings, and 14 to 16 ms then. It is not a wait
  of Polar Pins: a window of the probe itself was made active 75 to 520 ms after it was shown,
  in 17 of 36 openings of two runs. In other sessions of the same day there was no such wait,
  for the Crop Board alone and for the window of the probe. On 2027-01-02, with
  [the probe of the button on the taskbar](tried.md#the-probe-of-the-button-on-the-taskbar-kept-as-a-tool):
  18 to 33 of 300 windows that do nothing else took 0.43 to 0.53 s to be shown, in four
  sessions. In two other sessions, 21 of 30 and 10 of 20 Photo Managers were seen 0.29 to
  0.51 s after the command, each after a start of the program. In one more, a hook had noted
  the messages of three Photo Managers whose thread did not answer for 0.19 to 0.44 s: the
  time passed between two `WM_WINDOWPOSCHANGING` while the window was shown. And in 24 of the
  36 runs whose log says it, the longest copy of 96 by 96 pixels from the screen with `BitBlt`
  took 0.39 to 0.63 s, and 33 to 75 ms in the other 12, ten of which were one after the other.
  Not tried: the same on a desktop that somebody sees, and what Windows waits for.
  The help that takes 2.2 s on the hidden desktop of a probe, [below](#the-help), may be the
  same wait or another.
- **[Windows 10 before version 22H2](tried.md#windows-10-before-version-22h2).** Not tried: versions
  1703 to 21H2, among them 1809 and 21H2, which live on as LTSC 2019 and LTSC 2021, and the other
  items below that name Windows 10, such as a Remote Desktop session.
- **[Windows 10 22H2 with two monitors](tried.md#windows-10-22h2-with-two-monitors).** Not tried: a
  second start from the Start menu and from a button pinned to the taskbar, and files dragged from
  Explorer onto a photo.
- **[Win+D on Windows 10](tried.md#wind-on-windows-10).** Not tried: a Windows 10 that is not in a
  virtual machine, whose screen may show in between what no picture had there. Explorer started again
  with this change, on a real desktop. Programs that put a moving wallpaper behind the icons, which
  move them into another window as well.
- **[The protections of the program file](tried.md#the-protections-of-the-program-file)** on other
  computers than two. Not tried: whether Windows 10 turns shadow stacks on, on a processor that has
  them.
- **[The frame of a window in the corner of the screen](tried.md#the-frame-of-a-window-in-the-corner-of-the-screen).**
  Not tried: other versions of Windows 11 than builds 26100 and 26300. On Windows 10, where the
  windows are shown as before, [nothing was seen](tried.md#windows-10-22h2-with-two-monitors), but
  with nine pictures a second, which can miss a flash.
- **[The white boxes of a window that opens](tried.md#the-white-boxes-of-a-window-that-opens).** Not
  known to have been tried: Windows 10.
- **[The icon on the button of the taskbar](tried.md#the-icon-on-the-button-of-the-taskbar).** Not
  known to have been tried: Windows 10, and a window whose display scale is not the one at which the
  program was started. Not looked into: such a window still reads pixels, and can stand still for
  half a second.
- **[A second start of the program](tried.md#a-second-start-of-the-program).** Not known: from where
  the owner started it again on his desktop, and whether the Photo Manager lay behind another window
  or was minimized then. Only scripts tried those, with Win+R on Windows 11 and with a shortcut [on
  Windows 10](tried.md#windows-10-22h2-with-two-monitors). Not tried: the Start menu and a button
  pinned to the taskbar. "Open" in the Microsoft Store. A copy of version 0.6.0 that runs, which
  should do nothing. A second start while a dialog of Windows is open or the profile cannot be read.
- **Another Explorer.** Photos are owned by a window of Explorer that is not documented. Each big
  update of Windows can change it. They were last tried on Windows 11 build 26300. The prototype
  that compared the ways of attaching them is in the history from before the repository was
  opened, see [decision 0001](decisions/0001-photo-windows-owned-by-the-desktop.md).
- **Contrast themes** after a change of a window's look.
- **[The dark palette](tried.md#the-dark-palette).** Not tried: the versions of Windows 10 before
  the one that the owner has, which he did not name. The dark mode of applications begins with
  version 1809, and the menus are asked to be dark from 1903. Display scales above 200%. Not known
  to be tried, as the owner did not say what he did with the help, its search box and the progress
  window: the line of the search box while the keyboard is in it, and its open list. The list of
  errors of the progress window, which is in no picture. The states of the controls under a real
  pointer. The accent color of Windows in it. A profile in a folder that Windows Sandbox shares with
  the computer: in one run none was written there.

### The profile, and files from elsewhere

- **[Backups, profiles and language files that nobody thought of](tried.md#backups-profiles-and-language-files-that-nobody-thought-of).**
  Not tried: longer runs of the fuzz targets. A list with numbers that no photo has and photo
  windows on a real desktop, where Explorer is. A monitor of a list that is within the limits and
  larger than any screen, which a photo keeps while nobody is connected: the memory that its window
  then takes has not been measured.
- **[A portable copy](tried.md#a-portable-copy).** Not known to have been tried: which file systems
  the drive can have. Not tried: pulling the drive out at the moment when the program
  writes to it, or while it adds photos, and closing the program while the drive is out.
- **[Pictures too large for the memory of the computer, and exceptions that nobody has thought of](tried.md#pictures-too-large-for-the-memory-of-the-computer-and-exceptions-that-nobody-has-thought-of).**
  Not tried: a computer that is really short of memory, where Windows refuses small pieces as well
  and at any place. An exception on the real desktop. The seven procedures hung on controls with
  something thrown in them: their handlers are the same line as that of the window procedure, and
  none has a test of its own. What Windows does with an exception thrown in a procedure that it
  calls from the kernel. The WIC of another Windows than build 26300: the test that refuses it
  memory knows two names under which it may ask, and fails if it finds neither.
- **[Lists and language files with far more lines than the program writes](tried.md#lists-and-language-files-with-far-more-lines-than-the-program-writes).**
  Not tried: a file whose sections have names that were chosen to fall into one place of the hash
  table of the sections. The keys are in a tree, which has no such names. A real desktop, where
  Explorer waits together with the program.
- **[Names of devices in a list of photos, in the settings and in a backup](tried.md#names-of-devices-in-a-list-of-photos-in-the-settings-and-in-a-backup).**
  Tried on [Windows 10](tried.md#windows-10-22h2-with-two-monitors), where the other names are
  devices: a list with two of them. Not tried there: a backup that has `languages/COM1.ini`. What
  the program did there before with such names is known from what Windows
  documents ("Naming Files, Paths, and Namespaces"), not from a run: whether reading a port that is
  there made a thread of the loader wait for ever, and whether the bytes of such a language file
  went out through the port. No test opens a port, a printer or the console, on purpose.
- **[The extension of a restored picture](tried.md#the-extension-of-a-restored-picture).** Not
  tried: a picture whose decoder is installed apart from Windows, such as AVIF, JPEG XL or the raw
  format of a camera, restored without its extension. No such file was at hand. A raw format that is
  a TIFF file inside may be read by the decoder of TIFF then, which would show the small picture
  that the camera put into the file. A person can try it: add such a picture from "All files", save
  a backup, restore it, and see whether the photo shows the same picture.
- **[The list of the photos put together in core](tried.md#the-list-of-the-photos-put-together-in-core).**
  Not tried: the number of photos in the question before a backup is restored, while photos
  have no window. No test moves photos in the Photo Manager with the mouse, so that the new
  order is saved then has only been tried by hand.
- **[Every record in the list of the photos](tried.md#every-record-in-the-list-of-the-photos).**
  Not tried: that a new photo is put among the others, which no test of the program sees. What
  the photo windows do on a real desktop is in the item on the desk without Explorer.
- **[A new picture is on disk before it gets its name](tried.md#a-new-picture-is-on-disk-before-it-gets-its-name).**
  Not tried: a power failure itself, a disk that reports a flush before it has written, a hard disk,
  where waiting takes longer, and a volume with FAT or exFAT, as a profile on a USB stick may have.
  A person can try the first in a virtual machine: turn a large picture in the Crop Board, switch
  the machine off within a second of the photo showing it, and see after the start that the photo
  shows the picture, turned or not.
- **A disk that is really full**, and a virus scanner or backup program that holds a file of the
  profile. The tests use read-only files and files that are not shared, on a hidden desktop without
  photos. For thumbnails they also hold the old one open for 0.3 seconds, sharing everything, as a
  scanner would. On 2026-12-02 the owner tried a read-only `photos.ini` and one that was not shared
  on the real desktop, and Polar Pins did what it should.

### Closing, saving and the log

- **[Closing while photos are being added](tried.md#closing-while-photos-are-being-added).** Not
  tried: Windows shutting down (`WM_ENDSESSION`), which runs the same code as closing. How many
  photos are kept depends on how far the loader has come, so the tests ask only for what holds in
  every case.
- **[Closing inside a menu, and saving after closing](tried.md#closing-inside-a-menu-and-saving-after-closing).**
  Not tried: Windows really shutting down, which a test only tells the program of.
- **Windows shutting down** while the profile cannot be saved.
- **[The messages that were boxes of Windows](tried.md#the-messages-that-were-boxes-of-windows).**
  Not noted of the owner's trial on a real desktop: on which Windows, in which look and at which
  display scale. Not tried: the buttons in the taskbar of the windows behind the question, and a
  contrast theme. A menu of the program that is open when the question comes: only a test opened
  one. A disk that is really full. Windows shutting down while the question is there. Nobody who
  speaks them has read "Try again" in the languages other than Ukrainian.
- **[The log off the thread of the photo windows](tried.md#the-log-off-the-thread-of-the-photo-windows).**
  Not tried: a disk that really takes seconds, such as a network drive that is gone, a memory stick
  or a disk that was asleep. The delays that were tried are made inside the test program. Nor
  Windows really shutting down: the wait for the log after `WM_ENDSESSION` has no test, since the
  smoke tests cannot hold the disk of the real program.

### The help

- **The help, opened a second time**
  ([tried](tried.md#the-probes-of-the-touches-and-of-the-help-kept-as-tools)).
  On the hidden desktop of the probes in Windows Sandbox, the help takes 2.2 s to be there from
  its second opening on, and 0.2 s the first time. One log of 2026-12 has no such wait: the
  program held more handles and windows there before the help, so something of it may have
  been open. Not tried: the same on a desktop that somebody sees, and what the program waits
  for.
- **[The help asked for again while it opens](tried.md#the-help-asked-for-again-while-it-opens).**
  Not known: whether a second request by hand has ever come in time. On a real desktop the window
  opens in a few hundredths of a second and takes the keyboard, and nothing shows whether the second
  F1 was early enough. The speed of the program was not measured, as the change adds no work.
- **[The help for screen readers](tried.md#the-help-for-screen-readers).** Not known to be tried,
  beyond that Narrator read the page to the owner: whether it reads the text of the page from its
  first word to its last, line by line and word by word, goes from heading to heading, reads a
  picture by what it shows and follows a link, on Windows 11 and on Windows 10. Not tried: NVDA by
  words and letters, with a braille display, and on Windows 11: on Windows 10 it reads the parts of
  the page, and the whole page in one go, which nobody has listened to yet.
- **[The help without a browser](tried.md#the-help-without-a-browser).** Not tried: a touchpad and a
  pen, and Windows set to scroll a page with every notch of the wheel. A reader of Japanese, Chinese
  or Korean, on whose pages a block or two has other lines than the browser gave it. A slow
  computer: the page is drawn in software, a pane of 2200 by 1300 pixels in 9 to 10 ms on the
  computer that it was written on.
- **[The help on the desktop](tried.md#the-help-on-the-desktop).** Not tried: a screen reader, as in
  the item on the help for screen readers. Whether the owner still sees the page wait before a
  picture when he scrolls it fast with a finger, now that [the pictures near it are made on another
  thread while it moves](tried.md#the-pictures-of-the-help-that-the-program-draws).
- **[The pictures of the help that the program draws](tried.md#the-pictures-of-the-help-that-the-program-draws).**
  Not tried, or not said to be: a contrast theme on Windows 11 on a real desktop. A person's look at
  each language: a model looked at the pictures of all of them. The language changed while the help
  is open. A Windows in Japanese, Chinese or Korean, whose menus have a font of that language. A
  touch screen. Two monitors at different scales on Windows 11, and the help dragged from one to the
  other with the mouse. A display scale that is none of the eight that were measured, such as 110%
  or 350%. Whether a slow computer or one with a single processor makes the reader wait for a
  picture when the page is scrolled: the owner no longer saw it wait on his, with the pictures made
  on another thread. Whether the first step of a scroll after a rest is ever slow on a real desktop,
  as it was now and then on the hidden one of the measurements, where Windows took up to half a
  second to copy the page to the window. An antivirus program.

### Fonts and captions

- **[The list of fonts with thousands of them](tried.md#the-list-of-fonts-with-thousands-of-them).**
  Not tried: fonts of many makers, since the thousands were copies of one font, fonts installed for
  one user alone, the list of a user at a desktop with that many fonts, since the sandbox ran the
  measuring program as System, and how long the list takes on Windows 10, where nothing was
  measured.
- **[The open list of fonts](tried.md#the-open-list-of-fonts).** Not tried: a Windows whose fonts
  have names in another script, which are written as before, other scales than 100%, 125% and 200%,
  thousands of fonts, and the program itself with a clock on Windows 10 and on the desktop computer,
  where the owner judged by eye.
- **[The names of fonts in the field of the font list](tried.md#the-names-of-fonts-in-the-field-of-the-font-list).**
  Not known to be tried: which other fonts and scales the owner chose on Windows 10 than Segoe Print
  at 100%, and the window of the default style, which has the same field.
- **[Captions laid out by DirectWrite, with emoji in their colors](tried.md#captions-laid-out-by-directwrite-with-emoji-in-their-colors).**
  Not tried: how the photo and the sample in the window of the default style show emoji on the real
  desktop after the change of 2026-12-08, and whether the owner still sees a difference to GDI+
  there. A Windows in another language than English, other display scales, a color font other than
  Segoe UI Emoji, and a font that is installed for one user only.
- **[The letters of a caption where its font puts them](tried.md#the-letters-of-a-caption-where-its-font-puts-them).**
  Not tried: a caption drawn by GDI+ because DirectWrite does not know its font, since no such font
  was found: the test lays out its texts as that code does. Any scale but 125% and 200%, and letters
  other than those of the test.

### Languages

- **[Room for the texts of other languages than English and Russian](tried.md#room-for-the-texts-of-other-languages-than-english-and-russian).**
  The items below say what was not tried with the translations that came after this. Not tried:
  the help window, the list of errors and the texts that a window draws itself in a long language,
  and a window that grows over the edge of the screen when the language changes.
- **[The ten translations of the interface](tried.md#the-ten-translations-of-the-interface).** Not
  tried: reading by anyone who speaks one of the ten languages but Ukrainian. A Windows in any of
  them, where the program has to find its language by what Windows says, where the menus are in the
  font of that Windows, and where Setup offers its language. The keyboard letters of the menus on a
  keyboard.
  Pictures of the message windows, the list of errors, the color chooser and the progress window in
  these languages, and of the five photos of a new profile with their captions. Any scale but 125%,
  and 200% for the nine pictures that the help shows, see the next item.
- **[The help in the ten new languages](tried.md#the-help-in-the-ten-new-languages).** Not tried:
  reading by anyone who speaks one of the ten languages but Ukrainian. A Windows in Japanese, Chinese
  or Korean:
  the pictures show the menus in the font that the language file names, which is what such a Windows
  should show and nobody has seen. Not known to be tried: the search with a Korean text, and a text
  typed into the search box through the input method of Japanese, Chinese or Korean.
- **[The texts of every language, read again](tried.md#the-texts-of-every-language-read-again).**
  Not tried: reading by anyone who speaks one of the languages but Ukrainian. A running Windows 11
  in Ukrainian, Polish or Korean, for what it calls the accent color and the page of its startup
  apps.
  The words for the accent color come from the support pages of Microsoft in Ukrainian and Polish.
  Those in Ukrainian and Korean name the page of startup apps otherwise than the help, which has
  their words for the apps themselves. Setup with its changed texts on Windows 11: a model went
  through it in every language [on Windows 10](tried.md#windows-10-22h2-with-two-monitors). The
  program started in any of the languages on the real desktop after the changes.
- **[Setup in the twelve languages](tried.md#setup-in-the-twelve-languages).** Not tried: reading by
  anyone who speaks one of the ten languages. A Windows in any of them, where Setup offers its
  language by itself and where the message boxes have their buttons in it. The dark theme at
  100% or 125%, and the dark theme on Windows 10.
- **[Polish](tried.md#polish).** Not tried: reading by anyone who speaks Polish. A Windows in
  Polish, where the program and Setup have to find the language by themselves. Setup in Polish at
  125% and in the dark theme. Not known to be tried: the keyboard letters of the menus
  on a keyboard, the search of the help with a Polish word, the message windows, the list of errors,
  the color chooser and the progress window in Polish, and the captions of the five photos of a new
  profile. Whether an open menu takes a letter that a Polish keyboard types with AltGr is not known
  either, which is why no item has such a letter.
- **[Czech](tried.md#czech).** Not tried: reading by anyone who speaks Czech. A Windows in Czech,
  where the program and Setup have to find the language by themselves. Setup in Czech at 125%, in
  the dark theme. Not known to be tried: the keyboard letters of the menus on a
  keyboard, the search of the help with a Czech word, the message windows, the list of errors, the
  color chooser and the progress window in Czech, and the captions of the five photos of a new
  profile. Whether an open menu takes a letter with a mark, which a Czech keyboard has in its row of
  digits, is not known either, which is why no item has such a letter.
- **[A first start on a Windows that is not in English](tried.md#a-first-start-on-a-windows-that-is-not-in-english).**
  Not tried: a Windows that shows its texts in any other language than English or Russian, the
  windows of the program after such a start, which nobody looked at, and Windows 10.
- **[Where to write to the author](tried.md#where-to-write-to-the-author).** Not tried: reading by
  anyone who speaks the languages, Russian and Ukrainian among them. The topic in the help window,
  which nobody has looked at. A letter to the address from the mailbox of someone else, and an
  answer to it. What GitHub shows someone without an account who follows the link to the forms.
  The row of the home page in Firefox and Safari and on a real phone.

### Monitors and display scales

- **[Several monitors with different display scales, and moving photos between them](tried.md#several-monitors-with-different-display-scales-and-moving-photos-between-them).**
  Not tried: more than two monitors, a scale above 175% on one of two, and a dropped photo at the
  edge between monitors of 100% and 150%. Not tried by hand: a message that opens with the pointer
  close to the edge between them. Not known: why the Photo Manager and the help once opened on the
  other monitor, after the client of Remote Desktop had hung.
- **[A Remote Desktop session that is closed and opened again](tried.md#a-remote-desktop-session-that-is-closed-and-opened-again).**
  Not tried with `tools/tests_in_sandbox.ps1 -Disconnected`: a session with two monitors, and another
  scale or size of the screen than 125% and 2560 x 1440. Not tried: which messages come while a
  session with two monitors is disconnected; monitors that come back with each other's names; a
  session at the computer itself that Remote Desktop takes over and gives back; another user who
  signs in at the same screen; the lock screen alone; Windows 10.
- **Other display scales.** The integration tests have passed on Windows 11 at 100%, 125% and 200%,
  and CI runs them on a small screen at 100%. On
  [Windows 10](tried.md#windows-10-22h2-with-two-monitors) they passed at every scale from 100% to
  225%. Not tried: a scale above 225%, and on Windows 11 any but 100%, 125% and 200%.
- **[An icon that the notification area refused at first](tried.md#an-icon-that-the-notification-area-refused-at-first).**
  Not tried: Explorer itself. Whether it refuses the icon of a program that starts with Windows on
  a slow or busy computer, how long it then takes, and whether the icon comes afterwards, only a
  desktop can show. Whether 50 ms is the right patience with a taskbar that works.
- **[The tray icon after a change of the display scale](tried.md#the-tray-icon-after-a-change-of-the-display-scale).**
  Not tried: a remote session that comes back at another scale. Which of the messages that
  `ProgramTrayIcon::Refresh` waits for came has not been seen.

### Photos and the Photo Manager

- **[The mark of the photo that leads a selection in the Photo Manager](tried.md#the-mark-of-the-photo-that-leads-a-selection-in-the-photo-manager).**
  Not known to be tried: the ring in a contrast theme while another window has the focus. Not tried:
  another accent color or display scale.
- **[The icons of the toolbars, drawn for the program](tried.md#the-icons-of-the-toolbars-drawn-for-the-program).**
  Not tried: a contrast theme, and a scale above 200%. Not known to be tried: a change of the
  scale while the program runs. The credits of the help have not been read by anyone who speaks
  the languages, but for Ukrainian.
- **[Randomize in the Photo Manager](tried.md#randomize-in-the-photo-manager).** Not read by
  anyone who speaks the languages, but for Ukrainian.
- **[The size of a photo without its shadow, and upright photos on whole pixels](tried.md#the-size-of-a-photo-without-its-shadow-and-upright-photos-on-whole-pixels).**
  Not known to be tried: the second monitor. Not tried: an older program that opens a profile that
  this one has saved.
- **[The first photos of a new profile](tried.md#the-first-photos-of-a-new-profile).** Not tried:
  the taskbar at another edge, and a screen too low for the usual sizes.
- **[A menu that is opened while the photos come](tried.md#a-menu-that-is-opened-while-the-photos-come).**
  Not tried: display scales other than 100% and 125%, and a menu while the Photo Manager is open and
  its photos still come. Not noted: which Windows 10 the owner tried it on.
- **[The memory while the photos come](tried.md#the-memory-while-the-photos-come).** Not noted when
  the owner tried it on his desktop: how long the wheel waited for a sharper picture. Not tried: a
  profile with more photos than 177, other display scales, and on Windows 11 pictures as large as
  those that took [234 MB on Windows 10](tried.md#windows-10-22h2-with-two-monitors). Why the start
  is much faster on his desktop and not in Windows Sandbox.
- **[The desk of the photos without Explorer](tried.md#the-desk-of-the-photos-without-explorer).**
  With Explorer itself the owner tried the photos on 2026-12-14, see
  [every record in the list of the photos](tried.md#every-record-in-the-list-of-the-photos). Not
  noted: the order of the windows while a display changes its resolution or its scale under the
  photos. It was looked at, not measured.
  `PhotoDesk::OnPhotoGeometryChanged` for a dimmed photo that the wheel turns, and the two lines
  of the log for a window that Windows does not make.
- **[The shade after a click on the desktop](tried.md#the-shade-after-a-click-on-the-desktop).** Not
  tried: a display scale besides 100%, 150% and 200%, and a click on an icon of the desktop while a
  window that works on photos is in the foreground. The question before a photo is deleted and a
  color chooser with a real desktop: only the tests asked the editors about them.
- **[An editor that opens in the background](tried.md#an-editor-that-opens-in-the-background).** Not
  tried: a second monitor, and a computer so busy that the desktop takes longer to take over after a
  click than the program waits, where the shade would show for a moment. The program waits 60 ms by
  the tick count of Windows, and by a precise clock such a timer came after as little as 37 ms
  ([lessons](lessons.md#testing)). A color chooser and the Photo Manager that open in the
  background: only the tests asked them.
- **[The order of the photos that Windows undoes, and a heap moved one window at a time](tried.md#the-order-of-the-photos-that-windows-undoes-and-a-heap-moved-one-window-at-a-time).**
  Not tried: a screen without Remote Desktop, where the picture with two bright photos may or may
  not show. How long the moves of the windows take. A window of another program that lies between
  the photos on a real desktop. Another display scale than 100%.
- **[All the photos of a large heap gone for a moment](tried.md#all-the-photos-of-a-large-heap-gone-for-a-moment).**
  Not noted when the owner tried it on his desktop: what Windows asks of the photos when Explorer
  leaves the desktop that Win+D has raised, and whether the desktop goes down without them as it
  does in Windows Sandbox. Not tried: a window of another program that cannot be minimized and lies
  behind the raised desktop, which should come back over the photos within 150 ms after another
  window is activated.

### Touch screens

- **[A touch screen](tried.md#a-touch-screen).** Not tried: two fingers on a photo that lies under
  another one, at the edge of the screen, or one finger on each of two photos. A photo dragged with
  two fingers to another monitor. Fingers that go on moving the picture of the Crop Board after they
  have left the screen. A pen, a touchpad, and a mouse and fingers in turn. The Photo Manager, the
  properties of a photo and the color chooser under fingers, beyond what the owner did with them.

### Working on Polar Pins

- **[A new computer](tried.md#a-new-computer).** Not tried: [developing.md](developing.md) from its
  beginning on a clean Windows, with every `winget` command, the Build Tools of 2026, the first start
  of Windows Sandbox after it was turned on, and `tools/install_inno.ps1` without an Inno Setup.
  Nothing that is not in the document should be needed.

### Releases

- **[The files of a release, which are not signed](tried.md#the-files-of-a-release-which-are-not-signed).**
  Not tried: what Smart App Control says about them. What an antivirus program other than Microsoft
  Defender says about them on a real computer, and Defender with a higher level of blocking by the
  cloud. Whether a report of a false positive changes what the engines of VirusTotal say. Not
  noted of the owner's trial of 1.0.0: whether the older version ran while he installed over it
  with the pages of Setup. Of his trial of 1.0.1 nothing is noted but that he saw no change.
- **[A package for the Microsoft Store](tried.md#a-package-for-the-microsoft-store).** Not known
  yet: what the certification of the Store says of the package of 1.0.1, which went there on
  2026-12-29. Not tried: an update by the Store itself, Windows 10, and the startup task
  turned off by hand in the settings of Windows. A package whose folder Windows does not name, which
  only the tests could make up. Which languages the page in the Store shows for
  the program, and a package on a Windows in another language than English or Russian. Nobody who
  speaks the languages has read what the help says of this copy, but for Ukrainian. With the
  packages of 1.0.0 and of 1.0.1, a backup and an update of one package by another were not tried
  again, and "Start with Windows" was turned on by a message, not by a click.
- **[The pictures for the page in the Microsoft Store](tried.md#the-pictures-for-the-page-in-the-microsoft-store).**
  Not tried: how the Store shows them. No native speaker has read the words under the photos.
- **[The listings imported into Partner Center](tried.md#the-listings-imported-into-partner-center).**
  Not tried: an import of "What's new in this version", which the next version needs, a file with
  rows or columns removed, and the column "default". Not found out: what made the network in front
  of Partner Center refuse the owner's address, and how many files at once it bears. The pictures
  that Partner Center holds were not compared with the files, and nobody has seen the listings in
  the Store.

### The site

- **[The site open to everyone](tried.md#the-site-open-to-everyone).** Not tried: the site over
  IPv6.
- **[The site outside Edge](tried.md#the-site-outside-edge).** Safari, a screen
  reader and the contrast themes of Windows were not tried, of Firefox only the first screen, and
  of a real phone the first screen and the last card of the home page. Nor was a browser that has
  no container query units, such as Chrome before 105 or Firefox before 110: what it does with the
  drawing of the three layers was only imitated.
- **[The photos of the first screen that change places](tried.md#the-photos-of-the-first-screen-that-change-places).**
  Safari was not tried, on a Mac or an iPhone, which has its own ways with `@property` and long
  transitions: a photo that is pointed at or tapped should slide out from under its neighbor, come
  out on top and stay there, and no corner should flicker.
- **[The captions of the site as pictures](tried.md#the-captions-of-the-site-as-pictures).** Not
  tried: an iPhone or a Mac, where "Summer" and "October" should be in the two handwritings that
  they have on Windows, and Firefox and Safari.
- **[The clock of the site](tried.md#the-clock-of-the-site).** Not written down: the browser in
  which the owner saw it on the published site. Not tried: Firefox and Safari, a phone, and a
  browser whose first language is not the one of its menus: the clock should say the time of the
  computer, in two lines, as that first language writes it. A tab that was in the background for
  hours, a computer that has slept, and midnight: the clock should be right within a minute.
- **[The note under the buttons of the site](tried.md#the-note-under-the-buttons-of-the-site).**
  Not tried: Firefox and Safari, where two lines of the note should be about equally long and
  "64-bit" should stay whole. A narrower phone, and one that makes the letters larger. A screen
  reader, which should read "64-bit" as it did before a word joiner stood in it. A browser that
  does not know `text-wrap: balance`, which should show the note as it was.
- **[The site in the fonts of other systems](tried.md#the-site-in-the-fonts-of-other-systems).** The
  fonts that Android, iOS and macOS really use were not tried, nor a Linux with other fonts.
- **[The site with larger letters](tried.md#the-site-with-larger-letters).** Not tried: the same
  setting of Firefox and Safari, and a phone that makes the letters larger in its own way, as
  Android and iOS do. In a browser without container query units, the three photos of "Its own look"
  are not kept to half of their stage: with larger letters they can lie over the captions of each
  other in a window narrower than 480 px.
- **[The site with smaller letters](tried.md#the-site-with-smaller-letters).** Not tried: the same
  setting of Firefox and Safari, and a browser that is told to show no letters under a size of its
  own.
- **[Pictures and words of the site in each other's way](tried.md#pictures-and-words-of-the-site-in-each-others-way).**
  Not tried: the other pages for a picture over a text, windows lower than 600 px, a real screen
  wider than 1920 px, and other browsers than Edge.
- **[The site in every language](tried.md#the-site-in-every-language).** Not tried: reading by
  anyone who speaks one of the languages other than Russian and Ukrainian, and the words of Windows
  that the pages quote on a Windows in each language. A model that read every text on 2026-12-28
  left these to such a reader: the Polish headline, whose word for "right on" also reads as
  "straight", the Chinese heading of "Good to know", which the text for the Store shares, and the
  name of the page "Diagnostics & feedback" of Windows in Italian, Korean and Portuguese as in
  Portugal. A phone: in a window up to 375 px a title
  with a long word should be whole and smaller than the others, as "Téléchargement" is, and the
  menu of the languages should open as one column that can be scrolled where the screen is low.
  Firefox and Safari, where the lines of a Japanese title may end in the middle of a word. The
  fonts that a Japanese, Chinese or Korean Windows, a Mac and a phone show for these languages:
  the headings are in whatever serif font the browser has for them. A search in another language, which should find
  the page of that language on the published site. Every page with the menu open was not
  measured. The pictures of the windows were looked at in four languages of thirteen: in each,
  the windows and the menu of the icon should show the words of that language, whole, and the
  menu should stand on the taskbar of the page for downloading without a gap. A person's look at
  these pictures as Zola packs them once more for the pages.
- **[The menu of the languages closed from beside its list](tried.md#the-menu-of-the-languages-closed-from-beside-its-list).**
  Not tried: a real phone or tablet, Firefox and Safari. The menu should open with a tap or a
  click on its globe, and close with another one there or anywhere beside the list, without
  opening the link that is under it. The screen should not light up at that tap, and the page
  should scroll under a finger while the menu is open.

## Known limits

- A picture is reduced before it is cropped, so the outermost pixels of a crop can be slightly mixed
  with what was cut off.
- While the other photos are dimmed, a photo without a frame has a thin dark line around it on a
  light wallpaper.
- Photos can be dropped on photos but not on the desktop itself, where drops belong to Explorer.
- Most of the time to show a photo is spent in GDI+, which draws one photo at a time in a process.
  More threads do not help. Drawing with Direct2D would be a large change.
- While a slider in the properties of many photos moves, only the photos on top follow it, and
  those below catch up when it stops: each step makes all of them wait to be drawn again, from the
  top ([decision 0098](decisions/0098-the-properties-draw-their-photos-a-part-at-a-time-too.md)).
  How long the last one takes has not been measured.
- Menus, tooltips and title bars are in the font of Windows, whatever font a language names. On a
  Windows in English that is Segoe UI, which has no Japanese, Chinese or Korean letters. Windows
  takes them from the fonts that it lists for Segoe UI: Meiryo UI, then MS UI Gothic, the
  Chinese fonts and Malgun Gothic. Without Meiryo UI, which the owner's Windows 11 does not
  have, every letter of the Japanese menus and about three quarters of the characters of the
  Chinese ones are from MS UI Gothic, and not smoothed at display scales from 100% to 175%. The
  other Chinese characters are from another font, and smoothed. The Korean menus are smooth. The
  owner saw this on 2026-12-06 and took it for a small thing. A Windows in Japanese or Chinese
  should show its menus in a font of that language, which nobody has tried.
- A text in another language than the interface is in the font of the interface. In a language
  that names no font, such as English, German or Russian, that is the font of Windows, with the
  same result: a Japanese caption in the list of the Photo Manager is not smoothed. With
  Japanese, Chinese or Korean it is in the font that the language names, and smoothed. Such a
  font has the letters of its own language first, though: of the 144 characters of the Chinese
  menus, 34 are not smoothed in the Japanese font at 100% and 125%.
- A caption is in the font of its photo, and that of the default style is Trebuchet MS in every
  language. It has no Japanese, Chinese or Korean letters, so DirectWrite takes them from fonts
  that it chooses by the locale of Windows, not by the language of the program
  ([decision 0037](decisions/0037-captions-are-laid-out-by-directwrite.md)). On a Windows in
  English, Chinese characters are then in the Japanese Yu Gothic UI, and one of the four of the
  Chinese sample of the default style is from another font. Someone who writes captions in these
  languages should choose a font for them.
- An emoji in a caption has the flat colors of Segoe UI Emoji, not the gradients that Windows 11
  shows in other places. Windows has no flags: a flag shows as its two letters. The field where
  the caption is typed shows emoji in black and white.
- A Windows in Traditional Chinese gets English. A translation that is added as a file has the
  help in English, unless its file names the page of another language.
- A photo whose picture cannot be read keeps the number that it had in the order on the desktop,
  while the photos with a window are counted anew, from the bottom up without gaps
  ([decision 0063](decisions/0063-what-the-list-of-the-photos-has-besides-the-windows-is-in-core.md)).
  Two photos can then have the same number in the list, and the order of its sections decides
  between them. So when the picture can be read again, the photo may lie on a photo that it lay
  under. A trial with the code of `core` on 2026-12-14 showed it for three photos that the Photo
  Manager shows from the top one down: the middle one came back on top. Nobody has seen it in
  the program.

## The Microsoft Store

`tools/make_package.ps1` makes the package
([decision 0099](decisions/0099-the-package-for-the-store-has-a-profile-of-its-own.md)). The
account in Partner Center is open and the name is reserved since 2026-12-22. A package of the
program of 1.0.0, with the identity from there, has passed the Windows App Certification Kit, was
installed and used in Windows Sandbox, and Partner Center took it on 2026-12-29
([tried.md](tried.md#a-package-for-the-microsoft-store)). It is for Windows 10 from version 1809 on
([decision 0123](decisions/0123-the-copy-in-the-store-needs-windows-10-version-1809.md)), and the
first one that is sent is to be that of 1.0.1, which was made at its tag the same day and passed
the kit and the same trial. Partner Center has it since that evening, with the listings in all 14
languages, their pictures and the icon
([tried.md](tried.md#the-listings-imported-into-partner-center)), and the owner sent the
submission for certification that night. The copy has a small price,
[4.99 USD](../packaging/store/submission.md#pricing-and-availability), which an account for an
individual may ask
([decision 0102](decisions/0102-the-copy-in-the-store-has-a-small-price-and-is-under-the-gpl.md)).
The tax profile and the payment profile were entered on 2026-12-23, when Microsoft still had to
verify that they are assigned
([submission.md](../packaging/store/submission.md#tax-and-payment-profiles)). The pictures for the
page are made by `tools/make_store_screenshots.ps1`, in every language
([decision 0105](decisions/0105-the-pictures-for-the-store-are-made-in-windows-sandbox.md)).
Left to do:

- [ ] Publish the program in the Store once the submission of 1.0.1 has passed the certification,
      which it went to on 2026-12-29. If it is held as
      [submission.md](../packaging/store/submission.md#submission-options) has it, the owner
      publishes it with "Publish now" in Partner Center. Then enter the address of its page as
      `store` in `site/zola.toml`, and take "It is not in the Store yet" out of the README and
      what [releasing.md](releasing.md#the-package-for-the-microsoft-store) says of it. The
      package and the pictures of the page are not in the repository: that part of releasing.md
      says how they are made, of the published release.
- [ ] Compare the privacy page with the reports of Partner Center once the product has some. What
      it says Microsoft shows the author is taken from the documentation of Microsoft, see
      [website.md](website.md#writing-it), and nobody has seen the reports themselves.

## Signing the files

SignPath Foundation signs a program only when it has "a certain verifiable reputation", which its
terms do not measure, so the owner applies once people use Polar Pins
([decision 0093](decisions/0093-the-files-are-signed-by-signpath-foundation-once-it-accepts-polar-pins.md)).

- [ ] Apply to [SignPath Foundation](https://signpath.org/) for free signing. Before that:
      1. Put a code signing policy on the site and in the README, with the words "Free code signing
         provided by SignPath.io, certificate by SignPath Foundation", who approves the signing,
         and what the program changes in Windows and how it is uninstalled.
      2. Turn on two-factor authentication for the owner on GitHub and on SignPath.
- [ ] Once it has accepted, let `release.yml` send the program to SignPath before it goes into the
      installer and the portable copy, and the installer after it is made. Then the download page
      and the README stop saying that the files are not signed, and `docs/releasing.md` says how a
      signing is approved.

## Ideas

- How many pictures the help makes ahead: those up to two heights of its window away, as now
  (`kHelpReadyReach`), or all of a page. The owner chose the nearer ones on 2026-12-24, when
  the pictures were files ([tried.md](tried.md#a-touch-screen)). A page that scrolls no longer
  waits for either: the pictures are made on another thread while it moves. With all of a
  page, a reader who jumps to a topic far away would not wait for its picture either, once
  half a second or so has passed, and the help would hold every picture of the page from then
  on, as it does now after the page has been read to its end.
- Someone who speaks each of the languages that an AI model translated, the ten of decision 0031,
  Polish and Czech, reads its file, its help page and its text for the Store. The owner has read
  the Ukrainian ones. Until then the README and the site say that nobody has read the others.
- The installer could hand its language over to the first start with `--language=`. Today the
  program asks Windows itself, so the two differ only for someone who chooses another language
  in Setup than Setup offers. Passing it always would lose what the program does better: a
  Windows in a language that neither has, which falls back to one that the program has, gets
  English from Setup. Passing it only when the user has changed the choice needs the rule of
  Setup again in its script. Not decided.
