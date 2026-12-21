# 0006. An invisible window holds the mouse wheel, not a hook

Accepted, 2026-12.

## Context

Ctrl and the wheel turn a photo, Shift and the wheel resize it. A mouse button is no part of this,
because a pressed left button moves the photo.

Windows gives the wheel to the window under the pointer. A photo turned near a corner, or made
smaller, moves away from under the pointer. The next step of the wheel would then go to what lies
below. If that is the desktop, Explorer takes Ctrl and the wheel as a command to resize its icons.

## Decision

While the key is held, `win::WheelGrab` keeps a window under the pointer that cannot be seen, and
posts its wheel messages to the photo:

- It is layered with an opacity of 1 of 255, topmost and never active. It reaches 16 logical pixels
  from the pointer in every direction.
- It is put there **before** the photo is drawn anew, and centered again on every step.
- A timer of 100 ms removes it when the key is up or the pointer has left it. A window without the
  focus is not told that a key has been released.
- A press of the left or the right button removes it and goes to the window below, if that window
  belongs to the same thread.

## Why not the alternatives

- **A low-level mouse hook (`WH_MOUSE_LL`)** was the first version. In the environment where it was
  tried, it missed some steps of the wheel, both in the program and in three bare test programs out
  of three. The cause was not found, so it may not happen everywhere. One idea was that a step is
  lost when the hook is removed inside its own handler. That was not confirmed. An invisible window
  in the same test received every step, with the right `MK_CONTROL` and `MK_SHIFT`, also those that
  the hook had missed. The window of the program was then checked by hand and by tests, not in
  that bench. Do not go back to a hook without a new measurement.
- **`SetCapture`** has no effect over the windows of other programs while no button is pressed.
- **A fully transparent window** does not work: the mouse goes through it. That is why the opacity
  is 1.

## Consequences

- With both keys held, Ctrl wins and the photo turns. Locked photos ignore the wheel.
- Every step is a complete change and is saved with the usual delay, because nothing reports the end
  of the gesture.
- A press on a window of another program, such as the desktop, is lost if it falls into this small
  area at that moment. This was accepted.
- `WheelGrab::Input` replaces the keyboard and the pointer in tests. `test_wheel_grab.cpp` checks
  the real window on the hidden desktop, including `WindowFromPoint`.
- A bench with `SendInput` needs an active session, and nobody may touch the mouse meanwhile.
  Without such a session `GetCursorPos` fails and `GetForegroundWindow` gives null. Sending
  `WM_MOUSEWHEEL` to a photo tests the gesture but not the window, which appears only while the key
  is really down.
