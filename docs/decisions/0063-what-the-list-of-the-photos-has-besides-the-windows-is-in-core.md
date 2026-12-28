# 0063. What the list of the photos has besides the windows is in one class of core

Accepted, 2026-12. The owner chose it on 2026-12-14.
[Decision 0064](0064-every-photo-has-its-record-in-the-list-and-its-window-writes-to-it.md) is the
next step: since then the list has the record of every photo, also of one with a window.

## Context

What is saved in `photos.ini` had three owners in two layers. The record of a photo on the desktop
was in its window (`PhotoWindow::record_`). The records of the photos without a window, whose
pictures are still being read or cannot be read, were in `PhotoIntake`. The order in which the
Photo Manager shows the photos was in `PhotoDesk`, which has no use for it. `Application` put the
list together from the three at every save, and each change of the set of photos was a run of
calls to two or three of them, in a class that only the smoke tests reach.

The owner was shown three steps on 2026-12-14: tests for the desk, which had none; the order of
the Photo Manager and the photos without a window in one class of `core`; and all the records in
one model in `core`, with the desk left with the windows alone. He chose the first two now, and
the third after them.

## Decision

- **`core::PhotoList` has the order of the Photo Manager and the photos without a window.** It
  puts the list for `photos.ini` together from them and from the records that the desk gives.
  `PhotoDesk` does not know the order of the Photo Manager anymore. `PhotoIntake` keeps what is
  about loading: the batches with their progress windows and errors, and the photos of a
  replaced profile whose files are still to be removed.
- **The record of a photo with a window stays in its window** in this step, and the order on the
  desktop in the `PhotoStack` of the desk.
- **The program does what it did, and writes the same files.**

## Why not the alternatives

- **All the records in the model at once.** A photo that is dragged writes its place on every
  move of the mouse, and that would go through the model. What the photo windows do on a real
  desktop no test sees, so that step waits for the tests of the desk, and for a person who tries
  it.
- **A list that knows by itself which photos have a window.** The desk knows that, and nothing
  would keep the two the same. `MoveNextToShown` asks whoever calls it, as the function of that
  name always did.
- **`Remove` that takes the photo out of the order alone,** which is all that the code before
  did when a photo was deleted. No photo both has a window and waits for one, so it makes no
  difference now. A list that is told that a photo is deleted and keeps it would catch whoever
  deletes a photo without a window one day.

## Consequences

- The rules of the list have unit tests in `tests/unit/test_photo_list.cpp`: what is saved before
  a picture has been read, that a photo whose picture cannot be read stays, where a new photo
  goes, and what a restored profile forgets.
- `Application` still makes each change of the set of photos by calls to the desk, the list and
  the profile, one after another: `HandlePhotoLoaded`, `RemovePhotos`, `ReplaceProfile` and
  `KeepPhotosAddedWhileClosing`. Their order matters, and only the smoke tests see it.
- The order on the desktop is still counted twice: by the `PhotoStack` for the photos with a
  window, from 0 on without gaps, and by the number that the list had for the others. Putting
  them into one counting changes which photo lies on which after a picture could not be read,
  so it is no part of this step.
- This was checked with a program outside the repository. It has the lines of `PhotoDesk`,
  `PhotoIntake` and `Application` from before the change, makes random runs of what the program
  can ask of them, and compares the order, the count and the list that would be saved with what
  the class gives, after every step.
