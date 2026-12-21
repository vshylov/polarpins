# 0026. The side of a photo does not count its shadow, and an upright photo lies on whole pixels

Accepted, 2026-12. The numbers are from a bench that drew the sample of the default style at a
display scale of 100%, with the code before and after.

## Context

The side length of a photo was the side of the photo **with its shadow**, as in the program that
Polar Pins comes from. The frame and the picture got what the shadow left. So the width of the
shadow, which the user sets in the properties of a photo, changed the size of the photo: with a
shadow of 1 the sample was 207 pixels wide, and with a shadow of 10 it was 198.

Every step of the shadow also moved the edges of the photo by half a pixel. The edge of a frame is
a dark line with a light one inside it, each half a logical pixel wide. Where a pixel held both,
they mixed into the color of the frame, and the edge was gone. Half a pixel aside, both showed.
An upright photo therefore had its light line on two sides with one shadow, on all four with
another and on none with a third.

On 2026-12-05 the owner showed both in the window of the default style, and asked that the photo
keep its size while only its shadow grows or shrinks.

## Decision

**`PhotoPlacement::sideLength` is the side of the photo itself. The shadow lies around the photo,
half of its width on every side, and only the window grows with it.**

- `core::ComputePhotoSize` gives the width and the height of a photo from its side length, its
  frame and the shape of its picture. Both grow with the side length alone, so "make same width"
  and "make same height" need one step, and they compare the photos, not their shadows.
- The frame is a percentage of that side, and the least, the largest and the usual side length
  are those of the photo itself.
- **`SideLength` in `photos.ini` is still the side with the shadow.** The program takes the width
  of the photo's shadow off when it reads the file, and adds it when it writes. The version of the
  format stays 2.

**A photo that is upright, or turned by a right angle, is moved and resized by half a pixel at
most, so that the line between the dark and the light half of its frame's edge lies on whole
pixels of the screen** (`OnWholePixels` in `photo_layout.cpp`). A photo without a frame has its own
edge there. Smoothing then gives every side the same edge: at 100% a pixel that is half dark
outside the frame and a pixel that is half light inside it, and at 200% one whole pixel of each.
The rounding is done on the screen, from the center and the size of the photo alone, so the shadow
has no part in it.

## Why not the alternatives

- **Keep the side with the shadow, and change it whenever the shadow changes.** Every place that
  sets a shadow would have to do it: the properties of one photo and of several, "Defaults", "make
  same style", a new photo that takes the look of another. The default style has no side at all.
- **The new meaning in the file, with a later version of the format.** An older program would not
  open the profile any more, and nothing would be gained by it.
- **The new meaning in the file, without a later version.** Every photo of a profile that is there
  would grow by its shadow at the first start, by 8 logical pixels as a rule, and an older program
  would show the photos of a newer one smaller.
- **The photo itself on whole pixels, not the line of its edge.** At 100% one pixel then holds the
  dark and the light line, on every side, and the frame has no edge at all, while at 200% it has
  both.
- **Drawing the two lines as whole pixels in the renderer.** It would need a second way to draw an
  edge, for upright photos only. With the line between them on whole pixels, the drawing that is
  there gives the same result.
- **Whole pixels for every photo.** The edges of a turned photo cross the pixels anyway, and the
  smoothing along them is the same everywhere. Rounding its place would make it jump while it is
  being turned.

## Consequences

- The photos of a profile that is there keep the side that their side length gives, and an older
  program shows the photos of a newer one at their size.
- The frame of such a photo is thinner by its share of the shadow, and the picture larger by as
  much: half a pixel for a photo of 250 logical pixels with the usual frame and shadow. Its other
  side follows the frame: that photo, with a picture of 3:2, was 242 by 199.8 pixels and is 242
  by 198.6.
- A new photo is larger than before by the width of its shadow: the usual side length of 250 is
  now that of the photo. A photo that had the least side length of 72 with its shadow has it
  without, and grows by its shadow when the profile is loaded.
- The middle of the top edge of an upright photo that is dropped from the Photo Manager lies
  within half a pixel of the point, not exactly on it (`core::PlaceTopCenterAt`).
- The window of an upright photo keeps half a pixel more around the grip, for the move.
- Both sides of an upright photo are rounded apart, so the room that its frame leaves has not
  quite the shape of the picture. The frame keeps its widths, and the picture fills the room: it
  is stretched by a pixel at most (`ComputePictureRect`). With the shape kept, the part of the
  frame under the picture would be up to three pixels higher or lower on an upright photo.
- At 125% the light line of the top edge came out 3 levels of 255 lighter than that of the left
  edge, and that of the bottom edge 2 levels darker than expected. That fits GDI+ smoothing in
  quarters of a pixel down and in eighths across. Nothing else was measured.
- Drawing takes as long as before: 20.4 and 20.3 ms for a turned photo of 267 logical pixels at
  125%, 16.9 and 16.9 ms for an upright one, with the bench's picture of 1200 x 800 pixels. Each
  is the middle one of three runs.
- The photos of the help's pictures have their sides without the shadow in
  `tools/help_shots/scenes.cpp`, 8 less than before, and the sample of the default style has 200
  where it had 208. The six pictures of the help that show a photo were made again: the photos
  are a logical pixel higher or lower than before, for the thinner frame. The other sixteen came
  out as they were.
- What was tried is in [tried.md](../tried.md#the-size-of-a-photo-without-its-shadow-and-upright-photos-on-whole-pixels), and what was not in
  [the roadmap](../roadmap.md).
