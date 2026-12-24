# 0108. The photos follow the icons into another window of the desktop, as they are and at once

Accepted, 2026-12. It adds to [decision 0001](0001-photo-windows-owned-by-the-desktop.md), which
knew only one reason for another owner: that Explorer had started again. It also adds to
[decision 0067](0067-photos-stay-where-they-are-when-windows-moves-them-without-lifting-them.md).

## Context

The photos are owned by the top-level window that holds the icons, `SHELLDLL_DefView`. Explorer of
Windows 10 has two such windows in turn. When Win+D shows the desktop, the icons go from `Progman`
into a `WorkerW`, and when a window is opened again they go back. `Progman` stays all the while.

A timer that looks for a new Explorer every two seconds found another owner each time, and every
photo got a new window and was drawn again. On 2026-12-24 that was seen on a Windows 10 22H2 with
177 photos: they were gone from the screen for seconds, twice for each Win+D.

What Windows does there was noted on the same day, on the same computer:

- **Explorer raises the `WorkerW` over the windows of all programs, and leaves behind what
  `Progman` owns.** It lay over the photos 10 to 70 ms after the icons had moved, and once 200 ms
  after. The screen showed it 0.1 to 0.5 seconds after the key. So the photos were gone before the
  timer came, too, and staying with the old owner is no way out.
- **The photos are asked nothing.** In 36 times Win+D no question of the kind that decision 0067 is
  about came, neither on the way up nor down. As long as they have the old owner, nobody but the
  program brings them up.
- **A window can get another owner** with `SetWindowLongPtrW` and `GWLP_HWNDPARENT`. It stays as it
  is drawn. It also stays where it lies in the Z-order, which can be under its new owner.
- **Windows tells of it**: `EVENT_OBJECT_PARENTCHANGE` for `SHELLDLL_DefView`, 6 to 70 ms after the
  key that shows the desktop, and before the `WorkerW` is raised.

## Decision

1. **If the old owner is still there, the photos and the dimming layer get the new one and stay as
   they are** (`win::Window::ChangeOwner`): no new window, and nothing is drawn. If it is gone,
   Explorer has started again, and the windows are made anew as before.
2. **The program hears of it from Windows** (`win::DesktopWatch`, a hook with `SetWinEventHook` for
   that one event) and follows at once. The timer stays, for a new Explorer and in case the news does
   not come.
3. **If the desktop lies over the photos already, they first go over it, and then get it for their
   owner** (`PhotoDesk::EnsureAttached`). While Windows was busy with Win+D, 177 new owners took up
   to 130 ms, and 1 ms when it was not.
4. **On the way up the top photo goes first,** each of the others under the one before it, and on the
   way down the lowest one, as decision 0067 has it (`PhotoDesk::LieOnDesktop`). So no photo lies
   over one that it belongs under at any moment. Going up from the lowest one, a picture of the
   screen had photos in a wrong order. Which way it is, and where to, comes from one look at the
   order of all windows: Win+D changes it while the program asks for one window after another.
5. **A desktop that lies over its own photos is put right after 30 ms** (`PhotoDesk::KeepOrder`), and
   not only after 150 ms. It happens when Windows raises the desktop while the photos are becoming
   its own. A desktop that has yet to come after its photos is another matter, and `Settle` waits
   for that as before.

## Why not the alternatives

- **Staying with the old owner.** The photos lie behind the desktop that Win+D has raised.
- **`Progman` for the owner, always.** The same.
- **Only the timer.** The photos would be gone for up to two seconds after Win+D. A timer that comes
  often enough would look through all the windows of the desktop many times a second, for something
  that happens a few times a day.
- **A hook for the foreground window** (`EVENT_SYSTEM_FOREGROUND`). It comes for every change of the
  window in use, which the decisions
  [0066](0066-a-window-told-that-it-is-not-active-is-not-the-foreground-window.md) and
  [0106](0106-a-window-tells-that-its-title-is-drawn-as-active.md) left it out for. Another parent
  is rare, and it is exactly what has happened. A hidden desktop has this event, so a test can
  have it too.
- **A window of the program between the desktop and the photos,** which alone would get another
  owner. It would save the 177 changes, but what Win+D does with windows that are owned by an owned
  window would have to be tried on every Windows.

## Consequences

- **For some milliseconds the desktop can lie over the photos.** It was 12 to 114 ms, and once
  258 ms with 177 of them, while programs that measured kept Windows busy. No picture of the screen
  lacked a photo.
- **If Windows raises the desktop late, the photos are its own by then,** and Windows brings them up
  itself, as it seems from the lowest one up. That was seen once, and a picture of the screen had
  5% of the area of the photos in a wrong order for a moment.
- **The way up is checked, and gone a second time from the lowest photo up** if Windows has left some
  behind. It did so in the smoke test, on a hidden desktop, without an error and for good. Why is not
  known, and a real desktop has not shown it.
- **The log has `Moved N photo(s) to desktop`** for each Win+D on Windows 10, and `Attached` only
  when the windows are made anew.
- **On Windows 11 the icons stay in `Progman`,** so nothing of this happens there, but for points 4
  and 5 if the desktop ever lies over the photos.
- **The tests** have a stand-in for the desktop with two windows (`test::StandInDesktop::Raise`,
  `Lower`). They show that the windows stay the same, their order and that the news comes, and not
  what Explorer does. [What has been tried](../tried.md#wind-on-windows-10) has that.
