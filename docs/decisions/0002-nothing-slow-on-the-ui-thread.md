# 0002. Nothing slow runs on the UI thread

Accepted, 2026-11.

## Context

Photo windows are owned by a window of Explorer
([0001](0001-photo-windows-owned-by-the-desktop.md)). Windows joins the input queues of the two
threads, although they belong to different processes. While the UI thread of Polar Pins is busy, the
mouse and the keyboard of the desktop wait for it. A pause that would be a small flaw in another
program looks here as if Windows itself had hung.

The work can be slow. A disk may stall, and a camera picture of 20 to 30 megapixels took about 60 ms
to decode. A profile may have hundreds of them.

## Decision

- Pictures are copied, decoded and changed by `PhotoLoader`, on up to four threads.
- `AsyncFileWriter` writes and removes the files of the profile on its own thread.
- Backups are saved, unpacked and put in place by a `BackgroundTask`.
- The help has a thread of its own ([0005](0005-help-in-webview2-on-its-own-thread.md)).
- So has the log, since 2026-12 ([0052](0052-the-log-is-written-on-a-thread-of-its-own.md)).
  Until then each line was written on the thread that asked for it, which is mostly the UI
  thread.
- Photos are drawn on the UI thread. When many results come at once, `Application::OnLoaderResults`
  handles them for 30 ms. If input is waiting, the rest waits for a timer. Since 2026-12 it waits
  for a posted message otherwise: before that, all the results that were there were handled at
  once, up to 2 s of them, and the Photo Manager heard of the photos only then
  ([0069](0069-photos-have-their-tiles-while-they-are-loading.md)).

## Why not the alternatives

- **Writing small files directly.** A short write is usually quick, but not always, and the desktop
  would stand still each time it is not.
- **Handling all results at once.** Each result is a photo to draw, about 10 ms. The desktop would
  stand still for as long as all photos of a profile take.
- **Posting a message to go on while input waits.** Posted messages are delivered before input, so
  they would not let the input in. A timer comes after it.
- **Drawing photos on several threads.** GDI+ draws one at a time in a process, see
  [0003](0003-gdiplus-for-drawing-wic-for-pictures.md).
- **More than four loader threads.** Six to twelve threads made the start at most 8% faster in the
  measurement of 2026-11, because the thread that draws is the limit by then.
- **A single loader thread.** It was the first version. With it and the slower decoding of that
  time, the grips of 45 photos took 2.7 s to appear.

## Consequences

- Several loader threads must keep what one thread gave for free: photos come in order, two sizes of
  one photo do not overtake each other, and a picture change runs alone. If another thread had the
  file open, replacing it would fail. `test_photo_loader.cpp` covers all of this.
- Results arrive late. The photo may have been deleted by then, the Crop Board may want another
  picture (`token`), or the profile may have been replaced (`abandoned_`). Every handler must expect
  that.
- A write can fail long after it was asked for. `AsyncFileWriter` tries it again by itself and
  tells the window only if that does not help. See
  [0010](0010-a-profile-that-cannot-be-read-or-saved.md).
- The program may take a moment to close: it waits for the loader, the writer and, for up to
  3 seconds, the help. A write that keeps failing gets 2 seconds each time. The photo windows are
  gone by then, so the desktop does not wait for that, or for the question that may follow.
- The lists of the profile are read on the UI thread, again and again if that fails, and then the
  names of its pictures. That is only safe before the first photo window, see
  [0010](0010-a-profile-that-cannot-be-read-or-saved.md).
- New slow work goes to `PhotoLoader` if it is about pictures, otherwise to a `BackgroundTask`.
- The texts of the profile are still made on the UI thread, at every save. That is fine only while
  the time grows no faster than the photos. In 2026-12 every section of `photos.ini` was looked for
  among all the others, and 1000 photos took 280 ms to save, during which the desktop stood still.
  An index of the sections in `IniDocument` brought that down to 8 ms.
- The language files are read on the UI thread too: the one of the profile at the start, and
  every file again when the options list the languages. A file can come from anyone, in a profile
  or in a backup, so the time must grow no faster than the file. Until 2026-12 each key was
  looked for among all the others of its section. A language file has all its texts in one
  section, and one with 64 000 keys, a file of 2 MB, took 127 s to read. With an index of the
  keys it takes 45 ms. Only a section with more than 32 keys has its keys in the index: the 26
  keys of a photo are found quicker by a search, and with every key in the index 1000 photos
  took 15 ms to save instead of 8.
