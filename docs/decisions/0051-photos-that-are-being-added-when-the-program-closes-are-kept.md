# 0051. Photos that are being added when the program closes are kept, and closing does not wait for the rest

Accepted, 2026-12. The owner chose it on 2026-12-12 among three ways that he was shown, after the
review of 2026-12-11.
Since [decision 0063](0063-what-the-list-of-the-photos-has-besides-the-windows-is-in-core.md) the
list of the photos (`core::PhotoList`) keeps such a photo, not `PhotoIntake`.

## Context

A new photo comes into being in two steps. A thread of the loader checks that the file is a
picture, copies it to `images` and makes its thumbnail, or saves a pasted picture there as a PNG
file. Then the thread of the windows gets the result, gives the photo its place and its look,
opens its window and saves the list.

When the program closed between the two steps, the second one never came. `Application::Shutdown`
stopped the loader, which finishes what it is at work on, and then took only the picture changes
out of its results. The results of new photos were dropped. Their pictures and thumbnails stayed
in the profile without a photo, for good: the program removes no picture that no list names,
because it may be the only copy. The user saw nothing of those photos at the next start.

A test showed it on 2026-12-12 with the program as it was: six files were dropped on the Photo
Manager, and the program was told to close right after. In three runs the list had the one
photo that the profile had before, and the folders had the pictures and thumbnails of two to
four more. With the new handling switched off, the same happened to the five photos that a new
profile starts with, when the program was closed while it made them: none was in the list,
their pictures lay in the folder, and the profile was no longer new, so they never came.

A file that is dropped stays where it was, so nothing but time is lost there. A pasted picture
is nowhere else once the clipboard has changed.

## Decision

**When the program closes, a new photo that the loader has finished is put into the list**
(`Application::KeepPhotosAddedWhileClosing`). It gets the place and the look that it would have
got a moment later (`PlaceNewPhoto`), an order on top of all the others (`core::OrderOnTopOf`),
and goes to `PhotoIntake` as a photo without a window, which is saved with the list as a photo
that is still loading is. It has no window in this run. The next start loads it like any other
photo of the profile.

**Closing does not wait for the files that the loader has not come to.** They are not copied, and
their photos are not added. The loader finishes only what its threads are at work on, as before.

A photo that was canceled or whose file could not be read has nothing in the profile, and is not
kept. Nobody is told of such a file anymore: the windows are going.

## Why not the alternatives

- **Removing the pictures and thumbnails of those photos.** The folder and the list would say
  the same, with less code. But the user would have to add the photos again, and a pasted
  picture would be gone.
- **Waiting until the loader has done everything.** Nothing would be lost. But closing would
  take as long as the files take, which is seconds for hundreds of them, and when Windows shuts
  down it gives a program only a few seconds before it ends it. The list and the options are
  saved after the loader has stopped, so a program that is ended while it waits would lose more
  than the photos that it waited for.
- **Opening the windows of those photos before they are removed.** `HandlePhotoLoaded` would do
  it with the code that is there. But a window that is shown for a moment while the others go
  is a flash on the desktop, it costs the time to draw it, and the handler also starts a save
  timer and updates windows that are closing.

## Consequences

- **A batch that is cut off by closing is added in part,** and no message says which files are
  missing: those that were finished are on the desktop at the next start, the others are not.
  The log has a line for each photo that was kept, `Photo N: added while the program was
  closing`.
- **The first photos of a new profile can be fewer than five,** if the program is closed while
  it makes them. The others do not come at the next start, because the profile is no longer new
  ([decision 0027](0027-the-first-photos-are-drawn-by-the-program.md)).
- **The loader has to leave a result for every picture that it has stored,** also when it is
  stopped: `StopLeavesAResultForEveryPhotoThatItHasStored`. A change that drops results at
  `Stop` brings the pictures without photos back.
- **A photo that is kept has never had a window.** Whatever a window gives a record, such as the
  place on the monitors that there are now (`PhotoDesk::AddPhoto`), it gets at the next start.
- **Not covered:** a program that is ended and not closed, by the Task Manager or by a crash,
  still leaves the pictures that the loader has stored and that nobody has taken into the list.
