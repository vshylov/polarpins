# Roadmap

## Not tried yet

Do not say that these work. What has been tried, on what and how, is in [tried.md](tried.md), and
the title of an item leads to its part there. That part also says where a single trial left a
detail open. When something of an item has been tried, write it down there and take it out of the
item here.

### Windows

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
- **[The white boxes of a window that opens](tried.md#the-white-boxes-of-a-window-that-opens).** The
  owner tried it and found them gone. Not known to have been tried: Windows 10.
- **[A second start of the program](tried.md#a-second-start-of-the-program).** The owner tried it
  on his desktop on 2026-12-22, on Windows 11. Not known to be tried: each way of starting it again,
  from the Start menu, a shortcut and a button pinned to the taskbar, and the Photo Manager behind
  another window or minimized then. Not tried: "Open" in the Microsoft Store. A copy of version
  0.6.0 that runs, which should do nothing. A second start while a dialog of Windows is open or the
  profile cannot be read.
- **Another Explorer.** Photos are owned by a window of Explorer that is not documented. Each big
  update of Windows can change it. They were last tried on Windows 11 build 26300. The prototype
  that compared the ways of attaching them is in the history from before the repository was
  opened, see [decision 0001](decisions/0001-photo-windows-owned-by-the-desktop.md).
- **Contrast themes** after a change of a window's look.
- **[The dark palette](tried.md#the-dark-palette).** Not tried: the versions of Windows 10
  before the one that the owner has, which he did not name. The dark mode of applications
  begins with version 1809, and the menus are asked to be dark from 1903. Display scales above
  200%. The owner found the help, its search box and the progress window well, in the light
  and the dark palette and with contrast themes, the dark ones at five scales and on Windows
  10 too, and did not say what he did with them. Not known to be tried: the line of the search
  box while the keyboard is in it, and its open list. The list of errors of
  the progress window, which is in no picture. The states of the controls under a real
  pointer. The accent color of Windows in it. A profile in a folder that Windows Sandbox
  shares with the computer: in one run none was written there.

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
  The owner tried both on a real desktop on 2026-12-25 and found them well. Not noted: on
  which Windows, in which look and at which display scale. Not tried: a menu of the program
  that is open when the question comes, the buttons in the taskbar of the windows behind the
  question, and a contrast theme. A disk that is really full. Windows shutting down while the
  question is there. Nobody who speaks them has read "Try again" in the thirteen languages.
- **[The log off the thread of the photo windows](tried.md#the-log-off-the-thread-of-the-photo-windows).**
  Not tried: a disk that really takes seconds, such as a network drive that is gone, a memory stick
  or a disk that was asleep. The delays that were tried are made inside the test program. Nor
  Windows really shutting down: the wait for the log after `WM_ENDSESSION` has no test, since the
  smoke tests cannot hold the disk of the real program.

### The help

- **[The help asked for again while it opens](tried.md#the-help-asked-for-again-while-it-opens).**
  Not known: whether a second request by hand has ever come in time. On a real desktop the window
  opens in a few hundredths of a second and takes the keyboard, and nothing shows whether the second
  F1 was early enough. The speed of the program was not measured, as the change adds no work.
- **[The help for screen readers](tried.md#the-help-for-screen-readers).** Not tried: whether
  Narrator reads the text of the page from its first word to its last, line by line and word by
  word, goes from heading to heading, reads a picture by what it shows and follows a link, on
  Windows 11 and on Windows 10. NVDA by words and letters, with a braille display, and on Windows
  11: on Windows 10 it reads the parts of the page, and the whole page in one go, which nobody has
  listened to yet.
- **[The help without a browser](tried.md#the-help-without-a-browser).** Not tried: a touchpad
  and a pen, and Windows
  set to scroll a page with every notch of the wheel. On [a touch screen](tried.md#a-touch-screen)
  the owner scrolled the page with one finger and with two. A reader of Japanese, Chinese or Korean,
  on whose pages a block or two has
  other lines than the browser gave it. A slow computer: the page is drawn in software,
  a pane of 2200 by 1300 pixels in 9 to 10 ms on the computer that it was written on. Memory
  was measured at 125% only: 21 MB with the help just opened, 67 MB after every topic was
  opened in a window of 938 by 700 pixels, and 95 MB in a maximized one of 2578 by 1398.
- **[The help on the desktop](tried.md#the-help-on-the-desktop).** Not tried: a screen reader,
  as in the item above. A contrast theme, a change of the language while a topic is open, and
  the scales of 100% and 200% were tried by the owner with the help that has no browser. Not
  tried: whether the owner still sees the page wait before a picture when he scrolls it fast
  with a finger, now that [the pictures near it are made on another thread while it moves](tried.md#the-pictures-of-the-help-that-the-program-draws).
- **[The pictures of the help that the program draws](tried.md#the-pictures-of-the-help-that-the-program-draws).**
  The owner looked at the help with these pictures on Windows 11 at several display scales, and
  in the dark look, and a model on Windows 10. Not tried, or not said to be: a contrast theme on
  Windows 11 on a real desktop. A person's look at each language: a model looked at the pictures
  of all of them. The language changed while the help is open. A Windows in Japanese, Chinese or
  Korean, whose menus have a font of that language. A touch screen. Two monitors at different
  scales on Windows 11, and the help dragged from one to the other with the mouse. A display
  scale that is none of the eight that were measured, such as 110% or 350%. Whether a slow
  computer or one with a single processor makes the reader wait for a picture when the page
  is scrolled: the owner no longer saw it wait on his, with the pictures made on another
  thread. Whether the first step of a scroll after a rest is ever slow on a real
  desktop, as it was now and then on the hidden one of the measurements, where Windows took
  up to half a second to copy the page to the window. An antivirus program.
- **[The pictures of the help as WebP files](tried.md#the-pictures-of-the-help-as-webp-files).** Not
  tried: a person's look at the pictures of the site, which Zola packs once more.
- **[The pictures of the help as PNG and JPEG XR files](tried.md#the-pictures-of-the-help-as-png-and-jpeg-xr-files).**
  Not tried: the published site with the copies in `site/pictures/screenshots`: Zola built it
  from them on a computer, and they are the files that it had.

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
  The items below say what was not tried with the translations that came after this. Not tried: a
  real translation into any of the languages that are planned, Japanese, Chinese or Korean texts in
  any font, a Windows in one of those languages, the help window, the list of errors and the texts
  that a window draws itself in a long language, any scale but 100% in the tests of 2026-12-06, and
  a window that grows over the edge of the screen when the language changes.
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
  Not tried: reading by anyone who speaks one of the languages, as before. A running Windows 11 in
  Ukrainian, Polish or Korean, for what it calls the accent color and the page of its startup apps.
  The words for the accent color come from the support pages of Microsoft in Ukrainian and Polish.
  Those in Ukrainian and Korean name the page of startup apps otherwise than the help, which has
  their words for the apps themselves. Setup run with its
  changed texts: it was only compiled. The program started in any of the languages on the real
  desktop after the changes, and the 42 pictures of the 51 from the first review that no model
  looked at.
- **[Setup in the twelve languages](tried.md#setup-in-the-twelve-languages).** Not tried: reading by
  anyone who speaks one of the ten languages. A Windows in any of them, where Setup offers its
  language by itself and where the message boxes have their buttons in it. The dark theme at
  100% or 125%, and on Windows 10.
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
- **Other display scales.** The integration tests have passed on real screens at 125% and 200%, and
  CI runs them on a small one at 100%. On
  [Windows 10](tried.md#windows-10-22h2-with-two-monitors) they passed at every scale from 100% to
  225%. Not tried: a scale above 225%, and on Windows 11 any but 125% and 200%.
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
  scale while the program runs. The credits of the help in 13 languages have not been read by
  anyone who speaks them.
- **[Randomize in the Photo Manager](tried.md#randomize-in-the-photo-manager).** Not read by
  anyone who speaks the languages.
- **[The size of a photo without its shadow, and upright photos on whole pixels](tried.md#the-size-of-a-photo-without-its-shadow-and-upright-photos-on-whole-pixels).**
  Not known to be tried: the second monitor. Not tried: an older program that opens a profile that
  this one has saved.
- **[The first photos of a new profile](tried.md#the-first-photos-of-a-new-profile).** Not tried:
  the taskbar at another edge, and a screen too low for the usual sizes.
- **[A menu that is opened while the photos come](tried.md#a-menu-that-is-opened-while-the-photos-come).**
  The owner tried it on 2026-12-25 in the light and in the dark look, on Windows 10 and 11, at
  100% and 125%. Not tried: other display scales, and a menu while the Photo Manager is open
  and its photos still come. Not noted: which Windows 10 it was.
- **[The memory while the photos come](tried.md#the-memory-while-the-photos-come).** The owner
  tried it on his desktop on 2026-12-20, also with Explorer started again and with the loader
  only 16 photos ahead, and with the pictures that the photo windows ask for counted too. Not
  noted: how long the wheel waited for a sharper picture then. Not tried: a profile with more
  photos than 177, other display scales, and on Windows 11 pictures as large as those that took
  [234 MB on Windows 10](tried.md#windows-10-22h2-with-two-monitors). Why the start
  is much faster on his desktop and not in Windows Sandbox.
- **[The desk of the photos without Explorer](tried.md#the-desk-of-the-photos-without-explorer).**
  With Explorer itself the owner tried the photos on 2026-12-14, see
  [every record in the list of the photos](tried.md#every-record-in-the-list-of-the-photos). Not
  noted: the order of the windows while a display changes its resolution or its scale under the
  photos. It was looked at, not measured.
  `PhotoDesk::OnPhotoGeometryChanged` for a dimmed photo that the wheel turns, and the two lines
  of the log for a window that Windows does not make.
- **[The shade after a click on the desktop](tried.md#the-shade-after-a-click-on-the-desktop).**
  The owner tried it on his desktop on 2026-12-15: the shade went, and he found what the next
  item is about. Not tried: a display scale besides 100%, 150% and 200%, and a click on
  an icon of the desktop while a window that works on photos is in the foreground. The question
  before a photo is deleted and a color chooser with a real desktop: only the tests asked the
  editors about them.
- **[An editor that opens in the background](tried.md#an-editor-that-opens-in-the-background).**
  The owner tried it on a real desktop on 2026-12-23. Not tried: a second monitor, and
  a computer so busy that the desktop takes longer to take over after a click than the program
  waits, where the shade would show for a moment. The program waits 60 ms by the tick count of
  Windows, and by a precise clock such a timer came after as little as 37 ms
  ([lessons](lessons.md#testing)). A color chooser and the Photo Manager that open in the
  background: only the tests asked them.
- **[The order of the photos that Windows undoes, and a heap moved one window at a time](tried.md#the-order-of-the-photos-that-windows-undoes-and-a-heap-moved-one-window-at-a-time).**
  Not tried: the desktop of the owner with this change, and so whether the flash that he saw
  when a Crop Board or the question before a deletion opened is gone: it was not caught as such.
  A screen without Remote Desktop, where the picture with two bright photos may or may not
  show. How long the moves of the windows take. A window of another program that lies between
  the photos on a real desktop. Another display scale than 100%.
- **[All the photos of a large heap gone for a moment](tried.md#all-the-photos-of-a-large-heap-gone-for-a-moment).**
  The owner tried it on his desktop on 2026-12-15, with 153 photos on build 26300: the flash
  was gone. Not noted there: what Windows asks of the photos when Explorer leaves the desktop
  that Win+D has raised, and whether the desktop goes down without them as it does in Windows
  Sandbox. Not tried: a window of another program that cannot be minimized and lies behind the
  raised desktop, which should come back over the photos within 150 ms after another window is
  activated.

### Touch screens

- **[A touch screen](tried.md#a-touch-screen).** The owner tried version 0.6.1 on one, and then
  every change that came of it, up to the grip of a photo that a finger takes from beside it.
  Not tried: two fingers on a photo that lies under another one, at the edge of the screen, or
  one finger on each of two photos. A photo dragged with two fingers to another monitor. Fingers
  that go on moving the picture of the Crop Board after they have left the screen. A pen, a
  touchpad, and a mouse and fingers in turn. The Photo Manager, the properties of a photo and
  the color chooser under fingers, beyond what the owner did with them.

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
  known to be tried: the pages of Setup in an update from an older version, with a person at the
  mouse.
- **[A package for the Microsoft Store](tried.md#a-package-for-the-microsoft-store).** Not tried:
  the certification of the Store, an update by the Store itself, Windows 10, and the startup task
  turned off by hand in the settings of Windows. A package whose folder Windows does not name, which
  only the tests could make up. Which languages the page in the Store shows for
  the program, and a package on a Windows in another language than English or Russian. Nobody who
  speaks the languages has read what the help says of this copy.
- **[The pictures for the page in the Microsoft Store](tried.md#the-pictures-for-the-page-in-the-microsoft-store).**
  Not tried: whether Partner Center takes them, and how the Store shows them. No native speaker has
  read the words under the photos.

### The site

- **[The site open to everyone](tried.md#the-site-open-to-everyone).** Not tried: the site over
  IPv6.
- **[The site outside Edge](tried.md#the-site-outside-edge).** Safari, a screen
  reader and the contrast themes of Windows were not tried, and of Firefox and a real phone only
  the first screen. Nor was a browser that has no container query units, such as Chrome before 105
  or Firefox before 110: what it does with the drawing of the three layers was only imitated.
- **[The photos of the first screen that change places](tried.md#the-photos-of-the-first-screen-that-change-places).**
  Safari was not tried, on a Mac or an iPhone, which has its own ways with `@property` and long
  transitions: a photo that is pointed at or tapped should slide out from under its neighbor, come
  out on top and stay there, and no corner should flicker.
- **[The captions of the site as pictures](tried.md#the-captions-of-the-site-as-pictures).** Not
  tried: an iPhone or a Mac, where "Summer" and "October" should be in the two handwritings that
  they have on Windows, and Firefox and Safari.
- **[The clock of the site](tried.md#the-clock-of-the-site).** The owner has seen it on the
  published site, in a browser that was not written down. Not tried: Firefox and Safari, a phone,
  and a browser whose first language is not the one of its menus: the clock should say the time
  of the computer, in two lines, as that first language writes it. A tab that was in the
  background for hours, a computer that has slept, and midnight: the clock should be right within
  a minute.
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
  Firefox and Safari, where the menu should open and close with a click on its globe, and where
  the lines of a Japanese title may end in the middle of a word. The fonts that a Japanese,
  Chinese or Korean Windows, a Mac and a phone show for these languages: the headings are in
  whatever serif font the browser has for them. A search in another language, which should find
  the page of that language on the published site. Every page with the menu open was not
  measured. The pictures of the windows were looked at in four languages of thirteen: in each,
  the windows and the menu of the icon should show the words of that language, whole, and the
  menu should stand on the taskbar of the page for downloading without a gap.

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

## Before the first public release

- [x] Decide on which terms code and translations by others are accepted, and change
      `CONTRIBUTING.md`. Since 2026-12-20 none are: only the owner changes Polar Pins, and others
      help through issues
      ([decision 0094](decisions/0094-only-the-owner-changes-polar-pins.md)).
- [x] Decide whether the files will be signed. Since 2026-12-20 they are signed by SignPath
      Foundation as soon as it accepts Polar Pins, and not before
      ([decision 0093](decisions/0093-the-files-are-signed-by-signpath-foundation-once-it-accepts-polar-pins.md)).
- [x] Decide whether the code should stop using the name of Polaroid, which is a trademark.
      It has, since 2026-12-13
      ([decision 0055](decisions/0055-nothing-of-the-program-is-named-after-polaroid.md)). No
      text of the program, the help or the site has used it.
- [x] Decide what becomes of the seven photos from Pexels in the history. Small copies of them were
      in `site/pictures` until 2026-12
      ([decision 0072](decisions/0072-the-photos-of-the-help-are-made-with-image-models.md)). They
      stay in the history of the private archive: the public repository begins with one commit,
      since 2026-12-18
      ([decision 0081](decisions/0081-the-public-repository-begins-with-one-commit.md)).
- [x] Just before, look through the files of `main` for secrets and personal data once more. The
      owner did on 2026-12-21, in the files that `git archive main` gave, with `gitleaks dir` and a
      search for the e-mail and the IP address of the owner. These files are all that the public
      repository got.
- [x] Make the public repository. It is public since 2026-12-21 and begins with one commit, and the
      one of before is the private `vshylov/polarpins-archive`
      ([decision 0081](decisions/0081-the-public-repository-begins-with-one-commit.md), which says
      how it was made).
- [x] Rehearse a release, see [releasing.md](releasing.md). Two rehearsals made the files and they
      worked: on 2026-12-20 in the private repository, and on 2026-12-21 in the public one, which
      attested them ([tried.md](tried.md#the-files-of-a-release-which-are-not-signed)). The
      download page and the README say how to start them, as they are not signed
      ([decision 0093](decisions/0093-the-files-are-signed-by-signpath-foundation-once-it-accepts-polar-pins.md)).
- [x] Make the first release. 0.6.0 was published on 2026-12-22, and the links of the site lead to
      its files ([tried.md](tried.md#the-files-of-a-release-which-are-not-signed)). Its tag is
      protected by the ruleset of the release tags, so it cannot be deleted or moved.
- [x] Open the site, see [website.md](website.md). The owner opened it on 2026-12-22
      ([tried.md](tried.md#the-site-open-to-everyone)).

## Before the first copy is sold

The owner moved this from before the opening on 2026-12-18. The owner is the licensor of what is
published, so a fault in `NOTICE.txt` would stand in the way of those who share Polar Pins rather
than of the owner. Selling copies, as in the Microsoft Store, raises questions of its own.

- [x] Have a lawyer look at `NOTICE.txt`
      ([decision 0009](decisions/0009-gpl-version-3-only.md)), at the terms of a contribution in
      `CONTRIBUTING.md`
      ([decision 0082](decisions/0082-contributions-come-under-version-3-and-later-and-are-signed-off.md)),
      and at what a copy that is sold asks of these. The owner told on 2026-12-20 what the lawyer
      said:
      - The six photos that were made after photos from Pexels
        ([decision 0072](decisions/0072-the-photos-of-the-help-are-made-with-image-models.md),
        [decision 0089](decisions/0089-the-dog-and-the-houses-are-made-again-near-to-the-first-photos.md))
        are no cause for worry. The terms of Pexels forbid selling its photos or making another
        collection of them, and a few photos without people in a repository would give no ground
        for a complaint, not even those of Pexels themselves with their authors named. The marks
        that Google puts in what its models make (SynthID) make a complaint less likely still.
      - Fugue Icons are fine. They have been changed, but that their author complains is very
        unlikely.
      - The owner has to keep the right to change the license, as the terms of the Microsoft
        Store may stop going with the GPL. So only the owner changes Polar Pins
        ([decision 0094](decisions/0094-only-the-owner-changes-polar-pins.md)).
- [x] Have the lawyer read the consent of the form Translation. The lawyer did on 2026-12-20, and
      since then the form dedicates a suggested wording to the public domain under CC0 1.0, in the
      words that the lawyer gave
      ([decision 0094](decisions/0094-only-the-owner-changes-polar-pins.md)).

## The Microsoft Store

`tools/make_package.ps1` makes the package
([decision 0099](decisions/0099-the-package-for-the-store-has-a-profile-of-its-own.md)).

- [x] The owner opens an account in Partner Center and reserves the name. Done on 2026-12-22. A
      package with the identity from there has passed the Windows App Certification Kit
      ([tried.md](tried.md#a-package-for-the-microsoft-store)).
- [x] Decide whether that copy costs a small price beside the free one, or nothing. It costs a
      small one
      ([decision 0102](decisions/0102-the-copy-in-the-store-has-a-small-price-and-is-under-the-gpl.md)).
- [x] Find out whether an account for an individual may sell Polar Pins, as it cannot be changed
      into one for a company. It may, as the owner found out on 2026-12-22.
- [x] The owner enters the tax profile and the payment profile in Partner Center. Done on
      2026-12-23, when Microsoft still had to verify that they are assigned. What the forms want is
      in [submission.md](../packaging/store/submission.md#tax-and-payment-profiles).
- [x] Take the pictures for the page in the Store. `tools/make_store_screenshots.ps1` makes them in
      every language
      ([decision 0105](decisions/0105-the-pictures-for-the-store-are-made-in-windows-sandbox.md),
      [tried.md](tried.md#the-pictures-for-the-page-in-the-microsoft-store)).
- [ ] Send 1.0.0 to the Store as [submission.md](../packaging/store/submission.md) says, with a
      package made of the published release
      ([releasing.md](releasing.md#the-package-for-the-microsoft-store)) that has passed the kit
      again. Once it is published, enter the address of its page as `store` in `site/zola.toml`.
- [ ] Compare the privacy page with the reports of Partner Center once the product has some. What
      it says Microsoft shows the author is taken from the documentation of Microsoft, see
      [website.md](website.md#writing-it), and nobody has seen the reports themselves.

## Once people use Polar Pins

SignPath Foundation signs a program only when it has "a certain verifiable reputation", which its
terms do not measure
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

- The rest of the dark look. The program is dark while the applications of Windows are, with
  the dark title bars, menus and scroll bars of Windows, a dark page of the help and a dark
  progress bar ([decision 0112](decisions/0112-a-dark-palette-in-the-tones-of-windows-11.md)),
  and its messages are all windows of its own
  ([decision 0114](decisions/0114-a-message-of-the-program-can-wait-for-its-answer.md)). The
  dialog for files is drawn by Windows and follows its mode by itself.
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
