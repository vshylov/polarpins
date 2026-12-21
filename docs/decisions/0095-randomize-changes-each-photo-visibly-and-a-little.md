# 0095. Randomize changes each photo visibly, and a little

Accepted, 2026-12. On 2026-12-21 the owner chose the amounts from three ranges, that every change
can be seen, and that one photo is enough. How a photo stays on the screen was proposed with it.

## Context

The owner asked for a submenu "Randomize" in the Photo Manager, under "Make same", with the items
"Angle", "Size" and "Position". Each changes the photos by a small random amount, for some
disorder after "Make same" has made them alike. How small, and whether a change may be close to
none, had to be chosen.

## Decision

`core::RandomlyTurned`, `core::RandomlyResized` and `core::RandomShift` change each selected
photo on its own:

- **The angle by 2 to 6 degrees, the side by 4 to 10 percent, and the place by 4 to 10 percent of
  the side,** either way and in any direction. The place counts in parts of the side, so that a
  small photo moves as far for its size as a large one.
- **Never by less than the least amount.** Each item changes every photo so that it can be seen,
  also a single one: a change drawn from zero up would now and then do nothing that one notices.
- **A photo that is moved stays on the screen.** Along an axis where the shift would take a photo
  further beyond the work area of its monitor than it lies, it moves the other way. Where the
  limits of the size leave no room for growing or shrinking, the photo changes the other way.
- **The items work for one selected photo too.** They need no photo to follow, as "Make same"
  does.
- **Each click changes the photos again,** from where they are. Nothing is kept of what they were
  before.

## Why not the alternatives

- **Gentler: 1 to 3 degrees, 2 to 5 percent.** Hard to see on a single photo.
- **Stronger: 3 to 10 degrees, 5 to 15 percent, a shift of up to a fifth of the side.** It undoes
  more of the order that the user has made than "a little" means.
- **Changes from zero up to the most.** Some photos would hardly change, and a click on one photo
  could seem to do nothing.
- **Shifting a photo onto the screen after the move,** as a dropped photo is
  ([0023](0023-a-dropped-photo-moves-onto-the-screen.md)). Photos at the edge would come to stand in
  a row along it.

## Consequences

- Many clicks add up: the photos walk away from where they were, a few degrees at a time. "Make
  same" puts them back in line.
- A photo that is turned or resized keeps its center, as with "Make same". At the edge of the
  screen a corner of it may then reach a few pixels beyond.
- The changes come from the random numbers of the program (`Application::random_`), which new
  photos take their places from too, so they differ from one start to the next.
