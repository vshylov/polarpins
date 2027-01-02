# Lessons

Traps that have already cost time, and ways of checking that have proved themselves. Where nothing
else is said, behavior of Windows was seen on Windows 11 build 26300 in 2026-11. Another version
may behave differently. Add an item only if it will bite again, and remove it when it no longer
holds.

An item names a trap in bold, and then says what happened, what the remedy is and what the remedy is
called in the code. Read the parts that fit your work:

| When you work on ... | Read |
| --- | --- |
| a window that opens or is shown | [Showing a window](#showing-a-window), [Activation, the foreground and menus](#activation-the-foreground-and-menus), [Several monitors](#several-monitors) |
| the order of the photos on the desktop | [The order of the photos](#the-order-of-the-photos), [What Windows does to the order](#what-windows-does-to-the-order), [The desktop that owns the photos](#the-desktop-that-owns-the-photos), [Measuring the Z-order](#measuring-the-z-order) |
| a control | [Standard controls](#standard-controls), [What controls and windows repaint](#what-controls-and-windows-repaint), [A box with a field and a list](#a-box-with-a-field-and-a-list) |
| a menu or a menu bar | [Activation, the foreground and menus](#activation-the-foreground-and-menus), [When Windows paints](#when-windows-paints), [The menu bar and the line under it](#the-menu-bar-and-the-line-under-it), [The mode of Windows and its accent color](#the-mode-of-windows-and-its-accent-color) |
| touch | [Touch screens](#touch-screens) |
| painting | [Painting](#painting), [Drawing with GDI+](#drawing-with-gdi) |
| fonts and letters | [Fonts and their weights](#fonts-and-their-weights), [Sizes and text of a control](#sizes-and-text-of-a-control), [The letters of a caption](#the-letters-of-a-caption), [Letters and drawings by DirectWrite and Direct2D](#letters-and-drawings-by-directwrite-and-direct2d) |
| scale and monitors | [Scale](#scale) |
| the icon of the program, the taskbar and the notification area | [Icons, the taskbar and the notification area](#icons-the-taskbar-and-the-notification-area) |
| the dark palette and contrast themes | [Contrast themes](#contrast-themes), [The mode of Windows and its accent color](#the-mode-of-windows-and-its-accent-color), [The dark palette](#the-dark-palette), [A box with a field and a list](#a-box-with-a-field-and-a-list), [The menu bar and the line under it](#the-menu-bar-and-the-line-under-it) |
| pictures and captions | [GDI+ and WIC](#gdi-and-wic) |
| pictures of the windows, as for the help and the Store | [Capturing a window](#capturing-a-window), [What a captured picture depends on](#what-a-captured-picture-depends-on), [Pictures of windows that are never shown](#pictures-of-windows-that-are-never-shown), [Pictures of the screen in the sandbox](#pictures-of-the-screen-in-the-sandbox) |
| the help | [The help and its pages](#the-help-and-its-pages) |
| screen readers | [Screen readers and UI Automation](#screen-readers-and-ui-automation) |
| texts and translations | [Pages, texts and translations](#pages-texts-and-translations), [Other languages on the site](#other-languages-on-the-site), [Languages in a test](#languages-in-a-test) |
| the site | [The site](#the-site) |
| a test | [Testing](#testing): its first parts, from [Where the tests run](#where-the-tests-run) to [Breaking the code on purpose](#breaking-the-code-on-purpose), and then the parts about what the test touches |
| a test on a hidden desktop | [Real windows on a hidden desktop](#real-windows-on-a-hidden-desktop), [Exceptions and other threads on a hidden desktop](#exceptions-and-other-threads-on-a-hidden-desktop), [A window station of its own](#a-window-station-of-its-own), [Reading pixels back in a test](#reading-pixels-back-in-a-test), [The pointer, clicks and sounds in a test](#the-pointer-clicks-and-sounds-in-a-test), [Stand-ins for Explorer and for the monitors](#stand-ins-for-explorer-and-for-the-monitors) |
| a test of the whole program | [Driving the program from outside](#driving-the-program-from-outside), [Profiles and starts of the program](#profiles-and-starts-of-the-program), [Looking at the real help window](#looking-at-the-real-help-window) |
| the speed or the memory of something | [Speed in a test](#speed-in-a-test), [Memory in a test](#memory-in-a-test), [A bench that compares old and new code](#a-bench-that-compares-old-and-new-code), [Speed and memory of the help](#speed-and-memory-of-the-help) |
| the profile, its pictures and other files | [Pictures, their files and their memory](#pictures-their-files-and-their-memory), [Files and disks in a test](#files-and-disks-in-a-test), [File names, paths and the profile folder](#file-names-paths-and-the-profile-folder), [Fuzzing](#fuzzing) |
| Windows Sandbox | [Windows Sandbox and Remote Desktop](#windows-sandbox-and-remote-desktop) |
| the build | [MSBuild and CMake](#msbuild-and-cmake), [C++ and the headers of Windows](#c-and-the-headers-of-windows), [Resource scripts, icons and pictures](#resource-scripts-icons-and-pictures) |
| CI | [SonarQube Cloud and GitHub](#sonarqube-cloud-and-github), [The coverage script](#the-coverage-script), [Where the tests run](#where-the-tests-run) |
| the page in the Microsoft Store | [Partner Center](#partner-center), [Pictures of the screen in the sandbox](#pictures-of-the-screen-in-the-sandbox) |
| a script | [Git Bash and PowerShell](#git-bash-and-powershell), [Python scripts](#python-scripts) |
| a task done through an agent | [Pictures and pages that pass through an agent](#pictures-and-pages-that-pass-through-an-agent), [The hooks of Claude Code](#the-hooks-of-claude-code), [File names, paths and the profile folder](#file-names-paths-and-the-profile-folder) |
| file names and encodings | [Encodings and line ends](#encodings-and-line-ends), [File names, paths and the profile folder](#file-names-paths-and-the-profile-folder) |

## Windows and Z-order

### Showing a window

- **`SW_SHOWNA` raises a top-level window above all others.** Photos then cover the programs. Use
  `SW_SHOWNOACTIVATE`, which leaves the Z-order alone.
- **Do not show a window before it is in its place.** A new window starts on top, and one shown at
  the bottom and then sorted makes photos flash out of order. Create it hidden, place it, show it.
  The same for a window that is shown again: the dimming layer keeps its window while nothing is
  dimmed, hidden wherever it was left. It is drawn, put between the photos and shown then
  (`ShadeWall::Prepare`, `Reveal`).
- **The frame of a new window can flash in the corner of the screen though the window was placed
  first.** Windows 11 does that with the border and the shadow, for one picture, also with a window
  that was made at its place. Do not look for it in the order of the calls. Show a window that has
  a frame with `win::Window::ShowFramed`
  ([decision 0077](decisions/0077-a-window-has-no-frame-while-it-is-shown.md)). What was seen for one
  picture is found by recording the pictures of the screen (Desktop Duplication, in Windows
  Sandbox) and looking for pixels that differ from the first one and from the last:
  `tools/probe_in_sandbox.ps1 -Probe opening-frame` does that.
- **What a new window has not painted yet is white, and it is seen.** Windows shows the window and
  begins its movement before it asks for any painting. A window with `WS_CLIPCHILDREN` leaves the
  places of its controls out when it paints, and each control paints only when no other message
  waits. A computer that is quick enough hides that, and a screenshot nearly never has it. So
  `ShowFramed` puts a picture of the whole window into it first
  ([decision 0122](decisions/0122-a-window-opens-with-a-picture-of-itself.md)). Whoever changes the
  window right after it is shown has the old state seen for a moment: change it before.
- **To see what a slow computer shows,** stop the thread of the windows for 6 ms after every
  millisecond that it runs (`SuspendThread`, `ResumeThread`) and record the pictures of the screen
  meanwhile, as `tools/probe_in_sandbox.ps1 -Probe opening-paint` does. With the whole program on
  one processor beside three busy threads, that thread was hardly slower. The help has a thread
  of its own, which has to be stopped by itself. Set a thread free before the probe ends, or the
  program hangs.
- **`Sleep(1)` can take 16 ms, whatever `timeBeginPeriod` has asked for.** In 2027-01 the probe
  that stops a thread in this way waited 16 ms where it asked for 6 and for 1, in a session in
  Windows Sandbox, and a program that should have shown its white controls for a fifth of a
  second hardly showed them. Microsoft writes that since Windows 11 a program of whose windows
  none is seen is not promised the clock that it asked for, and the probe has only hidden
  windows of its own. A waitable timer made with `CREATE_WAITABLE_TIMER_HIGH_RESOLUTION` waited
  6.4 and 1.6 ms. Whatever waits to a rhythm measures the rhythm that it got, and writes it
  down.
- **`WM_DWMNCRENDERINGCHANGED` is posted and can come when it is no longer true.** If the drawing of
  the frame is turned off and on again at once, the window hears of the first after the second, and
  `DefWindowProc` paints the blue frame of Windows Vista. `Window::WindowProc` asks Windows first
  whether the frame is drawn.
- **Windows in a session of Windows Sandbox have no shadows,** and the session has 30 pictures a
  second. In 2026-12 a remedy that left the shadow of a window flashing passed there, and the
  owner saw it at once. `SystemParametersInfoW` with `SPI_SETDROPSHADOW` turns the shadows on. With
  `DWMFRAMEINTERVAL` = 15 under `Terminal Server\WinStations`, set before the session begins, it has
  60 pictures a second. The two probes of a window that opens have both.
- **A recording of the screen begins late, misses pictures, and can be of something else.**
  In the first seconds of a session of Remote Desktop, `AcquireNextFrame` of Desktop Duplication
  fails 45 to 175 times in a row, mostly with `DXGI_ERROR_ACCESS_LOST`: make the duplication
  anew each time, and wait for the first picture, which came after 3 to 17 s. With a picture
  every 15 ms, some come together with the one before them, which is then not seen alone
  (`AccumulatedFrames`): one in four while the recorder went over each picture three times,
  and one in ten to one in twenty of a window of the program since it copies it once. Count
  them, for a flash of one picture
  can hide there. Now and then a window that opens has two to five pictures where there are
  twenty, or none. Once in 2026-12 and once in 2027-01 every opening of a run had so few, in
  pictures that were seven tenths black, and a probe that counted white in them found none and
  said that all was well. Do not count an opening with so few pictures, and compare a picture
  with what `BitBlt` reads from the screen,
  before the work and after it, as `tools/probes/opening.hpp` does
  ([what was tried](tried.md#the-probes-of-a-window-that-opens-kept-as-tools)).
- **In a program that Explorer has started, each window that is shown gives the pointer the ring
  of a starting program,** until any thread of the program looks at its messages next. It does not
  end after some seconds: it was the same 20 seconds after the start. With 153 photos the pointer
  flickered about 150 times, over the windows of all programs. `STARTF_FORCEONFEEDBACK` for
  `CreateProcessW` brings about the same, and a start without that flag nothing of it.
  `SetWindowPos` and `DeferWindowPos` that show a window do the same as `ShowWindow`. It ends for
  good when a window is made with `WS_VISIBLE`. No top-level window of the program is, so
  `win::EndStartFeedback` makes an empty one before all others. This was found by trying, in 2026-12 on the builds 26100 and
  26300, and is not documented: what Microsoft writes about the flag says that the first
  `GetMessage` ends the ring.

### The order of the photos

- **Move only the windows that are out of place.** Hanging every window under the one before it
  moves the whole heap to let one photo sink to its place: one `SetWindowPos` for every photo
  that it passes, and the photo lies over them until the last one has moved. In 2026-12, with
  thirty photos in a heap, another thread could write down orders on the way, and the screen
  showed the photo over its neighbors meanwhile. The owner had seen all the photos flash now and
  then when a Crop Board or the question before a deletion opened, and when the Photo Manager
  went from one photo to the next. That flash itself was not caught, and this is the likeliest
  cause of it. `core::WindowsThatStay` finds the
  windows that already lie in the right order among themselves, and `PhotoDesk::ApplyOrder`
  moves the others, each right under the one before it: a move or two for a photo that comes
  forward or goes back. `OrderMoves` (`tests/integration/order_moves.hpp`) counts them in a test.
- **The window that belongs on top has none to be hung under.** It goes under the highest one,
  which then goes under it. Hung under a window lower down, it had the whole stack rebuilt under
  it, and a bench saw a wrong order in 602 of 979 states.
- **Which photo goes first depends on the way.** Down to the desktop it is the lowest one, and up
  from behind it the top one. The other way round each photo passes over those that it belongs under,
  and the screen can show it.
- **Several windows in one request are moved in the order of the request, and faster.**
  `BeginDeferWindowPos`, `DeferWindowPos` and `EndDeferWindowPos` take top-level windows, which
  have the same parent. 154 windows put right over the desktop that way took 3 to 17 ms, and
  50 to 65 ms one after another. From the lowest window up, each under the window that lies over the
  desktop, no photo lies over one that it belongs under at any moment
  (`PhotoDesk::LieOnDesktop`).
- **`HWND_TOP` does not put a window over all others from a program in the background.** In tests
  with nothing above the desktop that had been raised, photos stayed under it: on Windows 10 those of
  the program itself, and on Windows Server 2025, which CI runs, also those of the test program.
  Name the window that they are to go under. On a real desktop there always is one, the taskbar if
  nothing else, and `StandInDesktop` has one too.
- **`SetWindowPos` can leave a window where it is and return no error.** On a hidden desktop a photo
  that was to go right under the top photo, over a window that had just been raised between the two,
  stayed behind that window each time it was asked. Right under the window above the top photo it
  went. Look at the order afterwards, as `PhotoDesk::LieOnDesktop` does.
- **Ask for the order of the windows once, with `EnumWindows`.** A walk from window to window is of
  no single moment. `GetWindow`, one window after another, takes hundreds of calls, and while Win+D
  is at work each can wait for it. What the first of them said need not be true at the last. A walk
  through the windows with `FindWindowExW` can meet a window twice. Each call asks for the next
  window after the one before: a window that the program puts lower between two calls comes again,
  and one that it puts higher is left out. A new photo gets its window under the top photo, and then
  the top one goes under it (`PhotoDesk::AddPhoto`, `ApplyOrder`): a walk that has met the top
  window and the new one under it meets the top one again, if that happens in between. In 2026-12
  `PhotosFollowTheIconsOfTheDesktopAtOnce` counted three photos as shown that way while two had
  windows. Its list of the windows from before then had two of them, the third photo came 18 ms
  later, and the check at the end of the test, that the windows are the same as before, failed: once
  in about 150 runs on CI. Take the windows from one `EnumWindows`, also to count them
  (`PhotoWindows` in `tests/smoke/test_startup.cpp`, `WindowsOfTheDesk` in `test_photo_desk.cpp`).
  And `EnumWindows` fixes its list before you check visibility, so a single walk may show an order
  that never was. Count only what two walks in a row agree on.

### What Windows does to the order

- **Windows moves all that the desktop owns, with one request, from the top window down.** It
  does so whenever their owner is moved in the Z-order: when the desktop becomes the active
  window, as after a click on it or when the last window of the program closes, when Win+D
  raises it, and when it goes down again. The top one of its windows is put under a window of
  another kind and each of the others under the one before it, in the order that they had when
  Windows began. What the program has done to the order meanwhile is undone, and not by moving
  one window: with one photo of 153 brought forward, Windows put the layer and 142 photos over
  it, one after another, to have it back under them. In 2026-12 a photo whose properties had
  lost the foreground to the desktop went back under the others and lay on top again, after 14
  of 15 clicks. After Win+D and a click on the button of the taskbar, the photo was on top and
  the others dimmed for 2 ms, and then the layer lay under all of them, 9 times of 9. With 153
  photos, a recording of the owner's screen had two pictures with only the 27 lowest of them:
  the others had been taken down already, past a desktop that Win+D had raised. So a photo
  window and the layer ask the desk before somebody else moves them, and stay where they are
  unless the move lifts them over the window of another program, which is what Win+D needs
  (`PhotoDesk::HoldPlace`,
  [decision 0067](decisions/0067-photos-stay-where-they-are-when-windows-moves-them-without-lifting-them.md)).
- **Windows asks every window of such a move before it moves any.** `WM_WINDOWPOSCHANGING` comes
  to all of them, then they are moved, then `WM_WINDOWPOSCHANGED` comes to all. Where the windows
  lie when the question comes says nothing about where the one above will be: a window that is
  to go under another one of the desk gets the answer that this one got. When Explorer moves
  the desktop, the questions come from its thread, one at a time, 20 ms for 153 photos, and a
  message that the program has posted to itself is handled between two of them. So what has to
  be seen after the move waits for a timer (`PhotoDesk::Settle`): the desktop that Win+D raises
  comes after its windows.
- **The window that a photo is to go under need not be part of the same move.** In 2026-12 a
  temporary test on CI, which has Windows Server 2025, had the desktop raised while only the
  lower photos were its own. Most times Windows asked the first of them to go under the photo
  above it, which it did not ask at all. `PhotoDesk::HoldPlace` then gives the answer that this
  photo got in its last move, which can be two seconds old (`kMovedTogetherMs`). Windows 11 in the
  Sandbox named the window that stands in for the taskbar there, as it does for the top photo.
  Every answer was to stay, and nothing came of it: but with many photos the desktop is often
  raised while only some of them are its own.
- **In `WM_WINDOWPOSCHANGED`, do nothing that grows with the number of photos.** One comes for
  every photo that Windows has moved. For a day the desk applied its order from inside it,
  which meant looking through all the windows of the desktop 154 times for one move. A message
  that the program posts to itself does not gather them: when Explorer moves the desktop, the
  news comes from its thread, a tenth of a millisecond apart, and the posted message was
  handled between every two of them, 469 times for 463 windows. A timer that every news starts
  again does: the desk applies its order 30 ms after the last of them
  (`PhotoDeskListener::OnDeskDisturbed`).
- **A move without `SWP_NOOWNERZORDER` is a move of the owner and of all that it owns.** The
  layer was put at the bottom that way when it was made, and when that was while Win+D had the
  desktop raised, the desktop and every photo went to the bottom with it. That flag is also how
  a window tells its own moves from those of Windows: the program always sets it
  (`win::Window::PlaceUnder`), and Windows did not in anything that was noted. Windows hangs the
  owner under the lowest of its windows: when they refused to go down in a test, the window
  that stood in for the desktop stayed under them. Explorer's own desktop went down without
  them in the Sandbox.

### The desktop that owns the photos

- **The owner of a photo can vanish without a message.** See
  [decision 0001](decisions/0001-photo-windows-owned-by-the-desktop.md).
- **On Windows 10 the desktop has two windows in turn.** While Win+D shows the desktop,
  `SHELLDLL_DefView` is in a `WorkerW`, and in `Progman` again once a window is opened: seen on
  build 19045 in 2026-12, every time. `Progman` stays there all the while, so another desktop
  window does not mean that the old one is gone, and what it owns is left behind the `WorkerW` that
  Win+D raises. The photos follow
  ([decision 0108](decisions/0108-the-photos-follow-the-icons-into-another-window-of-the-desktop.md)).
  To see it on Windows 10, look at the owner of the photos (`GetWindow` with `GW_OWNER`) before and
  after Win+D, or for `Moved` in the log. `Attached` there means that the windows were made anew.
- **Another owner does not move a window.** After `SetWindowLongPtrW` with `GWLP_HWNDPARENT` it lies
  where it lay, also under its new owner, until something moves it. If the owner is being raised at
  that moment, Windows has its list of what goes along already, and the window stays behind for good:
  look again a moment later.
- **Win+D minimizes only the windows that can be minimized.** One without a minimize button, as
  the properties of a photo, is put under the desktop in the Z-order instead, and is not
  minimized: `IsIconic` says no, and the window is behind `Progman` in what `EnumWindows` lists.

### Activation, the foreground and menus

- **`GetForegroundWindow` can still name a window that has just been told that it is no longer
  the active one.** The photos are owned by the desktop window of Explorer, so the thread of the
  program shares its input queue with the thread of that window. When the desktop takes over, as
  after a click on it, that thread sends `WM_ACTIVATE` to the window that loses, and notes the
  new active window only when this one has answered. A message that the program posts to itself
  from `WM_ACTIVATE` runs against that. In 2026-12 it still found the old window after 33 of 40
  clicks on the desktop, and the other photos stayed dimmed until a window of the program was
  activated again. After a click on the window of another program it never did: that thread has a
  queue of its own, which is the one in the foreground before the old window hears anything. So
  ask the window as well what it was told last (`TopLevelWindow::active`,
  [decision 0066](decisions/0066-a-window-told-that-it-is-not-active-is-not-the-foreground-window.md)).
  A hidden desktop has no foreground window at all, so no test of the program shows this by
  itself: see "A real click on a real desktop" under
  [Windows Sandbox and Remote Desktop](#windows-sandbox-and-remote-desktop).
- **A window can come to the foreground without `WM_ACTIVATE`.** One that Windows does not let
  take the foreground as it opens, because the user is busy in the Start menu or in another
  program, is made the active window of its thread, and hears `WM_ACTIVATE` and `WM_ACTIVATEAPP`
  then, in the background. When the user brings it forward later, the active window of the thread
  stays the same, and only `WM_NCACTIVATE` comes. In 2026-12 the other photos were not dimmed for
  such a Crop Board. The same message comes when the user clicks the desktop instead: the desktop
  shares the input queue, so the window has the foreground for some milliseconds before the
  desktop does. So `TopLevelWindow` tells its activation handler at that message too, but 60 ms
  later ([decision 0106](decisions/0106-a-window-tells-that-its-title-is-drawn-as-active.md)).
  It looked like a race, because it depended on what had the foreground when the window opened. A
  line for every message, with the foreground at that moment, showed in one run that it was none.
- **The taskbar activates a minimized window before it restores it.** `WM_ACTIVATE` comes while
  the window is still minimized, and nothing says it again after the restore. Whoever decides
  something at the activation that depends on `IsIconic` decides it too early now and then.
  `TopLevelWindow` tells its activation handler also when `WM_WINDOWPOSCHANGED` finds the window
  minimized or back from it.
- **A window without the focus does not hear that a key was released.** Make every step complete in
  itself, or use a timer. See [decision 0006](decisions/0006-wheel-grab-window.md).
- **A menu opened in a window's message handler still runs inside it,** and its loop hands on
  every message meanwhile: a posted `WM_CLOSE`, a timer, `WM_ENDSESSION`. What they destroy is
  destroyed under the handler that waits for the menu, and closing the program cannot wait for
  it. So show a menu from the handler of a window that outlives it: a photo asks for its menu,
  and the main window shows it (`kPhotoMenuMessage`). Post commands that show a dialog or delete
  a photo. Windows shutting down does not close the menu, so `Application::Shutdown` ends it
  (`EndMenu`). That takes effect when the loop of the menu runs again. The question at exit
  waits before that, and the menu goes because the question disables the windows of the
  thread, as the message box of Windows did before it: tried with the windows left enabled,
  the menu stayed beside the question.

### Measuring the Z-order

1. Do it in Windows Sandbox, where Explorer is the real one and the photos appear in front of
   nobody: [Windows Sandbox and Remote Desktop](#windows-sandbox-and-remote-desktop) says how a
   script starts the program there, clicks, presses Win+D and notes the windows. On the desktop of
   the person at the computer, ask first. Either way, copy a profile and start
   `PolarPins.exe --profile=COPY`, and never use the real profile. When done, run
   `PolarPins.exe --quit` and wait for the process to end before the next start. A second copy
   starts nothing: it has the first one show its Photo Manager, and ends
   ([decision 0101](decisions/0101-a-second-start-shows-the-photo-manager-of-the-copy-that-runs.md)).
   So on the computer first see that no copy of the person runs there, whose Photo Manager would
   open in front of them, and which `--quit` would close.
2. Walk the top-level windows about every millisecond with `EnumWindows` and note the visible ones
   of the class `PolarPins.Photo`. Count only what two walks in a row agree on: a single walk may
   show an order that never was, as "Ask for the order of the windows once" under
   [The order of the photos](#the-order-of-the-photos) says.
3. List all visible windows, not just the photos. The whole stack has to lie right above `Progman`.
4. For states **during** a move, link [a bench](#a-bench-that-compares-old-and-new-code) with
   `PhotoDesk`, let it call `BringToFront` and `SendToBack`, and watch from a second thread. Every
   pair of windows must always stand as it did before the move or as it does after it.

A drag with a real mouse and a restart of Explorer have to be checked by hand.

## Standard controls

### Buttons, keys and the pointer

- **A quick second click on a button with `BS_NOTIFY` comes as `BN_DOUBLECLICKED`** and does not
  press it. For a button where every click counts, turn `WM_LBUTTONDBLCLK` into `WM_LBUTTONDOWN`
  (`options_window.cpp`).
- **`IsDialogMessage` turns Enter into `IDOK`** even when another push button has the focus.
  `DialogWindow` corrects that for push buttons. An owner-drawn button is not one, and Enter there
  means OK. That is why the chevrons of the Settings window are push buttons with custom draw.
- **A button without a theme sets `CDIS_HOT` but does not redraw itself** when the pointer comes or
  goes. Use `TrackHover` and `IsHovered`.
- **A control that has captured the mouse gets `WM_MOUSEMOVE` from outside too,** such as an open
  list. Hover counts only inside the client area.
- **Windows gives the wheel to the control under the pointer,** with the focus or without, while
  "Scroll inactive windows when I hover over them" is on, as it is by default. A list there changes
  its choice while the page around it should scroll. `TakeWheelOnlyWithFocus` hands the wheel on to
  the parent. A list with `CBS_DROPDOWN` holds the focus in its field, which passes the wheel on to
  the list.
- **A window hears `WM_CONTEXTMENU` for its children as well.** A child that shows no menu passes
  the message on to its parent, and Windows asks a window itself for its title bar, where
  `DefWindowProc` then shows the menu of the window. `wParam` names the window that was clicked.
  The Crop Board opened the menu of its picture for all of them, also over its toolbar, its
  status bar and its title bar. Look at `wParam` before a menu is shown, and leave the rest to
  `DefWindowProc`. A finger held on a touch screen is a right click, so it showed there first.

### Toolbars and labels

- **A toolbar measures an autosized button only when it is added.** After a change of font, language
  or DPI, remove the buttons and add them again. A maximized window may get no `WM_SIZE` after
  `WM_DPICHANGED`, so do the layout yourself.
- **A toolbar draws the text of a disabled button** without smoothing, in `COLOR_BTNSHADOW`. Custom
  draw colors do not change that. The program wipes it and draws it again in `CDDS_ITEMPOSTPAINT`.
  The place in `DrawDisabledToolText` was measured with nine sets of sizes.
- **Separators of a toolbar ignore `CDDS_ITEMPREPAINT`.** Paint over them in `CDDS_POSTPAINT`.
- **A static control embosses the text of a disabled label** with `DrawState`: without smoothing,
  in `COLOR_BTNSHADOW`, over a copy in `COLOR_BTNHIGHLIGHT` a pixel lower and to the right. The
  colors of `WM_CTLCOLORSTATIC` do not change that. `StyleLabel` writes the text itself while the
  label is disabled. A test that prints an enabled label must give it a background color with
  `SetBkColor`, as a dialog does: otherwise the text stands on a white cell of its own.

### List views and image lists

- **A list view repaints only its own rectangle of an item.** Whatever you draw has to fit in it.
  `LVS_NOLABELWRAP` would stretch the item over its neighbors, so the control gets a caption that
  is already cut, and a tooltip shows the whole one.
- **A list view repaints an item only when its own state changes.** If a tile also shows something
  about the others, such as which photo leads the selection, repaint the tiles that gain or lose
  it with `ListView_RedrawItems` (`UpdateLeadMark` in `photo_manager.cpp`). A test of it has to
  change the mark through another item alone and then ask `StalePixels`: when the item itself
  changes on the way, the list repaints it, and the missing call is not seen.
- **A list view measures through the notification for drawing.** While items with a caption are
  added or changed, also with `WM_SETREDRAW` off, it sends `NM_CUSTOMDRAW` with
  `CDDS_ITEMPREPAINT` for each, with an empty `rc` and the DC of its own window. Whoever draws
  the item then draws at once on the screen, where the item is not yet: in 2026-12 all the
  captions of 153 new tiles lay over each other at the left edge until the next painting. With
  `LVS_EX_DOUBLEBUFFER`, real drawing has a DC in memory, and an `rc`. `OnlyMeasures` in
  `photo_manager.cpp` tells the two apart. Seen on Windows 11 build 26300 only.
- **The focus of a list view is not always the item that was clicked last.** A right click on a
  selected item keeps the selection and moves the focus there. A click with Ctrl on a selected
  item takes it out of the selection and leaves the focus on it, so the focus is then outside the
  selection. A frame dragged around items selects them and leaves the focus where it was.
- **A list view that draws an item itself does not put its parts where the program's tile has
  them.** In a contrast theme the Photo Manager lets the list draw. The list has the image two
  pixels under the top of the item and the label at the very bottom: at 125% the thumbnail is 6
  pixels higher than in the tile, and the caption 12 lower. What is drawn over such an item goes
  by the list's places (`ManagerTileLayout::listCell`). The first mark of the lead went around the
  tile and so across the caption. No test saw it, because their photos had no captions, and the
  owner found it in a real theme. Test such a drawing with a caption and with a thumbnail as high
  as its cell.
- **An image list draws a 32-bit picture without any alpha as solid black.** Give an empty picture
  one pixel with an alpha of 1.
- **An image list multiplies the colors of a 32-bit picture by their opacity itself.** Give it
  straight colors (`core::StraightAlpha`). The toolbars gave it premultiplied pixels, and every
  pixel that was neither clear nor opaque came out darker than it was drawn. Nobody saw that in
  the Fugue icons, which have few such pixels. A test that compared a list with the drawing it
  was made from found it: what `ImageList_GetImageInfo` hands out is what the list kept.

### Sizes and text of a control

- **A control keeps the handle of its font, not the font.** When a window makes its fonts again,
  for another scale or another language, every control has to get the new one with `WM_SETFONT`
  before it measures or paints. With the handle of a deleted font it uses the font of the system,
  and half the texts of a dialog no longer fit.
- **Do not inherit the geometry of a system control** when drawing something in its place. Compare
  the distances with the program's own controls beside it.
- **`DT_VCENTER` centers the cell of a font, not its letters.** The cell has room for accents and
  more, and in many fonts it is higher than the field of a list: the names of Segoe Print and
  others lost the bottom of their letters, on Windows 10 at 100% and here at 125%.
  `DrawComboBoxItem` puts a line where `DT_VCENTER` would, at `(height - tmHeight) / 2` truncated,
  as `DrawText` does in all 35,629 cases that were measured, and moves it only as far as the
  outlines of its letters need (`GetGlyphOutlineW` with `GGO_METRICS`). A letter on the last row
  of the field is not yet cut, so a test compares the rows of ink with those of a line that has
  room for them.
- **`DrawTextW` shapes its text, and in a font that the process has not written in before that
  takes milliseconds.** Windows reads what the font says about kerning and ligatures: 2 ms a
  font on a laptop of 2023, and 10 ms on a Windows 10 in a virtual machine. The list of fonts
  has thirty such lines to a page. A font that the process has written in before still takes
  0.5 ms on Windows 11, and 0.04 ms on that Windows 10. Uniscribe called without its search for
  other fonts is no quicker, and keeping the `HFONT` gains nothing. What Windows has learned
  about a font belongs to the process: a name that another thread has written once is as quick
  as a name written before. `ExtTextOutW` puts the letters one after another as the font has
  them: 0.2 ms for a new font and 0.02 ms later, 0.7 ms and 0.02 ms on that Windows 10. It
  kerns nothing and joins nothing, but it still takes a letter that the font lacks from
  another font, as the pictures of two fonts of icons showed. With the numbers of the glyphs
  (`ETO_GLYPH_INDEX`) it took 0.2 ms a name however often, so the places of the letters from
  DirectWrite are no way out. `GetTextExtentPoint32W` took 0.35 ms a name on that Windows 10,
  and 0.03 ms on the laptop. See
  [decision 0053](decisions/0053-the-names-in-the-lists-of-fonts-are-written-letter-after-letter.md).
- **Windows takes its own time to open and to scroll a list where its effects are on.** With
  every line in one font, a list slid open in 0.2 s on Windows 10 and 11, and the first page
  that it scrolled took 0.33 to 0.39 s. The pages that followed at once took 0.02 s. In a
  session of Remote Desktop both effects are off (`SPI_GETCOMBOBOXANIMATION`,
  `SPI_GETLISTBOXSMOOTHSCROLLING`), so a pause that someone sees at the computer may not be
  there. They run on a hidden desktop as on the screen. To tell what a list of the program
  adds, measure the same list with one font beside it.

### A drop-down list that a button opens

`PropertiesWindow` opens its list of font weights from a hidden `COMBOBOX`. That looks and works
like any other list of Windows, if you know this:

- `CB_SHOWDROPDOWN` opens the list of a combo box that is not visible. Then call `SetFocus` on it,
  so that Enter, Esc, Tab and the arrows work. For a press of the mouse, send `WM_LBUTTONDOWN` to
  the combo box instead.
- After a choice the focus stays on the hidden control. Give it back in `CBN_CLOSEUP`, and pass it
  on in `CBN_SETFOCUS` while the list is closed. Otherwise activating the window restores it there.
- With the mouse the order is `CBN_SELENDOK`, `CBN_CLOSEUP`, `CBN_SELCHANGE`. Arrow keys in an open
  list send `CBN_SELCHANGE` at once, and Esc does not take it back.
- Before it opens, make the `ComboLBox` window (`GetComboBoxInfo`) as high as all its lines.
  Otherwise it scrolls to the chosen line by its old size and hides the first one.
- A drag from the button to a line does not choose the line. That is how lists of Windows behave.

### The file dialog

- **The open dialog adds " (patterns)" to the name of a filter** when Explorer shows file name
  extensions, unless the patterns are in the name already. Brackets or other tricks in the name do
  not help. `ShowFilterNameOnly` removes them from one item of the list (`cmb1`) and keeps its data.
  If a later Windows changes the dialog, the long name simply comes back.
- To choose another type from a test, send `CB_SETCURSEL`, then `CBN_SELENDOK` and `CBN_SELCHANGE`
  to the parent. `CBN_SELCHANGE` alone has no effect. `IFolderView::ItemCount` (from
  `SID_SFolderView`) says how many files are shown.

## Touch screens

Seen on Windows 11 build 26100 in Windows Sandbox in 2026-12, with touches that a program
injected (`tools/probe_in_sandbox.ps1 -Probe touch` runs it), and by the owner on a touch
screen, with version 0.6.1 and with the changes that came of it.

### A finger as a mouse

- **Windows makes messages of the mouse from a finger, and leaves its pointer where the finger
  was.** A tap is a move, a button down and a button up, all when the finger goes. A finger that
  is held for about a second is a right click when it goes, with `WM_CONTEXTMENU` after it. A
  finger that moves is a drag with the left button. Windows marks these messages:
  `GetMessageExtraInfo` has `0xFF5157` in its upper bytes, and the bit `0x80` for a finger, which
  a pen does not have. The pointer of the mouse, which cannot be seen then, stays where the
  finger left the screen. No `WM_MOUSELEAVE` comes, and Windows goes on sending moves for the
  pointer there that are **not** marked, as it does for any pointer when a window under it
  changes. So whatever shows the pointer over it stayed that way until a mouse was moved, and a
  tablet has none: buttons, tiles, the grip of a photo. `win::MouseIsAFinger` tells such a
  message, by the mark or by the place where a finger was last, and a control asks it before it
  marks itself.
- **A control of Windows marks itself.** A button, a toolbar and a list view know the pointer
  from `WM_MOUSEMOVE` and forget it with `WM_MOUSELEAVE`. `KeepFingersFromHover` stands before
  them: it keeps the moves of a finger from them while no button is down, and sends them
  `WM_MOUSELEAVE` when the finger goes. They need the moves while a button is down, or a press
  that leaves the button would still be a click.
- **The title of a menu stays marked after a finger has opened and closed its menu,** in any
  window with a menu bar of Windows: a bare one showed it too. Two ways around it changed
  nothing there: keeping `WM_NCMOUSEMOVE` of a finger from `DefWindowProc`, and sending it
  `WM_NCMOUSELEAVE` when the menu had closed. The mark goes with the next touch elsewhere.
- **A finger does not hit what a pointer hits.** A handle of the selection on the Crop Board has
  a target of 14 logical pixels for the pointer, which is 3 to 4 mm. The owner's finger came down
  beside it more often than on it, and moved the selection. Windows asks for 40 logical pixels
  for what fingers are to hit. A finger that comes down takes the nearest handle within 22 of
  its place, inside the selection no deeper than a quarter of its shorter side, so that a small
  selection keeps a middle to move it by (`core::CropHandleUnderFinger`). The edge then keeps the
  distance that it had to the finger: it would jump by up to those 22 otherwise, with the first
  move. The pointer of a mouse has its targets as before. The grip of a photo, a disc of 18 for
  the pointer, has the same 44 for a finger (`core::GripIsUnderFinger`), and what is dragged by
  the grip has always kept its distance to the pointer. Beyond the edge of the photo a finger
  finds the grip only as far as its window is not transparent, which is the rim and the shadow
  of the disc, about 13 logical pixels from its middle: farther out, a touch goes to what lies
  under the photo.

### Two fingers

- **By itself, Windows makes the wheel and the scroll bars of two fingers.** A window that does
  not ask otherwise gets `WM_GESTURE`, and `DefWindowProc` turns two fingers that spread into
  `WM_MOUSEWHEEL` with `MK_CONTROL`, and one finger that moves in a window with scroll bars into
  `WM_HSCROLL` and `WM_VSCROLL`: no message of the mouse comes then, so nothing can be selected
  there with a finger. `SetGestureConfig`, called at each `WM_GESTURENOTIFY`, says what the
  window wants (`win::TakeTwoFingers`): with the pan of one finger blocked, one finger is a mouse
  again, and two fingers still come as `GID_PAN` and `GID_ZOOM`. The distance of the fingers is
  in the lower half of `ullArguments`, and `ptsLocation` is their middle on the screen. A window
  that handles such a message frees it with `CloseGestureInfoHandle` and returns 0, and leaves
  every other one to `DefWindowProc`.
- **A gesture is either a zoom or a turn.** `GID_ROTATE` comes only if it is asked for, and then
  two fingers that turn give no `GID_ZOOM`, and two that spread no `GID_ROTATE`, until they leave
  the screen. With every gesture blocked, each finger still comes as `WM_POINTERDOWN`,
  `WM_POINTERUPDATE` and `WM_POINTERUP`, and the first one as the mouse as well.
- **The first finger is a mouse as well, and late.** With every gesture blocked, Windows sends
  the left button down for the first finger when it begins to move, not when it touches: after
  the second finger has come, if two come together, and before it, if one has moved first. The
  message names the place where the finger came down, so that is what a press hits, but the
  finger has gone 13 pixels by then, at 125%, and the pointer that `GetCursorPos` tells of is
  with it: a photo that a finger moves follows that far behind. A
  photo that follows two fingers ends what the mouse of the first has begun, and does not let
  the mouse of the finger that stays move it afterwards (`PhotoWindow::BeginTwoFingers`).
  `GetPointerType` tells a finger from a pen, which comes with the same messages.
- **The first of two fingers is a right click too.** A finger that was on the screen for about a
  second without going far is a right click when it leaves, also when a second finger was
  beside it, and Windows sends the click after the messages of both fingers. Under a photo that
  two fingers had held for a moment and then turned, its menu opened. A photo takes no button
  that Windows makes of a finger from the time that two have held it until the next finger comes
  down on it, which `WM_POINTERDOWN` tells before any message of the mouse.
- **Each finger has a message of its own, and none of them says where both are.** Two fingers
  that move at the same moment come as two `WM_POINTERUPDATE`, and a window that is slower than
  the screen gets only the last place of each. A photo that followed them one message at a time
  was, with each, where one finger alone would put it, the other still being where it had been:
  it shook by half of what a finger had gone, back and forth, and was drawn twice for every
  move. `GetPointerFrameInfo` gives all the fingers of the window as they were at the moment of
  the message (`win::FingersOf`): the message of one finger has the new place of the other
  before the other's own message comes, and a finger that has just come down before its
  `WM_POINTERDOWN`. The photo takes both from the first message, and the one for the other
  finger has nothing new.
- **The pixel of a finger is too coarse for two fingers.** `ptPixelLocation` and `lParam` name a
  whole pixel. Between fingers that are 160 pixels apart, a pixel more or less is half a percent
  and a third of a degree, and a photo of 450 pixels got 3 pixels larger or smaller with every
  move while two fingers only turned it. `ptHimetricLocation` has the same place in hundredths
  of a millimeter, and `GetPointerDeviceRects` the range of those and the pixels that they lie
  over (`core::ExactPlace`). Where the two do not agree within a pixel, the pixel is taken.
- **Fingers that rest are not still.** A screen that tells where they are to parts of a pixel
  tells of a little more or less with every message, and a photo is drawn in whole pixels:
  where its size lay near half a pixel, it got a pixel larger and smaller under two fingers
  that only moved it. `core::SteadyPlacement` leaves the size, the angle and the place of a photo
  as they are while they would change by less than half a pixel on the screen, and the photo is
  not drawn for such a message.

### Touches in a test

- **Windows sends no `WM_GESTURE` that it has not made.** `SendMessage` with anything else in
  `lParam` fails with `ERROR_INVALID_HANDLE`, and the window hears nothing. A test calls the
  procedure of the window instead (`CallWindowProc`), and stands in for `GetGestureInfo` and
  `CloseGestureInfoHandle` through the import table: `Gestures` in `test_crop_board.cpp`. The
  messages of the pointers are told the same way, with a stand-in for `GetPointerType`:
  `Fingers` in `test_photo_window.cpp`.
- **A test has no touch screen, and marks its messages itself.** `SetMessageExtraInfo` sets what
  `GetMessageExtraInfo` gives the window procedure for a message that the thread sends to its
  own window: `AsAFinger` in `screen_checks.hpp`. The trace of a finger belongs to the thread, so
  a test ends with a move of the mouse at another place.

## Painting

### When Windows paints

- **A hidden window is never painted.** To see real painting, show it on a hidden desktop (below).
- **Windows asks for painting only when no message waits, posted ones included.** Results that
  other threads post one after another keep a window from being painted until the last one: the
  Photo Manager stood empty for 0.2 s while its thumbnails came, all of them ready. Paint with
  `RDW_UPDATENOW` from time to time (`PhotoManagerWindow::PaintNow`). To see what a window owes,
  ask `GetUpdateRect`, also from another process. A window that paints as soon as something has
  changed owes it for less than a millisecond, and whoever asks from outside does not see it: a
  list that filled steadily seemed to stand still for 2.7 s. Lines in the log told the truth.
- **A menu is painted like any window, by a message that comes after all the others.** When it
  is shown, Windows fills its ground at once, with 240, 240, 240 also where the menu is a dark
  one, and leaves its items to `WM_PAINT`. A thread that
  goes on with its work by a message that it posts to itself gives Windows no moment for that:
  the menu of the icon in the notification area was an empty rectangle until the last photo of
  the profile had come, a second with 120 small photos. The work need not wait for a timer.
  Have the windows of the thread painted before each part of it (`win::PaintWindowsOfThread`,
  `app::PaintPace`,
  [decision 0113](decisions/0113-the-windows-are-painted-between-the-parts-of-long-work.md)).
  `GetQueueStatus` with `QS_PAINT` says whether any window of the thread waits, so the windows
  of hundreds of photos are gone through only then. A test finds the menu of the program as a
  visible window of the class `#32768` and asks `GetUpdateRect` about it, from its own process.
  The fault shows only while the photos are drawn more slowly than their pictures are read.
  Windows Sandbox reads large pictures more slowly than that, and showed nothing wrong with a
  copy of a real profile until its pictures were made small.
- **Many photos that change together are drawn in two ways, and a smoke test may see the wrong
  one.** A photo of a profile has no pixels once it is drawn, so for the first command the
  loader brings them. A photo that gets larger asks the loader for sharper ones also when it
  has some. Only photos that have their pixels and need no others are drawn by
  `PhotoDesk::DrawWaiting` alone: after a second "Randomize", "Angle" within ten seconds. A
  test of that way that resized the photos, once and then twice, passed when the way was
  broken: the results of the loader did what the test was looking for.

- **Do not read a pixel of a window that can be seen.** `GetPixel` with the DC of a window waits for
  the next picture of the desktop, 10 to 50 ms, and now and then the thread stood in it for half a
  second. Read from a picture in memory. The tests count such reads (`pixel_reads.hpp`).

### What controls and windows repaint

- **A trackbar repaints only its own old and new thumb,** at once (`TBM_SETPOS` with redraw, keys).
  If you draw something else, bits of the old thumb stay. `slider.cpp` invalidates the whole control
  in every `WM_PAINT`. A drag sets the value without redrawing, then calls `UpdateWindow` **before**
  it tells the parent, whose work may take long.
- **A window of your own that draws at its right or lower edge needs `CS_HREDRAW | CS_VREDRAW`.**
  Without them a new size keeps the old pixels and repaints only what the window gained, or
  nothing when it shrinks. The slider of the status bar left a copy of its end at every step of a
  drag of the frame. A double-buffered `WM_PAINT` does not help: it is clipped to that strip.
- **A combo box asks for a part of itself** (only its arrow when it opens), and draws the field past
  `WM_PAINT` when the line changes. So every paint is a whole one, and `DrawComboBoxItem` fills the
  field with the color of the current state.
- **A drop-down list takes the whole height that it is given,** field and list, until its
  `WM_SIZE`, and then goes back to its field with `SWP_NOREDRAW`. What it covered meanwhile is not
  repainted: the help flashed a light box under its search box at each step of a drag of the frame.
  Move it at the height it has, and give the list its height only when that changes
  (`HelpWindow::SizeSearchList`). Even a pixel more than the field becomes the height of the list.
  Only an empty list shows that height; one with lines is as high as they are.
- **An owner-drawn list may leave its DC clipped to the field.** Put `SaveDC` and `RestoreDC` around
  its painting (`WM_PRINTCLIENT`), or what you draw afterwards is missing.
- **An edit box redraws its frame on `WM_ENABLE`, but not when the focus changes,** if it has no
  `WS_EX_CLIENTEDGE`. Draw the focus line right after `WM_SETFOCUS` and `WM_KILLFOCUS`, and leave
  the client area out of it. Otherwise the text disappears until the next paint.
- **If the client area of an edit box is one line high,** return `HTCLIENT` for the whole frame
  (`WM_NCHITTEST`), or a click beside the text sets no caret.
- **Compose a menu bar item in memory** and show it with one `BitBlt`, or it flashes. Select the
  font from the DC that the system gives you. Without it the theme uses the system font.
- **`ScopedSelectObject` puts its object back at the end of its block,** and with a DC from
  `GetDC` that has to be before `ReleaseDC`. `ProgressWindow::Layout` had both in the block of
  the function, so the DC went back with the font of the window in it, and the font was put back
  afterwards. In a small program on Windows 11, in 2026-12, the handle was no DC any more by
  then (`GetObjectType` gave 0), and the late `SelectObject` failed with error 87 and changed
  nothing. Give the object a block of its own that ends before `ReleaseDC`.
  `ProgressWindowGivesItsDeviceContextBackAsItCame` notes the font of a DC when the window takes
  it and when it goes back.
- **Changes of a themed button fade.** If the shape changes, both show at once. Take the theme away
  (`SetWindowTheme(button, L"", L"")`). In a session where `SPI_GETCLIENTAREAANIMATION` gave 0
  nothing faded, so the fading could not be shown there. The test checks that there is no theme.

### Fonts and their weights

- **GDI has only regular and bold for a family.** A weight of 600 thickens "Segoe UI" by a pixel and
  widens the words. Use the family "Segoe UI Semibold" (`chrome::HeadingFont`). To see which font
  you really got, select it and ask `GetTextFaceW` and `tmWeight`. `GetObject` returns only what you
  asked for.
- **The other weights are families of their own in GDI.** DirectWrite knows which belong together,
  and `ConvertFontToLOGFONT` gives the name that GDI uses, cut to 31 characters.
- **DirectWrite opens the file of a font that is asked for by itself,** unless the font came with
  Windows. `IDWriteFontFamily::GetFont` does that, and it was called for every font of the
  system collection when the properties of a photo opened. On a computer with Cascadia Code
  and Cascadia Mono, which Windows Terminal brings, their four files were opened 24 times,
  once for every face. In a Windows with its own fonts alone nothing was opened. With 1000
  more fonts installed, in Windows Sandbox, the first list of a process took 250 ms. With 2500
  and with 5000 every list took 0.4 and 0.7 s: DirectWrite seems not to keep that many.
  `IDWriteFactory3::GetSystemFontSet` answers the same questions from what the system keeps
  about all fonts, as texts (`GetPropertyValues`), and opens nothing: the list then took 14
  and 25 to 60 ms. Three things about the set. It also has the fonts that Windows could fetch
  and has not, 102 names in 2026-12, so take only the names that GDI lists. It has some faces
  twice, such as those of Sitka. And its name for GDI,
  `DWRITE_FONT_PROPERTY_ID_WIN32_FAMILY_NAME`, is the whole one, which GDI cuts to 31
  characters.
- **DirectWrite may give a face another weight than its file has.** Candara Light is 300 for
  DirectWrite, which goes by what the font calls the face, and 400 in its file. GDI goes by
  the file: that is `tmWeight`, and `lfWeight` of `ConvertFontToLOGFONT`. A font asked for by
  the name with 300 is the same face here, but a face that DirectWrite calls much heavier than
  its file does would be thickened. `EnumFontFamiliesExW` with a name gives every face that GDI
  keeps under it, with its weight (`KeptFacesOf` in `font_faces.cpp`, and
  `core::MatchAskWeights`). Without a name it gives one face for each name. In 2026-12 that was
  the regular one, also when the file of the bold one had been added first.

## Scale

### Trying other scales

- **Tests depend on the scale of the monitor,** since a hidden desktop takes it over. The
  [roadmap](roadmap.md#not-tried-yet) says at which scales they have passed. At 200% four tests once
  failed for reasons of their own: one mistook a shadow for a grid line, one looked at a pixel only
  two pixels from an edge, and two needed a window taller than the screen. Later a test that was
  written at 125% counted the pixels of a frame by its exact color. A frame is shaded even without
  its texture, and at 200% hardly a pixel had that color. At 225% six more failed, five of them
  because their window or bitmap had the same number of pixels at every scale: what was in it grew,
  and left no room for what the test looked at. The sixth compared two distances exactly, and each
  edge is rounded for the scale by itself. Give a window of a test its size in logical pixels,
  derive distances from the same constants as the code, count colors with a tolerance, and check
  in the test that its assumption holds.
- **To test several scales,** run `tools/tests_in_sandbox.ps1` with `-Scale`, as in `-Scale 200`:
  the session in the sandbox has that scale, and no setting of the computer changes.
- **For windows at 96 DPI on another screen,** call
  `SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE)` before you create them.
  `PrintWindow` then gives a picture that has not been resized. Other scales cannot be had this way,
  and the picture has an extra line under the title, so use it only to look.
- **Replacing `GetDpiForWindow` through the import table** is only good if the value is the real
  scale. With any other, parts of Windows keep the real one, and tests fail for no reason. For one
  help picture it did work, with a change of `tools/help_shots` that was not committed: at 192 on
  a screen at 125%, the tiles of the Photo Manager came out pixel for pixel as in the picture made
  at a real 200%. The picture of the whole window did not: its frame kept the real scale. Compare
  with an older picture before you trust such a one.
- **Draw a new shape at many scales in one picture,** such as 96 to 288 DPI. A monitor shows only
  one scale at a time.

### Sizes and shapes that follow the scale

- **Whatever follows the edge of a photo has to grow with the scale.** The dimming layer once kept
  an outline of two pixels, and above 100% a light rim showed around dimmed photos. It now uses
  `render::PaintedOutset`. A photo without a frame still leaves a thin dark line on a light
  wallpaper. That is known.
- **A shape in the middle of another is half a pixel aside when one size is odd and the other
  even.** Each size is rounded for the scale on its own, and two such sizes have no middle in
  common on whole pixels. The dot of a slider's thumb was placed by halves in whole pixels, and at
  125% it lay half a pixel aside while a slider of a dialog was pressed, and at rest in the status
  bar; its ring was a pixel wider on two sides. A round shape that is smoothed may lie on a
  fraction of a pixel: place it by the middle of the other in `float`, as `DrawSliderThumb` and
  `render::DrawHandle` do. A thin straight bar would blur there, so the track of a slider keeps
  whole pixels, and at some scales lies half a pixel above or below the middle of the thumb. GDI+
  itself moves a smoothed shape by about a tenth of a pixel, so a test compares the middles of
  two shapes drawn alike (`SliderThumbHasItsDotInTheMiddleAtEveryScale`).
- **Sizes that are rounded one by one may add up to a pixel too many** at a fractional scale, and
  something is cut. Leave a spare pixel, as `kValueSliderHeight` does.
- **A tree keeps the indent of the largest pictures it ever had.** It makes its indent as wide
  as its pictures when it gets wider ones, and leaves it when it gets narrower ones: after a
  change of the scale from 200% to 100%, every level of the contents of the help stood about
  twice as far to the right as it should. After a new image list, ask for an indent of zero
  (`TVM_SETINDENT`): the tree takes the narrowest for its pictures, which it also begins with,
  23 px at 125% for pictures of 20 px. Whatever a control works out from what it is given may
  only grow: try the way from a large scale to a small one, not only the other way.

### Several monitors

- **A photo placed by another point than its center can slip back over the edge between monitors.**
  It takes the size for the monitor of its center, and the new size moves the center. Anything
  that places a photo so has to settle on one monitor, as `core::PlaceTopCenterAt` does.
- **A hidden window has the scale of the monitor that most of it lies on, too.** Moved to a monitor
  of another scale, it gets `WM_DPICHANGED` from inside `SetWindowPos`, and takes another size: a
  size and a place that were reckoned before the move are both wrong then. So make a window on the
  monitor that it opens on, and give it room there: one made at a point near the edge between two
  monitors is mostly on the next one as soon as it has its size, and so is one that gets a size from
  a larger monitor, wherever it is made. `TopLevelWindow::InitTopLevel` has every window wait in the
  corner of the work area that it opens in, and `SdiWindow::CreateFrame` makes none larger than that
  area. A test of that needs no second monitor if it asks where the window has been until it is
  shown (`WindowsStayOnTheMonitorThatTheyOpenOnWhileTheyAreMade`,
  `CropBoardIsMadeOnTheMonitorThatItOpensOn`).
- **The origin of a monitor does not name it.** Making another monitor the primary one moves every
  origin, and the new primary one then lies where the old one did. Know a monitor by
  `MonitorBounds::device`, and look at its origin only when the name is not there.
- **The screen of several monitors is not a rectangle.** Asking whether the part of a photo beyond
  the left edge is on the screen, and then the part beyond the top, counts the corner twice, and
  moves a photo off the edge between two monitors that both show it. Ask about the whole photo
  after each move that you try, as `core::ShiftOntoScreen` does.
- **`UpdateLayeredWindow` on another monitor can deliver `WM_DPICHANGED` from inside the call.**
  `PhotoWindow` guards against that with `refreshing_`.
- **A session that nobody is connected to has one monitor, named `WinDisc`,** in place of all the
  real ones: after a Remote Desktop connection was closed without a sign-out, when `quser` shows
  the session as `Disc`. Agents often work then, so the tests have to pass then as well, and a
  report says which state the session was in. In 2026-12, in Windows Sandbox with one monitor (build 26100),
  `WinDisc` had the place, the size, the scale and the work area of the monitor before it, and no
  `WM_DISPLAYCHANGE` came, only `WM_WTSSESSION_CHANGE`. The connection came back with the monitor
  as `\\.\DISPLAY17` where it had been `\\.\DISPLAY1`, and with one `WM_DISPLAYCHANGE`: the name
  of a monitor lasts for one connection there. For 0.3 seconds the session was active and still
  had `WinDisc`. With two monitors, of 2560 x 1440 at 125% and of 1920 x 1080 at 100% on its
  left, `WinDisc` was one of 4480 x 1440 at 125% at (0, 0): as wide as both, with the scale of
  the primary one, and beginning at 0 where the left one had begun at -1920. So a place on the
  stand-in is no place on the monitors that come back.
  A test must not want the name of a display from every monitor, and the program
  must not take `WinDisc` for the monitor of a photo: started and closed then, it once moved the
  photos of a second monitor and wrote the name into the profile
  ([decision 0030](decisions/0030-photos-keep-their-monitors-while-nobody-is-connected.md)). A
  session that came back with a smaller screen had a window with a title moved onto it by
  Windows, but not one without (`WS_POPUP`), as a photo is.

### Icons, the taskbar and the notification area

- **`LoadIconMetric` follows the system scale,** which can differ from the scale of a window, and
  keeps the value it had when the program started. The tray icon and the icons of the windows,
  loaded that way, blurred after a change of the scale: the taskbar and the title bar only stretch
  the picture they were given. Load them with `LoadIconWithScaleDown` at `SM_CXSMICON` and
  `SM_CXICON` for the scale of the taskbar or of the window, as `TrayGlyph` and `WindowIcons` do.
- **`LoadIconWithScaleDown` can hand out a shared icon.** Where the system scale is 100%, it gives
  for 32 pixels, the `SM_CXICON` of that scale, the icon that `LoadIcon` shares: the same handle
  every time, which `DestroyIcon` reports as destroyed and leaves alone. Measured on 2026-12-08 on
  Windows 11 (build 26300), in Windows Sandbox at 100% and on a thread unaware of scales at 125%;
  at 125% itself no size came twice. The CI runner, at 100%, caught it, while the tests at 125%
  passed. `WindowIcons` copies what it loads with `CopyIcon`, so that every picture is its own.
  A test that needs the system at 100% can run on a thread made unaware with
  `SetThreadDpiAwarenessContext`.
- **`TaskbarCreated` does not mean that the icon is gone.** Explorer of Windows 10 sends it also
  after a change of the display scale, with every icon of the notification area still there:
  on 2026-12-08 the log on Windows 10 22H2 (build 19045) showed it about 1.2 seconds after each of
  three changes. Windows 11 build 26300 sent none in four. `NIM_ADD` then fails, and a program
  that takes that for a missing taskbar stops sending pictures, so its icon stays blurry. Try
  `NIM_MODIFY` first, and `NIM_ADD` only if that fails (`TrayIcon::Restore`).
- **The notification area can refuse an icon while the taskbar is there,** and nothing says when
  to try again. `Shell_NotifyIcon` asks Explorer and waits for its answer for seconds. A program
  that starts with Windows meets an Explorer that is busy, and is told that the icon was refused:
  [others](https://devblogs.microsoft.com/oldnewthing/20181213-00/?p=100475) describe it. The
  taskbar was there, so no `TaskbarCreated` follows, and the icon may have been added all the
  same, by an answer that came too late. So try again later, with `NIM_MODIFY` first, which finds
  such an icon, and send it `NIM_SETVERSION`, which it never got: without that it reports in the
  old way (`TrayIcon::Restore`). Before each try, ask the taskbar for an answer to `WM_NULL` within
  a few hundredths of a second (`win::TaskbarAnswers`): a try with a busy Explorer keeps the
  thread of the photos waiting. No Explorer of ours has refused an icon: the tests have a
  notification area of their own.
- **The taskbar fetches the icon of a button only when the window gets another picture.** On
  Windows 11 (build 26300), `WM_SETICON` with the handle that the window already has told the shell
  nothing; another handle, at once `HSHELL_REDRAW`; a hidden window, never. So to make the taskbar
  take the icon again, as after `TaskbarCreated`, give the window a newly loaded one. To see what
  the taskbar is told, make a window of a test the shell of a desktop of its own, with
  `SetShellWindow`, `SetTaskmanWindow` and `RegisterShellHookWindow`: without the first two, which
  user32 exports and does not document, no message comes (`test_window_icons.cpp`).
- **The taskbar asks a window that opens for its icon, and waits half a second.** Without an answer
  the button gets the icon of the window class, and if that has none, the one that Windows gives a
  program without an icon. The taskbar does not look into the program file then. It asks a
  second time in some openings, about 0.75 s after the window was asked for, and takes the
  icon then: in 4 of 10 openings of the Photo Manager on one day, and on another day in all
  but the first opening of each run of a probe, with one more that was not asked. So a class
  whose windows have a button needs an icon of its own, whatever `WM_SETICON` gives them
  (`WindowIcons::Give`). Measured on build 26100, see
  [what has been tried](tried.md#the-icon-on-the-button-of-the-taskbar).
  `tools/probe_in_sandbox.ps1 -Probe taskbar-icon` tries it, with a window of its own and with
  the program.
- **Explorer keeps old icons of a program file.** After changing the icon, call `SHChangeNotify`
  with `SHCNE_UPDATEITEM` for the file and then with `SHCNE_ASSOCCHANGED`.

## DWM, themes and contrast

### Capturing a window

- **Capturing a window on a hidden desktop:** `PrintWindow` with `PW_RENDERFULLCONTENT` gives the
  frame of Windows 11, and with 0 that of Windows 7. At times the client area comes out black, so
  wait for two equal captures in a row and drop those that are mostly black. A capture can also be
  from the middle of a painting: `PrintWindow` with `PW_RENDERFULLCONTENT` has the window paint
  itself anew first, then it waits about 35 ms for DWM, and up to one picture in a hundred was from
  the middle of that painting, with the light line under the menu bar not covered yet. Two equal
  pictures in a row do not rule that out: in 400 new windows it was wrong twice in a row once, and a
  test of that line failed so now and then in 2026-12. A test that needs such a picture looks again
  until it is right, and what the window itself has painted is read without a capture, as the next
  item says. Cut along `DWMWA_EXTENDED_FRAME_BOUNDS`. The outermost pixels are black. With
  `DWMWA_CAPTION_COLOR` set, so is the top row. The tool for the pictures of the help did all of
  this, until the program drew them itself
  ([decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md)):
  `tools/help_shots/stage.cpp` of the commit before, `c0190ad~1`, has the code. For a quick look use
  0 and keep only the client area.
- **What a message has painted on a frame is read from `GetWindowDC`,** as `OnTheWindow` of
  `test_photo_manager.cpp` does, at once after the message. `WM_PRINT` draws the frame anew and
  leaves out what the window painted over it, and `PrintWindow` with `PW_RENDERFULLCONTENT` has the
  window paint itself anew first: `WM_PAINT` came with `WM_NCPAINT` inside it, and a red row drawn
  into the window before was in none of 130 rounds of pictures. Its picture can also be from the
  middle of that painting, as "Capturing a window on a hidden desktop" above says. The test of the
  line under the menu bar that failed for that also could not see what `WM_NCACTIVATE` left. Only
  what DWM draws itself, such as the title bar of Windows 11, needs `PrintWindow` (`Composed`), in a
  test that looks again until it is right.
- **A window can lose its active frame while it is captured.** In a session that had just begun in
  Windows Sandbox, while a full build and the tests ran on the computer, the Photo Manager came
  out once in three runs with the gray title buttons of an inactive window, and its tiles as
  usual. The stage of the tool, which captured the windows then, checked `WS_ACTIVECAPTION` of
  `GetWindowInfo` before every capture, and sent `WM_NCACTIVATE` again if it was gone. A
  `WM_NCACTIVATE` with `FALSE`, posted after the first one, showed that the check worked:
  without it, every window with a frame came out inactive. One of five such runs coincided with a
  hang of the screen for about two minutes, which looked like one of DWM and passed when the owner
  pressed the power button. The logs of Windows showed nothing, so whether the run caused it is
  not known. The run before it gave a disabled label that was almost white, which did not come
  again.
- **Capturing the taskbar:** `PrintWindow` of the window `Shell_TrayWnd` with flag 2
  (`PW_RENDERFULLCONTENT`), after making the thread Per-Monitor V2 aware. It worked where copying
  from the screen failed.
- **Capturing a menu:** a timer runs inside its modal loop. Message 0x01E5 selects an item, and
  `MF_HILITE` shows whether it worked. Use `PrintWindow` with 0, then `EndMenu`
  (`tools/help_shots/scenes.cpp` of the commit before decision 0116, `c0190ad~1`).

### What a captured picture depends on

- **A picture of a real menu is right only in a session that was signed in at its scale.** The
  pictures of the help were captured from real menus until the program drew them itself, with
  the rows that Windows 11 has in a session that began at each scale (`core/window_look.cpp`).
  After a change of scale without signing out, menus were captured twice with too little room
  around their lines:
  at 200%, in a session that began at 125%, a line was 40 px high and not 44, and the menu 12 px
  narrower. The theme of such a session has no pictures for the new scale. Its check mark of a
  menu, `MENU_POPUPCHECK` from `OpenThemeDataForDpi` with 192, was 25 px there, as for 150%, and
  32 px after signing in at 200%. The numbers fit a line that is as high as that mark with
  12 px around it, or as its text of 32 px with 8 px, whichever is more: nothing else was
  measured. The selected tiles of the Photo Manager differed
  between the two sessions as well, by three steps of a color at most, which nobody sees: its
  four pictures were left as they were. The pictures of all the other windows were the same,
  byte for byte. `AppliedDPI` in the registry does not tell the sessions apart. To measure a
  real menu, or to take a picture of one, begin a session at its scale in Windows Sandbox, as
  `tools/shots_in_sandbox.ps1` does
  ([decision 0024](decisions/0024-the-pictures-of-the-help-are-made-in-windows-sandbox.md)).
- **The picture of the Crop Board depends on the clipboard.** Its button Paste is enabled while the
  clipboard has a picture (`ClipboardHasBitmap`), and its icon is in color then. Windows Sandbox
  shares no clipboard with the computer, so the pictures made there have the button gray, as long as
  nothing is redirected to the session of Remote Desktop there: with the clipboard shared, a picture
  that the owner had copied made Paste available on the Crop Board, and two pictures of the help
  came out otherwise. Two sets of pictures that are made on the desktop to be compared, as before
  and after a change of the colors, have to be made one right after the other: 16 of 17 were the
  same, byte for byte, and the one of the Crop Board differed in that button alone, until both sets
  were made again. Some hours apart, six of 27 pictures of the same code differed by one level in
  the letters that Windows smooths in a menu and in a list. For the older code, check it out into a
  folder of its own with `git worktree add` and build it there, so that both tools are at hand.

### Pictures of windows that are never shown

- **A window that is never shown draws itself into a picture, all but its title bar.**
  `WM_PRINT` with `PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND | PRF_CHILDREN` gave the client
  area, the controls and the menu bar of every window of the program pixel for pixel as the
  screen of a hidden desktop had them, at 125%, with nothing on the screen for a moment
  (`ui/window_picture.cpp`). What it does not give:
  - **The title bar of Windows 11.** It is drawn by DWM, for a window on the screen. The
    classes of UxTheme that sound like it are no help: `Window` has the caption and the buttons
    of Windows 7, and `DWMWindow` almost nothing. `DwmGetWindowAttribute` with
    `DWMWA_CAPTION_BUTTON_BOUNDS` answers for a hidden window too, with numbers that do not fit
    it. The program draws the bar from numbers measured on real windows (`core/window_look`).
  - **A menu.** The window of a menu (`#32768`) lives only inside the loop of `TrackPopupMenu`.
    Outside it every message goes to `DefWindowProc`, and one that was made hidden had a size
    of 0 by 0. The program draws its menus for a picture itself (`ui/menu_picture.cpp`).
  - **The first layout.** A window gets its first `WM_SIZE` when it is shown. One that never
    is had a status bar of one pixel: `SdiWindow` lays its bars out by itself then.
  - **The light line under a dark menu bar,** which the program covers when the window is
    painted, comes back in the picture: `WM_PRINT` is another path. And with a contrast theme
    Windows writes the names of the menu bar gray for it, as of a window that is not the
    active one, whatever `WM_NCACTIVATE` said before. Both are put right for the picture.
- **`WM_PRINT` with `PRF_CHILDREN` prints the highest control first.** One that lies on another, as
  the search field of the help lies on a toolbar, is then under it in the picture.
  `win::FirstPicture` prints the controls itself, from the lowest one on.
- **`WM_PRINT` without `PRF_NONCLIENT` puts the controls at other places than the window:** the
  client area begins in the corner of the picture then, and the controls are as far from it as from
  the corner of the whole window. All tests but the eye missed it in 2026-12. Now one compares the
  picture of a window with what the window prints.
- **A window taller than the screen** needs a larger `ptMaxTrackSize` after the window's own handler
  of `WM_GETMINMAXINFO` (`AllowAnySize` in `ui/window_picture.cpp`).
- **Nothing may get the focus in a window that is not shown.** The first `SetFocus` in a hidden
  window, on a thread other than the one whose window the user worked in, took the foreground
  from that window for 0.1 to 0.2 s, in each of three runs in Windows Sandbox at 150%: it lost
  its active title, the keyboard and the mouse capture. The process had the last input, so
  Windows let it. Without any activation or focus, three runs at 200% changed nothing in 567
  to 595 looks at the foreground each. A window that is kept hidden only notes the control that would
  have the keyboard, and the controls ask `HasKeyboard`, not `GetFocus`, when they draw
  (`ui/toolkit/keyboard`).
- **Windows begins the title of a window by the strokes of its first letter, not by the
  origin of the text.** The strokes begin in the same column of pixels whatever the letter: a
  "P", which has two pixels of room before its stem at 175%, begins a pixel earlier than a "C"
  with one. For DirectWrite, which puts a text by its origin, the origin is that column plus
  the left overhang of the laid out text (`IDWriteTextLayout::GetOverhangMetrics`, below zero
  for room), rounded up to a whole pixel (`render/title_bar.cpp`). Measure the column on a
  title whose first letter fills it: at 175% the "C" of "Crop Board" has 0.96 pixels of room,
  its first column is a twentieth of a stroke, and a picture shows the title one pixel later.
  With that number three of five titles came out a pixel to the right. "Settings" showed the
  right one, and a small program that printed the overhangs of all five at the eight sizes
  showed why.
- **Windows 10 has no Segoe Fluent Icons.** Its font of symbols is Segoe MDL2 Assets, with the
  same symbols under the same numbers. GDI+ says nothing about a font that is not there and
  writes with another one, in which a symbol is the narrow box of a missing letter. Ask
  `Gdiplus::FontFamily::IsAvailable` first, as `SymbolFont` in `ui/help_scenes.cpp` does.

### Contrast themes

- **To see a contrast theme without switching it on for everyone,** replace `GetSysColor`,
  `GetSysColorBrush` and `SystemParametersInfoW` (for `SPI_GETHIGHCONTRAST`) in the import table of
  a test tool. Keep the address of the real function and call that one, or the replacement calls
  itself. The controls of Windows keep the real theme. In a test, `SPI_GETHIGHCONTRAST` alone is
  enough for what the program does differently (`ContrastTheme` in
  `tests/integration/contrast_theme.hpp`).
- **A contrast theme can be light,** as "High Contrast White" of Windows 10 and "Desert" of
  Windows 11 are. Choose a drawing for a dark or a light ground by the color of the ground
  (`win::IsLightColor`), not by whether a contrast theme is on: the white icon of the program
  could not be seen on the white taskbar of a picture of the help. And ask a control for its
  color, not a pixel of it: with a contrast theme Windows 10 marks a selected item of a list up
  to its edges.
- **A pretended contrast theme shows where things are, not how well they are seen.** A real one
  fills a selected item of a list with its highlight, and the color of the text can be close to
  that: in "Desert" it is 32, 32, 32 on 144, 57, 9, and in "Night sky" 255, 238, 50 on
  214, 180, 253. For a mark over a selection, take the one of the theme's colors that stands out
  more from the highlight (`core::ClearerInkOn`).
- **Darkening a color does nothing on black.** Use `core::ShadeApart`, not `core::Shade`.
- **A disabled toolbar icon can vanish on black.** In a contrast theme, and only there, the toolbar
  gets a list of silhouettes. Any other time it grays its icons itself.

### The mode of Windows and its accent color

- **Windows announces a new accent color several times:** `WM_SETTINGCHANGE` with
  `ImmersiveColorSet` and `WM_DWMCOLORIZATIONCOLORCHANGED`. It tells of a change of its mode as of
  its accent color: `WM_SETTINGCHANGE` with `ImmersiveColorSet`, several times. `Application` waits
  250 ms after the last one, then takes the accent color, reads `AppsUseLightTheme`
  (`win::AppsAreDark`) and gives the palette the mode. Reading the accent color needs COM, or
  `RoActivateInstance` fails with `CO_E_NOTINITIALIZED`. If the main thread is in an STA, it works
  on any thread. A program that is started to be looked at names its palette with `--theme=`, or it
  looks as the Windows of whoever runs it.
- **The taskbar follows `SystemUsesLightTheme`,** not `AppsUseLightTheme`. The two can differ.
- **The dialog for files follows the mode of Windows,** not the program: dark while the
  applications of Windows are dark, also for a program that asks for nothing. A message box of
  Windows is light in either mode, so the program shows none: a message that has to wait for
  its answer is one of its own windows
  ([decision 0114](decisions/0114-a-message-of-the-program-can-wait-for-its-answer.md)).
- **Windows 10 draws the title bar of the active window anew only with `WM_NCACTIVATE`.** After a
  change of `DWMWA_USE_IMMERSIVE_DARK_MODE` it keeps its color, and neither `SWP_FRAMECHANGED` nor
  `RDW_FRAME` helps, until another window comes to the front. `win::UseDarkTitleBar` hands
  `DefWindowProc` the message with `FALSE` and then `TRUE`. When every window is told of a new mode,
  something of Windows draws the frames anew too, at times after the program has changed its own,
  and the fault does not show. To see it, tell only the window `PolarPins.Main`.
- **A menu keeps the look it had when the first window was made.** Number 135 of `uxtheme.dll`
  alone changes the menus only before that. Later it needs number 136 after it
  (`win::UseDarkMenus`).

### The dark palette

- **The system colors stay light in the dark mode of Windows.** `COLOR_WINDOW`,
  `COLOR_WINDOWTEXT`, `COLOR_GRAYTEXT` and `COLOR_BTNTEXT` are what they are in the light mode,
  and Windows answers `WM_CTLCOLOREDIT` and `WM_CTLCOLORLISTBOX` with them. In the dark palette
  a control takes `field`, `fieldText` and `chrome::GrayText` instead, and `DialogWindow`
  answers the two messages itself.
- **A toolbar writes the text of its buttons in `COLOR_BTNTEXT`.** It takes another color from
  `clrText` when `CDDS_ITEMPREPAINT` is answered with `TBCDRF_USECDCOLORS` too. The text of a
  disabled button it writes in the shadow color whatever it is told: that one is drawn over, as "A
  toolbar draws the text of a disabled button" under [Toolbars and labels](#toolbars-and-labels)
  says.
- **A list view keeps the colors it was given** when the colors of Windows change. The Photo
  Manager gives its list those of the palette again in `OnPaletteChanged`.
- **A tone of the bars does not show on a sheet in the dark palette.** `hover` is 49 and a sheet
  43. A control that lies on a sheet as well as on the bars lays the ink over what is behind it,
  as the plain button does.
- **`DarkMode_Explorer` gives a progress bar a white bar.** `DarkMode_DarkTheme` has a proper
  one, on the builds of Windows 11 that have that class. The progress window draws the bar
  itself in the dark palette, in the place of the control's `WM_PAINT`, and leaves the counting
  to the control.
- **A tree is told to go back to the colors of Windows with -1,** for `TreeView_SetBkColor` and
  `TreeView_SetTextColor`, and answers with -1 while it has them.
- **`render` cannot ask the palette,** which is in `ui`. The page of the help is told that its
  window is dark, as it is told of a contrast theme.
- **A palette made by hand in a test has no colors but those it is given.** The disc of a thumb
  is `thumb`, the dot of a handle `handle`, and both are black in a `Palette{}`.

### A box with a field and a list

- **The dark theme of Windows for a box with a field and a list has a bright frame.**
  `DarkMode_CFD`, the theme of the dialog for files, draws it at 155 around a band of 56, where
  the bars are 32 and a field 25, and with square corners. `DarkMode_Explorer` has nothing for
  such a box. `StyleComboBoxWithField` draws the box, as a text field with an arrow, in the
  light palette too. Its list is a window of its own and takes `DarkMode_Explorer` for its
  scroll bar.
  The colors of the letters and of the list come from the answers of its parent to
  `WM_CTLCOLOREDIT` and `WM_CTLCOLORLISTBOX`.
- **The field of such a box does not tell the box with `EN_KILLFOCUS` that it has lost the
  keyboard.** It does send `EN_SETFOCUS`, and for the loss a message of Windows' own, number
  0x0167 on build 26300, which has no name. Watch `WM_SETFOCUS` and `WM_KILLFOCUS` of the field
  itself.
- **A box does not keep out of its field when it paints.** It has no `WS_CLIPCHILDREN`: whoever
  paints the box in its place takes the field out of the clipping first, or paints over the
  text, which stays gone until the field draws itself again.
- **What takes a press for the list of such a box is `rcButton` of `GetComboBoxInfo`.** At 125%
  it is 19 pixels wide and begins four pixels right of the field. A button drawn there is as
  large as that, at the whole height of the box: one drawn close around the chevron looked too
  small to the owner.
- **Such a box hears of the pointer only around its field,** which is a window of its own: over
  the frame, the gap before the arrow and the arrow. Marked as a whole, it lit its arrow up over
  the frame and not over the text. A press on the frame or in the gap gives the keyboard to the
  field and opens no list. `TrackHover` with `HoverPart::Arrow` marks it only over the arrow.

### The menu bar and the line under it

- **`MENUINFO.hbrBack` is ignored** by a themed menu bar. See
  [decision 0007](decisions/0007-own-chrome-and-controls.md).
- **Windows draws a line under a menu bar,** in the row above the client area, in the color of a
  light menu. No message asks a window to draw it. `SdiWindow` paints over it after
  `WM_NCPAINT` and `WM_NCACTIVATE` have been handled. It looks for the line in other rows only when
  the window has another display scale than the program was started at, for that means to read pixels
  of the window (see [When Windows paints](#when-windows-paints)).
- **On Windows 10 that line can be a row higher or lower.** It depends on the display scale at
  which the program was started (`GetDpiForSystem`) and on that of the window: seen from the first
  row of the client area it is at -1 while the two are the same, at -2 from 125% to 175% and from
  225% to 150%, and at 0 from 125% to 200%, from 150% to 200% and from 150% to 125%. At 0 it lies
  on the client area: painting the window hides it, and the next `WM_NCACTIVATE` brings it back.
  The row at -1 is then not drawn at all, and shows what was there before, in a picture black. The
  line can end a pixel before the edges of the window, so it is not to be looked for in the last
  column, and the light ground of the menu bar two pixels beyond the bar that Windows names. A
  window on a second monitor with another scale is such a case, too. To see it, start the program
  at one scale and change the scale while it runs: a program that was started at the new scale
  shows nothing. `StrayFrameLine` of the tests draws the line at another row.

## GDI+ and WIC

### Drawing with GDI+

- **GDI+ draws one thing at a time in a process.** More threads that draw take the same total time.
- **`DrawImage` leaves ragged edges when it is turned.** Bring the picture to its size in a bitmap
  first, then fill a shape with a `TextureBrush` and antialiasing (`confirm_delete_window.cpp`).
- **The topmost pixel of an antialiased circle is covered only to about 75%.** Do not expect an
  exact color at the edge of a shape.
- **A shadow has to fall down the screen, not down the photo.** Reset the transform and turn the
  position yourself, as `DrawGrip` does.
- **Two thin lines side by side are gone where one pixel holds both.** The edge of a frame is a
  dark line with a light one inside it, each half a logical pixel wide. At 100%, with the frame on
  whole pixels, one pixel held both, and they mixed into the color of the frame. Half a pixel
  aside, both showed. Whatever moved an upright photo by half a pixel, such as one more step of
  its shadow, made the edge come and go. Put the line between the two on whole pixels, not the
  shape that they surround (`OnWholePixels` in `photo_layout.cpp`).
- **GDI+ smooths a row of pixels more coarsely than a column.** A line that covered 0.625 of its
  pixels, at 125%, came out as three quarters at the top edge of a rectangle, as a half at the
  bottom edge, and as five eighths at the left and the right one. Do not expect the same level on
  every side.
- **A `LinearGradientBrush` starts again where it ends.** A shape that ends exactly there gets a
  line of pixels at its edge in the color of the other end. Let the brush reach a little beyond
  both ends, with the first and the last color repeated (`Gradient` in `welcome_pictures.cpp`).
- **A bitmap that `DrawImage` stretches fades out along its edges,** because the smoothing mixes
  the outer pixels with nothing. `ImageAttributes::SetWrapMode(WrapModeTileFlipXY)` mirrors them
  instead. `SoftLayer` in `welcome_pictures.cpp` needs it: a soft shape is drawn into a bitmap a
  few times smaller than the picture, blurred with `core::BlurPixels` and stretched over it.

### Pictures, their files and their memory

- **WIC goes by the first bytes of a file, not by its name,** and a picture of a profile can
  have any extension or none: the window for adding pictures has "All files", and a picture
  keeps the extension of the file that it was added from. So the extension is no way to tell a
  picture from another file. In 2026-12 the advice was to count a photo of a backup as lost if
  its picture had an extension that the program does not list, and that would have lost every
  photo added so
  ([decision 0050](decisions/0050-a-restored-picture-keeps-only-the-extension-of-a-picture.md)).
- **WIC reads a damaged picture without an error.** In 2026-12 a PNG and a JPEG that were cut to
  a half, to a tenth, or had 4,000 other bytes in their middle were decoded at their full size,
  with the rest of the picture missing, and the PNG even with only its first 200 bytes. Only a
  JPEG that ended before its pixels began was refused. A test that wants an error from the
  decoder needs such a file (`JpegThatEndsBeforeItsPixelsCannotBeRead`).
- **A picture that one thread has open cannot be replaced.** `MoveFileEx` then fails. That is why a
  picture change runs alone.
- **A stream of WIC opens its file itself and gives no handle to it.** So a file that an encoder
  has written can be flushed to disk only after WIC has let go of it, through a handle of one's
  own (`win::MoveFileOnceOnDisk`). `IStream::Commit` of that stream returns `S_OK`, and nothing
  says whether it flushes. `CopyFileW` does not flush either. A file that is renamed without
  that can come out of a power failure with its new name and nothing in it: Windows keeps what
  is written in memory for some seconds, and writes the name down on its own.
- **WIC and GDI count the bytes of a picture in 32 bits.** `CopyPixels` and `WritePixels` take
  the size of the memory as a `UINT`, and the header of a bitmap has a `DWORD` for it. Four bytes
  for each of 2^30 pixels are 2^32, which is 0 in 32 bits: for a picture of 32768 by 32768
  pixels the program first asked for 4 GB and filled them with zeros, and WIC then refused the
  size. Count in 64 bits and refuse before anything is asked for (`core::BytesOfRows`).
- **A vector that is made larger fills the new part with zeros,** so the memory of a whole
  picture is not only asked for but touched, before a single pixel is read.
- **The memory of a picture is held more than once while it is changed:** as it is read, as it is
  turned by what the camera wrote, as it is cut, as it is turned by the user, and as the format
  wants it when it is saved. Each of these can be refused when the one before was not, so
  catching the first refusal alone, as `ImageCodec::Decode` once did, covers the least likely
  case of a picture that is only a little too large.

### The letters of a caption

- **GDI+ text knows no color fonts.** `GraphicsPath::AddString` drew the sign that asks for a
  colored emoji (U+FE0F) as a box, and an emoji beyond the first 65,536 code points as a box, as
  it takes no other font for it. Captions are laid out by DirectWrite for that, see
  [decision 0037](decisions/0037-captions-are-laid-out-by-directwrite.md).
- **DirectWrite and GDI may take different faces for the same font.** For "Segoe UI Light" in
  bold, GDI thickens the light face. DirectWrite knows that face as a weight of the family Segoe
  UI, and a text format that asks for that family in bold takes its real bold face.
  `IDWriteGdiInterop::CreateFontFromLOGFONT` gives the face of GDI with its simulations, and
  `render/caption_outline.cpp` draws the plain face's runs with it. DirectWrite also leaves an
  accent that follows its letter as a sign of its own, which GDI+ put together with the letter:
  compose the text first (`NormalizeString`).
- **GDI+ sets letters 3% further apart than the font.** Its usual `StringFormat` multiplies every
  advance by 1.03, also in `AddString`, and in a line from right to left the room goes to the
  right of each letter. Its typographic format (`StringFormat::GenericTypographic`) adds nothing:
  its letters stand where DirectWrite and a browser put them, kerning included. In both formats
  GDI+ centers an underline and a line through on the place that the font gives, where
  DirectWrite starts the line there. The outlines of the letters are the same in GDI+ and
  DirectWrite. With the room and the lines of GDI+, DirectWrite gave the same pixels, which a
  bench found by filling both outlines at 500 pixels high. Two drawings of a text that look a
  little different may differ only in where the stems fall on the pixels: a stem on one column of
  pixels looks blacker than one across two. Compare the letters one by one and the sum of the
  darkness before you look for another cause.
- **That room is a share of each letter's width, and the eye finds it.** A wide letter gets more
  of it than a narrow one, and the gaps between the ink of the letters grow by far more than 3%,
  some by a fifth. The captions had it for a day and looked a little unnatural to the owner, see
  [decision 0039](decisions/0039-the-letters-of-a-caption-stand-where-its-font-puts-them.md). To
  see where a font puts its letters, lay the text out with DirectWrite and read the advances of
  the glyph runs, and compare them with the widths of the glyphs alone: what differs is kerning.
  A browser tells the same without a program: a page that measures each letter with
  `Range.getBoundingClientRect`, at a font size of 1000 px, read with
  `msedge --headless=new --dump-dom` and a `--user-data-dir` of its own, as
  [A browser without a window](#a-browser-without-a-window) says.

## The help and its pages

### Pages, texts and translations

- **A page can have only what `core::ReadHelpPage` knows.**
  `HelpPagesAreReadByTheProgramWithoutAProblem` names the line of a tag, an attribute or a class
  that the reader does not know, of a `<` or an `&` that is written as itself, and of a block
  that is not closed. For something new in a page, teach the reader first, then the code that
  draws: [decision 0083](decisions/0083-the-program-reads-the-pages-of-its-help-itself.md).
- **The pages of all languages have the same blocks,** with as many keys, bold words and links
  in each: `HelpPagesHaveTheSameBlocksInEveryLanguage`. The window counts on it: a reader who
  changes the language stays at the same block of the other page.
- **A name of the interface that the English page gets wrong was passed over,** because the test
  that compares the names skips what is no text of the program. When the option "Allow dropping
  photos on the desktop" got that name, one of the places where the page names it kept the old
  one, "Allow dropping photos to desktop". `EnglishHelpQuotesTheInterfaceAndLittleElse`
  now takes whatever the page has in quotation marks or in bold for a text of the interface or
  for one of the few other things that it lists. Add to that list when the page quotes
  something new.
- **Read the decisions before you change a word of a translation.** In 2026-12 a model read each
  language again, and eleven models that knew nothing of each other asked for the same change:
  the word that Windows has for its settings as the name of the Settings window.
  [Decision 0062](decisions/0062-the-window-of-the-settings-is-called-settings-in-english.md) had
  left exactly that to a speaker of each language. The edits went in and out again, and in once
  more when the owner had chosen them, and the pictures were made three times. A review finds
  what reads wrong, not what was chosen:
  [decision 0103](decisions/0103-a-model-read-the-texts-of-every-language-again.md) lists the
  words that are a choice.
- **Change the texts of many pages with a list of edits and a script,** not by hand: for each
  edit the old text, which has to stand exactly once in its file, and the new one. The script
  reads and writes bytes, so the signature and the line ends stay
  ([Shell and encoding](#shell-and-encoding)), and the list can be read, taken in part and
  applied again. After a rename, look for the other name of the same option: one has a longer
  name in the Settings window and a shorter one in a menu, and the page uses each in its place.

### The layout of a page

- **A wide pane is no reason to spread the page.** For a day a wide pane had the text at its left
  and the pictures on the desktop at its right. A short topic beside a tall picture left a gap
  in the text, and the reader of a maximized window looked to the left all the time. A mock-up
  of one screen shows neither. The text is in the middle now, with the pictures in it: see
  [decision 0025](decisions/0025-the-text-of-the-help-stays-in-the-middle.md). Before the owner
  chooses a layout, show it scrolled through a short topic and a long one, at the size of the
  owner's screen.
- **The lines of a page depend on the fonts of the computer.** Segoe UI Variable is not on
  Windows 10, and `render::HelpPageView` takes what there is. So the tests ask nothing that a
  font decides, such as where a line breaks or how high a text is: they ask the view where a
  thing is, and then the pane to be there. Whether a page looks as the browser showed it was
  compared with headless Edge, outside the tests, while the page still had its style sheet: it
  gave the place of every block (`getBoundingClientRect`), and the view gave the same.
- **The pane lays its page out before it has its size,** for a width of one pixel when its
  scroll bar does not fit at that scale, and keeps the place of that layout. Above the first
  block a place was a part of the height of that block, and the room there is 20 px in a
  narrow pane and 30 px in a wide one: at 100% every pane opened 10 px down. The tests had
  only run at 125%, CI found it. A place above the first block is now a part of the room
  there. Run the tests of a new window at 100% as well (`tools/tests_in_sandbox.ps1 -Scale
  100`), and with another `-Build` while a copy of the program from `build` is running.
- **The browser counted in 64ths of a pixel and dropped the rest.** A line of 14 px times 1.55
  was 21.6875 px high for it, not 21.7. Over the 450 lines of a page that was 5 px. The numbers
  of `core/help_look` are those of the style sheet that the pages had, so they are cut the same
  way.

### Letters and drawings by DirectWrite and Direct2D

- **A space of zero width goes before the space, not after it.** It lets a line break where
  DirectWrite would not, as between `”` and `(`. After the space, the space is no longer at the
  end of its line and takes room there: one word then went to the next line that the browser
  had kept.
- **DirectWrite counts the space at the end of a line into the box of what stands there.** A
  link that went on in the next line was underlined under that space as well.
  `HelpPageView::PiecesOf` takes it off.
- **The gray smoothing of Direct2D has few shades.** With
  `D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE` the edge of a letter had 17 shades, and at 200% only 5:
  the owner saw steps along the letters there, and at 125% edges that looked unusual. The
  rendering mode, the grid fit, the contrast and the gamma change nothing of it. ClearType with
  a level of color of zero (`CreateCustomRenderingParams`, and
  `D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE`) draws gray letters in more than a hundred shades, as
  dark as headless Edge has the same text, and as fast. `DWRITE_PIXEL_GEOMETRY_FLAT` does not
  do that: Direct2D still gave the letters their colors. Direct2D drops ClearType inside a
  layer (`PushLayer`), so no text of the page is drawn in one.
- **Compare smoothed letters by their shades, not by eye.** A picture enlarged five times shows
  steps in any text. What told the page from the browser was a count: of the pixels of three
  lines of text, how many have each tenth of the ink, and how many shades there are at all. The
  letters of the browser had a smooth row of tenths, and the page had nothing in six of the ten
  at 200%.
- **Direct2D draws an SVG drawing as large as its root says, not as large as its target.** With
  a `width` and a `height` on the root, a drawing of 16 units stays 16 pixels wide in a picture
  of 32. With a `viewBox` alone it fills the size that `CreateSvgDocument` is given: the
  drawings of the toolbar icons have no size for that. What Direct2D does not know, such as
  text, filters, masks and style sheets, it leaves out without a word: look at a drawing as
  Direct2D draws it (`out/toolbar-icons/preview.png`), not only in a browser.
- **The first SVG drawing of Direct2D costs a process time and memory.** Measured on
  2026-12-25, when the program drew its toolbar icons itself for a day: the first drawing in a
  process 13 to 15 ms, and 45 ms in Windows Sandbox, the first of every later factory 4 ms, and
  each drawing after that 0.3 to 1 ms. A list of five icons took 7 ms, where decoding five
  small PNG files takes 0.2 to 0.35 ms. The first drawing also brings `D3D10Warp.dll`,
  `d3d11.dll`, `dxgi.dll` and `XmlLite.dll` into the process, for any target, also a bitmap of
  WIC: in a program that did nothing else, 6 MB more of private memory while the factory lived
  and 3 MB after it was gone. The Photo Manager opened that much later, and a smoke test that
  wants it open before the restored photos are loaded failed in Windows Sandbox. So a tool
  draws the icons before the build, and the program reads frames
  ([decision 0115](decisions/0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)).

### The pictures of a page

- **Windows reads no WebP file unless a program of the Store is there.** The codec is not a
  part of Windows: on the computers that the program was made on it was there, and in Windows
  Sandbox WIC opened none of the pictures (`0x88982F8B`). Every Windows reads PNG, JPEG XR and
  JPEG files, and those are what the help has: its logo, its wallpaper and the photos in its
  pictures. The tests run in Windows Sandbox, and `WindowsReadsEveryPictureOfTheHelp` decodes
  each one there.
- **Keep the form `<img src="scene:NAME" width="W" height="H"`.** The script that has the
  program draw its pictures into files finds the tag by it, and sets the sizes there.
  `kTaskbar` and `kDarkTaskbar` in `src/render/help_page_view.cpp` are the colors of the
  taskbar that `src/ui/help_scenes.cpp` draws, light (238, 243, 250) and dark (42, 49, 73), and
  `kTaskbarHeight` its height in the picture of the menu of the icon: the page goes on with the
  taskbar at both sides of that picture. Change them together.
- **The taskbar beside a picture is measured from the last row of the picture,** not from the
  bottom of its box, and in whole pixels of the screen (`HelpPageView::TaskbarIn`). The picture
  ends with its taskbar, so the two begin in the same row at every scale. Measured from the box,
  49 logical pixels up, it was a part of a pixel off at 125%, 175% and 225%.
- **A picture that the program draws has a size in whole logical pixels,** at any scale
  (`core::TrimmedToLogicalPixels`). At 125% a window of 836 pixels would be 668.8 logical ones,
  and the page under it would lie between the pixels of the screen. The rows and columns of
  nothing that make the size whole are added above and to the left, never below: the picture of
  the menu of the icon ends with the taskbar, and with up to four rows of nothing under it at
  125%, six at 175% and eight at 225%, its taskbar began that much above the one beside it. The
  sizes that a page says are those at 200%, so at another scale most pictures come out a pixel
  or two larger or smaller, and the pane lays the page out once more before it paints:
  `SettleScenes`. A test that wants a page to keep its height gives it pictures of sizes that
  can be divided by 4.
- **The wallpaper and the logo of the help are pictures of two drawings.** The program reads no
  SVG file. After a change of `site/pictures/wallpaper.svg` or of
  `resources/icons/app/app-48.svg`, run `tools/make_help_ground.py`: nothing else notices.
- **A headless Edge window is never narrower than 500 px.** `tools/make_help_ground.py` cuts the
  logo out of a wider page. Give Edge its own `--user-data-dir`, as
  [A browser without a window](#a-browser-without-a-window) says, and the scale with
  `--force-device-scale-factor`.
- **Whatever is kept by its size is kept once for every size.** The view kept each decoded
  picture under its block and its width. A pane that is narrower than a picture shows it as
  wide as its room, so every step of a drag of the frame left another picture of some
  megabytes, until the help closed. It keeps one for each block now, the last that it drew.

### The thread of the help

- **What the UI thread asks of the help can come at any moment of the help thread.** A topic
  that was asked for after the thread had taken the first one, and before `HelpHost` knew the
  window, stayed where it was put: the open window was not told, and the thread found the topic
  when the window had closed and opened the help again. The real program on a hidden desktop,
  where a window on a new thread can take two seconds to show, still lost a request made 1.9 s
  after the frame was there. When one thread takes what another one leaves for it, go through
  every place where the first can be at that time, and decide for each where the thing goes.
- **`HelpHost` says that the help has closed before the window is gone.** It posts its message
  while the `HelpWindow` still lives, so `IsWindow` just after the message may still say yes. A
  test waits for the window to go.

### Speed and memory of the help

- **On the hidden desktop of a probe, the help takes two seconds longer to be there from its
  second opening on:** 2.2 s where the first takes 0.2 s, in Windows Sandbox since 2026-12-26.
  So a time of opening that is measured there says little after the first one, and 300
  openings take 14 minutes. Nobody knows yet what the program waits for, or whether a desktop
  that somebody sees has the wait: see
  [what was tried](tried.md#the-probes-of-the-touches-and-of-the-help-kept-as-tools).
- **A picture of the help costs its making when it is first shown, and the page stands still
  that long.** As files, in 2026-12, the six PNG pictures of a page took 0.4 to 2.7 ms each,
  the seven JPEG XR ones 8 to 41 ms, and the wallpaper 100 ms at any size. Drawn by the
  program, a menu takes 3 ms and a window 40 to 60 ms. A page that scrolls draws a picture
  every 10 ms, so each of them was a picture that came late, and the owner saw that twice: with
  a finger on a touch screen, and with the wheel once the program drew the pictures. Getting
  them ready on the thread of the page while it rests (`HelpPageView::ReadyAPicture`, by a
  timer of the pane) helped only a reader who stops now and then: a wheel that is turned on and
  on leaves the timer no turn. And the thread answers nothing while it makes one, also when
  the page rests. So the pictures near the pane are made on a thread of their own
  (`render::HelpPicturesAhead`), while the page moves too, and the view only takes what is
  made: when the pane shows it, and by the timer while the page rests, since a picture of
  another size than the page gave it has the page laid out again. What was found on the way:
  - The wallpaper at the size in which it lies under a picture counts as well: it was still
    115 ms in the middle of a scroll when only the pictures were ready.
  - What is made first matters. The wallpaper takes longer than any picture, so a reader who
    turned the wheel at once came to the second picture while the thread was still busy with
    the wallpaper under the first. The pictures come first now, and under a picture a page on
    its way has the wallpaper from another of its sizes until its own is made
    (`ShowsAStandIn`). Only under a picture, and only on the way: behind the page nobody would
    ever replace it, and a page that rests would show the change.
  - A window is made on the desktop of its thread, and a new thread is not on the desktop of a test:
    see "A thread that the code under test starts is not on that desktop" under [Exceptions and
    other threads on a hidden desktop](#exceptions-and-other-threads-on-a-hidden-desktop). So the
    thread moves itself (`SetThreadDesktop`) before it makes anything.
  - What such a thread draws from must be its own. It gets a function with a copy of the
    setting of the pictures, and another function when the setting changes: the one that the
    thread of the help had, which read a member of the help window, would have been read and
    written at once.
- **How long the page stands still while it scrolls is asked from another program.** A probe,
  `tools/probes/help_scroll/main.cpp`, sent the pane `WM_NULL` every few milliseconds while it
  turned the wheel: "To see how long the thread
  of a window stands still" under [Speed in a test](#speed-in-a-test) says how, and what it found
  besides the pictures.
- **Draw the page before the window is shown.** The first drawing of a page takes 120 ms, 100
  of them for the wallpaper of 3200 by 2000 pixels, whatever size it is decoded to. Left to the
  first paint, that was while Windows let the window appear: the owner saw the frame, the
  contents and an empty pane come up. `HelpWindow::Open` has the pane draw into its bitmap
  first (`HelpPane::DrawAhead`), at the size that the pane is going to have. For a window that
  opens maximized that is not the size it has while it is hidden, so the window works it out
  from the work area. A test that paints after `Open` sees nothing of this: it asks what the
  pane has drawn before anything was painted (`HelpWindowHasItsPageDrawnWhenItAppears`).
- **What the help leaves at each opening is kept by Windows, about a kilobyte.** The owner saw
  the memory grow while he opened and closed the help. Done 300 times in Windows Sandbox in
  2026-12, by what is now `tools/probes/help_leak/main.cpp`, the program kept its 225 handles,
  30 GDI and 13 USER objects, and had 3 MB of its own memory before the help, 10.5 after the
  first opening, about 25 after the 30th and 27 after the 300th: the heap keeps what the
  pictures and fonts took. Of the blocks of the heaps that
  were asked for after 30 openings, 90 KB were still there 100 openings later, and as much for
  a bare window of Win32 with a menu and a field, on a thread of its own each time. MSCTF keeps
  about 940 bytes for every new thread that gets the keyboard
  (`ShellHandwriting::StaticPerThreadStore`), and UxTheme 24 for every window with a menu bar.
  One thread for all the help windows would save the first: the owner chose to leave it. UMDH
  collected no stacks in the sandbox. A probe that put its own functions in the place of
  `RtlAllocateHeap`, `RtlFreeHeap` and `RtlReAllocateHeap` in the import tables of all the
  modules found them.

### Screen readers and UI Automation

- **A test can be a client of UI Automation in its own process.** From another thread, which
  has moved to the same hidden desktop, it reads the page through the window of the pane, while
  the thread of the test takes the messages through which the pane answers. That works because
  the pane asks UI Automation to call it through COM (`ProviderOptions_UseComThreading`), on its
  own thread.
- **A document of UI Automation has to give its text** (`ITextProvider`): the rules say so, and
  screen readers go by it. The page of the help called itself a document while it gave only its
  parts, and Narrator went past it to the windows under the help, though a client of UI
  Automation in another process got every part. A control of parts alone is a pane or a group.
- **A paragraph of the text ends after its line end.** The range that a screen reader gets for a
  paragraph has it, and the block that holds that range has to count it as its own: else the
  part around a paragraph was the whole page.
- **A list of one item has the same text as its item.** UI Automation wants the innermost part
  that holds a range, and of two parts as long the tree has the outer one first: the later one
  wins.
- **The frame of Narrator is a window of the class `HighlightCursorClass`**, so a probe can read
  where it is. It stays where it was when the page scrolls or its window is maximized, in
  Microsoft Edge too, and with every event that the help tried. In Windows Sandbox, Narrator starts and
  frames what it reads, but it does not read on from there.
- **Narrator takes nothing from an ordinary program.** It shows a message about its keys when it
  starts, and a click that a script sends there does nothing. Its process cannot be stopped either.
  Bring another window to the front: then Ctrl+Windows+Enter ends Narrator.
- **NVDA reads on only if it can put its cursor at each line.** It calls
  `ITextRangeProvider::Select` when its voice reaches a line, and asks for the next line after that.
  An error there ends the reading without a word, a few lines after the start, and only the log of
  NVDA has it. A text without a selection has to take the call all the same.
- **NVDA can be tried without hearing it.** A portable copy (`--create-portable-silent
  --portable-path=DIR --minimal`), with `synth = espeak` and `volume = 0` in its `nvda.ini` and
  started with `--log-level=12 --log-file=FILE`, writes a line `Speaking [...]` for all that it
  says. The texts of those lines, without the names of the parts such as `link` or
  `heading level 2`, can be compared with the page letter by letter. It needs a real desktop.
- **A test that looks through the page for a block stops at its last block.** One looked for a
  block of two lines, and with the code broken to give every block one line it went on for
  ever: Windows Sandbox waited 20 minutes for its programs to end, and nothing was learned.
- **A test that numbers the parts of the page by the tree of core checks their count first.**
  When the way from part to part broke, a test took the part of a number that was not there,
  and the program of the tests stopped: the failures of the other tests were never seen.

### Looking at the real help window

The tests open the help window with its page on a hidden desktop
(`tests/integration/test_help_window.cpp`, `test_help_pane.cpp`), and ask the pane and the view
where things are. For a picture of the window, the program itself will do, and a program of one file
drives it from a thread that has moved to a hidden desktop with `SetThreadDesktop`
([Driving the program from outside](#driving-the-program-from-outside) has what else such a program
can post):

1. Start `PolarPins.exe --profile=...` there, with a profile whose `options.ini` has
   `[HelpBrowser] Maximized=1`, and `[Program] Language=russian` for the page of another language.
2. Post `kDeferredCommandMessage` with `Command::Help` to the window of the class `PolarPins.Main`,
   again and again until a window of the class `PolarPins.Sdi` is there.
3. Walk the tree of the contents with `TVM_GETNEXTITEM`, open a topic with `TVM_SELECTITEM`, and
   call `PrintWindow` with `PW_RENDERFULLCONTENT`. The handles of the items need no memory of the
   other process. The page is the child of the class `PolarPins.HelpPane`.
4. End with `--quit` and the same profile, on the same desktop.

## The site

### The content security policy

- **A `style` attribute works on your computer and not on the real site.** CloudFront sends the
  content security policy of `infra/website.cfn.yaml`, which allows only the style sheet, and
  `zola serve` sends none. The same goes for a script that is written into a page, a `data:`
  picture and anything from another site. Give the element a class, see
  [website.md](website.md#writing-it). A font, sound or video is refused even as a file of the
  site: of its own files, a page may load only style sheets, pictures and scripts.
  `python tools/check_repo.py` looks for all of these in the templates, the pages and the style
  sheet, and CI runs it. It does not see what Zola makes of an expression or a shortcode, so the
  next item still holds.
- **Try the pages with the policy before you believe them.** Build the site, serve the result with
  a few lines of Python that add the header `Content-Security-Policy` with the text from the stack,
  and open every page in Edge without a window: `--headless=new --enable-logging=stderr` prints
  what the console says, and a refusal names the policy. Open a page that breaks the policy on
  purpose first. If nothing is refused there, the check sees nothing. Open the pages at the
  address that the site was built for, with `--base-url`: `'self'` is that address to the letter,
  and at `localhost` a site built for `127.0.0.1` is refused its own style sheet and pictures.

### Zola

- **`zola serve` can miss a change**, such as an edited `macros.html` or a new folder in `static`.
  It prints a line for every change that it has seen. If none came, start it again.
- **`zola serve` does not see a new language.** After a change of `zola.toml` every page of
  that language is "Not Found" until the server is started again.
- **A macro of Zola sees the page, and not what the page has set.** `lang`, `config` and
  `page` are there in a macro. A variable that a template has set is not, so a macro that shows
  a text loads the texts of its language itself. What `base.html` sets before its first block
  is there in the blocks of the templates that extend it.
- **Zola deletes the copies of pictures that its last build did not ask for.** To compare what the
  site shows before and after a change, build each state into a folder of its own with `-o`.

### Widths of the window

- **A page goes wrong between the widths at which it was looked at.** The pages had been tried
  1440, 820 and 390 px wide. In windows 993 to about 1120 px wide, the names of the three layers
  lay over the words beside the drawing, and just above 576 px they left the window. A laptop
  screen 1280 pixels wide, at 125%, gives a page 1024 px. Try the widths on both sides of every
  `@media` rule of the style sheet, and those where two columns have the least room.
- **What is turned, or placed by hand, takes no room.** The layers of that drawing are turned with
  `transform`, and their names are placed with `position: absolute`. The layout knows about
  neither: nothing wraps or moves aside, and the names lie over whatever is beside them. So the
  margins of `.iso` keep that room free, and the drawing takes its size from its box, with `cqw`.
- **Count the room for a text in `ch`, not in `rem`.** The site loads no fonts, so the same words
  are wider on a computer without Segoe UI: the longest name of the three layers is 98 px wide in
  Segoe UI, 105 px in Arial and 125 px in Verdana, which is about as wide as the DejaVu Sans of
  many Linux computers. Single words differ more than whole lines do: on the whole, Arial is as
  wide as Segoe UI. The room of that name was 6.5rem, 104 px, and in narrow windows the page
  became wider than its window in all of them but Segoe UI. Nobody saw that on Windows: the first
  measuring on a runner of GitHub, which has DejaVu Sans, found it. Counted in `ch`, the width of
  a "0", that name is 10.5 to 12.1 in nine fonts of Windows, so 12.5 `ch` is room enough in all
  of them. Only in a font whose letters are all equally wide it is 13, one for each letter. A
  `ch` is that of the element whose property uses it, also when it comes out of a `var()`: give
  that element the font of the text. To see a page in another font on Windows, build a copy of
  the site whose `--text` and `--ui` name it, and measure that.
- **`overflow-wrap` does not help what is as wide as its words.** A paragraph in a flex box
  with `align-items: flex-start` is as wide as its content, and never narrower than its
  longest word: "Administratorrechten" made it wider than its card, and nothing was broken.
  Such an item needs `max-width: 100%`, or `min-width: 0` where it is laid along the main
  axis.
- **Chromium breaks a line between a no-break space and a `<kbd>`** that is an `inline-block`. Put a
  key combination into an element with `white-space: nowrap`, as `.combo` is.

### Letters larger and smaller than yours

- **A reader can have larger letters than you.** Chrome and Edge have "Font size" in their
  settings: "Large" makes a `rem` 20 px and "Very large" 24 px, and a page in `rem` grows with
  it. That is what a `rem` is for, and nobody had tried it. With 24 px, the page was wider than a
  narrow window, the bar at the top had no room for the name and the button, the words of the
  first screen lay over the caption of a photo, three photos lay over the captions of each
  other, and in a wide window the words beside a picture had one word in a line. To see it
  without changing your own browser, start Chrome or Edge with
  `--blink-settings=defaultFontSize=24`: `tools/site_widths.py` does so.
- **A `@media` rule in `rem` counts in the letters of the reader,** whatever the page makes of its
  own. With 24 px, `max-width: 36rem` holds up to 864 px, so a window 800 px wide gets the page
  of a phone. That is right: it is the page of a window two thirds as wide, made 1.5 times as
  large. Only what is in `px`, in `vw` or in `%` stays as it was, and that is where to look: a
  text in `rem` beside a picture in `px`, or photos in `rem` in a box that is as wide as the
  window lets it be. The worst was the width of the page itself, 1120px: the columns stand side
  by side from 62rem on, which is 1488 px with such letters, on a page that was no wider than
  before. It is 70rem now.
- **In a column that is too narrow, nothing lies over anything.** The words of that tile were a
  hundred pixels wide, one word to a line, and the check passed: every text was in its window
  and apart from the others. Only a picture of the page showed it. Look at the pages after you
  have measured them, and teach the check what you saw: it now reports a sentence whose lines
  hold a word or two.
- **The gaps of a grid stay when its columns are not used.** The tiles of the first page had
  twelve columns, and in a narrow window every tile took all twelve. The eleven gaps of 1.25rem
  were still there: 220 px, and 330 px with letters of 24 px, more than a window of 320 px has.
  Where one thing is under another, give the grid one column.
- **What cannot go to the next line must stop growing.** A text wraps when its letters get larger.
  A bar of one line, a heading of one long word and a picture that the style sheet puts together
  do not. Their sizes are in `--r`, which is `min(1rem, 5vw)`: a `rem` of which a window always
  holds at least 20, as a window of 320 px does with the usual letters. With those nothing
  changes, and with larger ones a narrow window shows these things as large as the narrowest
  one always did. See [website.md](website.md#writing-it).
- **A reader can have smaller letters, too.** "Small" and "Very small" in the same settings make
  a `rem` 12 and 9 px. Every rule in `rem` then holds in a narrower window: with 9 px the
  columns stand side by side from 559 px on, and the first screen, 54rem at most, is 486 px
  high. That is right, as it is with larger letters. But what was in `px` stayed as large as it
  was. The photos of the first screen had 0.62 px to a unit at least, and lay over the words
  and out of the window. They had 1.12 px at most, and in a wide window their desktop was
  higher than the first screen. The pictures of the windows of the program, as large as they
  were taken, were cut off by their stages, whose heights are in `--r`: the Photo Manager lost
  its title bar, and the menu of the icon its first line. A size in pixels beside sizes in
  `rem` is now in `--px`, which gets smaller with letters below 16 px. Try the smallest letters
  when you try the largest: `--blink-settings=defaultFontSize=9`.
- **With other letters, a page should be the page of another window.** With letters of 9 px in
  a window of 559 by 800 px, it is that of a window of 994 by 1422 px with the usual 16 px, at
  nine sixteenths of its size. Take a picture of both, make the second one smaller and put them
  side by side: what differs has a size that does not follow the letters. Of all that was wrong
  with 9 px, the check reported one caption outside the window, at three widths. The rest was
  pictures over texts and pictures cut off by their boxes, which it does not measure.

### Pictures and their boxes

- **A screen at 125% loads the picture for 200%** if `srcset` offers only `1x` and `2x`: Chromium
  takes the next larger one. Many laptops with Windows are at 125% or 150%, so the macro `webp`
  offers `1.5x` as well.
- **A picture in parts of the width outgrows a box with a height of its own.** Where one tile is
  under another, the stage of the Photo Manager was 19 units high, and the picture 86% of its
  width. In windows 527 to 576 px wide the picture was higher than the stage, and lost up to
  half of its title bar and as much at its lower edge. In the window of a phone and in a wide
  one it fitted, and those had been looked at. A box around a picture that is shown whole
  takes its height from the same width as the picture. The check now reports such a picture
  if it is named in `WHOLE`, see [website.md](website.md#measuring-it).
- **`aspect-ratio` carries a least height over to the width.** The first fix gave that stage
  `aspect-ratio: 4 / 3` beside its `min-height`. In the window of a phone the least height is
  more than three quarters of the width, and the stage, an item of a grid, became four thirds
  of its least height wide: wider than its tile, which cut the picture off by up to 136 px.
  The new check found that a few minutes after it was written. A box that only has to be high
  enough gets an empty box with `padding-top` in percent: that is counted from the width,
  and changes no width.
- **A picture that the page gives a width does not get smaller in proportion.** `width="312"`
  is a width like one of the style sheet, and `max-height` then makes the picture lower and
  no narrower: it is squeezed. With `width: auto` beside `height: auto`, a browser makes a
  picture smaller in both directions for whichever of `max-width` and `max-height` it meets
  first. The menu of the icon needed that: it has another width in each language.
- **The shape that `width` and `height` give a picture holds only until the picture is
  there.** Then it has its own. A page that shows the upper part of a picture by a smaller
  `height` therefore needs a fixed height and `object-fit`, and such a picture cannot follow a
  narrow box. The copy of the menu of the icon is made without its lower edge instead.

### The first screen

- **Words beside a photo end where the photo begins, not where their own width ends.** With the
  usual letters the words of the first screen were 480 px wide in every window. Where the two
  columns begin, at 993 px, the first photo begins 38 px before the words end, and the second
  line of the paragraph ended on its frame. The limit of the words now names that photo: 13
  units before its corner. Nothing measures a picture over a text, so look at the first
  screen on both sides of 992 px after a change of the photos or of the words.
- **A background that covers its box grows with the window, and the words on it do not.** The
  wallpaper of the first screen is as wide as the window, and its peaks grow with it: the
  small peak at the left was 155 px high in a window 1280 px wide and 417 px in one of
  3440 px. The first screen is 54rem high at most, and its words stay where they are. So a
  peak that is under the words in one window is behind them in a lower or a wider one: in a
  window of 1440 x 900 px nothing was wrong, at 1366 x 650 px the last line crossed a white
  peak, and from about 2700 px on the slope of a big one was behind the ends of the lines. Look at
  such a screen in a low window and in very wide ones, 2560, 3440 and 5120 px, before you
  believe it. The first screen now shows a wallpaper without those small peaks, see
  [decision 0016](decisions/0016-no-small-peaks-behind-the-words-of-the-first-screen.md).
- **What is behind the letters can be counted.** Take a picture of the same screenful twice,
  in frames of a page of your own: once with its words in magenta, once with transparent
  words (`color` and `-webkit-text-fill-color`, set by the script of that page). Where the
  two pictures differ, there are letters, and the second picture says what is behind each of
  their pixels. In a gray copy of it the sky is below 100 of 255 and the lit side of a peak
  above 170. The page with its words and without them would not do: white letters on a white
  peak differ from nothing. A star is behind a few pixels of a letter now and then, so count
  a window only from 20 such pixels on. For the first screen, 239 windows of all shapes, each
  in the old pages and in the new ones, took 13 minutes. They showed where the fix holds, and
  one thing that it brought: at 2880 px the wallpaper, which sinks there, has a ribbon of the
  northern lights behind the end of the first line of the title.

### Measuring the pages

- **Measure the widths, do not only look at them.** `python tools/site_widths.py` puts every page
  into an `<iframe>` of one width after another, in a browser without a window, and compares the
  rectangles of the texts (`Range.getClientRects()`) with each other and with the window, see
  [website.md](website.md#measuring-it). After a change of the script, run its `--self-test`, and
  put a known fault into a copy of the site once: if it finds nothing there, it sees nothing.
- **Two runs of `tools/site_widths.py` need two copies of the repository.** Each run begins by
  deleting `site/static/images` and `site/screenshots` and copying the pictures anew, so of two
  runs in one folder one failed, and the other could not be trusted. In two copies, one run with
  `--letters 16` and one with `--letters 24` can go at the same time.
- **Measure a page when nothing moves any more.** The photos of the first screen land one after
  another, and a text is measured where it is at that moment. End what moves first:
  `document.getAnimations()`, then `finish()`, or `cancel()` for what never ends.
- **To show that a change of the style sheet moved nothing else, compare the boxes, too.** Two
  pictures of one page can differ by chance, in a photo or in the drawing of the layers, so a
  pair is taken again until a picture of the old pages is the same as one of the new pages.
  But two pictures that were not drawn to the end can be the same by chance as well: with
  letters of 24 px the home page is fifteen screenfuls long, and in a picture of all of them
  one screenful showed only the bar at its top, in the old pages and in the new ones. Four
  screenfuls to a picture were all drawn. What cannot go wrong like that: open the old and the
  new page in frames of the same width, as the check does, and compare `getBoundingClientRect()`
  of every element and `Range.getClientRects()` of every text. Where they are the same and the
  change sets only sizes, a reader sees the same. 4,500 widths took two and a half minutes, so
  every width can be compared, and it says where a change begins and where it ends: the words
  of the first screen got narrower up to 1094 px, not up to 1093 as the pictures had it. A
  change of a background moves no box, so there the pictures have to say it: take the old
  and the new page with that background switched off by the script of your page, and what
  is left has to be the same.
- **A closed `<details>` still has its texts in their places.** Chromium only stops painting
  them (`content-visibility`), and `Range.getClientRects()` gives their rectangles as if they
  were shown. The list of the menu of the languages has a place of its own, under the bar, and
  the check of the widths found a name of a language over the title of every page. The style
  sheet now takes the list away while the menu is closed, with `display: none`.
- **What is `fixed` in a box with a `backdrop-filter` is fixed to that box**, not to the window,
  as with `transform` and `filter`. The bar at the top has one, so the sheet that closes the menu
  of the languages would end with the bar if it had `inset: 0`: it has the height of the window
  instead (`100dvh`). Not its width: `100vw` counts the scroll bar, and the page would get
  wider than the window.

### A browser without a window

- **A browser without a window can answer without a debugger.** Chrome and Edge print a page as
  it is when its scripts have nothing left to do, with
  `--headless=new --dump-dom --virtual-time-budget=60000`. So a script writes its findings into
  its own page, and the caller reads them from the output. Give the browser a temporary folder as
  `--user-data-dir`, so that it does not touch the profile of the person at the computer.
- **Pictures of the pages need no server.** Build with `--base-url file:///FOLDER` and
  `--output-dir FOLDER`, and give `index.html` to Edge without a window, with `--screenshot` and
  `--window-size`. Add `--force-prefers-reduced-motion`, or the picture can be taken while the
  photos are still landing. A copy of `zola.toml` with another `release`, given with `--config`,
  builds the other state of the site: delete the copy afterwards.
- **A browser without a window can stop drawing,** for minutes, while the page still answers. In a
  Remote Desktop session even an empty page got none to two frames where it had asked for 30, and
  an hour before it had got them all. `tools/site_widths.py` then says "the browser printed no
  findings", also for pages that nobody has changed, so try it on `main` before you look for the
  fault in your page. With `--disable-gpu --disable-gpu-vsync --disable-frame-rate-limit` the
  frames came again, but not together with `--virtual-time-budget`: the same check passed when its
  page was opened with these and read over `--remote-debugging-port` in real time. Why the frames
  stop is not known. It may be that the window of the Remote Desktop client was minimized.
- **Less motion in Windows is less motion in a browser without a window,** too, and a Remote Desktop
  session can ask for it. Set `prefers-reduced-motion` with `Emulation.setEmulatedMedia` before you
  measure what moves. And count what the check has seen: a page that had lost its style sheet had
  no jumps either.
- **A server that closes the connection after every file can run out of ports.** `http.server`
  of Python does that unless its handler has `protocol_version = "HTTP/1.1"`. With
  `Cache-Control: no-store` on top, for pictures that must be fresh, every frame fetched every
  file again: after some thousand frames Windows had 14,000 closed connections waiting, files
  stopped arriving, and pages were measured without their style sheet. `tools/site_widths.py`
  sends no such header with the pages of the site, so the browser keeps what it has: a run with
  one size of letters leaves about 1,200 connections waiting, far from that limit.
- **A browser keeps a file for a tenth of its age, if nothing tells it otherwise.** The page of
  `tools/site_widths.py` with the plan of what to measure is written anew for every size of the
  letters, under the same address. If the browser is slow to start, that page is old enough to be
  kept, and the next browser, with the same profile, follows the plan of the size before. A
  runner then said "the browser did not measure every page at every width", in a pull request
  that had changed only texts. On Windows it was the same when the first start was made 30 or 60
  seconds late, and not with 20. That page is now sent with `Cache-Control: no-store`, and the
  self-test says of its files that they are a day older, so without that header it fails in
  every run, and not by chance.

### What moves on a page

- **A transition with a delay of days remembers a state without a script,** and there are three
  traps. The value for "nobody points here" has to differ from every value that is remembered: a
  transition that already goes to a value does not start anew for it, so the photo could never go
  back. What a child makes of such a value must not have a transition of its own: by the
  specification, the child looks at the value that its parent goes to, not at the one that it has
  now. And a number that counts the way has to be declared with `@property`, or it jumps.
- **A photo that moves over a drawing has the drawing painted anew in every frame,** if the two are
  in one layer. A transition of `transform` gives the element a layer of its own, and one of a
  custom property from which `transform` is calculated does not. With graphics in software
  (`--use-angle=swiftshader`), a frame took about 450 ms, and 100 ms with `will-change: transform`
  on the box of all the photos. On every photo it took about 50 ms, but their captions were softer,
  also at rest.

### Other languages on the site

- **A page cannot ask how Windows writes a date.** `Intl.DateTimeFormat` writes it as a language
  does, and the browser names the languages: no page is told the regional format of Windows, so
  that it cannot know its visitor by it. The clock of the taskbar that the site draws therefore
  shows `11:38 PM` and `12/23/2026` in a browser in American English, also where the taskbar of
  Windows beside it says `23:38` and `23.12.2026`. That is not a fault of the script. To see the
  clock of another language, put that language first in the settings of the browser.
- **A text in the visitor's language has no known width.** The date of that clock is 59 px wide in
  English and 79 px in Bengali, whose digits come from another font. In a window of 320 px, the
  clock of the template was already 5 px over the icon beside it, which no check saw: the icons
  are no texts. Give such a text a column that takes what it needs (`minmax(max-content, 1fr)`),
  keep it in one line, and measure it with the longest texts that `Intl` can make, not with yours.
- **In another language, one word can be as long as an English line.** A title of one long
  word does not go to a second line, so the Russian word for privacy, with 18 letters, left
  every window up to 414 px. A button of the bar at the top is twice as wide in German or
  Ukrainian. Give a word of that kind room that follows it, let something else give way, as
  the name beside the icon does, make the letters as small as the word needs, as the titles
  do, or choose a shorter word. And measure every language in a wide font as well: in Sitka,
  which is narrow, every page passed, and with Georgia in its place eight titles left the
  narrowest windows, as they would have on a phone.
- **`config.title` is the title of one language.** Zola has a `title` and a `description` for
  each language, and gives a page those of its own. The site had them for English alone, and
  every page of another language was published with "Download - " for its title and no name
  of the site for the card of a link: nothing fails for an empty setting. The comparison of the
  pages with those of `main` looked at the English ones, and the checks read what is written,
  not what Zola makes of it. Put what all languages share under `[extra]`, and look at what a
  page of another language has in its `<head>`: the workflow now does that for the title.
- **A page has no translations while the site has one language.** `page.translations` is empty
  then, and from two languages on it names the page itself as well. A template that is tried
  with English alone shows a menu of the languages that leads to the home page from everywhere.
- **The end of a line in a paragraph is a blank**, also between two Chinese or Japanese
  characters, which have none between them. A page of Markdown in these languages has each
  paragraph in one line.
- **A text that is reworded to sound natural also promises more.** In 2026-12 a model rewrote
  the privacy page in thirteen languages so that it would not follow the English sentences word
  for word. Every page then said that the author gets "aggregate" data, that a portable version
  writes "nothing" to the registry, and that things are stored, seen and used "only" so: words
  that make a sentence round, and promises that the English page does not make. The check of the
  repository compares links, tags and placeholders, and saw nothing. After such a rewording,
  read a page that makes promises against the English one, sentence by sentence, and look for
  "only", "exclusively", "fully", "isolated" and "aggregate"
  ([decision 0121](decisions/0121-a-translated-privacy-page-promises-what-the-english-one-promises.md)).

## Testing

### Where the tests run

- **A test program that is started hidden fails the first test that shows a window.** `Start-Process
  -WindowStyle Hidden` gives the process a wish for how to show its first window, and Windows
  follows it at the first `ShowWindow` with `SW_SHOWNORMAL`, whatever the code says. In 2026-12
  `ErrorsShareOneWindowUntilItIsClosed` failed so in every whole run and passed when it was started
  from a console. Redirect the output instead, and let the window be.
- **How large a photo may be depends on the screen that the tests run on.** A photo is no longer
  than a third of the short side of its monitor: 256 logical pixels on the screens of CI, which
  are 768 pixels high, and 384 or more elsewhere. Two tests of 2026-12 had fingers make a photo of
  200 half as large again. They passed here and in Windows Sandbox, and failed on CI, where the
  photo stopped at 256. A test that resizes a photo of a real window makes it smaller.

### Checks and the test framework

- **Put the result of a lambda into a variable before `CHECK`.** A `CHECK` inside a lambda that is
  an argument of another `CHECK` reports the line of the outer one.
- **A `CHECK` that fails does not end its test.** The next line still runs. If it reads through a
  pointer that the failed check was about, the test program crashes: its output ends in the middle
  of a line, and no test after it reports anything. Ask for the pointer in the same `CHECK`, or
  through a function that gives a text of its own for a pointer that is null, as `ValueOf` in
  `tests/unit/test_ini_document.cpp` does.
- **A walk through the windows with `FindWindowExW` can meet a window twice.** In 2026-12 a test
  that counted the photos so failed once in about 150 runs on CI: "Ask for the order of the windows
  once" under [The order of the photos](#the-order-of-the-photos) has the story.
- **The check that fails need not be where the test went wrong, so have it print what it saw.**
  The log of that run had the line of the check, at the end of the test, and nothing else. What
  was wrong was the list that it compared with, from the start. A temporary test on a branch of
  its own, run by hand on CI (`workflow_dispatch`), repeated the scenario and printed the windows
  after every step: no failure in 386 starts of the program, and 2 in 603 of a second run, both
  with two windows in the first list. In Windows Sandbox 200 starts showed none. There a program
  that was made to wait 30 ms with the new window under the top one, and a walk that waited 5 ms
  after each window, counted three too soon in 14 of 40 starts, and `EnumWindows` in none of 40.
  The check now prints the windows of the desktop with their owners and the log of the program
  (`WindowsAndLog`), where new windows for the photos are a line with `Attached`. It prints a
  handle whole: a new window can have the last four digits of one that is gone.
- **Which windows a program has, and how they lie, are two questions.** The same check asked both
  with one comparison of two lists, at the moment when the last photo had its new owner. The desk
  sees to the order of the photos after that (`PhotoDesk::EnsureAttached`), and again 30 ms later
  (`KeepOrder`). No run showed another order at that moment, but nothing promises the old one
  there. So the test asks whether the windows are the same without their order
  (`std::ranges::is_permutation`), which holds at any moment, and waits for the order.

### Time and races

- **Wait for what has to happen, sleep only for what must not.** `OnlyAFailureThatLastsIsReported`
  slept 800 ms and wanted the message of a lasting failure in that time. The writer looks at the
  time only between two attempts, and on 2026-12-10 one attempt in the coverage job on `main`
  took longer: four checks failed. A test now waits up to ten seconds for a message that has to
  come (`MessageArrives`). A fixed sleep is fine before a check that nothing more came: a slow
  computer makes that check weaker, but never wrong. An attempt slowed on purpose with `Sleep`
  shows the difference.
- **"Not yet" is safe only where nothing can come in between.** A window of the program that
  hears `WM_NCACTIVATE` tells the program 60 ms later, with a timer.
  `CheckTellsWhenItHasComeForward` sent the message, let the waiting messages come, and wanted no
  news yet. The first painting of the window was among those messages, and in the job "Build and
  test" on `main` it once took longer than the 60 ms, on 2026-12-23: after four runs that had
  passed, and for a change without a line of C++. With `Sleep(100)` before the messages the check
  failed every time. Right after `SendMessage` nothing can have come, so "not yet" is asked there.
  That the news is late enough is asked as a time, at least the 42 ms that the desktop was seen
  to need. A slow computer makes everything later: "at least" is never wrong on it, and "not
  yet" after other work, like "at most", is. What else takes time has to be over before the
  clock starts, here the first painting of the window: measured with it, a program that waited
  no time at all still seemed to wait long enough.
- **A timer of Windows never comes early by the tick count, and it does by a precise clock.** Of
  200 timers of 60 ms on Windows 11, `WM_TIMER` came after 62 to 78 ms by `GetTickCount64`, and
  after 37 to 78 ms by `QueryPerformanceCounter`. So a test that asks for "at least" measures
  with the tick count. And a wait of the program that has to outlast something can be shorter
  than its number says, by 23 ms here: give it more than a tick or two of 16 ms to spare.
- **Give no time limit to what the code waits for however long it takes.**
  `FlushWaitsForSlowWorkButNotForAFailure` wanted `Flush` back within ten seconds, but `Flush`
  waits for a text of 32 MB to be written, and on 2026-12-11 it took longer in the coverage job.
  That `Flush` returns at all is the check: the file that fails stays locked. To hold a write as
  long as a test wants, without changing the code, take a batch oplock on the file that the writer
  replaces (`FSCTL_REQUEST_BATCH_OPLOCK` on a handle opened with `FILE_FLAG_OVERLAPPED` and all
  sharing): `MoveFileExW` waits until the handle is closed.
- **The loader keeps an order only for photos and for picture changes.** The pictures of
  different photos are decoded side by side and come as they are finished, even pictures of one
  size and one color. `PicturesThatPhotoWindowsAskForCountWithThePhotos` wanted those of photos 1
  and 2 in that order, and failed 22 of 60 times on the computer of the owner. Compare their
  numbers sorted (`SortedIdsOf`), or give the bench one thread.
- **Make slow test pictures of noise** (`SaveSlowPicture`). A picture of one color decodes too
  quickly to show a race: 25 ms for a PNG of 3000 by 3000 pixels.
- **A smoke test may hold only because one thing is faster than another.**
  `RestoredPhotosHaveTheirTilesAtOnce` passes alone, and on a fast computer, also with a Photo
  Manager that opens 50 ms later. It failed only in a full run in Windows Sandbox. When a test
  that has nothing to do with a change fails there, look for what the change made slower before
  calling the test flaky, and run `main` in the same way to compare.

### Speed in a test

- **Test speed by how it grows, not by a time.** `LongListOfPhotosTakesNoLongerThanItsLength`
  times 250 and 1000 photos and wants less than eight times as long for the four times as many. A
  limit in milliseconds that suits Release fails in Debug with coverage or on a slow runner. Saving
  the list once looked up every section among all the others, and then the time went up sixteen
  times. `LongSectionTakesNoLongerThanItsLength` asks the same of the keys of one section.
- **Other work on the computer makes one of two timings longer, not both.** On 2026-12-04 the
  coverage job on `main` saw the 1000 photos take more than eight times as long as the 250, with
  the very sources that had passed the same job for the pull request half an hour before. In a
  bench built in Release, work that came and went on the same processor did that to 14 of 300
  runs of the test. Other work only adds time, so keep the shortest time of each size over
  several rounds, and stop at the first round that shows the right growth: then none of the 300
  failed, and the slow code still fails every time. A computer that stays slow through all the
  rounds can still fail the test.
- **Time a search with real names, and with the names that are slowest to tell apart.**
  `IniDocument` compares two names letter by letter, with `towlower` when these numbers were
  taken, but only if they are of one length. Made-up keys such as `Main.Text.17` are all of one length and begin alike, so each
  comparison goes through most of the letters: 250 of them took 1.3 ms to read, when each was
  looked for among the others. The 209 keys of a real language file took 75 us, because most
  pairs differ in length. So an index of the keys, which reads the 250 made-up keys in 0.15 ms,
  makes a real language file slower to read, 135 us: for each key it makes the name in lower case
  and a node of a tree. A bench with made-up names alone would have called that nine times
  faster. The index is there for the file that someone else has made, see
  [decision 0002](decisions/0002-nothing-slow-on-the-ui-thread.md).
- **`towlower` changes only the letters A to Z,** as long as the program has not called
  `setlocale`, and Polar Pins never does. `[Photos]` and `[PHOTOS]` are one section, a section
  named in Cyrillic or with an accent is the same only if it is written the same. The calls
  took time all the same, nearly half of saving and reading a list of photos. Since 2026-12-12
  `IniDocument` changes A to Z itself: a list of 1000 photos is saved and read in 13 ms instead
  of 22. `IniNamesIgnoreTheCaseOfTheLettersAToZAlone` and
  `IniKeyOfAShortSectionIsFoundInAnotherCaseOfAToZAlone` try every character, and passed with
  `towlower` before the change, which is how the two are known to give the same.
- **To see how long the thread of a window stands still, ask it from another program.** Send the
  window `WM_NULL` with `SendMessageTimeout` every few milliseconds and note the longest answer. A
  sent message is answered between two messages of the thread, so the longest answer is the longest
  that the thread did in one go, and the program is measured as it is built, with nothing added.
  Three things were measured so:
  - **The help while it scrolls.** A probe, in the repository since 2027-01
    (`tools/probe_in_sandbox.ps1 -Probe help-scroll`), turned the wheel over the help of the
    real program, on a hidden desktop in Windows Sandbox, with a posted `WM_MOUSEWHEEL` every 25 or
    50 ms, and sent the pane `WM_NULL` meanwhile. To see what a drawing alone costs, draw the page
    from end to end in steps of 60 pixels and time each drawing, with and without a rest now and
    then. Not every long answer is a picture. On the hidden desktop of that probe, the program of
    before and the changed one both had two more: a window that cannot come to the foreground
    flashes its title, and some of those turns took half a second (see "A window that asks for the
    foreground there flashes" under
    [Real windows on a hidden desktop](#real-windows-on-a-hidden-desktop)), and among the first
    steps of a scroll after a rest, one took up to half a second now and then: in `BitBlt`, which
    copied the finished page to the window, or in `SetScrollInfo`, where Windows draws the scroll
    bar. Lines that wrote down every message which took over 30 ms, and where a drawing spent its
    time, told them apart, in a copy of the program made for those runs alone. Such a copy is built
    from a source that is put back afterwards: put it back with a new date, or the build keeps the
    object that it made from the changed one (see [MSBuild and CMake](#msbuild-and-cmake)).
  - **To see how long the desktop waits for a command,** send it to the window and time
    `SendMessageW`, then send `WM_NULL` to the main window every few milliseconds for some seconds
    and note the longest answer. Do it twice in a row: photos that have not been drawn for 10
    seconds have dropped their pixels, so a command only moves their windows and the loader brings
    them later, 30 ms at a time. On 2026-12-21 "Make same" for 150 photos took 29 ms that way and
    1441 ms right after, when each photo was drawn in it.
  - **To find out what a program in the foreground waits for,** time `WM_NULL` to its window with
    `SendMessageTimeout`, and ask `GetThreadWaitChain` about its thread meanwhile: it named the port
    `DwmApiPort`. `DwmGetWindowAttribute` with `DWMWA_CAPTION_BUTTON_BOUNDS` for a window of your
    own takes as long as DWM is behind. "Windows that nobody sees still make the other programs
    wait" under [Real windows on a hidden desktop](#real-windows-on-a-hidden-desktop) has what was
    found so.

### Breaking the code on purpose

- **Check a new test by breaking the code on purpose.** Do it in a copy of the sources with its own
  build (`cmake -S COPY -B COPY/build`), so that the work tree and the running program stay whole.
  If a script edits files in place, it should keep the old text and put it back in a `finally`
  block. Write the text back, do not copy a saved file over it: "A source put back from a copy keeps
  the time of the copy" under [MSBuild and CMake](#msbuild-and-cmake) says what the build makes of
  such a file.
- **A break made on purpose has to build.** Deleting the one use of a parameter is a warning,
  warnings are errors, and the tests then pass with the program that was built before. Look at the
  exit code of the build before the result of the tests, and break the code so that everything is
  still used, as with `* 0`.
- **Count only the checks that fail because of the break.** A script broke `tools/claude_hooks.py`
  in 22 places, one at a time, and ran the self-test of each copy in a temporary folder. One check
  asks Git about the repository, and failed there for every copy, also for the whole one. So every
  break counted as noticed, and two were not: their tests passed with and without the code. Run
  the copy that is not broken first, and count what fails besides.

### Real windows on a hidden desktop

`OnHiddenDesktop` (`tests/integration/screen_checks.hpp`) runs the body of a test on a thread that
has moved to its own desktop with `CreateDesktopW` and `SetThreadDesktop`. Windows shown there are
painted as usual, but the user does not see them and keeps the focus. The thread must not have had
a window before.

- **Windows that nobody sees still make the other programs wait.** DWM has 3 to 5 ms of work with
  every window that is made, and every button and field is one, whether it is ever shown or not, and
  on the usual desktop as well as on a hidden one. It takes them in turn after the program has gone
  on: 20 windows with 40 controls each kept it busy for two seconds after the last one. Any program
  that asks DWM about its own window meanwhile waits behind them. So while the integration tests
  ran, the window in the foreground did not answer for 38 of 61 seconds, up to more than three at a
  time. Painting, the animations and the frames are the smaller part: the same windows still took two
  thirds of that time when they were never shown. It was measured in 2026-12 in a session of Remote
  Desktop, on Windows 11 build 26300.

  Waiting for DWM after each window (`DwmFlush`) made the longest wait 0.5 s instead of 1.3 s, and
  the tests two to four times as long. In a window station of its own DWM has nothing to do with the
  windows, but they cannot be read back from the screen there, and `IsWindowVisible` says no
  ([A window station of its own](#a-window-station-of-its-own) says why): 101 of the first 358 tests
  failed, and the next one, which opens the dialog for pictures, hung. So
  `tools/tests_in_sandbox.ps1` runs the tests in Windows Sandbox, which has a DWM of its own.

  What the program in the foreground waited for was found by timing `WM_NULL` to its window: see "To
  see how long the thread of a window stands still" under [Speed in a test](#speed-in-a-test).
- **Two copies of the integration tests at a time disturb each other.** Their hidden desktop has
  one name, `PolarPinsControlTests`, so both are on the same one and see the windows of the
  other. In 2026-12 three of 773 tests failed so, and passed alone. Copies whose name for the
  desktop was changed in the file, one letter in each, ran side by side.
- **One thread serves all the tests** and keeps one window active. On a desktop without input,
  activating a window takes two seconds while the thread has no active one.
- **A window that asks for the foreground there flashes.** `SetForegroundWindow` gets it no
  foreground, and Windows draws its title bar as active and as inactive in turn, twice a second: a
  window that cannot come to the foreground flashes its title once a second. For a test that needs
  an active title bar, `FlashWindowEx` with `FLASHW_STOP` ends that, and `WM_NCACTIVATE` with `TRUE`
  makes the frame an active one, which it stays. The flashing takes time of the thread, too: when
  the thread of the help was timed on such a desktop, some of those turns took half a second
  (`WM_SYSTIMER` with the number 0xFFF8, which `FlashWindowEx` with `FLASHW_STOP` from the probe
  ended).
- **The key state of that thread is not to be trusted.** `IsDialogMessage` takes Tab for Shift+Tab
  if the thread thinks that Shift is held. In 2026-12 Tab went backwards in 2 of 20 runs of the
  whole suite while somebody worked at the computer, and in none of 120 while nobody did. A key
  that a test hands on itself lets go of Shift, Ctrl, Alt and Win first (`SetModifierKeys` in
  `test_properties_window.cpp`). That changes only what the thread knows, not the keyboard.
- **The first visible window of a program costs more on a hidden desktop.** Windows then starts its
  text services in the program itself (`msctfmonitor.dll`), with a thread and windows of their
  own, and ends them with the last visible window. In 2026-12 taking away the empty window of
  `win::EndStartFeedback` took 56 ms there, and 2 ms on the real desktop. So time a start on a
  real desktop, that of Windows Sandbox or the computer's own with windows that are transparent,
  and do not count the windows of a program without looking whose they are.

### Exceptions and other threads on a hidden desktop

- **What a body throws comes back to its test.** `REQUIRE` throws, and an exception that leaves a
  thread ends the whole program, so that no test after it runs. `OnHiddenDesktop` catches it on
  its thread and throws it again in the test. A thread that a test starts itself, such as the
  ones of `OnDesktop` in the smoke tests and of `WithTestShell`, does not: use `CHECK` there.
- **What is thrown inside a window procedure does not come back to the test.** Every window of
  the program catches it at the end of its procedure
  ([decision 0049](decisions/0049-an-exception-that-cannot-go-on-ends-the-program-with-a-line-in-the-log.md)).
  The program would end there. The program of the integration tests prints
  `EXCEPTION at the end of a window procedure or a thread`, counts a failed check and goes on
  (`FailTheTest` in `integration_main.cpp`), so a `REQUIRE` in a delegate that a window calls
  fails its test but does not end it.
- **A window that waits for its answer is answered from inside the wait.** In an integration
  test the thread that waits is the thread of the test: a timer of the thread runs a task from
  the loop of the wait (`test::DuringTheWait`). Windows calls the task, so a `REQUIRE` that
  fails there cannot get out. If the task cannot answer, let it close the window, or the test
  waits forever. A `WM_QUIT` that a test posts has to be taken from the queue again: one
  thread serves all the tests on the hidden desktop.
- **A thread that the code under test starts is not on that desktop.** `SetThreadDesktop` moves one
  thread, and a new thread lives on the desktop that the program was started on, not on the one that
  the thread of a test has moved to: a window that it shows comes up in front of the person at the
  computer. `HelpHost` opens its window on a thread of its own, so each of its tests begins with
  `RunsOnHiddenDesktop` (`tests/integration/hidden_program.hpp`), which starts the program of the
  tests again on a hidden desktop, for that test alone, and fails if it failed there. What the
  second program printed is shown only then. The name of such a test must not be a part of another
  name: `--filter` would run both there. A thread of the program that is told the desktop can move
  itself instead, before it makes anything: the one that makes the pictures of the help
  (`render::HelpPicturesAhead`) does so with `SetThreadDesktop`.
- **To do something while a window of another thread is opening,** hold that thread where it
  has made the window. `OpeningFrames` in `test_help_host.cpp` puts its own `CreateWindowExW`
  into the import table of the test program, as `DiskCalls` does with its functions
  (`import_table.hpp`): a thread other than that of the test stops there when it has made a
  window without a parent, and goes on when the test says so. Its own `GetMessageW` tells when
  that thread begins to take messages, which is when the window has opened. Do not send a
  message to the window while its thread is held: the answer comes only when it goes on. A
  window that must not open is waited for for half a second: one that the code is about to
  make is made in a few milliseconds.

### A window station of its own

- **A hidden desktop shares the clipboard with the real one,** so a test that copies something
  there takes away what the person at the computer has copied. The clipboard belongs to the
  window station. Make an `OwnWindowStation` before the `HiddenDesktop`, and the program that the
  test starts pastes from a clipboard that nobody else has (`PhotosPastedOverAPhotoAreTurnedFromIt`
  in `test_startup.cpp`). `Copy` asks for that station. A program has to be told the station with
  the desktop, as `station\desktop`: given the desktop alone, it did not come to the new station.
- **In a window station of its own, `IsWindowVisible` says no for every window.** It asks the
  window and all its parents, the last of which is the window of the desktop, and that one has
  `WS_VISIBLE` only in the usual station, `WinSta0`, also on its hidden desktops. The windows are
  shown all the same: `ShowWindow` sets their own `WS_VISIBLE` at once. Ask for that with
  `IsShown` (`smoke_helpers.hpp`). The only test with an `OwnWindowStation` waited 20 seconds for
  the Photo Manager, which was there after a moment, and then passed.
- **A helper that waits has to say when it has waited in vain.** `WaitForWindow` gave the window
  that it had found also when it had not seen it visible in time. So the test above was slow and
  never failed, and the silence in the log of the program looked like a wait of the program.
  Windows was suspected of it, until the time of each step was printed: a step that takes as long
  as the limit of a wait, here `kStartMs`, is that wait.

### Reading pixels back in a test

- **`StalePixels`** finds leftovers. It compares what is on the screen (`GetDC` and `BitBlt`) with a
  fresh `WM_PRINTCLIENT`. Call `PaintPending` between steps, as a real message loop would paint. A
  full repaint left over from the step before hides a partial one.
- **What a window has not painted yet shows the real screen.** On a hidden desktop, `BitBlt` from
  the DC of such a window gave the windows of the person at the computer, also with a window of
  one color behind it. Never save or look at such a copy. Compare it in memory, after the window
  has been painted, and follow the painting with `GetUpdateRect`.
- **For a frame outside the client area,** use `GetWindowDC` for the screen and `WM_PRINT` with
  `PRF_NONCLIENT` for the fresh picture. The DC of a parent with `WS_CLIPCHILDREN` gives
  `CLR_INVALID` where a child lies.
- **Read whole pictures with `Canvas::Pixels`.** `GetPixel` for every pixel takes seconds.
- **A layered window cannot be read back from the screen** of a hidden desktop: `BitBlt` from
  `GetDC(nullptr)`, also with `CAPTUREBLT`, and `PrintWindow` with 0 gave black. With
  `PW_RENDERFULLCONTENT` it came out, but see the capture under "DWM, themes and contrast".
  `PhotoDragWindow::picture()` shows a test what the window gave `UpdateLayeredWindow`.
- **The focus ring depends on the last input.** A new window shows it if the keyboard was used last,
  and a hidden desktop, where nobody uses the mouse, always does. Set it with `WM_UPDATEUISTATE`
  (`ShowKeyboardCues` in the tests) before you look at pixels near the ring.

### The pointer, clicks and sounds in a test

- **A dragged photo follows `GetCursorPos`,** not the place in the messages of the mouse. A test
  sends the messages and names the place of the pointer with `PointerPlace`.
- **`TrackMouseEvent(TME_LEAVE)` reports at once** if the real pointer is elsewhere. After a made-up
  `WM_MOUSEMOVE`, do not run the message loop before you have looked at the hover state. Use
  `UpdateWindow` or `PrintWindow`. `BM_SETSTATE` shows a pressed button.
- **Windows tells a hidden desktop when a program there changes the shape of the pointer:**
  `EVENT_OBJECT_NAMECHANGE` with `OBJID_CURSOR`, from `SetWinEventHook`. `GetCursorInfo` fails
  there, and also on the real desktop while nobody works in the session. The event names the
  thread that caused the change, which is how the flickering pointer was found to come from the
  photos (`PointerDoesNotFlickerWhileThePhotosCome`). On the runners of GitHub no such event
  comes, not even for the ring of a starting program. So what keeps the pointer still has a test
  of its own (`ProgramShowsAWindowAndTakesItAwayBeforeAllOthers`).
- **To click an item of a list view,** post the release of the button and then send the press
  (`Click` in `test_photo_manager.cpp`). The list waits inside the press for what the mouse does
  next, and without a release in the queue it never returns. `SetKeyboardState` holds Ctrl or
  Shift for it.
  A right click opens the context menu inside the press: a timer of the thread that calls
  `EndMenu` closes it.
- **To drag a frame around items of a list view,** post the moves and the release before you send
  the press, and correct where the pointer was (`DragFrame` in `test_photo_manager.cpp`). The list
  takes that from `MSG::pt`, not from the message, and a posted message has the place of the real
  pointer there, so nothing is selected. A `WH_GETMESSAGE` hook of the thread can write the place
  into the message. It changes nothing outside the thread.
- **A message window with an icon makes a sound,** also from a hidden desktop, and from a window
  station of its own. An integration test that opens one keeps the sounds from the speakers with
  `MutedBeeps` (`tests/integration/muted_beeps.hpp`), which counts them instead. The smoke tests
  start the program with `--no-sounds` (`ProgramCopy::Start`).
- **`MessageBox` makes its sound inside Windows,** where `MutedBeeps` does not reach. With
  `MB_USERICON` and `IDI_ERROR` in `MSGBOXPARAMS::lpszIcon`, `MessageBoxIndirect` shows the same
  icon as with `MB_ICONERROR`, and makes none. The program did so until its last message box
  went (decision 0114). Whether a sound is heard can be asked of Windows:
  the meter (`IAudioMeterInformation`) of the session of the system sounds
  (`IAudioSessionControl2::IsSystemSoundsSession`) goes up with it.

### Stand-ins for Explorer and for the monitors

- **A photo window can be tested without the desktop:** give it a window of the test as its owner
  (`test_photo_window.cpp`). A `Picture` that is smaller than the photo asks for pixels at every
  drawing, so `OnPhotoPixelsNeeded` counts the redraws.
- **The desk with all its photos can be tested without Explorer.** A hidden desktop has none, so
  `win::FindDesktopRoot` finds nothing there and no photo gets a window: that is how the smoke
  tests run the whole program. `StandInDesktop` (`stand_in_desktop.hpp`) gives the desktop of a
  test a `WorkerW` with a `SHELLDLL_DefView` inside, which is all that the program looks for.
  They are on a thread of their own, as those of Explorer are in a process of their own. A window
  that is destroyed on the thread of the windows that it owns takes them with it, and each is
  told. From another thread they only lose their owner and hear nothing, which is what Explorer
  leaves behind when it ends, and what `PhotoDesk::EnsureAttached` and the dimming layer have to
  cope with (`StandInForExplorerIsWhatTheProgramTakesForTheDesktop`). `Raise` and `Lower` move the
  view into a second `WorkerW` and back, as Explorer of Windows 10 does with Win+D.
- **A hidden desktop has the monitors of the session.** With several of them, a temporary test can
  move a photo window across the edge a pixel at a time and back: `CenterIn` as a drag moves it,
  `MoveTopCenterTo` as a drop does. After each step compare the monitor of its record with
  `MonitorBoundsAt` of its center, and `GetDpiForWindow` with the scale. In 2026-12 that found
  what no single move by hand had shown. CI has one monitor, so a lasting test needs monitors made
  up in `core`, or the list of displays that `StandInDisplays` gives the code. With it
  `win::EnumerateMonitors` names what the test wants, while `win::MonitorBoundsAt` still asks
  Windows: such a test can change the displays under photos that lie still, and cannot move a
  photo from one of them to another.

### Languages in a test

- **To use another language,** parse an INI text with `[Strings]`, call `ui::strings::SetLanguage`
  with it, and `SetLanguage(nullptr)` afterwards.
- **Whether the texts of a window have room** is asked in a language that nobody speaks:
  `test::CheckTextRoomAsLanguagesChange` in `text_room.hpp` opens nothing itself, but changes the
  language of an open window to a made-up one with every text made longer, and to every built-in
  one. It sees labels, push buttons and check boxes. A text that the window draws itself, a list
  and a toolbar need a check of their own. `[Main] Font=Courier New` in the INI text of a test
  gives a window a font that every Windows has and none shows its messages in.
- **Access letters are checked in the menus as they are at that moment:**
  `test::CheckAccessLettersInEveryLanguage` in `menu_letters.hpp` walks the menu bar of an open
  window. An item that a window adds only in some state is checked only if the test brings
  that state about. "Return to screen" of the Photo Manager is there only while a lost photo is
  selected, and it had the letter of "Resize and rotate" in English.
- **Pictures of the windows in a language that is not built in:** `polarpins_help_shots` reads
  language files from the folder `no languages here` of its output folder. A file there that sets
  `HelpBrowser.Page=help_xx.htm` gets its pictures with `_xx` in their names. In 2026-12 the
  made-up long language was looked at that way, and the pictures of `main` and of the branch were
  compared pixel for pixel.
- **Pictures of the windows in a built-in language without a help page of its own:** the tool
  makes none, because they would take the names of the English ones. Put a copy of the file into
  `no languages here` under the same name, with `HelpBrowser.Page=help_german.htm` or the like:
  it takes the place of the built-in one, and the pictures get `_german` in their names. The
  page need not be there. A second copy with another name, another page and a `Font=` line
  shows the same windows in that font, to compare. In 2026-12 the ten new languages were looked
  at that way, 9 pictures each, and Japanese, Chinese and Korean with and without a font.
- **Japanese, Chinese or Korean letters that look right in a text can be wrong in a heading.**
  The font of an English Windows has none of them, and Windows takes each from another font,
  not always from the same one for the bold letters. Look at a section heading, a toolbar and a
  status bar, not only at a label. And Chinese shares most of its characters with Japanese, so
  without a font of its own a word can come from two fonts.
- **A test that puts a language file into a profile** for the language of its Windows gives it a
  name that sorts before the built-in ones. Of two files for the same language of Windows the
  first by its name is taken, and `chinese_simplified` names `zh-CN` itself.

### Driving the program from outside

- **Drive the whole program on a hidden desktop** by posting to its main window, of the class
  `PolarPins.Main`, what a click would send: from a script with `CreateDesktop` and `CreateProcess`
  (`lpDesktop`), or from a smoke test. The numbers of the messages are in
  `src/app/main_window_messages.hpp`. Without Explorer there are no photos and no tray icon: no
  photo has a window, and no icon is in the notification area.
  - **To reach the windows of the program on its hidden desktop,** use a thread that has moved there
    (`OnDesktop` in `tests/smoke/program_under_test.hpp`). The thread of the smoke tests cannot
    move, because COM has made a window for it. From there, commands can be posted straight to a
    window.
  - **To have the program do a command of a menu,** post `kDeferredCommandMessage` with the
    `Command`, again and again until the window that it opens is there: the program takes the
    command only when it has started. The steps of
    [Looking at the real help window](#looking-at-the-real-help-window) do that with
    `Command::Help`.
  - **To open the Photo Manager,** send `kTrayMessage`, which is `WM_APP + 1`, with `NIN_SELECT` in
    `lParam` to the main window, then `WM_COMMAND`.
  - **To open a menu of the program on a desktop without Explorer,** post the message that asks for
    it to the main window (`OpenMenu` in `test_profile_errors.cpp`): `kPhotoMenuMessage` for the
    menu of a photo, and `kTrayMessage` with `WM_CONTEXTMENU` for the menu of the icon. The menu is
    a window of the class `#32768`.
  - **In a file dialog** use `WM_SETTEXT` on its edit box and `WM_COMMAND` with 1.
- **The smoke tests take the numbers that they post to the program from the program's own
  lists:** the messages of the main window from `src/app/main_window_messages.hpp`, the commands
  of the menus from `Command` (`src/ui/commands.hpp`), and those of a window from its header, as
  `CropBoardWindow::kCmdApply` (`tests/smoke/smoke_helpers.hpp`). A list that they need is in a
  header for that. As long as they had the numbers written out, a command added in the middle
  of the list gave "Options" the next number, and the test that posts it then opened
  another window and still passed, since it only checks that no window appears.
- **A posted `IDOK` goes to the button that has the focus.** `DialogWindow` takes `IDOK` for the
  Enter key and gives it to the push button with the focus, and that may be a button of another
  window of the thread. While a message box was open, `IDOK` posted to the Settings window
  became the button of the box, and the window did nothing.
- **To read what a message of the program says,** send `WM_GETTEXT` to its edit box.
  `GetWindowText` does not ask a window of another process, and gives an empty text there: a check
  that the text names something fails, and a check that it does not passes.
- **The question at exit has the title of the window about trouble with saving,** "Error", and
  both can be there. `FindWindow` gives the first window with a class and a title, also a
  hidden one, so look for the question by its second button (`WaitForQuestionAboutSaving` in
  `test_profile_errors.cpp`).
- **To add a photo to the program from a test,** post `WM_DROPFILES` to its Photo Manager
  (`DropFile` in `test_startup.cpp`). Only a posted message brings the list of files to the other
  process, and the system then frees the memory. With `SendMessage` the list arrives empty, so no
  photo is added, and a test that only checks that nothing was replaced passes. Do not choose a
  file in the open dialog, since Windows remembers such files for the user.
  To add it on top of another photo, drop it on that photo's tile (`FirstTileOf`): a desktop
  without Explorer has no windows of photos. The places of the tiles are in the pixels of the
  program, which is aware of the display scale, and the tests are not.
- **To close the program in the middle of its work,** wait for something that the work leaves on
  the disk, such as the first picture in `images`, and then post `WM_CLOSE` to the main window
  from the thread on its desktop. `PolarPins.exe --quit` does the same, but only after a process
  has started, and the work may be over by then. Nothing says how far the threads of the program
  have come at that moment, so check only what holds however they take turns:
  `PhotosAddedWhileTheProgramClosesAreKept` asks that the list and the folder say the same, and
  that the photo whose picture it saw is among them, and not how many photos there are.
- **To tell the program that Windows shuts down,** send `WM_ENDSESSION` with `TRUE` to its main
  window, with `SendMessageTimeout` (`EndSession` in `test_profile_errors.cpp`). The program has
  saved when the call returns, and then runs on: Windows would end it, and here the test does.
  That time after closing is what `NothingIsSavedOnceClosingHasSavedTheProfile` is about.
- **To ask where a window of the program is, or how large its monitor is,** make the thread aware
  of the display scale for the moment: `SetThreadDpiAwarenessContext` with
  `DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2`, and the old value afterwards (`MainDisplayOn` in
  `test_startup.cpp`). Otherwise the test gets the numbers of a screen at 100%, and they differ
  from what the program counts with at every other scale.

### Profiles and starts of the program

- **Do not start a program with a `STARTUPINFO::lpDesktop` that `CreateDesktopW` did not make.**
  In a restricted environment where `CreateDesktopW` returns `nullptr`, `CreateProcessW` still
  starts the process, `user32.dll` fails to initialize with `0xc0000142`, and Windows shows an
  "Application Error" box on the real desktop for every launch. `HiddenDesktop` aborts the test
  when `CreateDesktopW` fails, and `ProgramCopy::Start` refuses to launch without a desktop handle.
- **A program started with an empty profile folder adds five photos and opens the Photo Manager**
  ([decision 0027](decisions/0027-the-first-photos-are-drawn-by-the-program.md)). A test that
  counts photos or windows, and is not about these, starts it with `--no-welcome`, as
  `ProfileArgument` in `test_startup.cpp` does.
- **A program started with a new profile speaks the language of Windows**
  ([decision 0029](decisions/0029-a-new-profile-starts-in-the-language-of-windows.md)), which is
  another one on every computer, while the tests find windows by their English titles. Both
  arguments of `test_startup.cpp` name `--language=english`. A test about the language of
  Windows cannot change Windows: it puts a language file with `Locale=` for the first of
  `win::PreferredUiLanguages()` into the profile, which the program then has to find on any
  computer.
- **The log begins anew at every start, but the old one is there until then.** A test that
  starts the program a second time and waits for a line that the first start wrote too finds it
  at once, and `--quit` then meets no program. Wait for the main window first
  (`WaitForMainWindow`).
- **A profile that a test has just made has no thumbnails, and one that has been used has
  them.** Without a thumbnail the loader decodes a picture large enough for one, at least 512
  pixels, whatever the photo needs. A side below zero in the list was hidden by that: the
  photos of a new test profile were loaded, and those of a profile with thumbnails were not, at
  every start. A test about the size that pictures are decoded for starts the program once
  before, and waits for the thumbnails (`ProgramLoadsPhotosWhoseNumbersNoScreenHas`).
- **To see that every photo of a profile has been loaded,** open the Photo Manager and count the
  items of its list (`WaitForPhotosInManager` in `test_profile_errors.cpp`). It lists a photo
  once its picture has been decoded. The log has a line only for a picture that could not be
  loaded, and a program that is closed before the loader is done saves the list as it read it.
- **To see what a start costs in memory,** ask for `PeakPagefileUsage` of the process
  (`MostMemoryOf` in the same file) and compare it with a start of the same profile that is as
  it should be, not with a number of megabytes. Eight pictures of 24 megapixels decoded whole
  made 741 megabytes of 14.
- **A profile that a test writes names the monitor as the program finds it**
  (`MonitorsOfTheProgram` and `WorkAreasOfTheProgram` in `smoke_helpers.hpp`). `MakeProfile` once
  named the monitor that a test unaware of scales gets: 2048 x 1152 at 100% for one of 2560 x 1440
  at 125%. While the session was connected, nobody noticed, because the program adapts a photo from
  the monitor of its list to the real one. While nobody is connected, a photo keeps the monitor of
  its list ([decision 0030](decisions/0030-photos-keep-their-monitors-while-nobody-is-connected.md)),
  and the photos added on top of it were placed on a screen of another size:
  `ManyPhotosDroppedOnAPhotoAreAHeapThatStaysOnTheScreen` had 66 failed checks, only in that state.
- **`core::ReadPhotoRecords` gives the photos from the bottom one to the top one,** not as the
  file has them. `PhotoRecord::listIndex` is the place in the file, which is the order of the
  Photo Manager.
- **The list of the photos has the size of a photo with its shadow.** A probe that reads
  `photos.ini` finds `SideLength` larger by the width of the shadow than the limit that the code
  names: 392 for the 384 of a third of the screen.
- **A test cannot be the program that ends.** To see how the program ends after an exception,
  the program of the integration tests starts itself again with `--fail-in-a-window` and a log
  file (`failing_program.hpp`), without a console (`CREATE_NO_WINDOW`), and the test looks at
  the exit code and at the log of that copy. That copy has a slow disk for its log
  (`HeldWrites`): the log writes on a thread of its own, and only a slow disk shows for
  certain whether the program waits for its last line.

### Files and disks in a test

- **A folder that two programs share can be gone between two calls.** Every `ScratchFolder` removes
  `%TEMP%\PolarPinsTests` when nothing else is in it. When the integration tests and the smoke
  tests began to run side by side, one could do that just when `create_directories` of the other
  had found it there and not yet made its own folder in it. Two programs that did nothing else
  lost 12,000 of 40,000 folders. `ScratchFolder` now tries again until its folder is there.
- **What an earlier run has left behind can make a test pass.** The test of that race passed without
  the repair on the computer of the owner: a run that was stopped days before had left a folder in
  the shared one, which was therefore never empty and never removed. A test of such a thing needs
  a `%TEMP%` of its own (`OtherTempFolder` in `test_scratch_folder.cpp`).
- **To make a write fail,** make the old file read-only. Replacing it then fails with error 5, as
  it also does when another program has it open. To make a read fail, hold the file open without
  sharing it, which gives error 32. The same with a folder (`FILE_FLAG_BACKUP_SEMANTICS`) makes
  listing it fail. Its files can still be written, but not renamed. None of this needs a full disk.
- **Asking about a file opens it for a moment.** `std::filesystem::exists`, `last_write_time` and
  `GetFileAttributesExW` do. If `MoveFileEx` with `MOVEFILE_REPLACE_EXISTING` replaces the file just
  then, it fails with error 5, also when the file is opened with every kind of sharing. A smoke test
  that waited for a new thumbnail this way made the program keep the old one, once in CI in 2026-12
  and in 37 of 300 runs when the test asked without a pause. The loader tries again since then. A
  test that waits for a file to be replaced can cause what it looks for.
- **To see that a file is on disk before it gets its name,** note what the code asks of Windows:
  `test::DiskCalls` (`tests/integration/disk_calls.hpp`) puts functions of its own into the
  import table of the test program, in the places of `FlushFileBuffers` and `MoveFileExW`, and
  knows a file by its number on the volume (`FileIdInfo`), which stays when the name changes.
  Nothing tells from outside how much of a file Windows has written down. A read without the
  cache makes NTFS flush the file first. `FSCTL_QUERY_FILE_REGIONS` answers for the cache
  (`FILE_REGION_USAGE_VALID_CACHED_DATA`), but for the disk
  (`FILE_REGION_USAGE_VALID_NONCACHED_DATA`) it gave `ERROR_INVALID_PARAMETER` on NTFS, on
  Windows 11 build 26300. The helper sees the calls of the program's code only, not those
  that WIC or `CopyFileW` make themselves, and it holds for every thread, so one test has one
  of them at a time.
- **To see what the code does while a disk does not answer,** hold what it writes:
  `test::HeldWrites` (in the same file) stands in for `WriteFile` in the import table and keeps
  every write to one file waiting until the test lets go, or makes each take a while. The
  standard library of the program is linked into the test program, so what `std::ofstream`
  writes goes through there too. So does everything that the test program prints, which is no
  file on a disk and is told apart by that. What the thread of the test writes is never held,
  only counted: code that writes on the thread that asks would hang the test, and now fails
  it. Wait until a write is held (`WaitForOne`) before you check what has not happened yet.
  When the time of something matters, as that of a line of the log, make it wait behind an
  earlier write: a thread takes its work at once, and only what comes after waits.
- **Check backups with other programs too,** such as `zipfile` of Python, .NET, `tar` and Explorer.
  Give `tar` a path in Latin letters. Sparse files (`fsutil sparse setflag`) make long jobs and
  Zip64 archives without filling the disk.

### Memory in a test

- **To see what the code does when memory is refused,** refuse it: `test::RefusedMemory`
  (`tests/integration/refused_memory.hpp`) makes `operator new` of the whole test program throw
  `std::bad_alloc` for the piece that the test names, among the pieces of at least so many
  bytes. Count the piece up from 0 until none is refused, and the code goes through every place
  where it asks for much memory (`DecodeGivesAnErrorWhenMemoryIsRefused`). It also counts the
  pieces, so a test can ask that nothing large was asked for at all. It sees only what the
  code of the program allocates, not what WIC and GDI+ allocate for themselves, and it holds
  for every thread, so one test has one of them at a time.
- **WIC asks the C runtime of Windows for its memory,** through its own table of imports. To
  refuse it, stand in for `_o_malloc` there (`MemoryRefusedToWic` in `test_image_codec.cpp`):
  every larger piece came that way on Windows 11 build 26300, in 2026-12. WIC asks for
  little, since it reads a picture some rows at a time: for 6000 by 4000 pixels no piece was
  above 288 000 bytes, for a JPEG, a PNG, a TIFF or a BMP, at any size of the result. **An
  interlaced PNG is the exception:** WIC holds it in one piece that grows with its pixels, 36
  megabytes for 6000 by 4000 of them at 24 bits each, however small the file.
  `SaveInterlacedPng` in the same file makes one, with the option `InterlaceOption` of the PNG
  encoder. Refused, WIC says `E_OUTOFMEMORY`. Its JPEG decoder does not: it says
  `WINCODEC_ERR_BADIMAGE` and writes "Insufficient memory" to the standard error output of the
  program.
- **A picture of any size in a small file:** `test::SaveBlankPng` (`vast_picture.hpp`) writes a
  black PNG with one bit for each pixel, a band of rows at a time. 32768 by 32768 pixels were
  written in about a quarter of a second in 2026-12, and read whole they would take 4 GB.
- **To give the program itself little memory,** put it into a job with
  `JOB_OBJECT_LIMIT_PROCESS_MEMORY` right after it has started (`LimitMemoryOf` in
  `test_profile_errors.cpp`). Windows then refuses it what goes beyond. Choose the limit
  between once and twice the memory that the work under test asks for, nearer to twice, so
  that the first request has room beside all that the program has anyway and the second never
  has. `PeakPagefileUsage` afterwards tells which of them was refused. **Count the limit, the
  peak and the piece in the same megabytes,** and ask of the peak only what the piece itself
  makes of it: at least once the piece, and less than twice. The pixels of 8000 by 8000 are 256
  million bytes, which is 244 megabytes of 1024 times 1024 bytes, as `MostMemoryOf` counts. A
  check for at least 256 passed only while the Crop Board, which another thread was removing,
  still had its picture of 34 megabytes, and failed a few times in a hundred. What else the
  program holds at the moment of the peak depends on which thread is first.

### Other techniques

- **Look at real output without the program:** write a temporary test, not to be committed, that
  calls `RenderPhoto` or sends `WM_PRINTCLIENT`, and saves the result with `ImageCodec::SavePng`.
- **What a library of Windows asks Windows for can be noted too.** A library has an import table
  like the program, and `test::ExchangeImport` takes the library as its third argument.
  `DWrite.dll` calls `CreateFileW` through its table, so a test sees which font files
  DirectWrite opens (`OpenedByDirectWrite` in `test_font_faces.cpp`). Such a test depends on how
  the library is built. Have it do first what must be noted, as reading a font file is there,
  and fail if nothing was. And it shows a fault only where the fault happens: with the fonts of
  Windows alone, the code that opened every font opened none.

### A bench that compares old and new code

1. Get the old version into another folder (`git archive` or `git worktree`) and build
   `polarpins_app` in Release there.
2. Write one `.cpp` file and compile it twice, with the headers (`/I src`) and the
   `build/Release/polarpins_*.lib` of each version. Run `cl` after `vcvars64.bat`, with the flags of
   the project (`polarpins_build` in `CMakeLists.txt`) and `/MT`. The libraries have no list of the
   system libraries they need, so add those that the linker asks for. The codec needs `oleaut32`.

   ```
   /std:c++20 /MT /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00
   ```

3. Use the same pictures for both, copied from where they are, and never change a real profile.
4. A `PhotoWindow` works without the desktop: give it a hidden owner and do not call `Reveal`. Its
   memory is dropped only after 10 seconds without drawing, so sleep a little longer, unless it
   was told to keep none once it has been drawn, as a photo of a profile that is opened is.
5. To see where the time goes, copy `photo_renderer.cpp` under another function name and add
   timers.
6. Compare the pixels too (mean and largest difference), not only the times.
7. Run the old and the new program in turns, and more than one round. For a while the old
   program took 229 ms for what had taken it 127 ms, and its runs differed by 50 ms, so a step
   of 5 ms could not be seen. Half an hour later both programs were steady again, and why is
   not known: the processor showed no load. If the old program differs from round to round,
   wait and measure again. A step that is small beside the whole can also be measured alone.
   Rounds that agree are not enough either, if they are all from the same minute: three rounds
   in turns showed a line of the log 8 microseconds slower with new code, 49 against 40, and
   four rounds a few minutes later showed it no slower, 15 to 18 against 18 to 24.
8. To see whether a call was slow or its thread was not running, take `__rdtsc` and
   `QueryThreadCycleTime` before and after it: the second counts only what the thread itself
   ran. Of the 17 microseconds that a line of the log took, the thread ran 7.
9. Measure what grows with what a computer has on a computer that has a lot of it. The list of
   fonts took 1 ms here, with the fonts of Windows, and 0.7 s with 5000 more. For GDI alone,
   `AddFontResourceExW` with `FR_PRIVATE` gives the measuring program thousands of fonts that
   nothing else sees. DirectWrite does not have those in its system collection: for it the
   fonts have to be installed, which is for Windows Sandbox. As System there
   (`Invoke-InSandbox`), copy the files to `C:\Windows\Fonts`, name each under
   `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Fonts`, call `AddFontResourceW` for each,
   and restart the service `FontCache`. The first program after that takes longer for its
   first list, about a second with 5000 fonts, so run each measurement in more than one
   process. The
   programs of the tests run there as well, without a session of a user, as long as the tests
   asked for show no window.
10. Thousands of fonts can be copies of one. `fontTools` of Python gives a font names with a
    number in them. The number is then replaced in the bytes of the `name` table for every
    copy, and the sum of that table and the one of the file are made again: 5000 files in 14
    seconds. Take a font whose license lets anybody change it under another name, as that of
    JetBrains Mono does, and delete the copies afterwards.
11. A processor with fast and slow cores gives two sets of numbers. On an i7-1360P, a bench that
    Windows moved between them saved the same list in 8 ms in one round and in 13 ms in the
    next, and old code on a fast core looked as quick as new code on a slow one.
    Keep the program on one core, and say which: there `start /b /wait /affinity 0x4` is a fast
    core and `/affinity 0x400` a slow one. The rounds then differ by a few percent.
12. One process can make the next one slower. Five ways of writing the names of the fonts were
    measured in a process each, in turns. After a process that had written every name with
    `DrawTextW`, the next one took 12 ms to choose the same fonts, and 1 ms after any other.
    Let another way go first in every round, and count a number only if the rounds agree.
    A program that measures on other computers has to say what it ran on: the version of
    Windows, the scale, whether the session is one of Remote Desktop, and which effects are on.

### Fuzzing

- **AddressSanitizer of MSVC is a library beside the program,** `clang_rt.asan_dynamic-x86_64.dll`,
  also with `/MT`. A program linked with `/DEPENDENTLOADFLAG:0x800`, as everything that takes
  `polarpins_build` is, cannot load it, so the fuzz targets take `polarpins_code` instead, and
  CMake copies the library beside them.
- **The libFuzzer of MSVC reports `ft:`,** the features of the code that it reached, and no `cov:`.
- **A rule that a value read and saved again is saved the same can miss a NaN.** `CropRatio=nan`
  was saved as `nan` and read back as a NaN, the same each time. Ask for finite numbers as well. A
  finite double can still be too large for a float, which makes it infinite: that is how the
  fuzzer found the angle that was not a number.
- **A fuzz target finds only what one of its rules forbids.** `Picture=..\..\file.jpg` in a list
  of photos was read and saved the same each time, and no access to memory was wrong, so the
  target `profile` passed every run while the program joined that name to the folder of the
  pictures: it showed a file from anywhere and removed it with the photo. A reading of the code
  found it in 2026-12, not the fuzzer. For a value that becomes a part of a path, a size of
  memory or a number of steps, give the target a rule about what the value may be, as it now has
  for the name of a picture.
- **`/RTC1` of Debug and AddressSanitizer do not go together.** Build the fuzz targets in Release,
  with `/Zi` for the names of functions in a report.
- **`tools/fuzz.ps1` throws when a target stops,** and what follows it in the same command is
  not run. In 2026-12 a source was broken on purpose to see a new rule of a target fail, with
  the line that puts it back after the script: the source stayed broken until it was put back
  by hand. Put it back in a `finally`, or in a command of its own. The input that stopped the
  target stays in `out\fuzz\crashes` after that.
- **Format only texts that have `{}` in English.** `core::ResolveTranslation` makes a format string
  of a translation only then, with its braces doubled. Any other translation comes back as it is,
  and `std::vformat` throws on a `{` in it. In 2026-12 every text that the program formats had a
  placeholder, and the fuzz target `language` checks only those.

## Build and tools

### MSBuild and CMake

- **A running `PolarPins.exe` cannot be replaced.** Close a copy that you started with
  `PolarPins.exe --quit` before building, and ask before closing one of the person at the computer,
  or build in another folder meanwhile, as `tools/tests_in_sandbox.ps1 -Build` does. Otherwise the
  linker fails, and tests started afterwards run the **old** program. Check that the build
  succeeded before you believe them.
- **Do not edit sources while a build is running.** An object file compiled from the old text can
  end up newer than the edited file. MSBuild then keeps it, and the new tests never run, although
  everything passes. Check that the names of the new tests appear in the output.
- **A source put back from a copy keeps the time of the copy,** with `Copy-Item` as with Explorer:
  the time of its last change, and not the time of now. The build takes it for unchanged. A source
  that had been broken on purpose, to see the tests fail, was put back from a copy. It was then
  older than the object files of the broken code, MSBuild did not compile it again, and the tests
  ran the broken code: 14 checks failed that should have passed. Another time six sources were
  broken on purpose to see the tests fail, and put back from copies made before: the next build
  linked the objects of the broken ones, and 29 checks failed in Windows Sandbox for code that was
  sound. And after a changed header came back that way, MSBuild kept objects that were built from
  the other text, and every test program crashed. Put a file back with `git checkout` or by writing
  it, or give it the time of now afterwards, `(Get-Item $file).LastWriteTime = Get-Date`, and check
  that the build compiled the file.
- **MSBuild did not notice a changed `.inc` file** in a bench in the temporary folder. Touch the
  `.cpp` file that includes it.
- **A bench outside the repository keeps the libraries that it was linked with.** Building the
  program does not build the bench. Its pictures of "the new code" came from the code before the
  last change, and only a comparison with a fresh drawing showed it. Build the bench before every
  measurement.
- **Options after `--` take the place of those of the build preset.** With `"nativeToolOptions":
  ["/m"]` in the preset, `cmake --build --preset release -- /v:m` ran MSBuild without `/m`. CI lost
  it that way when it took up the presets, on 2026-12-09, and nobody noticed. `"jobs": 0` in the
  preset gives `/m` and stays. Add `-v` to see the command that CMake runs.
- **`/m` does not compile the files of a project side by side,** only projects that do not need each
  other. On two processors it took 81 of 427 seconds off the Release build, and 108 together with
  `/MP`.
- **Every worktree has a `build` folder of its own.** When the owner tries a change, give him the
  full path of the program built from its branch. In 2026-12 he tried new access letters in the
  build of another worktree, of an older branch, where they were not, and they seemed not to work.

### The coverage script

- **The smoke tests are skipped while Polar Pins runs** (exit code 77). `tools/coverage.ps1` then
  does not check its minimums.
- **The coverage tool always returns 0.** The script reads the line "N tests, 0 failed checks"
  instead, so keep the output of `test_framework.hpp` in that form.
- **The programs that the coverage tool instruments load a library from beside them,**
  `static_covrun64.dll`. A program linked with `/DEPENDENTLOADFLAG:0x800`
  ([decision 0040](decisions/0040-the-program-file-asks-windows-for-its-protections.md)) then ends
  at once with `0xC0000135`, a library not found, and prints nothing. In 2026-12 the script then
  reported every layer at 0 lines, not a failed test. It now builds without the flag, and fails
  when a test program prints no result.
- **Do not cut the script off with a pipe.** `coverage.ps1 | Select-Object -First N` stops it, but
  MSBuild goes on, and the next run fails with "The build failed". Put the output into a variable.

### C++ and the headers of Windows

- **`small` is a macro** in `rpcndr.h`, which comes with the COM headers. Do not use it as a name.
  So is `interface`, which stands for `struct`: a variable of that name gave errors about a
  conversion, lines away. So are `far` and `near`, which stand for nothing. The test of the
  help pane had a `small` and a `far` in it on its first day, and the test of its screen
  readers a `near` and a `far`. A probe had a `far` in a struct in 2027-01: the compiler
  named a syntax error at the `=` after it, and then ended with an internal error.
- **UI Automation needs the COM headers, which `WIN32_LEAN_AND_MEAN` leaves out of
  `windows.h`.** Without `<ole2.h>` before `<UIAutomation.h>`, `interface` is no macro, and the
  errors point into the Windows SDK as if it were broken.
- **A COM object of several interfaces is a `win::ComObject`, not a `Microsoft::WRL::RuntimeClass`.**
  RuntimeClass builds a hierarchy of seven classes and more for three interfaces, which
  SonarQube Cloud counts against the class (S110). It also has a member named `value`, which a
  parameter of that name hides: `/W4` reports it (C4458), and the build takes that for an error.
- **The `&` of a `ComPtr` is not its address:** it gives the place for what the pointer holds, to
  hand to a function that fills it. For a list of such pointers, as the brushes of
  `HelpPageView`, take `std::addressof`.
- **A struct with a `std::map` or a `std::unordered_map` in it is copied when its vector grows.**
  In the library of MSVC the move of these two allocates, so it is not `noexcept`
  (`std::is_nothrow_move_constructible_v` says so), and a vector then copies its elements to
  their new place instead of moving them. The index of the keys of `IniDocument` is therefore
  one map of the document, by the number of the section and the name of the key, and not a map in
  each section.
- **clang-format sorts the includes of a block,** and a header of Windows that needs another one
  before it then does not compile: `<shellapi.h>` before `<windows.h>` fails in its first lines.
  `.clang-format` keeps `<windows.h>` first. A header that has to stand before another for any
  other reason gets a block of its own, with an empty line after it, because the blocks keep
  their order.
- **clang-format undoes what is laid out by hand.** A table with one `case` in a line gets a line
  for every statement, a list with a row for each group gets a line for every name, and a text in
  two parts, as in `"\xFF\xFE" "A"`, is put into two lines. Put such a place between
  `// clang-format off` and `// clang-format on`, and look at what `python tools/format.py` has
  changed before a commit
  ([decision 0059](decisions/0059-the-sources-are-formatted-by-clang-format.md)).

### Resource scripts, icons and pictures

- **`rc.exe` reads all of a `.hpp` file.** From an included `.h` or `.c` file it takes only the
  lines of the preprocessor, but `resource.hpp` and `version.hpp` are read as resource scripts
  ([decision 0046](decisions/0046-headers-end-in-hpp.md)). A line such as
  `constexpr int kValue = 1;` there fails the build with `error RC2135 : file not found: kValue`.
  Put only `#define` lines and comments in them.
- **Two resource scripts with icons cannot be linked into one program.** `rc.exe` numbers the
  pictures of the icons from 1 in each script, and the linker stops with `CVT1100: duplicate
  resource`, type `ICON`, name 1, whatever numbers the icons themselves have. Include one script in
  the other, as `test_resources.rc` includes `note.rc`. Explorer shows the icon with the lowest
  number, wherever it stands in the script.
- **`make_icon.ps1` can change an icon whose drawings did not change:** not its pixels, but a few
  bytes of the PNG frame. Name the icons to make, as in `-Name notes\*`, or leave the others out of
  the commit.
- **`System.Drawing.Icon` cannot load the 256-pixel frame.** It gives the one of 64 pixels. Use
  `LoadImageW` with `LR_LOADFROMFILE`.
- **Two PNG files with the same pixels can differ in their bytes.** Four pictures of the help that
  were made again in 2026-12 did, a few days after the first ones, and the WebP files packed from
  them did not. To see whether `make_screenshots.ps1` changed a picture, compare the WebP files or
  the pixels.
- **Pillow's `Image.getbbox` looks only at the alpha of a picture that has one.**
  `ImageChops.difference(a, b).getbbox()` was `None` for two screenshots whose colors differed,
  and they passed for the same. Pass `alpha_only=False`, or count the pixels of every channel.
- **A mark of CC0 on a page is a claim of whoever uploaded the photo.** Of seven photos taken from
  such pages in 2026-12, one said in its own data that it may be used "if found on pexels.com", and
  another had an e-mail address in it. Read the EXIF, IPTC and XMP data of a file before you use
  it. Wikimedia Commons names the author and the source of each, and its search takes
  `haswbstatement:P275=Q6938433` for CC0.

### Pictures and pages that pass through an agent

- **A picture pasted into the chat with an agent comes as another file.** Two photos of an image
  model came at 2000 pixels on the longer side, packed again, and without their mark of origin
  (C2PA), while the files that the model gave had 2304 and 2494 pixels and the mark. Take the file
  that the model gave: ask for it, or compare the pixels of the files that are on the computer.
- **An HTML page sent for review may be shown as a fixed picture,** without scripts and with
  `data:` images missing. Put drawings into the page as inline SVG, and try it with the policy
  `default-src 'none'; style-src 'unsafe-inline'` first.

### The hooks of Claude Code

`tools/claude_hooks.py` is what `.claude/settings.json` has Claude Code run
([decision 0124](decisions/0124-hooks-of-claude-code-keep-three-rules.md)). Seen with Claude Code
2.1.341 in 2026-12.

- **What a hook at the end of a turn says in `additionalContext` sends the agent on again.** The
  hook told the agent once, with exit code 2, that the checks of the repository failed. The second
  time it only wanted the person to know, and wrote `additionalContext`: the agent got that as
  well, answered, the turn ended again, and so on until the limit of turns. `systemMessage` is shown
  to the person as "Stop says: ..." and the agent does not get it: `answer_at_the_end`.
- **Try a hook in a turn that needs no person.** In a worktree of the branch, with the settings,
  the script and something that the checks refuse,
  `claude -p "Reply with one word" --output-format stream-json --verbose --max-turns 6` runs a turn
  and ends it. Its records show what the hook said to the agent ("Stop hook feedback") and to the
  person. `--disallowedTools "Bash PowerShell Edit Write NotebookEdit Agent"` keeps that agent
  from putting anything right. The run leaves a folder with its name under `~/.claude/projects`.
- **A `cd` into another worktree moves the session there,** and what the agent does next lands in
  that worktree. Start such a command in brackets, `(cd out/copy && ...)`, or use `git -C` and full
  paths.
- **The settings are read again while a session runs.** A hook that was written into
  `.claude/settings.json` refused the next command of the same session. A mistake in the script
  would reach the next command as fast. So the script ends with exit code 1 when it breaks: for
  Claude Code that is a hook that failed, not a refusal, and the commands ran while a name was
  missing in the script.
- **The end of a turn sees the whole folder, also what the agent has not made.** The first hook
  told the agent that the checks had to pass, whoever had left the source that they refused: the
  agent would have "put right" unfinished work of the owner after a turn that only answered a
  question. The script now runs the checks at every prompt as well (`at_a_prompt`), keeps the
  agent going only for what they had not found then (`new_among`), and tells the person about
  the rest.
- **Claude Code calls it a prompt when a subagent reports,** not only when the person writes: the
  file of the script had the turn of a session as going on again right after the report of its
  subagent. Its documents say the same of a message from another session and of a scheduled
  task, and that a turn which is stopped before its end has no end for a hook. A hook that writes
  something down "at the start of a turn" has to know whether a turn is going on, and a turn
  goes on while a subagent is at work: the event at the end of a turn lists such tasks
  (`at_work`), and the script keeps it with what the checks found (`keep_turn`).
- **A fix is reviewed like the code that it puts right.** The fix for a command inside double
  quotes passed its own 100 checks and 48 breaks made on purpose, and took the program away from
  every command around such a command. The author's tests had no command with a program or an
  option after the inner one. A reviewer that compared the old and the new script on 250 command
  lines found it.
- **A reader of commands is tried with what a shell does, not with what the rule names.** The
  tests of the first hook had `cmake` at the start of a command, after `&&` and in `$(...)`. A
  review asked what else Bash runs: `"$(cmake ...)"` inside double quotes, `pwsh -c cmake ...`
  word by word, and a `<<` in `print(1 << 3)` that hid every line after it.
- **What a session did with a question of a hook is in its records.** The `.jsonl` file of the
  session under `~/.claude/projects` has a `permissionDecision` for every tool: `"source": "hook"`
  for a refusal, and `"source": "user_temporary"` when the person allowed it once.

### Python scripts

- **Python starts a program by its full path only.** `subprocess.run(["build/Release/x.exe"])`
  fails with "The system cannot find the file specified", although the file is there:
  `CreateProcess` does not take a relative path with forward slashes. Use `os.path.abspath`.
- **An option that takes a number can get 0.** `if arguments.letters:` took `--letters 0` for "no
  size was named": `tools/site_widths.py` then measured with the two usual sizes and said that
  all was well. Ask `is None`, and refuse a number that cannot be meant where the option is read.

### SonarQube Cloud and GitHub

- **A project of SonarQube Cloud cannot be bound to another repository.** Its documentation names
  *Administration > General Settings > Repository binding*, but in 2026-12 the project of Polar
  Pins had no such page, and others have reported the same. When the public repository was made
  ([decision 0081](decisions/0081-the-public-repository-begins-with-one-commit.md)), the old
  project was deleted and the new repository imported. The free plan would not have taken both,
  each with 35,000 lines in private projects. The states of the issues marked by hand went with
  the old project: write them down before, with the rule, the file and the line of each, and mark
  them again after the first analysis.
- **GitHub prints the variables of a repository in the logs of workflows,** and anyone can read the
  logs of a public repository. A value that names the AWS account, such as the ARN of a role, goes
  into a secret. A condition (`if:`) cannot see secrets, so check a variable there.
- **Give the analyzer the whole file before a push.** The SonarQube connector of an agent analyzes
  a file that it is sent (`analyze_code_snippet`). A model sent it `tools/claude_hooks.py` without
  the tables of its self-test, to have less to write, and it found nothing. The analysis of the
  pull request then found five things, all in those tables: `python:S1192`, a text that is written
  out more than three times. A table of cases names what it expects, as `SELF_TEST_COMMANDS` names
  the verdicts, and does not repeat a text.
- **That analyzer does not see all that SonarQube Cloud sees.** It has no PowerShell among its
  languages, and it found nothing in two scripts of Python in which the analysis of pull request
  101 then found `pythonsecurity:S8707`: a path from the command line that goes into `write_text`
  or `mkdir`. That gave the new code a security rating of C, and the quality gate failed. The
  analysis of a pull request does read PowerShell. There it found a function with the name of a
  command of PowerShell itself, `Get-Package` (S8625), and `$null` on the right of a comparison
  (S8641). In a new script, ask `Get-Command` about the name of each function, and write
  `$null -eq`.

### Partner Center

From 2026-12-29, when the listings of the Microsoft Store went in:
[submission.md](../packaging/store/submission.md#importing-the-listings) has the way that worked.

- **A folder with many pictures, imported into Partner Center, gets the address refused.** With
  one `.csv` file and 84 pictures, 143 MB, the import stood still at a third, and then the network
  in front of the site answered "Access Denied" to everything from that address, for a while that
  evening: less than two hours. Signing in again did not help. Import the texts first, as one
  file, and then the pictures of one language at a time.
- **A file for Partner Center that leaves a text out takes that text away,** as the documentation
  of Microsoft has it: an empty cell of a text removes what went in before, while an empty cell of
  a picture leaves the picture. Nobody tried that. The files of the later steps were made for it,
  and nothing was lost: each repeated every text of the steps before it, and had a caption only
  where the picture was in already or came with it.

## Windows Sandbox and Remote Desktop

`tools/shots_in_sandbox.ps1`, `tools/tests_in_sandbox.ps1`, `tools/release_in_sandbox.ps1`,
`tools/package_in_sandbox.ps1`, `tools/setup_in_sandbox.ps1`, `tools/desk_in_sandbox.ps1`,
`tools/probe_in_sandbox.ps1`, `tools/make_store_screenshots.ps1` and `tools/sandbox_session` do
what this section describes. The eight scripts share the set-up of the sandbox, in
`tools/windows_sandbox.ps1`.

### Starting a sandbox and sharing folders

- **`wsb.exe` is not on the path.** It is an alias of the app, in
  `%LOCALAPPDATA%\Microsoft\WindowsApps`. `wsb start --config` with the XML of a configuration
  starts a sandbox without a window and prints its id. `wsb exec` returns the exit code of a
  command, but not its output.
- **A file put into a shared folder after the start may not be seen in the sandbox.** `-File` of
  PowerShell then ended with -196608. Put everything there before the start, and send scripts with
  `-EncodedCommand`.
- **Lines appended in the sandbox to a file in a shared folder can be lost.** In 2026-12 a log
  written with `Add-Content` kept its first line only, and nothing failed. Keep the file in the
  sandbox, and copy it into the shared folder, each time under a new name.

### A session of Remote Desktop in the sandbox

- **Remote Desktop in the sandbox listens only to the sandbox's own window** while `ContainerMode`
  under `HKLM\System\CurrentControlSet\Control\Terminal Server` is 1. With 0,
  `fDenyTSConnections` 0, the firewall rules `RemoteDesktop-UserMode-In-*` and `TermService`
  restarted, port 3389 answers this computer. A sandbox that had its own window closed itself at
  that restart, one without a window did not.
- **Sign in as a user made for the run,** a member of Remote Desktop Users (S-1-5-32-555), so that
  the session begins at the scale asked for. A scheduled task with an `AtLogOn` trigger and an
  interactive principal runs in that session, and the user can write to a shared folder.
- **Remote Desktop Connection warns about a file of settings,** which is not signed, and waits for
  a click. Its control (`MsRdpClient9NotSafeForScripting` in `mstscax.dll`) takes the same settings
  without a file. The scale is `DesktopScaleFactor` of `IMsRdpExtendedSettings`.
- **The control does not connect on a hidden desktop.** `Connect` fails with `E_OUTOFMEMORY`, also
  with a larger heap for the desktop. A window on the real desktop connects, and nobody sees it if
  DWM cloaks it (`DWMWA_CLOAK`), it lies beyond the right edge of the virtual screen, has
  `WS_EX_TOOLWINDOW` and `WS_EX_NOACTIVATE`, and is shown with `SW_SHOWNOACTIVATE`.
- **Redirect nothing to the session.** With the clipboard shared, a picture depends on what the
  owner has copied: see "The picture of the Crop Board depends on the clipboard" under
  [What a captured picture depends on](#what-a-captured-picture-depends-on).
- **A sign-out on the other side ends the session with an extended reason of 2 or 12**
  (`ExtendedDisconnectReason`). `GetErrorDescription` calls both "an internal error".
- **A disconnected session can be had in the sandbox,** where it disturbs nobody. Never close,
  lock or sign out the session of the person at the computer for it. `Disconnect` of the control
  closes the connection and leaves the session there. After its `OnDisconnected` event, `Connect`
  comes back to that session, with `ClearTextPassword` set again, and with another
  `DesktopWidth`, `DesktopHeight` or `DesktopScaleFactor` if the screen is to be another one.
  `tools/sandbox_session` does that with `--disconnect-file` and `--reconnect-file`, when a
  script in the session has written each file into the shared folder, and
  `tools/tests_in_sandbox.ps1 -Disconnected` runs the tests so (see
  [tests/README.md](../tests/README.md)). The script in the session asks
  `WTSQuerySessionInformationW` for the state, since `WinDisc` comes a moment before the session
  counts as disconnected. In 2026-12 a small program there also wrote down the monitors
  (`GetMonitorInfoW`), the messages about the display and the places of the windows, ten times a
  second; it was not kept. The session has the monitors of the computer that connects, so two
  monitors need two here.
- **A sign-out right after a connection came back can be lost.** The session counted as active
  half a second after the file that asked for the connection was written. A `logoff` at that
  moment did nothing: the session stayed, and `polarpins_sandbox_session` waited for its end. In
  the next run a `logoff` three seconds later worked. The script in the session now waits, and
  tries again.
- **A script for the session that Windows PowerShell 5.1 cannot read does nothing, and says
  nothing.** The task ends at once, nobody signs out, and `polarpins_sandbox_session` waits for
  its `--timeout`. In 2026-12 a function was named `Data`, which is a keyword there, and the run
  stood for five minutes without a log. Have `powershell.exe`, which runs the script there, read a
  new one before the sandbox starts: `[System.Management.Automation.Language.Parser]::ParseFile`
  names every error with its line.

### The Windows of the sandbox

- **Windows in the sandbox is not the one of the computer.** In 2026-12 it was build 26100
  Enterprise on 26300 Pro, and the pictures still matched those made on the computer, pixel for
  pixel. After an update of Windows, compare the pictures before you keep them.
- **Windows in the sandbox does not know which font stands in for another.** The fonts of the
  computer are all there, but two lists of the registry under
  `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion` are not. `FontLink\SystemLink` has one
  value, where the computer has one for every font of Windows, and `FontSubstitutes` has no
  `MS Shell Dlg`. Without the links, a text in the font of Windows, as in a menu, shows
  Japanese and Chinese characters as empty boxes, while Korean ones and everything in a font
  that is named are right: the first pictures of the Japanese and Chinese help had such menus.
  Without `MS Shell Dlg`, GDI+ takes other fonts than on the computer for the letters that a
  font without links of its own lacks, as Trebuchet MS and Arial are. A Japanese caption of a
  photo had the letters of a Korean font, small and far apart, also after the sandbox had the
  links. `tools/shots_in_sandbox.ps1` now gives the sandbox both lists of the computer before
  anyone signs in there, and the captions came out as on the computer. Which font GDI+ had
  taken was found by a script that laid out the caption as a path (`GraphicsPath.AddString`)
  in a dozen fonts, on the computer and in the sandbox, and compared the sizes of the letters.
  Since then captions are laid out by DirectWrite, which chooses such fonts itself
  ([decision 0037](decisions/0037-captions-are-laid-out-by-directwrite.md)). Whether the sandbox
  still needs the lists for them was not tried. With the links, a Japanese menu at 100% came out as on the computer, in a font that is not
  smoothed there. So `polarpins_help_shots --menu-fonts` still gives the menus the font of
  each language, see
  [decision 0032](decisions/0032-the-help-in-every-language-of-the-interface.md). Look at a
  picture of every new language before you keep it.
- **A Windows in another language can be had there, if the computer has that language.** The
  sandbox has the display languages of the computer (`HKLM\SYSTEM\CurrentControlSet\Control\MUI\UILanguages`),
  in 2026-12 English and Russian. `Set-WinUserLanguageList` with one of them first, run as the user,
  and a new sign-in make Windows show itself in it, and then `GetUserPreferredUILanguages` names
  it. Without the new sign-in nothing changes, and a language that Windows cannot show itself in
  is never named, wherever it stands in that list. The program says in its log which languages
  Windows named for a new profile.
- **The Windows App Certification Kit runs in the sandbox, but not from its own folder alone.**
  Without the rest of the Windows SDK it ends with "The system cannot find the file specified". Map
  the whole of `C:\Program Files (x86)\Windows Kits\10` read-only to the same place, and write that
  path as `KitsRoot10` under `SOFTWARE\Microsoft\Windows Kits\Installed Roots`, also under
  `WOW6432Node`. Its installer also registers seven libraries, which `regsvr32` does in the sandbox:
  `binaryinfo`, `compresslib`, `filetrace`, `certcom`, `appprelaunchlib`, `appxman` and `prchauto`.
  Without them the kit goes on, and in 2026-12 it said that the program is not DPI-aware and has
  files for another processor. Its log, in `%LOCALAPPDATA%\Microsoft\AppCertKit`, said "Class not
  registered". The user has to be an administrator there and signed in. The task needs `-RunLevel
  Highest`. A run takes about a minute. `tools/package_in_sandbox.ps1 -Kit` does all of this.

### Pictures of the screen in the sandbox

- **After the first sign-in in the sandbox, the Start menu can lie over everything.** In 2026-12
  pictures of Setup copied from the screen showed the Start menu instead. `PrintWindow` with
  `PW_RENDERFULLCONTENT` takes what the window itself draws.
- **The taskbar in the sandbox, for a picture of the whole screen.** On build 26100 the search box
  went only with the policy `SearchOnTaskbarMode`, set for the computer before the sign-in:
  `SearchboxTaskbarMode` of the user did nothing. A new icon near the clock is among the hidden
  ones until `IsPromoted` is 1 in its key under `HKCU\Control Panel\NotifyIconSettings`, which is
  there once the program has run. Explorer has to start anew for both that and `HideIcons`.
- **A click on the icon near the clock leaves its hint on the menu.** The window of the hint
  (`Xaml_WindowedPopupClass`) lay on the menu for as long as that was open, more than twelve
  seconds. For a picture, post the message that the taskbar would send, `kTrayMessage` with
  `WM_CONTEXTMENU`, while the pointer is somewhere else.
- **A caret blinks, so a picture of the screen has it or has it not, by chance.** In 2026-12 four
  of the 14 pictures of the properties for the Store had the caret in the field of the caption.
  Waiting until two pictures in a row are the same does not help: the caret is there for half a
  second and away for half a second. `HideCaret` is for the thread that owns the window, and no
  other can call it. A script that takes pictures of the running program asks `GetGUIThreadInfo`
  where the window in front has its caret:
  `tools/store_shots/desk.ps1` leaves that place out when it compares two pictures, and saves
  one in which the place looks like the field beside it. The flag `GUI_CARETBLINKING` does not
  say whether the caret is there at the moment: it was set in every answer.
- **Pictures at even intervals can keep step with a caret.** The script first waited 250 ms
  after each picture of the screen. In the sandbox one picture then came 330 ms after the last
  and the next 720 ms, again and again, which together is the 1060 ms from one showing of the
  caret to the next, and every picture but the first had the caret: 19 in a row, in four
  languages of 14 in one run and in three in the next. Why every second picture took so long
  was not found. With each wait 60 ms longer than the one before, every language had a picture
  without the caret among its first three.

### A real desktop for clicks, keys and notes

- **A real click on a real desktop can be had in the sandbox.** Explorer there is the real one,
  with the desktop window that owns the photos, and `GetForegroundWindow` answers as on the
  computer, which it does not on a hidden desktop. A script at the sign-in of the session can
  start the program with a new profile, which gets five photos, find its windows by class and
  title (`EnumWindows`), have the main window do a command as the smoke tests do
  (`kDeferredCommandMessage`), click with `SetCursorPos` and `mouse_event`, and look at what is
  there afterwards: the window in the foreground, and whether a window of the class
  `PolarPins.ShadeWall` is visible. `WindowFromPoint` says before a click what lies at its place,
  and an empty place of the desktop is one where it gives the list of the icons, `SysListView32`
  in `Progman`. Clicks at two places in turn make no double click. In 2026-12 such a script made
  the clicks on the desktop that showed why the other photos stayed dimmed (see
  [Windows and Z-order](#windows-and-z-order)), in a session at 100%. That script was not kept.
  `tools/desk_in_sandbox.ps1` does the same since 2027-01, with the functions of `user32.dll`
  in `tools/desk_trial/desk.cs`.
- **Who may take the foreground can be tried there, with keys.** A script starts a program as a
  person does with Win+R, the path typed key by key (`VkKeyScanW`, `keybd_event`), and Enter: the
  program that Explorer then starts may come to the foreground, as one from the Start menu. A
  start by the script itself is no comparison for it. The script has just sent a click, Windows
  then lets it take the foreground too, and what it starts as well: in 2026-12 such a start
  brought a window forward just as the keys did. Compare with a copy of the program built without
  the call in question, as for `AllowSetForegroundWindow` in
  [tried.md](tried.md#a-second-start-of-the-program). `SPI_GETFOREGROUNDLOCKTIMEOUT` says whether
  Windows locks the foreground at all. In PowerShell, `$null` for a string of a function of
  Windows arrives as an empty text, so `FindWindowW` looks for a window without a title: pass
  `[NullString]::Value`. The step `start` of `tools/desk_in_sandbox.ps1` starts the program so.
  It waits for the Run dialog by its class, `#32770`, which is the same in every language.
- **To have a window of the program open in the background there, start the program anew for each
  round,** give the foreground to a window of Explorer with a click, and post the command. In
  2026-12 a program that no click had reached yet opened its window behind that one every time.
  Once one of its windows had been clicked, the next one mostly came to the front by itself, also
  after a click on the desktop and with another window opened and closed in between.
- **What flashes can be written down there.** A second thread of such a script walks the
  top-level windows about every millisecond and notes the windows of the program from the
  highest one down, with the window in the foreground, each time that two walks in a row agree and
  differ from the last note: [The order of the photos](#the-order-of-the-photos) says why one walk
  is not enough. A third one copies the screen (`BitBlt` from `GetDC(nullptr)`, about 30 times a
  second for a part of 1000 x 700) and says for one place of each photo whether it shows the photo
  as it was, at half its brightness, or something else. A profile with thirty photos in a heap is a
  `photos.ini` of seven lines for each and pictures in one color, which `System.Drawing` saves.
  `keybd_event` presses Win+D and chooses in a menu: after the right button on a photo, Up goes to
  the last item. The button of the program on the taskbar is found by UI Automation
  (`System.Windows.Automation`, under the window of the class `Shell_TrayWnd`) and has the name of
  the program, not of the window: "Polar Pins - 1 running window". In 2026-12 these notes showed
  what the owner had seen, and what no test on a hidden desktop shows: the order that Windows
  undoes, and a photo that sinks through the heap one window at a time.
  `tools/desk_in_sandbox.ps1` writes such notes now. For a heap of any size, a line of them
  counts the photos that lie one under another, and names only the three that the steps work
  with. `tools/watch_windows.ps1` writes the notes of the order alone, on the desktop of a
  person, without a click or a key.
- **The menu of another program can be read, so a script need not count its items.** The
  window of a menu that is open has the class `#32768`, and answers the message `MN_GETHMENU`
  (0x01E1) with its menu. `GetMenuItemCount`, `GetMenuStringW` and `GetMenuState` take that
  handle from any program of the session, as they take the one that `GetMenu` gives for the
  menu bar of a window. `tools/desk_trial/desk.cs` finds an item by how its text begins, and
  says how often Up leads to it from below, whether it is checked, and which number it has for
  `WM_COMMAND`. The script of 2026-12 pressed Up once, twice or three times, and posted the
  command of an item of the Photo Manager by a number that it had from the sources of that day.
- **A window that opens later can lie over the place that a script is to click.** The Photo
  Manager of a new profile opened over the properties of a photo, and the script found no free
  place in their title. A window is as wide as its title only where nothing is over it, and the
  search for a place leaves out the ends, where the icon and the buttons are. The script moves
  the second window below the title of the first, with the middle of its own title beside it,
  and notes where the two are. An empty place of the desktop is no other: the script looked for
  one at its start, and in every second round its click "on the desktop" went to a window of
  Explorer that it had put there itself, while the notes said "click on the desktop". It looks
  for the place before each click now, and notes where it clicked.
- **What Windows asks of a window can be noted by the program itself.** For one investigation
  in 2026-12, a build wrote a line for every `WM_WINDOWPOSCHANGING` and `WM_WINDOWPOSCHANGED`
  of a photo and of the layer: the window that it was to go under, the flags, and the time
  from `QueryPerformanceCounter`, which every process has the same and the script that walks
  the windows can note too. A window of the program is named by its photo, any other by its
  class. For the first window of a move, the places of that window, of the photo and of the
  desktop in the Z-order tell where the move leads. That showed in one run what a week of
  guessing would not have: the one request for all the windows, its order, and that it comes
  when nothing is to change. The lines were in a header that four sources included, put in by
  a script and taken out by another that also gives the sources the time of now
  (see [MSBuild and CMake](#msbuild-and-cmake)). None of it is in the repository.
- **Where the program stands still can be caught there, also in a release.** A thread of a probe
  sends `WM_NULL` to the main window every millisecond with `SendMessageTimeout`. When an answer is
  late, another one writes a minidump of the program (`MiniDumpWriteDump`), and `cdb` shows the stack
  on this computer, with the symbols of a build with `/Zi` and `/DEBUG`. Write that of the program
  first: one of Explorer takes up to a second, and the pause is over by then. In 2026-12 that
  showed in one of 100 openings what a clock alone had not explained. A hook
  (`WH_CALLWNDPROCRET`) that sleeps does the opposite: it holds the program up at a message of one's
  choice, so that something rare can be seen every time.
- **The Sandbox does not show everything that the owner's desktop shows.** With a copy of his
  profile of 153 photos and his steps, the notes had every move of Windows that explains what he
  saw, and the screen never had a photo gone: not at 16 to 32 looks a second, and not with
  every message made half a millisecond slower. The Sandbox said that it is build 26100, and his
  Windows is 26300. A profile is copied into the Sandbox from a folder that is mapped read-only,
  to a place where the program can write.
- **A recording of the screen can be read picture by picture.** The owner recorded a flash with
  the Snipping Tool. `Windows.Media.Editing.MediaComposition` gives the picture at any moment of
  a video (`GetThumbnailAsync` with `VideoFramePrecision.NearestFrame`), in Windows PowerShell
  5.1, which can call the Windows Runtime; its list of clips is reached through the interface
  (`ICollection<MediaClip>.Add`). Pillow says which pictures differ from the one before. Which
  photos a picture shows follows from the places in `photos.ini` and from the thumbnails of the
  profile: that is how the 27 lowest of 153 were found to be the ones that were left.
  `tools/video_frames.ps1` takes the pictures out of a video, and `tools/frame_sheets.py` says
  which differ, puts them on a sheet, and compares two of them at the places of the photos.

## Shell and encoding

### Git Bash and PowerShell

- **Heredocs of Git Bash can spoil backslashes,** also through Python: `\n` becomes a real line
  break. Once `"\xFF\xFE"` in `EncodeText` became characters in UTF-8, and the program would have
  written a profile that it could not read. Write lines with backslashes with an editor. After
  editing sources with a script, search them for characters that are not ASCII.
- **Git Bash changes arguments that look like paths.** `/m` for MSBuild becomes a path, and `//` is
  changed too. Run builds from PowerShell, and keep patterns in a file.
- **PowerShell splats a single string letter by letter.** A pipeline that gives one item gives a
  string, not a list: `cmake --build build --target @targets` passed `p` to MSBuild as a project.
  Wrap the pipeline in `@()`.
- **Windows PowerShell 5.1 writes what a program prints in UTF-16** when it is redirected with `>`
  or `*>`. The output of the tests, saved so in Windows Sandbox, had a zero byte after every
  letter, and `grep` found nothing in it. `tools/tests_in_sandbox.ps1` redirects with
  `cmd.exe /c`, which keeps the bytes as the program wrote them.
- **`Start-Process -Wait` of Windows PowerShell 5.1 also waits for what the process starts.** It
  waited for Setup, and then for the program that Setup had started again, until that was closed.
  `tools/release_in_sandbox.ps1` starts Setup with `-PassThru`, reads `Handle` at once, or
  `ExitCode` can stay empty, and calls `WaitForExit()`.
- **`Test-Path` on a folder that is being deleted fails with "Access is denied"** under
  `$ErrorActionPreference = 'Stop'`, as it did while the uninstaller removed the folder of the
  program. `[IO.Directory]::Exists` answers `$true` or `$false`.
- **In Windows PowerShell 5.1 a single object that PowerShell made itself has no `Count`.** A
  function that ends with `@(...)` still gives one item back alone. A process or a file answers 1
  to `.Count` then, but an item of `Get-StartApps` answers nothing: the check "it is in the list
  of apps, once" of `tools/package_trial/use.ps1` failed with the one app in its hand. Put `@()`
  around the call, where the result is counted.
- **`throw` does not end a script in a session that passes errors over in silence.** With
  `$ErrorActionPreference = 'SilentlyContinue'` the script goes on with its next line. A check at
  the top of a script that must not run where it is, as the scripts of the sessions in Windows
  Sandbox, which sign out at their end, is only a check once the script has set the preference
  itself. Try such a check with every value of it. Where the lines of a script are run one by
  one, as when they are pasted into a console, a `throw` ends nothing either, and a `finally`
  at the end still runs: `tools/desk_trial/session.ps1` keeps the answer of its check, asks it
  again as the first line of its `try`, and signs out only if it was yes. A copy whose `try`
  had nothing but that line, with a text in the place of `logoff`, was fed to `powershell.exe
  -Command -`, which runs a script so, and did not get to the text.
- **A path in square brackets is a pattern to `Set-Content` and `Test-Path`, unless they are
  given `-LiteralPath`.** `Set-Content (Join-Path $folder 'settings.json') -Encoding UTF8` in a
  folder `work [1]` failed with "A parameter cannot be found that matches parameter name
  'Encoding'", and `Test-Path` said that a file which was there was not. `New-Item` with such a
  path for a folder, and `Copy-Item` with one as its destination, took the brackets as they are.
- **How a path is written does not say which folder it is, so a script deletes only what it has
  made in the same run.** A tool that deleted its work folder first compared the whole paths of
  the folders that were to stay with it, letter by letter. A blank or a dot at the end of the
  name, the short name that Windows gives a folder with a long one, and a link to the folder
  from elsewhere each went past that, and a profile in the folder was deleted. A file with a
  name of its own, put into the folder and looked for in the others and the folders over them,
  held against those, and not against a link to a folder in it. Three reviews found a way past
  each check. `tools/desk_in_sandbox.ps1` now makes a folder for each run, with a name that
  nothing else has, in the folder that it is given, and deletes that one alone: there is
  nothing left to compare.
- **Windows PowerShell 5.1 gives a program a path that ends in a backslash with the closing
  quote eaten,** when the path has a blank: `robocopy 'D:\my copies\profile\' ...` ended with
  16, and PowerShell 7 copied. Tab completion writes a folder that way. Take the backslash off
  before the call.
- **`Add-Type -ReferencedAssemblies` of PowerShell 7 takes the assemblies that are named, and
  not those that it takes by itself.** C# that Windows PowerShell 5.1 compiles with
  `-ReferencedAssemblies System.Drawing` then has no `List<>` and no `Thread`, and `Bitmap` is
  in another assembly there. `tools/watch_windows.ps1`, which loads `tools/desk_trial/desk.cs`,
  and `tools/video_frames.ps1`, which calls the Windows Runtime, say that they are for Windows
  PowerShell 5.1, and stop in PowerShell 7.
- **`-f` comes before `+`.** In `('a {0} ' + 'b' -f $x)` only `'b'` is formatted, and `{0}`
  stays as it is. A text that a line has no room for goes into a variable first.
- **`powershell.exe -Command` with a script and more arguments joins them to one text,** and the
  script gets no `$args`. `-EncodedCommand` takes a script with quotes of both kinds as it is,
  with the values written into it.

### Encodings and line ends

- **The help pages and the language files are UTF-8 with a signature** (BOM). Some editors and tools
  drop it when they rewrite a file, and some write a new file without one. The sources are UTF-8
  without one, and all line ends are LF (`.gitattributes`). A help page without the signature still
  looks right in an editor and in a browser. But the program takes its bytes for the code page of
  Windows (`win::DecodeText`): three of the ten new pages were first written without the
  signature, and the only sign was a test that looked for the names of the interface in their text.
  `HelpPagesBeginWithTheMarkOfTheirEncoding` asks every page for it now.
- **The log has CRLF line ends,** because it is written in text mode.

### File names, paths and the profile folder

- **`std::filesystem::path` compares names with their case, Windows does not.** `00001.JPG` and
  `00001.jpg` are one file. To know whether a name is taken, ask the disk (`exists`), not `==`.
- **A name can be a device and no file, and which names are depends on the Windows.** To a
  Windows 10, `COM1.jpg`, `con.ini` and `nul .txt` in any folder are the serial port, the console
  and the device that holds nothing: what follows the first point does not count, nor do spaces
  before it. On Windows 11 build 26300, asked with `GetFullPathNameW` on 2026-12-11, only `NUL`
  without an extension was still the device, and the others were files of their folder. So a
  test on the newer Windows sees nothing of this, and a file that it makes there under such a
  name cannot be made on the older one, where the bytes go to the device. A name that comes
  from a file of someone else goes through `core::IsPlainFileName`, which has the longer list,
  that of Windows 10. A test asks Windows before it makes such a file (`IsFileToWindows` in
  `test_language_catalog.cpp`), and takes `NUL` for it, which every Windows has and which
  takes what it is given: no test opens a port, a printer or the console. Windows also drops
  points and spaces from the end of a name, so `a.jpg.` is the file `a.jpg`.
- **A path can be longer than `MAX_PATH`.** A buffer of that size cuts it without an error, and the
  cut path still begins with real folders: the log once landed beside the folder of the program,
  named after a piece of its name. Ask for the path of the program with `win::ExecutablePath()`. A
  test reaches such a folder only through `\\?\`, and `ScratchFolder` cannot remove it, see
  `ProgramLogsNextToItselfInADeepFolder`.
- **A program started from a packaged app (MSIX) may get a redirected `%APPDATA%`** and work with
  another copy of the profile. This also happens to programs started by some agent tools. Use
  `--profile` for tests, and leave it to the person to start the real program, from an ordinary
  terminal.
- **Windows reckons `%APPDATA%` from the variable `USERPROFILE`,** as long as nobody has moved the
  folder elsewhere. A program that is started with another value there has its `%APPDATA%` and
  `%LOCALAPPDATA%` in that folder, so a test can start Polar Pins without `--profile=` and never
  reach the real profile (`AccountIn` in `tests/smoke/account_folder.hpp`). Changing `APPDATA`
  itself does nothing: the program asks `SHGetKnownFolderPath`. That function answers a process as
  it did the first time, whatever the variable says since, so ask a new process whether it worked.
