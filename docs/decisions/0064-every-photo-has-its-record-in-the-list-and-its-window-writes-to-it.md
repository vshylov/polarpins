# 0064. Every photo has its record in the list, and its window writes to it

Accepted, 2026-12. The owner chose the step on 2026-12-14. How a window gets its record was
settled while the step was made.

## Context

After [decision 0063](0063-what-the-list-of-the-photos-has-besides-the-windows-is-in-core.md),
`core::PhotoList` had the order of the Photo Manager and the photos without a window. The record
of a photo with a window was still in its window (`PhotoWindow::record_`), and the order on the
desktop in the `PhotoStack` of `PhotoDesk`. To save the list, `Application` asked the desk for
the records of its windows and handed them to the list. Whoever wanted to know something of a
photo, such as its look or the file of its picture, asked the desk, which asked a window.

This is the third of the three steps that the owner was shown on 2026-12-14: all the records in
one model in `core`, and the desk left with the windows alone.

## Decision

- **`core::PhotoList` has the record of every photo,** whether it has a window or waits for one,
  and the `PhotoStack` with the order on the desktop. `PhotoList::All` puts the list for
  `photos.ini` together without asking anyone.
- **A photo window keeps the record of the list and writes to it.** `PhotoList::Show` gives back
  the record itself, and `PhotoWindow` has a reference to it. What the user does to a photo with
  the mouse or the wheel is in the list at once: there is one copy, and it is the one on the
  screen.
- **`PhotoDesk` has the windows.** It gives a photo of the list its window (`AddPhoto`, which
  calls `Show`), takes it away (`RemovePhoto`, which calls `Remove`), and puts the windows into
  the order that the list has. What is asked of a photo, and whether it has a window, is asked
  of the list.
- **The program does what it did, and writes the same files.**

## Why not the alternatives

- **A copy in the window, which the desk writes back to the list after every change.** A window
  changes its record in eleven places: a drag, the wheel, the grip, another monitor,
  another look, another picture. A place that someone forgets leaves the list one move behind
  the screen, and the file with it.
- **Every change through a function of the list,** so that nothing else writes a record. The
  window would work out the new place, ask the desk, which asks the list, and read the answer
  back, at every move of the mouse. The list has no rule yet that it could keep that way. It can
  be done later, one place at a time, behind the same tests.
- **The records in a vector.** A window keeps the place of its record while other photos come
  and go, so the record must stay where it is: it is in a node of a map
  (`RecordOfAPhotoStaysWhereItIsWhileOthersComeAndGo`).
- **Making the photos the same size, and giving them the angle or the look of one, in the list
  as well.** They need the proportions of the picture and the limit of the display, which the
  window has. They stay in the desk for now.

## Consequences

- **A window goes before its photo leaves the list.** `PhotoDesk::RemovePhoto` destroys the
  window and then calls `PhotoList::Remove`. `PhotoList::Reset` forgets every photo, so the desk
  is emptied first (`Application::ReplaceProfile`). And `photos_` is declared before `desk_` in
  `Application`, so that the desk is destroyed first.
- **The list is told the outline of a photo by its desk** (`SetOutline`), because the outline
  comes from the layout, which needs the picture. `Show` puts the photo on top of the others with
  no outline, and `AddPhoto` tells it right after.
- **The number of a photo in the order on the desktop is not in its record while it has a
  window.** The `PhotoStack` has it, and `ShownRecords`, `ShownRecord` and `All` write it into
  the records that they give. The two countings of
  [decision 0063](0063-what-the-list-of-the-photos-has-besides-the-windows-is-in-core.md) are
  still two.
- **`PhotoDesk::AddPhoto` asks for the top window before it calls `Show`.** The new window starts
  under that one, so that the photos of a loading profile do not flash out of order, and after
  `Show` the new photo is the top one itself. No test sees the order on the way.
- The rules have unit tests in `tests/unit/test_photo_list.cpp`, and the tests of the desk
  (`tests/integration/test_photo_desk.cpp`) run against the list. A program outside the
  repository compared this with the code before, as for decision 0063.
