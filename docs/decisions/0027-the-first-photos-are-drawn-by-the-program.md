# 0027. A new profile starts with five photos, which the program draws itself

Accepted, 2026-12. The numbers are from one computer, in Release.
[Decision 0029](0029-a-new-profile-starts-in-the-language-of-windows.md) changes one consequence: a
new profile starts in the language of Windows, and the captions of the first photos are in it. Since
[decision 0085](0085-the-help-shows-its-page-without-a-browser.md) the help uses no WebView2.

## Context

When Polar Pins started for the first time, nothing showed but an icon in the notification area,
and Windows may hide that one. On 2026-12-05 the owner asked for about five pictures, well placed
in the middle of the primary monitor, with the Photo Manager open. Stock pictures were not wanted
in the program, because of the size of its file, and the question was whether the pictures could
be generated, or drawn from SVG, in the style of the site.

From mock-ups of the pictures and of three arrangements, the owner chose pictures that code
draws, in a row with the window below them, and these five: a warm evening, an iceberg, the polar
night, a lighthouse and a cabin. The polar night and the warm evening are the two photos of the
program's icon.

## Decision

**A profile that has nothing yet gets five photos in the middle of the primary monitor, and the
Photo Manager opens below them. The program draws their pictures with GDI+.**

- **New means that nothing is there:** neither `options.ini` nor `photos.ini`, and no picture in
  `images` that is named after a photo. Whoever deletes the five photos has an `options.ini`, and
  whoever has lost both lists still has pictures. Neither gets the photos again.
- **The pictures are code** (`render::DrawWelcomePicture`). A scene is drawn in the units of the
  icon, where a square photo is 126 units wide, so it has any size. Its shapes are the path data
  of the SVG drawings, read by `core::ParsePath`. Soft light is a small layer that
  `core::BlurPixels` blurs and GDI+ stretches. The stars come from a fixed number, so a picture
  is the same every time.
- **They become photos like any other.** The loader draws each picture on one of its threads and
  stores it as a pasted bitmap is stored: a PNG file in `images`, 1280 pixels on the longer side.
  Nothing in the profile marks these photos, and its format has not changed.
- **The layout** (`core::MakeWelcomeLayout`) puts the photos in a row, each turned a little, and
  the window below them, both in the middle of the work area. On a low screen the photos give way
  first, down to a side of 180, then the window down to a height of 360, then the photos again,
  and the window last.
- **Two of the five have a caption,** "Polar night" and "Lighthouse", so that a new user sees what
  a caption looks like. They are texts of the program, in the language that it has then.
- **`--no-welcome` leaves a new profile empty.** With `--restore` or `--backup` there are no first
  photos either: a restore brings its own, and a start that only saves a backup should show
  nothing.

## Why not the alternatives

- **Photos built into the program.** Five JPEG files of this size take from 0.4 to 0.6 MB, a fifth
  of the program, and every one needs a license and a credit. The code of the five scenes adds
  47 KB.
- **The same drawings as picture files.** As PNG files of 1280 pixels they take from 86 to
  375 KB each, 0.8 MB together, and the drawings of the study took from 80 to 119 KB each as JPEG
  files of quality 95: ten times the code or more, and only one size.
- **SVG files drawn by Direct2D** (`ID2D1DeviceContext5::CreateSvgDocument`). It drew the wallpaper
  of the site and the icon in 5 to 6 ms, but it leaves out `filter` and `mask`. The northern lights
  came out as hard bands, and the shadows were missing. The drawings of the site live on both.
- **SVG files drawn by WebView2.** The help uses it, but the program must work without it, and
  Windows 10 may not have it. It also takes seconds and several processes to start, at the one
  moment when the program should show something at once.
- **A renderer of SVG of our own.** Reading path data takes 160 lines. Gradients, clipping,
  blurring and masks by the rules of SVG would be a library, for five pictures.
- **Pictures made from random numbers,** such as landscapes from noise. The look of the site is
  drawn by hand, with few shapes and soft light. Only the stars are scattered, and even they are
  the same every time, so that a test can compare the pictures.
- **Drawing on the UI thread.** A picture of 1280 pixels takes from 15 to 39 ms, and the five
  together about 135 ms, during which the desktop would not answer
  ([decision 0002](0002-nothing-slow-on-the-ui-thread.md)).
- **Pictures of the size that the screen needs.** A photo can be made larger later, or moved to a
  larger monitor. Its side is at most a third of the shorter side of its monitor, so a picture of
  1280 pixels has enough for every screen up to 3840 pixels high.
- **A mark on these photos,** to tell them from the user's, or to take them away when the first
  real photo is added. It would be a new key in the profile, and the program would delete photos
  by itself. They are deleted as any photo is.
- **The photos whenever the desktop is empty.** They would come back after the user has deleted
  them.
- **The Photo Manager where it always opens,** in the middle of the screen. It would cover the
  photos. `PhotoManagerWindow::Open` takes a place now.
- **Tests that write an `options.ini` first,** to get no first photos. A start with an empty
  folder is what most smoke tests are about. The switch says what they want, and it serves anyone
  who starts the program from a script.

## Consequences

- The program file is 47 KB larger, 2.97 MB instead of 2.92 MB, and a new profile holds 0.8 MB
  of pictures.
- A first start takes 0.2 seconds from the reading of the profile to the fifth photo, on four
  threads of the loader.
- GDI+ draws one thing at a time in a process. While the loader draws the five pictures, a photo
  that the UI thread wants to draw may have to wait for one of them, for up to 39 ms, once in the
  life of a profile.
- The first photos show what the program does, and the first thing that a new user does may be to
  delete them. The help says in its first steps that they do not come back.
- **The captions are in English at a first start,** also on a Russian Windows: the program does
  not choose its language by that of Windows. If it ever does, the captions follow, because they
  are taken when the photos are made.
- The smoke tests start the program with `--no-welcome`, except those that are about the first
  photos.
- A picture that GDI+ draws depends on the GDI+ of the computer. The tests compare a stored
  picture with one drawn in the same run, and look at colors in places of each scene. They hold
  no reference pictures.
- No test shows the photos on a real desktop: see [the roadmap](../roadmap.md#not-tried-yet).
