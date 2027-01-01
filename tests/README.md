# Tests

The tests are three programs. `.\tools\tests_in_sandbox.ps1` runs them
[in Windows Sandbox](#in-windows-sandbox), and `ctest --preset release` (or `ctest --preset debug`
after `cmake --build --preset debug`) on the desktop that it is started from:

| Program | Sources | What it tests |
| --- | --- | --- |
| `polarpins_tests` | `tests/unit` | The core, that is geometry, the photo model and the file formats. It links only `polarpins_core` and needs no Windows API. |
| `polarpins_integration_tests` | `tests/integration` | The WinAPI, GDI+ and WIC layers and the parts of the program below its main window, and the files built into the program against the code: languages, help pages and icons. |
| `polarpins_smoke_tests` | `tests/smoke` | `PolarPins.exe` itself: copies of it that the tests start with temporary profiles, and its program file. |

None of them shows anything on the screen or touches the real profile or the
real startup entry. But while the last two run, the other programs of the
session can stop answering the mouse and the keyboard for seconds at a time:
see [in Windows Sandbox](#in-windows-sandbox).

## In Windows Sandbox

```powershell
.\tools\tests_in_sandbox.ps1
```

builds the program and the tests in Release and runs the three programs in a
Remote Desktop session in a sandbox that has no window. The person at the
computer can go on working meanwhile, and Polar Pins may run on the computer,
since the sandbox is another one. The script prints the tests and the failed checks
of each program, and what a program that failed has printed about it. It fails
if a test failed or was skipped. What the programs printed stays in
`out\tests-in-sandbox\out`. `-Scale` and `-Size` give the screen of the session,
125% and 2560 x 1440 by default. A run takes about three minutes, and
one minute with `-Filter CropBoard`, which runs only the tests with that in their
names. Windows Sandbox has to be turned on once (see the top of the script). CI
cannot run it: the runners have Windows Server, which has no Windows Sandbox.

The integration tests and the smoke tests open hundreds of windows with all
their buttons and fields. On a hidden desktop nobody sees them, but DWM, which
draws the desktop for all the programs of the session, has a few milliseconds of
work with every one of them, and the other programs wait for it
([decision 0079](../docs/decisions/0079-agents-run-the-tests-in-windows-sandbox.md)).
Even the 14 tests of the Settings window, which take less than three seconds,
made a program wait for almost seven.

The sandbox has another build of Windows than the computer, and one monitor. What
depends on either, such as a test with two monitors, has to run on the
computer itself.

## While nobody is connected

The tests also pass while nobody is connected to the session, as after a
Remote Desktop connection was closed (`quser` shows the session as `Disc`).
Windows then lists one monitor, named `WinDisc`, in place of the real ones,
and `EveryMonitorHasItsOwnName` prints that it met it. Say in a report which
state the session was in.

That state can be tried at any time in Windows Sandbox, where it disturbs
nobody. Never close, lock or sign out your own session for it.

```powershell
.\tools\tests_in_sandbox.ps1 -Disconnected
```

runs the three programs in the sandbox twice: once while the session is
connected, and once after `polarpins_sandbox_session` has closed the connection.
It prints the state of the session before and after each program, too. It also
fails if the session was not disconnected through the whole second run, or if
`EveryMonitorHasItsOwnName` did not meet `WinDisc` then. Such a run takes a little
more than five minutes.

## Running them

Each test binary accepts `--list` to print its test names and
`--filter=<text>` (or `--filter <text>`) to run only tests whose name contains
the substring, ignoring case; a filter matching no tests exits non-zero.
`tests/test_framework.hpp` provides `CHECK`, `CHECK_EQ`, `CHECK_NEAR`, `CHECK_FOR`
and fatal `REQUIRE`, which also ends only its own test from a body on the hidden
desktop, and catches unexpected exceptions per test.

The program runs once per session, so ctest reports `polarpins_smoke_tests` as
skipped while Polar Pins is running.

The presets of ctest run the integration tests and the smoke tests side by side,
because both wait more than they work, and the unit tests alone, because some of
them compare times. So a test must not change anything that a test of the other
program needs. The code of the tests is not optimized, also in Release, but what
they test is
([decision 0075](../docs/decisions/0075-the-tests-are-built-for-speed-of-building-and-run-side-by-side.md)).

## The unit tests

Each source of `src/core` has a file of its own in `tests/unit`, with the name
of the source: the tests of `ini_document.cpp` are in `test_ini_document.cpp`.
`photo.hpp` and `scaling.hpp` have no `.cpp` file, and their tests are in
`test_photo.cpp` and `test_scaling.cpp`. A test that uses several sources
stands with the one whose function it checks. `python tools/check_repo.py`
refuses a `test_*.cpp` file there that has the name of no source.

Two headers have what the tests of more than one source need:

| Header | Has | For the tests of |
| --- | --- | --- |
| `packed_data.hpp` | Data that zlib packed, and the same data as it is when unpacked | `crc32.cpp`, `inflate.cpp`, `zip_format.cpp` |
| `time_by_length.hpp` | `TakesNoLongerThanItsLength`: whether four times the length takes about four times as long, and not 16 times | `ini_document.cpp`, `profile_format.cpp` |

## The integration tests

They work in `%TEMP%\PolarPinsTests` and in hidden windows, and test the
startup entry in `HKCU\Software\PolarPinsTests`.

Photo windows on the desktop need Explorer, so how they live there, under the
windows of other programs and through Win+D, is checked by hand. What the
program does with them is tested on a hidden desktop: the desk with all its
photos in `test_photo_desk.cpp`, with windows there that the program takes for
those of Explorer, and what a photo window does by itself, such as showing the
pointer over its grip, in `test_photo_window.cpp`, with a window of the test as
its owner. Which photos the windows that work on photos bring forward is in
`test_photo_editors.cpp`. Whether the other photos are dimmed then depends on
the window in the foreground, which a hidden desktop does not have: that is
tried with a real desktop.

`.\tools\desk_in_sandbox.ps1` has one in Windows Sandbox, with Explorer, and
does there what a person does: the menu of a photo, clicks on the desktop,
Win+D, the Photo Manager, another program over the photos, and a second start.
It brings back notes of how the windows lay and what the screen showed, and
compares nothing: see its help. What the owner saw on his desktop did not
always show there, so a person still looks.

### What a test cannot do, and what it does instead

Look here before you write a test for something that seems out of reach. The files are in
`tests/integration`. Each item says what there is to see and why a test cannot simply look, what a
test does instead, and where its helper is.

#### What a window shows

- **What a control really painted**, such as pieces left behind by a dragged slider, or a whole
  dialog. A test shows its window on a hidden desktop: a hidden window is never painted at all. See
  `OnHiddenDesktop` in `screen_checks.hpp`.
- **That no label, button or check box is cut or covered**. A test opens the dialogs there in a
  made-up language with every text made longer, and in every language that is built in. See
  `text_room.hpp`.
- **That no two items of one menu share an access letter**. A test walks the menu bars of the
  windows in English and in every built-in language. See `menu_letters.hpp`.
- **The line that Windows 10 draws under a menu bar at another row**, in a program that was started
  at another display scale than its window has: no test can change the scale. A test draws it there
  itself, after Windows has drawn or printed the frame, and leaves the usual row black, again
  through the import table. See `StrayFrameLine` in `stray_frame_line.hpp`, used in
  `test_photo_manager.cpp` and `test_help_scenes.cpp`.
- **That a window does not wait for a picture of the desktop**, which takes half a second now and
  then, and no test can count on that. A test counts how often the code reads a pixel of a window,
  again through the import table. See `PixelReads` in `pixel_reads.hpp`, used in
  `test_photo_manager.cpp`.
- **That the frame of a window does not flash in the corner of the screen**, where Windows 11 now
  and then draws it first, for one picture: a hidden desktop has no pictures of the screen. A test
  notes when the code tells Windows to draw no frame and to draw it again, and whether the window
  could be seen at that moment, again through the import table. Windows hears none of it, and the
  test says whether it is Windows 11. See `FrameDrawing` in `frame_drawing.hpp`, used in
  `test_window.cpp`, `test_crop_board.cpp`, `test_message_windows.cpp` and
  `test_progress_window.cpp`.
- **That a window is made on the monitor that it opens on**, and so with the scale of it, also when
  it is opened from a point at the edge: the computer of a test may have one monitor. A test names
  the place of the pointer, and notes every place that the window has had until it is shown: none
  may reach out of the work area. See `PlacesOfWindows` in `test_top_level_window.cpp`.

#### Memory, disks and failures

- **What the code does with a picture too large for the memory of the computer**. A test refuses the
  memory itself: the program of the tests has an `operator new` of its own for that. See
  `refused_memory.hpp`.
- **The same when it is WIC that is refused**, which asks Windows for its memory. A test stands in
  for the function through which it asks, in the one test that refuses it. See `MemoryRefusedToWic`
  in `test_image_codec.cpp`.
- **That a picture is on disk before it gets its name**, since no test can cut the power. A test
  notes what the code asks of Windows: which files it has flushed and which it has moved, in that
  order. For that the program of the tests puts functions of its own into its import table. See
  `DiskCalls` in `disk_calls.hpp`, `import_table.hpp`.
- **What the log does while a disk does not answer**, which no test has either. A test has a
  stand-in for `WriteFile` that keeps what is written to one file waiting, or makes it slow: the
  tests of the log ask for lines while nothing reaches its file. See `HeldWrites` in
  `disk_calls.hpp`, used in `test_logger.cpp`.
- **How an exception in a window procedure ends the program**. A test starts the program of the
  tests with `--fail-in-a-window` and a log file. It then runs no test: it is the program that the
  exception ends, and the test looks at its exit code and its log. The disk of its log is slow, so
  that the line is there only if the program waits for it, and with `--fail-without-a-disk` it never
  answers. See `failing_program.hpp`.
- **What the code does when Windows makes no window for it**. A test has `CreateWindowExW` fail for
  the program of the tests, again through the import table. See `WindowsRefused` in
  `test_alerts.cpp`.

#### The desktop, the foreground and the order of the windows

- **What the desk does with the windows of its photos**, which a hidden desktop does not have:
  without Explorer the program finds no window to own them, and makes none. A test gives that
  desktop the two windows by which the program knows Explorer, on a thread of their own. The photos
  are owned by them, and when they go, the photos stay without an owner and are told nothing, as
  when Explorer ends. It can also move the icons into a second window and raise that one, and back,
  as Explorer of Windows 10 does with Win+D. See `StandInDesktop` in `stand_in_desktop.hpp`, used in
  `test_photo_desk.cpp`, `test_desktop.cpp` and the smoke tests.
- **What the program does in the moment when Windows still names a window as the one in the
  foreground that it has already told otherwise**: a test cannot have that moment, and a hidden
  desktop has no foreground window at all. A test makes another window of its thread the active one,
  and asks the editors about the window that has just heard so: that is what the program asks them
  in that moment. See `ActiveElsewhere` in `screen_checks.hpp`, used in `test_photo_editors.cpp` and
  `test_photo_manager.cpp`.
- **That a window which opened in the background tells the program when the user brings it
  forward**: no window of a hidden desktop comes to the foreground. A test sends the window the one
  message that Windows sends it then, `WM_NCACTIVATE`, and looks whether the program is told to ask
  again which window is in the foreground: not while the window hears the message, and for the
  editors no sooner than the desktop needs to take over, by the tick count. It never asks whether
  the news has "not come yet" after other messages, which fails on a slow computer. See
  `CheckTellsWhenItHasComeForward` in `test_photo_editors.cpp`, and `test_photo_manager.cpp`.
- **What the desk answers when Windows moves all the windows that the desktop owns**, as it does
  when the desktop of Explorer becomes the active window or Win+D raises it: no test has Explorer to
  do that. A test moves the windows itself as Windows does: with one request for all, so that each
  is asked before any has moved, with the flags of Windows, the first under a window of another kind
  and each of the others under the one before it, in an order that may be older than the one of the
  desk. See `MoveAsWindows` in `screen_checks.hpp`, used in `test_photo_desk.cpp`.
- **That the photos lie over or under the window of another program**. A test makes a visible window
  that is none of the program's, puts it over or under the photos, and walks the Z-order from one
  window down to the other. See `Bystander` and `LiesOver` in `screen_checks.hpp`.
- **That the desk goes down to the desktop from its lowest window up**: the order is right in the
  end either way. A test stands in for the window procedure of the photos meanwhile, and notes them
  in the order in which Windows tells them of their new place. See `WatchedPhotos` in
  `test_photo_desk.cpp`.
- **That a photo comes forward or goes back with a move or two, and not with one for every photo of
  the heap**: the order is right in the end either way, and what differs is what the screen shows
  meanwhile. A test counts how often the code asks Windows to put a window at another place in the
  Z-order, one by one or several in one request, again through the import table. See `OrderMoves` in
  `order_moves.hpp`, used in `test_photo_desk.cpp`.
- **That the dimming layer is shown only when it lies under the photo that stays bright**: shown
  elsewhere it is a flash that is over before a test looks. A test stands in for the window
  procedure of the layer for that moment, and notes what lies over the layer when Windows tells it
  that it is shown. See `WatchedLayer` in `test_photo_desk.cpp`.

#### The pointer, fingers and displays

- **A photo that the mouse drags**, which follows the place of the pointer and not the messages of
  the mouse: a test must not move the pointer of whoever sits at the computer. A test names that
  place itself. The code gets it from a function of the test in place of `GetCursorPos`, again
  through the import table. See `PointerPlace` in `pointer_place.hpp`.
- **What a control does under a finger on a touch screen**, which no computer of a test has. A test
  marks the messages of the mouse that it sends as Windows marks those that it makes from a finger,
  and then sends one without the mark at the same place, as Windows does for its pointer that rests
  there. See `AsAFinger` in `screen_checks.hpp`.
- **What two fingers do on a touch screen**: Windows tells of them in `WM_GESTURE`, with something
  that only it can make, and sends no such message for anyone else. A test calls the procedure of
  the window with the message, and has the code read what the test says, in place of
  `GetGestureInfo` and `CloseGestureInfoHandle`, again through the import table. See `Gestures` in
  `test_crop_board.cpp`.
- **What a photo does under two fingers**: they come with `WM_POINTERDOWN` and its kin, under
  numbers that Windows gives them, and Windows knows none that a test makes up. A test calls the
  procedure of the window with the messages, and says itself that a number is a finger, or a pen, in
  place of `GetPointerType`, where all the fingers are at the moment of a message, in place of
  `GetPointerFrameInfo`, and what the units of the touch screen are, in place of
  `GetPointerDeviceRects`, again through the import table. See `Fingers` in `test_photo_window.cpp`.
  What Windows itself makes of touches, and what the real program does with those, is not a
  test: `.\tools\probe_in_sandbox.ps1 -Probe touch` injects touches in Windows Sandbox and writes
  down what came of them, for a reader to look at.
- **What the photos do when a display gets another resolution or scale, or when their list names a
  display that is not there**: the computer of a test has the displays that it has. A test lists
  displays of its own for the code, in place of `EnumDisplayMonitors`, `GetMonitorInfoW` and
  `GetDpiForMonitor`. Only the list is another one: which display a point is on, the code still asks
  Windows. See `StandInDisplays` in `stand_in_displays.hpp`.

#### Fonts

- **That the list of fonts is what every font says of itself**. A test compares it with what every
  installed font says when DirectWrite is asked for it by itself, which is exact, and too slow for
  the program on a computer with thousands of fonts. See `test_font_faces.cpp`.
- **That the list opens no font file**. A test notes what `DWrite.dll` opens: a library of Windows
  has an import table of its own. The test first has DirectWrite read a font file, and fails if that
  is not noted. On a computer that has only the fonts of Windows it would pass with the slow code
  too: DirectWrite knows those without their files. See `test_font_faces.cpp`.
- **That the list of fonts opens sooner**, which no test can show by the clock: what it saves is the
  milliseconds that `DrawTextW` takes for a text in a font that the process has not written in
  before. A test counts how often the code calls `DrawTextW`, again through the import table: for a
  name in its own font only where Windows has to do more than put the letters one after another. See
  `draw_text_calls.hpp`, used in `test_dialog_controls.cpp` and `test_properties_window.cpp`.
- **That the progress window gives a device context back as it came**. A test notes the font of
  every device context that the window takes with `GetDC`, again through the import table, and fails
  if another font is in it when the context goes back. See `test_progress_window.cpp`.

#### Messages and sounds

- **The windows in which the program reports an error**, which make the sound that Windows has for
  one, also on a hidden desktop. A test has a function of its own called in place of `MessageBeep`,
  again through the import table, which makes no sound and counts. See `MutedBeeps` in
  `muted_beeps.hpp`, used in `test_alerts.cpp`, `test_message_windows.cpp` and `test_sounds.cpp`.
- **What happens while a message waits for its answer**, as the question about what could not be
  saved when the program closes: the call returns only with the answer, and the thread of the test
  is the one that waits. A test has a timer of the thread run a task from the message loop of that
  wait, once: it looks at the windows and answers. The task has only `CHECK`s, and closes the window
  if it cannot answer, or the test would wait forever. See `DuringTheWait` in `during_the_wait.hpp`,
  used in `test_message_windows.cpp` and `test_alerts.cpp`.

#### The help

- **What `HelpHost` does**, which opens the window of the help on a thread of its own: a thread that
  the code starts is on the desktop of the program, not on the one that the thread of a test has
  moved to. A test starts the program of the tests again on a hidden desktop, for itself alone, and
  fails if it failed there. See `RunsOnHiddenDesktop` in `hidden_program.hpp`.
- **What the help does with another topic that is asked for while it opens**. A test holds the
  thread of the help there at the moment when it has made its window, again through the import
  table, and asks just then. See `test_help_host.cpp`.
- **What the page of the help looks like when the program draws it**: where its lines break depends
  on the fonts of the computer, and its pictures have every color. A test lays out and draws every
  page with pictures of its own, each in one color, and asks only what holds with any font: the
  blocks one under the other, the keys of one press on one line, where the topics open and the links
  are, and the colors at places that the layout itself names. See `Pictures` and `Pane` in
  `test_help_page_view.cpp`.
- **What a reader does with the page of the help**, which takes a mouse and a keyboard. A test has
  the pane in a window of its own on the hidden desktop, with the real page and pictures of one
  color in place of those that the program draws (`PlainScenes`, asked under a lock: two threads
  draw them), and sends it the messages of the wheel, the keys and the mouse, with Shift held
  through `SetKeyboardState`. It asks the view where a link or a topic is, lets the pane scroll to
  where it is going, and asks the pane where it is. See `Shown` in `test_help_pane.cpp`.
- **That a page of the help which scrolls on and on finds its pictures made on another thread**: how
  fast a thread is differs from run to run, and a page that rests takes the pictures in another way.
  A test steps the scrolling of the pane itself and has it paint, so that none of its timers comes
  and the page never rests, and goes on when the view says that everything near the pane is made
  (`HelpPageView::LackingNear`). The pictures of the test note the thread that each was drawn on.
  `HelpPicturesAhead` alone is tested with a maker that holds a picture back until the test lets it
  go. See `HelpPaneScrollsOnWithoutARestAndFindsItsPicturesDrawnAhead` in `test_help_pane.cpp`,
  `Studio` in `test_help_pictures_ahead.cpp`.
- **That the pictures of the help, which the program draws from windows that it never shows, disturb
  nobody**: no test sees a screen. A test has a window of its own that is the active one and has the
  keyboard, counts what it is told about losing either, and has Windows tell of every window that is
  shown (`EVENT_OBJECT_SHOW`) while every picture is drawn. Whether a picture looks right, only a
  person can say: the tests ask that each is there, dark in the dark palette, whole in logical
  pixels, and near the size that the page of each language says. The title bar and a menu are asked
  at the places that `core/window_look` names. See `Working` and `ShownWindows` in
  `test_help_scenes.cpp`.
- **That a link of the help to the web opens the default browser**: the test would open it. A test
  gives the help window another way to open a link, which notes the address. See
  `HelpWindow::SetLinkOpener`, used in `test_help_window.cpp`.
- **What a screen reader gets of the page of the help**: no test hears one. A test asks the parts of
  the page as UI Automation does, through the interfaces that the pane gives it, and numbers them by
  the tree of `core::HelpAccessTree`. Its text is asked through ranges, which the tests read, move
  and compare as a screen reader does, and check against `core::HelpReading` and the lines of the
  pane. One test is a client of UI Automation itself, on a thread of its own on the same hidden
  desktop, while the thread of the test takes the messages through which the pane answers. See
  `PartsOf`, `Answer`, `DocumentOf` and `Read` in `test_help_pane_access.cpp`, and
  `ProgramGivesThePageOfItsHelpToScreenReaders` in `tests/smoke/test_help.cpp`, which reads the help
  of the real program from the process of the test.

#### A package of the Store

- **What the program makes of the startup task of a package**, which the user or a policy can keep
  on or off, and about which Windows may answer late or not at all: the tests are in no package, and
  there Windows has no such task. A test gives the code a task of its own, in place of the one from
  `RoGetActivationFactory`, again through the import table. What Windows does with a real one is
  tried by a person. See `StandInStartupTask` in `stand_in_startup_task.hpp`, used in
  `test_startup.cpp`.

### Other helpers

| File | What it has |
| --- | --- |
| `scratch_folder.hpp` | An empty folder in `%TEMP%\PolarPinsTests`, removed with everything in it when the test ends. The smoke tests use it, too, and may run at the same time |
| `test_pictures.hpp` | Pictures in one color or in two, and pixels compared within a tolerance, for lossy formats and smoothing |
| `vast_picture.hpp` | A small PNG file that is quickly written, for a picture of any size |
| `built_in_files.hpp` | The names and the texts of the files built into the program, as `resources/content.rc` lists them |
| `contrast_theme.hpp` | A contrast theme that only the program believes in: no setting of Windows is touched, and its colors stay as they are |
| `help_checks.hpp` | Where a topic is in the contents of the help, and which one a help window shows as chosen |
| `icon_checks.hpp` | Whether a window has the small and the big icon for its scale, which icon Explorer shows for a program file, and the sizes that an icon has. The smoke tests use it, too |
| `notification_area.hpp` | A notification area that answers as that of Explorer does, in place of `Shell_NotifyIconW`, and the size and the ink of the picture that it was given |
| `screen_checks.hpp` | Besides `OnHiddenDesktop`: a bitmap that a control paints itself into, how many pixels a window shows on the screen differently from what it would paint at this moment, the visible window of the thread that has a given title, and a window that is the active one while it lives |

## The smoke tests

They start copies of `PolarPins.exe` with temporary profiles, each on a hidden
desktop of its own. To see what the user would see, the tests find and answer
the windows on that desktop. Every copy is started with `--no-sounds`, since the
person at the computer would hear those windows, and with `--theme=light`, so that
the mode of the Windows it runs on changes nothing. What a click in a menu
or on a button would do there, they do with the message or the command that the
program has for it, and take its number from the program's own lists
(`smoke_helpers.hpp`). The hidden desktop, a started copy that is stopped when its
test ends, and a copy of the program in a folder of its own are in
`program_under_test.hpp`. `AccountIn` in `account_folder.hpp` gives the started copies another
`%APPDATA%`, for the tests that start the program without `--profile=`: it must never find the
profile of whoever runs them. So is a window station with a clipboard of its own, for a test that
copies something: the hidden desktops share theirs with the person at the computer.

The smoke tests that are not about the first photos start the program with
`--no-welcome`, so that an empty profile folder stays empty. All but one name
`--language=english`, so that they find the windows by their English titles on
a Windows in any language.

What the copies do there, by the file in `tests/smoke` that starts them:

**`test_startup.cpp`**

- start and quit, where a second copy has the first show its Photo Manager and leaves alone one on
  another desktop, and `--quit` without a running copy says so
- load a profile and keep it
- give a new profile its five photos and the Photo Manager below them, only once and not with
  `--no-welcome`
- start a new profile in the language of Windows or in the one that `--language` names
- give new photos the default style of the profile
- turn the photos that are pasted over another one from it
- make a heap that stays on the screen of many photos that are dropped on one
- take the settings that the rows of the Settings window have when OK is pressed, and save them
- keep the order of the Photo Manager beside that of the desktop, and show the photos in it
- show an empty window before all others and take it away, and leave the pointer as it is while the
  photos come, which is not checked where Windows tells nothing of the pointer, as on the runners of
  GitHub
- delete a photo, from the list first and then its files
- keep the photos that are made for a new profile when they close, and leave those that are still
  loading then as they were

**`test_backup_smoke.cpp`**

- save a backup and restore it (`--profile`, `--backup` and `--restore`), with the photos in the
  order of the Photo Manager
- restore photos beside pictures and thumbnails that no list names
- leave alone a file outside the profile that its list names by a path
- take no device for a picture that its list names after one
- restore a picture without an extension that is not of a picture and still show it

**`test_profile_errors.cpp`**

- change a picture
- add and change photos beside pictures and thumbnails that no list names
- keep the photos that are being added when they close
- close while one of their menus is open
- save when Windows shuts down, also inside a menu, and save nothing after that
- open no menu for a photo that is not there
- load photos whose list gives them sides, monitors and places that no screen has, with no more
  memory for their pictures than usual
- leave a photo whose monitor in the list could be no screen where it lies, on each monitor that the
  session has
- go on, in a job of Windows that gives them little memory, after a picture was too large to turn,
  and say that memory was the matter
- refuse a picture too long and narrow for a photo, both added and on the Crop Board
- meet a profile that cannot be read or saved, or that a newer version has saved

Two files read the program file:

| File in `tests/smoke` | What it reads |
| --- | --- |
| `test_program_icons.cpp` | The icons: every frame is there, and the glyph for the notification area has the ink of its taskbar |
| `test_program_file.cpp` | The headers, which ask Windows for Control Flow Guard, shadow stacks and the libraries that the program needs from System32 only: it starts a copy with copies of those libraries beside it, which must load none of them from there. And the manifest, which has to name the program with the version of the file |

## Fuzzing

```powershell
.\tools\fuzz.ps1
```

builds the fuzz targets (`tests/fuzz`) in Release and runs each for a minute,
`-Seconds` for longer. Each feeds made-up inputs to the code that reads what
comes from elsewhere: Deflate data and Zip archives as backups hold them
(`inflate`, `zip`), archives written and read back (`zip_writer`), the files of
a profile (`profile`) and language files (`language`). libFuzzer changes the
inputs to reach more of the code, and AddressSanitizer stops a target at the
first wrong access to memory. Both come with Visual Studio. Besides that, each
target checks rules that must hold for any input, such as that a profile read
and saved again is saved the same, or that a translation can be formatted.

The inputs that reached new code stay in `out\fuzz\corpus`, and the next run
goes on from them. An input that stopped a target is kept in
`out\fuzz\crashes`; run the target with that file to see it again. Make a test
of it in `tests` before fixing the code. The targets are not a part of the
usual build. CI runs each for half a minute in every pull request that changes
code, see [docs/ci.md](../docs/ci.md).

## Coverage

```powershell
.\tools\coverage.ps1
```

builds the program and the tests in Debug in `out\coverage`, runs the tests
under Microsoft.CodeCoverage.Console, which comes with Visual Studio, and prints
line coverage per layer. The tool puts a library of its own beside the
programs, so they are built to load it from there, and the smoke test of the
libraries that the program loads prints "not checked". `-Files` adds every file outside `ui`, and the full
report is `out\coverage\coverage.xml` in Cobertura format. The script fails
when a test fails or a layer falls below the minimum set at its top. A run
takes a little less than two minutes, as long as the smoke tests take, and the
first one a minute more, to build everything. That build uses precompiled
headers, so it does not notice a missing `#include`: the usual build does.
