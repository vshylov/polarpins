# 0017. One side of a new photo is at most four times as long as the other

Accepted, 2026-12.

## Context

A photo could have a picture of any shape. With a frame, the frame keeps a shape between 1:2 and
3:2, and a longer picture shrinks to a strip in its middle. Without a frame, the window takes the
shape of the picture: at the least size, 72 logical pixels with the usual shadow, a picture of 10:1
was about 6 pixels thick, and hard to see or to take hold of. On the Crop Board, a selection one
pixel high could be applied.

The owner asked for a protection against such photos, and chose the limit and what the user sees.

## Decision

**A photo's picture is at most 4:1, either way** (`core::kMaxSideRatio`, `core::IsAcceptableShape`).
Exactly 4:1 is allowed.

| Where | What happens |
| --- | --- |
| Adding photos: from the menus, by dropping files, or by pasting | A longer picture is not added. Its file is not copied into the profile, and the reason goes into the list of errors of the batch. The other files are added |
| The Crop Board | The selection can be drawn in any shape. "Apply changes" is refused while the selection, or the whole picture when nothing is selected, is longer than the limit. A message says so, and the board stays open with the edit, also when it closes after applying |
| Photos already in the profile, and pictures put in place by a restore | Nothing changes. They keep their shape until their picture is changed on the Crop Board |

The loader checks a file after decoding it, before copying it, so a refused picture leaves nothing
in `images` or `thumbs`. A pasted bitmap is checked on the UI thread before it gets a number, so that
the message speaks of the pasted picture rather than of a file of the profile. The loader checks
pasted pixels as well.

A picture can be too long to add and still be opened, dropped or pasted on the Crop Board: that is
how a part of a panorama gets onto the desktop.

## Why not the alternatives

The owner was shown these and chose the decision instead:

- **3:1,** which would refuse most panoramas, **or 5:1,** which lets nearly all of them through,
  and makes a photo without a frame about 13 pixels thick at the least size.
- **Adding the middle of a long picture,** cropped to the limit. Nothing is lost that way, because
  the file is kept whole, but the user may not notice that the photo shows only a part.
- **A selection that cannot leave the limit while it is dragged:** a handle would stop, and the
  short side of a new frame would grow with the long one. The owner preferred a free selection.

Checking the photos of a profile when it is loaded was not offered: older profiles must keep
working, and a failure never drops a photo.

## Consequences

- The limit is named in the texts as a number (`{}`), but the help says "four" in words, and the
  Russian texts put the word for "times" after the number in the form that fits 2, 3 and 4 only. A
  new limit needs both help pages and `russian.ini` checked.
- `render::ImageError::TooNarrow` never comes from the codec. Only the loader gives it.
- A photo that has an older, longer shape cannot have its picture turned or flipped on the Crop Board
  until a part of it that fits is selected.
