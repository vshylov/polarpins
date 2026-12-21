# 0030. Photos keep their monitors while nobody is connected to the session

Accepted, 2026-12. [Decision 0080](0080-a-photo-added-while-nobody-is-connected-takes-the-monitor-of-the-others.md)
replaces what it says about a photo that is put on the desktop meanwhile: among other photos it
takes the monitor that they keep, and the stand-in only if there are none.

## Context

When a Remote Desktop connection is closed without a sign-out, the session goes on, and Windows
takes all its monitors away. In their place it lists one of its own making, named `WinDisc`,
until somebody connects again. The same name is known from a session that another user has
taken the screen from.

The program took that monitor for a real one. `core::ChooseMonitor` did not find the name of a
photo's monitor, so it took the monitor with the same origin, which is `WinDisc` for the photos
of the primary monitor, and the nearest one for all the others, which is `WinDisc` too. The
photos of a second monitor were moved onto it and measured anew, and when the real monitors came
back, every photo belonged to the one at (0, 0).

On 2026-12-06 this was tried in Windows Sandbox, in a Remote Desktop session of its own with one
monitor of 2560 x 1440 at 125% (Windows 11 build 26100):

- `WinDisc` had the place, the size, the scale and the work area of the monitor before it. No
  `WM_DISPLAYCHANGE` came when the connection was closed. So with one monitor, a program that
  was running saw nothing.
- A program that was started and closed while the session was disconnected wrote `WinDisc` into
  the profile as the monitor of every photo. Two photos that the profile had on a monitor on the
  left, 1920 x 1080 at 100%, were saved in the middle and on the right of the stand-in, 6% larger.
- When the connection came back, the monitor was `\\.\DISPLAY17` where it had been
  `\\.\DISPLAY1`, and one `WM_DISPLAYCHANGE` followed.

It was found because a test wanted every monitor to have the name of a display, and failed
whenever the tests ran with the owner's Remote Desktop connection closed.

No choice was put to the owner: nothing that a user is used to changes, and no other outcome
seemed wanted than photos that are where they were.

## Decision

**While every monitor that Windows lists is named `WinDisc`, a photo keeps the monitor that it
has, with its place and its size (`core::IsDisconnected`, asked in `core::ChooseMonitor`).
Nothing changes then, so nothing is saved.**

- **The program knows the state by the monitors themselves,** the same list that the photos are
  measured against, and does not ask Windows about the session.
- **A photo without a monitor takes the stand-in,** as one from a file that names none: it has
  nothing to keep. So does whatever is put on the desktop meanwhile, such as the first photos
  of a new profile. They find the real monitor by its origin afterwards.
- **When the monitors come back, the photos look for theirs as after any change:** by the name,
  then by the origin, then the nearest one. A Remote Desktop session gives its monitor another
  name with every connection, so there it is the origin that finds it
  ([decision 0022](0022-a-photo-knows-its-monitor-by-its-name.md)).

## Why not the alternatives

- **Ask Windows whether the session is connected** (`WTSQuerySessionInformation`, or
  `WM_WTSSESSION_CHANGE`). The answer and the monitors change at different moments: the session
  was active again 0.3 seconds before its monitor was a real one, and had `WinDisc` a moment
  before it counted as disconnected. It would also be one more library for the program. The
  tests do ask, to see that the name means what the program takes it for.
- **Follow the stand-in, and remember the monitor to go back to.** Every photo would have two
  monitors, also in the profile, since the program can be closed meanwhile.
- **List no monitor at all then** (`win::EnumerateMonitors`). `ChooseMonitor` already keeps a
  photo's monitor when there is none. But a new photo and a window still need a monitor to be
  measured on, and the stand-in has the size and the scale of the screen that was there.
- **Leave it.** With one monitor only the name in the profile was wrong. With two, the photos of
  the second one would come back on the primary monitor.

## Consequences

- A photo comes through a disconnected session unchanged, to the last bit, whichever monitor it
  is on and whether the program runs through it or is started or closed meanwhile. The unit
  tests take photos of two made-up monitors through it, with stand-ins of two sizes.
- In Windows Sandbox, the program with this change, started and closed in a disconnected
  session, left `photos.ini` as it was, byte for byte. A session that came back with a screen of
  1280 x 720 at 100% had its photos adapted to that, as after any change of the monitor.
- The owner tried it in his own session with two monitors, with the program running while the
  connection was closed and opened again, and started while it was closed: the photos stayed
  on their monitors, and both monitors came back under new names. While such a session is
  disconnected, Windows lists one `WinDisc` as wide as both monitors side by side, at (0, 0),
  which was looked at on 2026-12-13. Which messages come then, nobody has looked at. See
  [what was tried](../tried.md#a-remote-desktop-session-that-is-closed-and-opened-again), and
  [the roadmap](../roadmap.md) for what was not.
- A photo without a monitor that takes the stand-in of two monitors is moved sideways when
  they come back. That stand-in is as wide as both, and the photo then takes the primary
  monitor by its origin, with its place reckoned from the one to the other: on 2026-12-13,
  with monitors of 2560 and 1920 pixels, a photo at 640 came back at 366, and one that lay on
  the left monitor stayed there with the primary one for its monitor. All five photos of that
  day stayed on the screen. By the same reckoning, the five photos of a new profile, which
  were seen to lie in the middle of the stand-in, would come to the middle of the primary
  monitor, which was not tried.
- If Windows ever gave the name `WinDisc` to a monitor that somebody sees, the photos would not
  follow it. `EveryMonitorHasItsOwnName` in the integration tests checks, whenever it meets
  that name, that Windows itself does not go on calling the session active.
- Qt knows the monitor by the same name, and treats it as a screen that is there only for a
  while (`qwindowsscreen.cpp`).
