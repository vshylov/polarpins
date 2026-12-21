# 0080. A photo added while nobody is connected takes the monitor of the others

Accepted, 2026-12. The owner chose it on 2026-12-18 from three ways. It replaces what
[decision 0030](0030-photos-keep-their-monitors-while-nobody-is-connected.md) says about a photo
that is put on the desktop while nobody is connected to the session. The rest of that decision
stands.

## Context

While nobody is connected to a session, Windows lists one monitor named `WinDisc` in place of the
real ones. The photos that are there keep their monitors then. A new photo had none to keep, so it
took the stand-in, and found the real monitor by its origin afterwards.

Nobody can add photos while nobody is connected. But the files of one drop are placed one after
another, as the loader finishes them, so the connection can be closed in the middle of a batch.

With one monitor nothing was wrong: the stand-in has its place, its size and its scale. With two
monitors the stand-in is as wide as both, and begins at 0. Reckoned with the code of the program, for
a monitor of 2560 x 1440 at 125% and one of 1920 x 1080 at 100% on its left, and with the photos
adapted to the resolution, as they are by default, those added on top of

- one at 1900 on the primary monitor came back around 1085, some 800 pixels left of it;
- one at -900 on the left monitor came back around -465, a quarter larger than it, with the primary
  monitor for theirs.

It was found on 2026-12-17 because a test gave a photo a monitor of another size than the stand-in.

## Decision

**While the monitor that Windows finds for a new photo is the stand-in, the photo takes one of those
that the photos there keep** (`core::MonitorForNewPhoto`):

- **Added on top of another one, it takes the monitor of that photo.** The heap is laid out on that
  monitor too, with its scale and its edges.
- **Added on no other one, it takes the one that has its place,** among the monitors of the photos
  with a window, or the nearest of them. Its place is near the middle of those photos.
- **If there are no photos, it takes the stand-in,** as the five photos of a new profile do.

## Why not the alternatives

- **Leave it.** It takes two monitors, Remote Desktop and a batch that is still loading, and no
  photo is lost. But the photos know the right monitor, so it costs next to nothing to ask them.
- **Let the photos wait until somebody connects.** The real monitors and their work areas would be
  known then. But the photos would not be on the desktop until then, and a program that is closed
  before would have to place them anyway.
- **Remember the monitors that Windows listed last.** A program that starts while nobody is connected
  has never seen any. The photos of the list know theirs.

## Consequences

- The work area of a real monitor is not known while two of them have one stand-in. The whole
  monitor counts then (`core::WorkAreaOf`), so the heap on a photo near the taskbar may reach behind
  it.
- While somebody is connected, nothing changes.
- The owner tried it on 2026-12-18 in his session with two monitors, see
  [what was tried](../tried.md#many-photos-added-on-top-of-another-one).
- `NewPhotosAreOnTheMonitorOfThePhotosThatAreThere` in the smoke tests notices it only in a
  session that nobody is connected to (`tools/tests_in_sandbox.ps1 -Disconnected`). The unit tests
  take heaps on photos of two monitors through stand-ins of three sizes anywhere.
