# 0092. The loader works only a little ahead of the photos that have been handled

Accepted, 2026-12. The owner chose it on 2026-12-20, from three ways that he was shown, after
[decision 0091](0091-the-photos-of-an-opened-profile-keep-no-pixels-once-drawn.md) had left the
program with about 70 MB at most while it opened his profile of 153 photos.

## Context

The loader decodes the pictures of a profile on up to four threads, and the main window draws the
photos on one. Until now the loader decoded every photo that it was given as soon as a thread was
free, and its results waited, pixels and all, until the main window had drawn the photos before
them.

A build that noted every 25 ms where the pixels were, run three times in Windows Sandbox with a copy
of that profile, found at the most memory, about 2 seconds after the start:

| Where | How much |
| --- | --- |
| Decoded pictures that waited to be drawn (`LoaderResults`) | 54 to 62 MB |
| Finished in the loader and not taken yet | 0 to 1.5 MB |
| The pixels of the photo windows | under 1 MB |
| The bitmaps that photos are drawn into | under 2 MB |
| The program itself, and what drawing and decoding need for a moment | about 8 to 10 MB |

All 153 pictures were decoded after 1.5 to 2 seconds, and the photos were drawn at about 35 a
second, so about a hundred waited at that moment. How many wait grows with the photos of the
profile, while the time that the start takes does not get shorter for it: drawing is what takes
the time ([decision 0003](0003-gdiplus-for-drawing-wic-for-pictures.md)).

## Decision

- **The loader works on at most 16 photos (`kPhotosAhead`) that have not been handled yet.** It
  counts a photo from when it starts it until the main window gives the result back as handled
  (`PhotoLoader::Handled`, from `Application::OnLoaderResults`). It never counts more as handled
  than it has given out.
- **Since 2026-12-20 the pictures that the photo windows ask for count with them**
  (`DecodePurpose::Display`), at the owner's word: every window asks for its picture again when
  Explorer has started again, or when the grips of all photos are turned on after a while. They
  still go before the photos.
- **The other tasks do not wait for that:** a picture that the Photo Manager, the Crop Board or
  another window asks for, and a picture change.

Measured on 2026-12-20 in Windows Sandbox, build 26100, at 2560 by 1440 and 125%, with a copy of
that profile, three starts of each program in turns:

| | Before | Since |
| --- | --- | --- |
| Most private working set (Task Manager) | 67 to 76 MB | 20 MB |
| All 153 photos shown after | 4.4 to 4.9 s | 4.4 to 4.7 s |
| Processor time of the start | 10.0 to 10.4 s | 8.5 to 9.2 s |

On his desktop the owner saw under 20 MB at the start and about 30 MB while a backup was
restored, instead of about 35 and 85 MB, and the program started much faster than before.

With the pictures that the photo windows ask for counted too, measured in the same way with
Explorer ended 12 seconds after the start and started again 3 seconds later. Before is the program
that counted the photos alone:

| After Explorer had ended | Before | Since |
| --- | --- | --- |
| Most private working set | 59 to 61 MB | 19 to 20 MB |
| All 153 photos back after | 6.2 to 6.3 s | 6.1 to 6.3 s |
| Processor time until 28 seconds after it had ended | 11.4 to 11.6 s | 10.7 to 10.8 s |

On his desktop, with Explorer started again and the grips of all photos turned on after a while,
the owner saw 8.5 MB at most.

## Why not the alternatives

- **Fewer threads in the loader.** Fewer pictures would wait, but how many would still depend on how
  fast the computer draws and decodes, and on the number of photos. A slow disk would make the
  start longer.
- **Leaving it as it was.** 60 MB for 2 or 3 seconds with 153 photos, and by the same reckoning some
  hundreds of megabytes with a thousand.
- **A limit in bytes instead of photos.** The pictures of a profile are decoded for their size on
  the screen, which differs little from photo to photo. A count needs nothing that the loader does
  not know.
- **Taking fewer results at a time on the main window.** The loader tells the window only when its
  list of results stops being empty, so the window would have to ask again by itself. Counting the
  handled photos keeps that as it is.

## Consequences

- Whoever takes the results of the loader has to give each one back as handled, or the loader
  stops after 16 of them. The other tests of the loader take 12 photos at most.
- With one photo that takes long, such as a large PNG, the loader stops 16 photos after it until it
  has been drawn. The photos after it could not be drawn before it anyway.
- A photo that the user turns or resizes while all the photos ask for their pictures again waits
  for its sharper picture behind at most 16 of them. Until then it is drawn with the pixels that
  it has, or keeps what it shows.
