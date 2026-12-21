# 0091. The photos of a profile that is opened keep no pixels once they have been drawn

Accepted, 2026-12. The owner asked for it on 2026-12-19, after Task Manager had shown Polar Pins
with 224.5 MB right after it had opened his profile of 153 photos, and with 5.4 MB a little later.
On 2026-12-20 he asked for the same when Explorer has started again.

## Context

A photo keeps the pixels of its picture, and the bitmap that it was drawn into, for 10 seconds
after it has been drawn (`PhotoWindow::ReleaseIdleMemory`, see also
[decision 0003](0003-gdiplus-for-drawing-wic-for-pictures.md)). While the user turns or resizes it,
it is drawn again and again, and decoding its picture for each drawing would be slow. Windows keeps
what a layered window shows, so after that the photo needs neither.

When a profile is opened, every photo is drawn once, all of them within a few seconds, and nobody
works with any of them yet. Their pixels and bitmaps were all held together until 10 seconds after
the last of them had been drawn.

## Decision

- **A photo of a profile that is opened, at the start or from a backup, keeps no pixels once it
  has been drawn** (`PixelsAfterDrawing::Dropped` for `PhotoDesk::AddPhoto`,
  `PhotoWindow::KeepNoPixelsOnceDrawn`). Only once it has been drawn as sharp as it needs to be: a
  smaller picture is kept until the sharper one has come and has been drawn. If the desktop is not
  there yet, as at logon, this happens when the photo is first drawn on it.
- **So does every photo that is drawn again because Explorer has started again**
  (`PhotoDesk::EnsureAttached`), since 2026-12-20. The photos get new windows then, all of them at
  once, and those whose pixels are gone decode their pictures again.
- **Everything else keeps the 10 seconds:** the next drawing of such a photo, and the photos that
  the user adds, which are often turned or resized next.

Measured on 2026-12-19 in Windows Sandbox, build 26100, at 2560 by 1440 and 125%, with a copy of
that profile, three starts of each program in turns. Private working set is the memory that Task
Manager shows.

| | Before | Since |
| --- | --- | --- |
| Most private working set | 224 to 227 MB | 68 to 69 MB |
| Most private memory | 227 to 230 MB | 70 to 71 MB |
| Most working set | 383 to 385 MB | 166 MB |
| Private working set 5 seconds after the last photo has come | 224 to 227 MB | 5 MB |
| Private working set at the end, 22 seconds after the start | 3 to 6 MB | 4 to 5 MB |
| All 153 photos shown after | 4.4 to 5.5 s | 4.4 to 4.6 s |
| Processor time of the start | 9.8 to 11.9 s | 9.8 to 10.4 s |

Before, the memory went down in two steps at 12 and 15 seconds after the start, with the timer
that looks at the photos every 2.5 seconds. Since, it is largest about 2 seconds after the start,
while the photos come, and is back at 5 MB with the last of them. What is held then are pictures
that the loader has decoded and that wait their turn to be drawn: four threads decode, and one
draws. [Decision 0092](0092-the-loader-works-only-a-little-ahead-of-the-photos.md) has the loader
wait for them.

The same on 2026-12-20, with Explorer ended 12 seconds after the start, when the memory had come
down after the start, and started again 3 seconds later. Before is the program with the first
part of this decision:

| After Explorer had ended | Before | Since |
| --- | --- | --- |
| Most private working set | 205 to 206 MB | 59 to 60 MB |
| Private working set 5 seconds after the last photo has come back | 205 to 206 MB | 6 MB |
| All 153 photos back after | 6.2 to 7.0 s | 6.1 to 6.2 s |
| Processor time until 28 seconds after it had ended | 11.6 to 11.7 s | 11.5 to 11.8 s |

Before, the memory came down 10 to 13 seconds after the last photo had come back.

## Why not the alternatives

- **A shorter time for every photo.** A photo that the user turns or resizes with the wheel, a
  turn or two every few seconds, would have its picture decoded again between them.
- **Dropping the pixels of all photos once the last of them has come.** The memory would still grow
  to all of it while the profile is opened: 225 MB for 153 photos, and more for more.
- **The same for the photos that the user adds.** A photo that has just been added is often turned
  or resized at once. Many photos added at once keep their pixels for 10 seconds, as before.

## Consequences

- Turning on the grips of all photos, or anything else that draws a photo again, in the first 10
  seconds after the start decodes its picture again. Before, that happened only after the 10
  seconds.
- A photo that the user was turning or resizing when Explorer started again decodes its picture
  again at the next turn.
- A photo that is drawn again for another display keeps its pixels for 10 seconds, as before.
