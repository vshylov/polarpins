# 0070. Many photos added on top of another one are a heap

Accepted, 2026-12. The owner chose it on 2026-12-15 from pictures of three ways.

## Context

Photos that are added on top of another one took its place, and each was turned by three degrees
more than the one before. That is a nice fan of five photos. Nothing ended it: the thirtieth lay on
its side and the sixtieth upside down. The owner dropped so many at once and found the last ones,
which lie on top, turned over. All of them had the same center, so of seventy photos one could be
seen, in a ring of corners.

## Decision

`core::MakeInheritedPlacement` places them:

- **The first four are the fan as it was,** in the place of the photo below and 3, 6, 9 and 12
  degrees from it.
- **The others are a heap around it.** The distance from the middle grows with the root of the
  number, so twenty photos lie up to a quarter of their side away and seventy up to half of it, and
  parts of many of them can be seen. After a hundred the heap does not become wider.
- **No photo is turned further from upright than the one below, or than 12 degrees.** The heap on a
  photo that is turned further lies about as that one does, up to 24 degrees towards upright.
- **Near the edge of the screen the heap grows inward.** What would go beyond the edge is turned
  back there. The photo below may lie further out, and no other goes further out than it.
- **The places and the turns are computed, not random.** They come from multiples of two irrational
  numbers, which lie evenly and do not repeat.

## Why not the alternatives

- **A fan that swings back at 12 degrees.** It is neat, but the angles repeat, and the photos cover
  each other exactly: seventy look like ten.
- **A heap that keeps its width.** It looks like a real pile of photos, and only the few on top can
  be seen.
- **Random places and turns.** They leave gaps and put photos exactly on others now and then, and a
  test can only say that this is rare.
- **Only a limit for the turn, measured from the photo below.** The last photo of a heap is the one
  that the next ones are dropped on. Each heap would lean a little more than the one under it.
- **Shifting each photo onto the screen,** as a photo that is dropped from the Photo Manager is
  ([0023](0023-a-dropped-photo-moves-onto-the-screen.md)). Many of them would stand in a row along
  the edge.

## Consequences

- Photos that were added before stay as they lie.
- The same number of photos on the same photo makes the same heap. Photos that are dropped a second
  time on the photo at the bottom, on its tile in the Photo Manager, lie exactly on those of the
  first time. It was so with the fan, too.
- Photos that are added one at a time, each on the one before, are not a heap: every one of them is
  the first of its own fan. Near upright they lie in turns at two angles.
