# 0010. A profile that cannot be read or saved is kept as it is

Accepted, 2026-12. It builds on the order of steps in
[0004](0004-ini-profile-and-zip-backups.md).
[Decision 0114](0114-a-message-of-the-program-can-wait-for-its-answer.md) changes what it says of a
message box: the question at exit is a window of the program, with "Try again" and "Cancel".

## Context

Four ways to lose photos or settings were found by reading the code, and then reproduced in the real
program on a hidden desktop:

- A `photos.ini` or `options.ini` that another program had open was taken for an empty one. At exit
  an empty list or the default settings replaced it.
- A profile saved by a newer version was opened and saved again, without what the older version does
  not know.
- When `photos.ini` could not be written, the pictures that it still named were deleted all the same.
- The second of two quick picture changes worked with a file that was about to be removed. That one
  is described in [0004](0004-ini-profile-and-zip-backups.md#consequences).

The first three need an answer from the program while it runs, so the owner chose what the user
sees.

## Decision

**A profile is changed only after it has been read.** `Profile::Open` first reads both files, and
makes or removes nothing until it knows that they are fine. Until then, `Profile` ignores every
request to save or to remove something. So no path through the program, also not closing it, can
change such a profile.

| What is wrong | What the user sees |
| --- | --- |
| A file is there but cannot be read, `images` cannot be listed, or `photos.ini` has neither a version nor a photo | Nothing for 10 seconds, with an attempt every half second. Then a question whether to try again. "No" closes the program. Attempts go on meanwhile, and once one works, the question goes away and the photos appear |
| Either file has a later `kProfileFormatVersion` | A message at once, and then the program ends |
| A file cannot be saved | Nothing for 5 seconds, with an attempt every second. Then one window with the reason. Attempts go on, and the window closes by itself once everything has been saved. At exit, a message box offers to try again or to close without saving. When Windows shuts down, there is no question |

**A removal waits for the list that no longer names the file.** See
[architecture, section 7](../architecture.md#7-threads).

## Why not the alternatives

The owner was shown the first five and chose the decision instead:

- **A message as soon as a save fails, and no attempts until something changes again.** Virus
  scanners and backup programs often hold a file for a moment. There would be a message every time.
- **Closing without a question when the last changes cannot be saved.** They would be lost with
  only a line in the log.
- **Ending the program when the profile cannot be read,** after the same 10 seconds. If the file
  stays busy for longer at logon, the photos would stay away until somebody started the program by
  hand.
- **Running without photos and without saving.** It looks as if the photos were lost, and whatever is
  added disappears at exit.
- **Showing a newer profile without saving.** Saving and every change to a picture would have to be
  turned off all over the program. An older version could also misread what it shows.
- **Starting with the copy in `photos.ini.bak`.** It may be old, and saving would replace the list
  that could not be read. The message names it instead, so that the user can decide.
- **Holding back every later operation after a failed write.** If only `options.ini` could not be
  saved, pictures would never be removed, although the list no longer names them.

## Consequences

- A setting or message that comes before the profile has been read cannot rely on the options. The
  language is used if `options.ini` can be read. Otherwise the message is in English.
- `options.ini` without a version is not taken for damaged. It only has settings, and the numbers of
  the photos also come from the list.
- If both INI files are **missing**, the profile counts as new, but there may still be pictures in
  `images`. A failed save that the user gives up can also leave files there that no record names.
  They are never removed, because such a file could not be told from one that is needed.
- New and restored photos do not replace those files, because they get other numbers. In 2026-12 it
  was found that they did. The numbers started at 1 again, or with one that had been used but could
  not be saved. Now `Profile::Open` also looks at the names in `images`
  ([architecture, section 10](../architecture.md#10-the-profile)). It does not just go above the
  highest number. A single file such as `999999998.jpg` would then leave one number for new photos,
  and those after it would be lost at the next start.
- If `images` cannot be listed, the profile is not opened either. The owner chose this in 2026-12.
  Opened all the same, the counter would only know the photos in the list, and a new photo could
  replace a picture there: another program that holds the folder keeps it from being listed, but
  not its files from being written. The question then names the folder, although its text speaks
  of a file.
- A change of a picture does not replace a file that is left of **the same photo** either. Until
  2026-12, `PhotoLoader` only avoided the names that the picture had had since the program started.
  Now it gives the new file a number while a file of the name is there, also one whose name differs
  only in case. A name that cannot be looked up counts as free, so a disk that fails cannot keep the
  loader waiting.
- The thumbnails do not move the counter. A new or restored photo always gets a new thumbnail, so
  one that is left of its number is replaced. A thumbnail is made from the picture again at any
  time and is not in a backup, so nothing is lost.
- With autostart on, the message about a newer profile appears at every logon, until the program is
  updated. The startup entry stays, also with smart autostart.
- The profile is read on the UI thread, if need be more than once, and so are the names in `images`.
  That is safe only because there are no photo windows yet, see
  [0002](0002-nothing-slow-on-the-ui-thread.md). With 50 photos in the list, listing 10,000 files
  took 3 to 4 ms (measured in 2026-12, on a local disk with the names in the cache).
- The tests stand in for a full disk with a read-only file, and for another program with a handle
  that does not share the file. A disk that is really full has not been tried.
