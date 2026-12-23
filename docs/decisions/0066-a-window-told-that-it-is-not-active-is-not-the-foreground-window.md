# 0066. A window that was told that it is no longer active does not count as the foreground window

Accepted, 2026-12. The owner chose it on 2026-12-15 among three ways that he was shown, after he
had seen the other photos stay dimmed when the properties of a photo had lost the foreground.
[Decision 0106](0106-a-window-tells-that-its-title-is-drawn-as-active.md) adds the way to the
foreground that comes without `WM_ACTIVATE`.

## Context

While a window that works on photos is in the foreground, its photos come forward and the others
are dimmed: the properties of a photo with their color choosers, the question before a photo is
deleted, a Crop Board, and the Photo Manager if it is set to. `Application::UpdateShading` decides
which photos those are. Each of these windows tells it when `WM_ACTIVATE` comes, the program posts
a message to itself, and with that message it asks `GetForegroundWindow` which window it is now.
The message is posted because the foreground window is still the old one while `WM_ACTIVATE` is
handled.

That was not late enough. The photos are owned by the desktop window of Explorer
([decision 0001](0001-photo-windows-owned-by-the-desktop.md)), so the thread of the program and
the thread of that window share an input queue. When the desktop takes over, as after a click on
an empty place of it, the thread of Explorer does it: it sends `WM_ACTIVATE` to the window that
loses, waits for the answer, and only then notes the desktop as the active window of the queue.
The program answers and takes its posted message at once. If it is the faster one,
`GetForegroundWindow` still names its own window, nothing changes, and no further message comes:
the other photos stay dimmed until a window of the program is activated again. A click on the
window of another program then changes nothing either.

Measured on 2026-12-15:

- **A model**, two threads of one program on a hidden desktop, one with a window that owns a
  window of the other: the posted message still saw the old active window in 88 and in 96 of 200
  rounds. Without the owned window, and so with two queues, the windows did not hear of each
  other at all.
- **The program itself with Explorer**, in Windows Sandbox (build 26100, 100%), with real clicks:
  after a click on the desktop the shade stayed 33 times of 40, and 19 of 20. After a click on
  the window of another program it stayed 0 times of 40. The thread of such a window has a queue
  of its own, and Windows makes that one the queue in the foreground before the old window hears
  anything.

No test had seen it. A hidden desktop has no foreground window, so nothing is ever dimmed in the
program as the smoke tests run it.

## Decision

**A window of the program counts as the one in the foreground only if Windows names it and has
not told it otherwise.** Every top-level window notes what `WM_ACTIVATE` last said
(`TopLevelWindow::active`). `UpdateShading` still asks `GetForegroundWindow`, and then the window
itself:

- the editors in `PhotoEditors::AttendedBy`, where the properties answer for their color choosers
  too (`PropertiesWindow::IsActiveIn`);
- the Photo Manager in `UpdateShading`.

A window that has heard `WA_INACTIVE` is not the foreground window, whatever
`GetForegroundWindow` says for the next moment. So the answer no longer depends on which thread
is faster.

## Why not the alternatives

- **Being told by Windows: `SetWinEventHook` with `EVENT_SYSTEM_FOREGROUND`.** It comes after the
  change, whichever window loses. It would also come for changes that no window of the program
  hears of, but none such is known. It is one more way into the program, a test on a hidden
  desktop cannot have it, and whether it comes when the desktop takes over inside one queue
  would have had to be shown first.
- **A timer that asks again while photos are dimmed.** It asks all the time for something that
  happens once, and the shade would go a moment late, by up to its interval.
- **Asking later:** a second posted message, or a short wait. How long the other thread takes is
  its own business. Any wait is either too short now and then, or can be seen.
- **Going by `WM_ACTIVATE` alone.** A window can be the active one of its thread while another
  program is in the foreground: on a hidden desktop every window that the tests open is. Photos
  would be dimmed for a window that the user is not working in.

## Consequences

- **A new window that brings photos forward has to be asked the same.** For an editor that is
  one line in `AttendedBy`. `test_photo_editors.cpp` asks the editors about a window while
  another one of the thread is active (`ActiveElsewhere`), which is what the program asks them
  in that moment, and `ManagerKnowsWhenAnotherWindowHasBecomeTheActiveOne` holds the Photo
  Manager to its word.
- **The other direction was not seen and is not guarded.** When a window of the program becomes
  the active one, its own thread does it, and the queue has the new window before `WM_ACTIVATE`
  comes. A window that was the active one before and only comes to the foreground is another
  matter: [decision 0106](0106-a-window-tells-that-its-title-is-drawn-as-active.md).
- **Whether photos are dimmed is still not in a test,** since that needs a foreground window.
  [What has been tried](../tried.md#the-shade-after-a-click-on-the-desktop) says what was seen
  with a real desktop, and [lessons](../lessons.md#windows-sandbox-and-remote-desktop) how to
  have one that disturbs nobody.
