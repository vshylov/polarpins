# 0001. Photo windows are owned by the desktop's top-level window

Accepted, 2026-11.
[Decision 0108](0108-the-photos-follow-the-icons-into-another-window-of-the-desktop.md) adds what
happens when the desktop gets another window while Explorer runs on, as on Windows 10.
Windows 10 and monitors with different display scales have been tried since: see [what has been
tried](../tried.md#windows).

## Context

Photos have to lie over the wallpaper and under all programs, with smooth transparent edges. They
have to stay when Win+D shows the desktop, and come back after Explorer restarts. Windows has no
documented way to put windows there. On Windows 11 the icons are in `SHELLDLL_DefView`, which lies
inside the window `Progman`. Other versions may move it into a top-level `WorkerW`.

A prototype showed four cards, each attached in another way. This is what was seen on Windows 11
build 26300 in 2026-11. The prototype was removed in 2026-12, before the repository was opened,
and it shares no code with the program. To try it on another Windows, take it from the history
from before the opening, which stays private
([decision 0081](0081-the-public-repository-begins-with-one-commit.md)): there
`git restore --source 7d0e165 prototypes/desktop_embed` puts it back, and its `embed_diag.cpp`
shows the cards.

| | A layered window that is | Drawn | With Win+D |
| --- | --- | --- | --- |
| A | a child of `SHELLDLL_DefView` | Yes | Stays |
| B | top-level, owned by `Progman` | Yes | Stays |
| C | top-level without an owner, at the bottom of the Z-order | Yes | Disappears |
| D | a child of `Progman` | Never | |

## Decision

Variant B. `win::FindDesktopRoot` finds `SHELLDLL_DefView` and takes its top-level window as the
owner. Photos (`PhotoWindow`) and the dimming layer (`ShadeWall`) are layered `WS_POPUP` windows
with that owner.

## Why not the alternatives

- **C and D** do not work, as the table shows. D looks like the natural choice, but is not drawn at
  all.
- **A** works as well, but puts the photos among Explorer's own child windows, in the coordinates of
  their parent. A top-level window has screen coordinates, and one `UpdateLayeredWindow` call moves,
  resizes and redraws it.

## Consequences

- The owner belongs to another process, so the photos share an input queue with Explorer. That
  leads to [0002](0002-nothing-slow-on-the-ui-thread.md).
- When Explorer ends, the photo windows get no `WM_DESTROY`. `TaskbarCreated` came up to about ten
  seconds late. So a timer compares the owner of every window with the current desktop window
  (`PhotoDesk::EnsureAttached`). Do not rely on messages alone.
- An owned window stays above its owner, so `HWND_BOTTOM` means right above the desktop. The whole
  stack must lie there. How to measure that is in [lessons](../lessons.md).
- A new photo must not be shown before it is in its place, and only with `SW_SHOWNOACTIVATE`.
- Photos never become active (`WS_EX_NOACTIVATE`, `MA_NOACTIVATE`), so that a click on one does not
  disturb the state that Win+D has made.
- A file dropped on the desktop itself goes to Explorer. Only the program's own windows take files.
- This rests on how Explorer is built, and an update of Windows may change it. If photos vanish or
  no longer survive Win+D, run `embed_diag` again first.
- Photos on the desktop need Explorer, so no automatic test covers this: check it by hand. Windows
  10 and monitors with different scales have not been tried. Since 2026-12 the tests of the desk
  give a hidden desktop windows that the program takes for those of Explorer
  (`test::StandInDesktop`). They show what the program does with its own windows, and nothing of
  what Explorer does with them.
