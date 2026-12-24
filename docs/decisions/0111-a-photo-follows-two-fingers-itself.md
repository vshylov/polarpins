# 0111. A photo follows two fingers itself, and the Crop Board takes the gestures of Windows

Accepted, 2026-12. The owner chose what the fingers do on 2026-12-24.

## Context

On 2026-12-24 the owner tried version 0.6.1 on a touch screen. Two fingers that spread on a photo
turned it, and on the Crop Board they zoomed only with one setting of the wheel, while one finger
scrolled a picture that had scroll bars. The program did nothing about touches then. A window
that does not ask otherwise gets `WM_GESTURE` from Windows, and `DefWindowProc` makes the wheel
with Ctrl held from two fingers that spread, and scrolling from one finger in a window with scroll
bars. For a photo, the wheel with Ctrl held is a turn
([decision 0006](0006-wheel-grab-window.md)).

He asked that two fingers resize a photo, and agreed that they turn it as well, both at once, as
on a phone. On the Crop Board one finger is to select, and two are to zoom and to move the picture.

A probe in Windows Sandbox, with touches that a program injected, showed what Windows offers
([what has been tried](../tried.md#a-touch-screen)): with `SetGestureConfig` a window chooses its
gestures, and one gesture is **either** a zoom **or** a turn. `GID_ROTATE` came only when it was
asked for, and then two fingers that spread gave no `GID_ZOOM` until they had left the screen,
and the other way round. With every gesture blocked, each finger still came as `WM_POINTERDOWN`,
`WM_POINTERUPDATE` and `WM_POINTERUP`, and the first one as the mouse as well.

## Decision

- **A photo blocks every gesture and follows its fingers itself.** It keeps the places of up to
  two fingers from the messages of the pointers, and `core::ContinueTwoFingerDrag` gives the
  placement: as much larger as the fingers are farther apart, turned as the line between them
  has turned, and with what was between them still there. One finger stays the mouse that
  Windows makes of it, so moving, the grip, the menu after a held finger and the double tap are as
  they were.
- **The canvas of the Crop Board takes two gestures of Windows,** zoom and the pan of two fingers
  ([the change before this one](0110-the-wheel-of-the-crop-board-always-zooms.md) took the
  setting of the wheel away). A picture is not turned by fingers there, so one gesture at a time
  is enough, and Windows goes on moving the picture for a moment after the fingers have left.
- **Both ask at each `WM_GESTURENOTIFY`,** which comes when fingers come
  (`win::TakeNoGestures`, `win::TakeTwoFingers`).
- **A locked photo is not changed by fingers,** as it is not by the wheel or the mouse.

## Why not the alternatives

- **`WM_GESTURE` with `GID_ROTATE` for the photos.** One gesture at a time: a photo would be
  resized or turned, and whoever wanted both had to lift the fingers in between. What Windows
  takes two moving fingers for is also for Windows to guess.
- **`WM_TOUCH` and the manipulation processor of Windows,** or the interaction context. They
  give size, turn and move at once, with inertia. Both are more machinery than two points and
  three lines of arithmetic, which have unit tests, and a window that registers for `WM_TOUCH`
  gets no mouse from Windows for its first finger, so everything that one finger does would have
  to be written anew.
- **Taking the wheel with Ctrl held for a resize when it comes from a touch.** It comes in steps
  of the wheel, and tells nothing of where the fingers are.
- **Following the fingers on the Crop Board too.** Possible, and the same arithmetic. The gestures
  of Windows were enough there, and they bring the inertia.

## Consequences

- **The first finger is a mouse as well.** Windows sends its button down once it moves, which may
  be before the second finger comes. The photo then ends what the mouse began, and does not let
  the mouse of the finger that stays move it once two have held it
  (`PhotoWindow::BeginTwoFingers`, `fingersHeld_`). A real mouse still moves it.
- **Both fingers have to be on the photo.** A finger beside it belongs to the window under it,
  another photo or the desktop.
- **The photo is drawn again for every message of a finger,** as for every move of the grip.
- **Tests have no fingers.** They call the procedure of the window with the messages, and stand in
  for `GetPointerType` and `GetGestureInfo` through the import table. What Windows makes of real
  touches is tried with injected ones in Windows Sandbox, and by a person on a touch screen.
