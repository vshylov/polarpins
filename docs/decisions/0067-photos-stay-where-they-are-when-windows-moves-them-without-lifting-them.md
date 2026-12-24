# 0067. The photos stay where they are when Windows moves them without lifting them

Accepted, 2026-12. Made on 2026-12-15, after the owner had seen all the photos of a large heap
flash when a window of the program opened or closed. He tried it on his desktop the same day,
and the flash was gone.
[Decision 0108](0108-the-photos-follow-the-icons-into-another-window-of-the-desktop.md) adds a
desktop that lies over its photos: they go up to it from the top one down, and sooner.

## Context

The photos are owned by the desktop window of Explorer
([decision 0001](0001-photo-windows-owned-by-the-desktop.md)). Whenever that window is moved in
the Z-order, Windows moves all that it owns as well: when the desktop becomes the active window,
as after a click on it or when the last window of the program closes, when Win+D raises it over
the other programs, and when it goes down again because another window is activated. Windows
does it with one request for all of them. The top one is put under a window of another kind, and
each of the others under the one before it, **in the order that they had when Windows began**.
Every window is asked first (`WM_WINDOWPOSCHANGING`), then all are moved, then every window is
told (`WM_WINDOWPOSCHANGED`).

What that did was written down on 2026-12-15 by a build that noted these messages, in Windows
Sandbox (build 26100, 125% on 2560 x 1440) with a copy of the owner's profile of 153 photos in a
heap ([what has been tried](../tried.md#all-the-photos-of-a-large-heap-gone-for-a-moment) has the
numbers):

- **Nothing to change, and 154 windows moved.** When the menu of a photo closed, the desktop was
  the active window for a moment. Windows asked the layer and the 153 photos in under a
  millisecond, took 3 to 8 ms to move them to where they were, and 8 ms to tell them.
- **One photo back, by moving all the others.** With a photo brought forward for the window
  that had just opened, Windows had the order from before. It did not put that photo back
  under the others: it put the layer and 142 photos over it, one after another.
- **The desk answered each message.** Since the day before, it applied its order again whenever
  a window told of another place ([lessons](../lessons.md#windows-and-z-order)), which meant
  looking through all the windows of the desktop once for every photo.

On the owner's desktop, Windows 11 build 26300, a recording of the screen at 30 pictures a
second showed more than the Sandbox ever did. When the question before a deletion opened after
Win+D, two pictures had only the 27 lowest photos of the 153, with the icons of the desktop
where the others had been. Then, for some 80 ms, the layer lay over all the photos, also over
the one that was to stay bright. Only then was the picture right. The photos that were gone were
the ones that Windows had already taken down, from the top one, while the desktop that Win+D
had raised was still up.

## Decision

1. **A move by somebody else is refused unless it lifts the window.** The program moves its
   windows without their owner (`SWP_NOOWNERZORDER`, `win::Window::PlaceUnder`), so any other
   move in the Z-order is not its own. A photo window and the layer ask the desk before such a
   move (`PhotoDesk::HoldPlace`), and the desk keeps the window where it is, with `SWP_NOZORDER`,
   unless the move would put it over a visible window of another kind that it lies under now.
   That is what Win+D needs, when the photos go up with the desktop. A window that is to go
   under another window of the desk gets the answer that this one got: Windows asks them all
   before it moves any, so where they lie at that moment says nothing.
2. **The order is put right once, and not from inside the message.** A window that has another
   place tells the application (`PhotoDeskListener::OnDeskDisturbed`), which starts a timer
   again each time, and the desk applies its order 30 ms after the last of them
   (`PhotoDesk::KeepOrder`). A message that the application posted to itself did not do: when
   Explorer moves the desktop, the news comes from its thread, a tenth of a millisecond apart,
   and the posted message was handled between every two of them, 469 times for 463 windows.
3. **The desk goes down to the desktop by itself.** Kept in place, the photos lie over the
   windows of other programs once the desktop has gone down. 150 ms after the last time that
   Windows asked or moved one of its windows, the desk looks whether a visible window of
   another kind lies between it and the desktop, or the desktop over it
   (`PhotoDesk::Settle`). Then it puts its windows right over the desktop, **from the lowest one
   up**, each under the window that lies over the desktop, in one request
   (`DeferWindowPos`). The windows that have gone down lie under those that have not, as they
   belong, so at no moment does a photo lie over one that it belongs under. Windows does it
   from the top one down.

## Why not the alternatives

- **Only answering faster,** by leaving the order alone inside the message. Windows would still
  move every window, in an order of its own and from the top down.
- **Refusing every move.** The desktop that Win+D raises would come to lie over the photos.
- **Going where Windows asks, but from the lowest window up.** When Windows asks, nothing has
  moved yet, the desktop included, and where it will be is not in the question.
- **Going down at once,** with the message that puts the order right. That message can come
  while Windows is still asking: its questions come from another thread, one for each photo,
  and took 20 ms for the 153. In a test, a heap that had been lifted went down again because
  its owner had not followed yet.
- **`HWND_BOTTOM` for the lowest window, with its owner.** Windows then moves the desktop and
  all that it owns itself, again from the top down. The layer did that when it was made while
  the desktop was raised: the notes had the desktop and all the photos go to the bottom with
  it.

## Consequences

- **After Win+D, the photos lie over the windows of other programs for some 150 ms** when the
  desktop has gone down. If it went down later than that, they stay there until Windows next
  asks one of them, as when the desktop becomes the active window: in the Sandbox, Windows
  itself left them there until then. The desk does not look by itself from time to time: a
  window of another program that keeps itself right over the desktop would be pushed up again
  and again.
- **A new move of a window of the desk in the Z-order has to leave the owner out,** or the desk
  refuses it as somebody else's. The two that cannot, a photo and the layer that are put right
  over the desktop when they are made, say so themselves (`placing_`).
- **What Windows does with the desktop when its windows stay** is its own matter. In the Sandbox
  it went down without them. In a test with a window that stands in for it, Windows hung that
  window under the lowest photo instead. A desktop that stayed raised because of that was not
  seen. The notes of the order of the windows would show it: the desktop over the minimized
  windows of other programs after a window of the program had been activated.
- **No test has Explorer.** The tests move the windows as Windows does, with one request and
  its flags (`test::MoveAsWindows`), on a desktop with a window that stands in for Explorer's.
  They show what the desk answers and does, and not what Windows asks on a real desktop:
  [lessons](../lessons.md#windows-sandbox-and-remote-desktop) say how that was written down.
