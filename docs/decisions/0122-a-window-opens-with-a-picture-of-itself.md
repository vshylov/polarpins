# 0122. A window opens with a picture of itself

Accepted, 2026-12. The owner had tried the program on several computers, and on some of them the
controls of the photo properties, the Crop Board and the options were not there yet while the
window opened: white boxes stood in their places, plainest in the dark palette. He reported it on
2026-12-28 with a picture of the properties in the middle of their opening movement.

It follows up on [decision 0077](0077-a-window-has-no-frame-while-it-is-shown.md), and the window
still opens with the movement that Windows has for all windows.

## Context

- Windows shows a new window, and begins its movement, before it asks the window to paint anything.
  What has not been painted is white.
- The windows of the program leave the places of their controls out when they paint
  (`WS_CLIPCHILDREN`), and the dialogs paint nothing at all when Windows asks for their background,
  only later. So when `ShowWindow` had returned, every pixel of the options was still white, and
  nearly all of the properties.
- Each control then paints when Windows asks it to, which it does one control after another, and
  only while no other message waits. On a quick computer all of that is over before the window can
  be made out. On a slower one the movement shows the steps.

The recordings are in
[what has been tried](../tried.md#the-white-boxes-of-a-window-that-opens).

## Decision

**A window draws itself and its controls into a picture while it is still hidden, and the picture is
the first thing that is in the window when it can be seen** (`win::FirstPicture`, used by
`win::Window::ShowFramed`).

- The picture comes from `WM_PRINT`, as the pictures of the help do
  ([decision 0116](0116-the-program-draws-the-pictures-of-its-help.md)). The window prints its
  background, and then each control is printed, from the lowest one to the highest.
- It goes into the window, over the places of the controls as well, with the first message that the
  window gets as a visible one. The window does not paint its background over it, and the picture
  goes in once more when `ShowWindow` has returned, since some controls have wiped their places by
  then.
- The menu bar and the borders by which the window is resized get the color of the bars at the same
  time. The borders are there to be seen for as long as Windows draws no frame (decision 0077).
- The controls still paint themselves afterwards, as before. They paint what is there already.
- A window that opens maximized has its size only when it is shown. It is filled with the color of
  the bars first, draws itself then, and has its picture when `ShowWindow` has returned.
- What is in the window has to be right before it is shown. So the Crop Board sets its commands, its
  zoom and its status line before that, and no longer after it.

## Why not the alternatives

- **Hiding the window from the desktop until it is painted** (`DWMWA_CLOAK`). It then appears at
  once, without its movement, as decision 0077 had found.
- **Painting everything right after `ShowWindow`** (`RedrawWindow` with `RDW_UPDATENOW`), as the
  Photo Manager does. The controls paint sooner, but still one after another, in a window that can
  be seen, and it begins white.
- **Only filling the places of the controls with their background.** Nothing white is seen, but the
  controls still come one after another.
- **`WS_EX_COMPOSITED`,** with which Windows paints all the controls of a window together. It holds
  for the whole life of the window, not for its opening, and changes how each control paints. It was
  not tried.
- **Leaving out the painting that follows,** as the picture is the same. It would save the time that
  the picture takes. But a control that prints itself differently from how it paints would stay
  wrong, and not only for a moment.

## Consequences

- A window is painted twice when it opens. The Crop Board, which has a large picture to draw, opened
  15 ms later in the Sandbox, the Photo Manager 4 ms, and the others no later.
- Every control has to answer `WM_PRINT` or `WM_PRINTCLIENT` with what it paints. The pictures of
  the help need the same.
- A test opens the windows in the light palette, the dark one and with a contrast theme, and
  compares each at the first moment, and when it has opened, with what it is once everything has
  been painted, pixel by pixel (`WindowsOpenWithAllTheirControlsDrawn`). A new kind of window
  belongs into it. It leaves out the caret and the ring around the control that has the keyboard,
  which come when Windows wants them.
- The title bar is drawn by Windows and is not in the picture. Neither are the names in the menu bar,
  which the window paints with its frame.
