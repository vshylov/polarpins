# 0077. A window has no frame for the moment in which it is shown

Accepted, 2026-12. The owner had seen the frame of a window flash in another place before the
window showed, most of all with the Crop Board opened from the Photo Manager, and asked for a remedy
on 2026-12-17. The first one took away the border alone, and he then saw the shadow flash.
[Decision 0122](0122-a-window-opens-with-a-picture-of-itself.md) follows up on it: `ShowFramed` also
gives the window a picture of itself with all its controls, for its first moment.

## Context

It looked as if the windows were shown first and put into their place afterwards. They are not:
`SdiWindow`, `DialogWindow` and `ProgressWindow` place their window while it is hidden, and show it
then. In a recording of every picture of the screen, in Windows Sandbox with build 26100, the
window was in its place when it was shown, and now and then the first picture after that had its
border and its shadow at the top left corner of the screen: the thin line with the round corners
that Windows 11 draws around a window, as large as the window, with nothing inside. In the next
picture it was gone.

It comes from Windows. A window of a test program that was made at its place and never moved had it
too, and so had one that was placed and shown by a single call, and one that was shown without
becoming the active window
([what has been tried](../tried.md#the-frame-of-a-window-in-the-corner-of-the-screen)).

## Decision

**`win::Window::ShowFramed` shows every window that has a frame.** It tells Windows to draw no frame
around the window (`DWMWA_NCRENDERING_POLICY` with `DWMNCRP_DISABLED`), calls `ShowWindow`, and tells
Windows at once to draw it again (`DWMNCRP_USEWINDOWSTYLE`). Windows then draws the frame of a window
that it already shows, and draws it in the right place. The window opens with the same movement as
before.

Windows posts `WM_DWMNCRENDERINGCHANGED` for both. The first, which says that the frame is not drawn,
reaches the window when it is drawn again. `Window::WindowProc` leaves it out then: `DefWindowProc`
would believe it and paint the frame that Windows has for a program whose frames it does not draw, a
blue one with a red button, as in Windows Vista. It was seen for one picture in 4 of 80 openings
with the animations of Windows off.

On Windows 10 it only calls `ShowWindow`: its windows do not have this border, and nobody has seen
or measured anything there. Windows 11 is known by an attribute that only it has
(`DWMWA_VISIBLE_FRAME_BORDER_THICKNESS`).

## Why not the alternatives

- **Another order of the calls,** or one call for the place and for showing. That changes nothing,
  as the test program showed.
- **No border for 70 ms** (`DWMWA_BORDER_COLOR` with `DWMWA_COLOR_NONE`), the first remedy. The shadow
  still flashed. In the Sandbox nobody had noticed, because the windows of its session had no
  shadows ([lessons](../lessons.md#windows-and-z-order)).
- **No frame until the next picture of the screen, or for 40 ms.** Nothing flashes in the corner
  either, but where the animations of Windows are off, the window is seen with the blue frame
  meanwhile: with 16 ms in half of the openings.
- **Keeping the window from painting its frame while it is shown,** and painting it after that. That
  did not keep the blue frame away: it was seen in 3 of 280 openings.
- **Hiding the window from the desktop until it is drawn** (`DWMWA_CLOAK`). Nothing flashes, but the
  window then appears at once, without the movement with which Windows opens all others. The same
  for a window that is shown hidden in this way, taken away and shown again.
- **A window that is transparent at first** (`WS_EX_LAYERED` with an alpha of 0). Its border and its
  shadow flash all the same.

## Consequences

- A new kind of window with a frame is shown with `ShowFramed`, not with `ShowWindow`. The photos and
  the dimming layer have no frame and go on as before.
- The program imports `dwmapi.dll`, which Windows 10 has as well.
- Why Windows draws the frame in the right place then is not known. It was found by trying, and
  another version of Windows can behave differently.
- No test sees the flash. The tests check that the frame is off when a window is shown and on right
  after that (`tests/integration/frame_drawing.hpp`).
