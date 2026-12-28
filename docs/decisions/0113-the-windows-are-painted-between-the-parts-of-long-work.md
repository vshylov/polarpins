# 0113. The windows are painted between the parts of long work

Accepted, 2026-12. The owner found the fault on 2026-12-25 and asked for it to be fixed. How it
is fixed was chosen by the model that wrote the code.
It adds to [decision 0068](0068-the-photo-manager-is-filled-before-it-shows.md) and [decision
0096](0096-photos-that-change-together-are-drawn-a-part-at-a-time.md).

## Context

The owner saw that the menu of the icon in the notification area, opened right after the start
while the photos still came, was a plain light rectangle for a moment. He says that it always
was, and it shows much more since a menu can be dark. In his recording the rectangle stayed for
about a quarter of a second.

Windows asks a window to paint only when no message waits for its thread, posted ones included
([decision 0068](0068-the-photo-manager-is-filled-before-it-shows.md)). A menu is such a window:
when it is shown its ground is filled at once, and its items are left to that painting. While
the photos of a profile come, the loader posts a message for its results, and the program posts
itself one for those that it has not handled after 30 ms. While photos that have changed
together are drawn, it posts itself one for those that still wait
([decision 0096](0096-photos-that-change-together-are-drawn-a-part-at-a-time.md)). So a message
nearly always waits, and the menu was painted when the work was over.

Measured on a hidden desktop with a stand-in for Explorer, with a profile of 120 small photos
and the menu asked for as soon as the program had its main window: the menu was shown 0.12 to
0.16 s after the start and painted 1.04 to 1.10 s after it, in the moment in which the last
photo came.

## Decision

- **Each part of that work begins with the painting that the windows of the thread wait for:**
  `PaintPace::Paint`, in `Application::OnLoaderResults` and `Application::DrawWaitingPhotos`. A
  window that has been shown is painted by the first message of the work that comes after it.
- **`win::PaintWindowsOfThread` tells every top-level window of the thread to paint now, with
  its children** (`RedrawWindow` with `RDW_UPDATENOW`), and only if Windows says that one waits
  (`GetQueueStatus` with `QS_PAINT`): the thread has a window for each photo.
- **Once windows have been painted, none is for the next 30 ms.** A thumbnail of the Photo
  Manager leaves a tile to be painted and is handled in less time than the painting takes, and
  the Photo Manager already paints itself every 15 ms while they come (decision 0068). As long
  as no window waits there is no pause: a painting that did not happen keeps no menu waiting.

## Why not the alternatives

- **A timer for the rest of the work,** as while input waits: a timer comes after the painting
  too. Each one takes 10 to 16 ms, after every 30 ms of work, for as long as a window changes
  with the work, as the Photo Manager does. Decision 0068 did not take it for the thumbnails
  for that reason.
- **Taking the paint messages from the queue and handing them out.** Windows then also hands
  out what other threads have sent meanwhile, in the middle of this work, and it never ends if
  a window leaves itself to be painted again.
- **Painting the menu alone,** while one of the two menus of the program is open. The menus of
  the Photo Manager and of the Crop Board are opened by Windows, and any other window of the
  thread that is shown while the photos come waits in the same way.
- **Painting after each part,** not before it. The menu then waits for the part that began when
  it was shown, which is 30 ms or more: tried so, it was painted up to 33 ms after it was
  shown, and before each part 2 ms after it at most.

## Consequences

- Measured as above, the menu waits to be painted for 2 ms at most after it is shown, and the
  120 photos come as fast as before: 936 to 955 ms from the main window to the last photo,
  against 938 to 955 ms. On a desktop with Explorer in Windows Sandbox, with 225 photos whose
  pictures are read quicker than the photos are drawn, the screen showed the menu as a light
  rectangle for more than five seconds before, and never since
  ([what has been tried](../tried.md#a-menu-that-is-opened-while-the-photos-come)).
- A menu that is opened less than 30 ms after other windows were painted here waits for the
  rest of that pause, and for the part of the work that has begun by then. That takes a window
  that changes while the photos come, as the Photo Manager does.
- The windows are painted inside the handler of the main window for the results of the loader,
  between two results. `PhotoManagerWindow::SetThumbnail` paints there already. Whatever a
  window shows has to be whole between two results.
- The tests: `MenuIsPaintedWhileThePhotosOfTheProfileStillCome` and
  `MenuIsPaintedWhilePhotosThatChangedTogetherAreStillDrawn` start the program with 120 photos
  and ask Windows from outside what the menu still has to paint (`GetUpdateRect`).
  `MenuIsPaintedWhileMessagesKeepComing` shows a menu on a thread that posts itself a message
  again and again.
