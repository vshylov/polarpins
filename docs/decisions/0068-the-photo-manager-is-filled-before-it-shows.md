# 0068. The Photo Manager is filled before it shows, and paints while its thumbnails come

Accepted, 2026-12. The owner had asked for it on 2026-12-15, with a recording of the window, and
chose the sign of a picture for a thumbnail that is still missing among three looks that he was
shown.
[Decision 0113](0113-the-windows-are-painted-between-the-parts-of-long-work.md) adds that the
windows of the thread are painted between the parts of long work, and since [decision
0122](0122-a-window-opens-with-a-picture-of-itself.md) the window has a picture of itself from the
first moment on.

## Context

With the 153 photos of the owner's profile, the Photo Manager opened in four steps. In his
recording, 30 pictures a second, they were: for 100 ms a frame with nothing in it, through which
the desktop was seen; for 67 ms a white list, with all the captions over each other at its left
edge; then the whole window at once. Measured on a hidden desktop, the window was first painted
after 204 to 322 ms. Nearly nothing of that was painting, which takes 1 ms:

- The window was shown first, and its list was filled then: 50 to 170 ms.
- Meanwhile the loader, on its four threads, had read the thumbnails. Its results are posted
  messages, and Windows asks a window to paint only when no message waits. So the window was
  painted after the last of them: 0.7 ms for each to be drawn into its cell, 110 ms in all.
- Each photo had an empty picture of its own in the image list from the start, which was then
  replaced by the thumbnail.
- The captions were drawn while the list only measured them
  ([lessons](../lessons.md#standard-controls)).

## Decision

- **The list is filled before the window is shown,** and the window is painted at once after that,
  not when Windows comes to it.
- **A photo without its thumbnail has its place filled in a quiet gray, with the sign of a
  picture.** All of them share one picture of the image list.
- **While thumbnails come, the window paints by itself,** when 15 ms have passed since it last did.
- **The thumbnails in view are asked for first.** At the start that is the order of the list.
- The list draws nothing when it only measures.

## Why not the alternatives

- **Showing the window when the first thumbnails are there.** They come about 20 ms after the
  list, and from a slow disk much later. A click on the icon would then do nothing for a while.
- **Reading only the thumbnails in view, and the others when the list is scrolled.** It saves work
  and memory with thousands of photos, but every turn of the wheel would show signs first. All
  153 are there after a tenth of a second.
- **Letting thumbnails wait for a timer,** as the results of the loader do while input waits. A
  timer comes after painting too, but each takes 10 to 16 ms, and the last thumbnail would come
  later.
- **Hiding the window from the desktop until it is painted** (`DWMWA_CLOAK`). It would close the
  few milliseconds between the frame and its content, and change how Windows lets a window appear.
- **The place alone, or a thin outline,** the two other looks.

## Consequences

- The whole window is painted after 19 to 89 ms now, and the thumbnails in view are there after 52
  to 124 ms ([what has been tried](../tried.md#the-photo-manager-with-many-photos-while-it-opens)).
- Whatever the window needs from the start has to be there when `Open` is called. It gets the
  photos as a parameter.
- `SetThumbnail` can paint. It must not be called from inside the painting of the window.
- The sign is seen for a frame or two when the window opens, and longer after a change of the
  thumbnail size, while the disk is slow.
- The tests ask `GetUpdateRect` whether the window still owes anything, without a message loop in
  between: `ManagerIsPaintedWithAllItsTilesWhenItOpens`, `ManagerPaintsThumbnailsWhileOthersStillCome`.
