# 0101. A second start shows the Photo Manager of the copy that runs

Accepted, 2026-12. The owner chose it on 2026-12-22, before the program goes to the Microsoft
Store.

## Context

The program has no window that opens with it. What it shows of itself is its icon in the
notification area, and Windows 11 puts a new icon among the hidden ones. One copy runs per session,
and a start while it ran ended without a word. From the Start menu, or with "Open" in the Microsoft
Store, that looked like a program that does not start. The menu of a photo has neither the Photo
Manager nor the settings nor "Close", so whoever did not find the icon had no way to them.

## Decision

- **A second start asks the copy that runs for its Photo Manager, and ends.** That copy does what
  it does for a click on its icon: it opens the window, or brings the open one to the foreground.
  While a click on the icon does nothing, as while the profile is being opened or a dialog of
  Windows is open, a second start does nothing either.
- **It asks with a message that Windows registers by name**, `PolarPins.SecondStart`
  (`app::SecondStartMessage`), posted to the main window. The copy that runs may be of another
  version. One that does not know the name does nothing, where a number of the program's own list
  could be another message there.
- **It first lets that copy take the foreground** (`AllowSetForegroundWindow`). Windows lets the
  program that the user has just started come to the foreground, and not one that has been running.
- **It looks for that copy on its own desktop only.** The lock is one per session, and a window is
  found on the desktop of whoever looks for it. So the copies that the tests start on hidden
  desktops never open a window of the copy that the person at the computer runs.
- **What else is on its command line is not looked at.** A second start with `--backup=` or
  `--restore=` did nothing before, and now shows the window in which both can be done.

## Why not the alternatives

- **A message that the program is already running.** It tells the user what is wrong and not where
  the program is, and it would be one more text in every language.
- **Showing the icon.** Windows gives a program no way to take its icon out of the hidden ones.
- **A window of the second copy.** The photos and the profile belong to the first one.

## Consequences

- With two copies that both start with Windows, such as an installed one and the one from the
  Store, the later one opens the Photo Manager of the other at every sign-in. Only one of them can
  run, and the help says so.
- A script or an agent that starts the program on the desktop of the person at the computer, while
  a copy runs there, opens the Photo Manager of that copy
  ([lessons.md](../lessons.md#measuring-the-z-order)).
- No test has a foreground window: a hidden desktop has none. That the Photo Manager comes to the
  foreground, and that it does not without `AllowSetForegroundWindow`, was tried with real keys in
  Windows Sandbox, and the owner tried a second start on his desktop
  ([tried.md](../tried.md#a-second-start-of-the-program)). What is left to try is on the
  [roadmap](../roadmap.md#windows).
