# 0073. The photos of the first screen change places as paper does, without a script

Accepted, 2026-12. The owner asked for it on 2026-12-16. Since
[0107](0107-the-site-has-one-script-for-the-clock-of-its-taskbar.md) the site has one script, for
the clock of its taskbar. The photos still change places without one.

## Context

A photo of the first screen rose under the pointer ([0014](0014-the-site-shows-a-desktop.md)), and
lay over the others from the first moment on: its `z-index` changed at once, while everything else
about it moved softly. From the Mona Lisa to the dog, "Summer" was over the corner of the Mona Lisa
in one frame. With the pointer going quickly from one to the other, that corner flickered.

The program has an answer to this, "natural shuffling" (`core::PhotoStack`): a photo that is pulled
out from under another one and pushed back ends up on top of it, and stays there. The owner asked
whether the site could do the same. The site has no scripts, and a style sheet has no memory.

## Decision

- **Two photos slide apart, change their order where they do not touch, and slide together again.**
  This happens only if the photo under the pointer lies under another one. If it is on top already,
  it just rises, as before. If the pointer leaves before the photo is back in its place, the two
  go back the way they came.
- **The order stays.** The photo that was pointed at last stays over its neighbor until the neighbor
  is pointed at. Opening the page again brings the first order back.
- **Transitions are the memory.** Each pair of photos that overlap has a number, a custom property
  that `@property` declares, and it says which of the two is on top. It changes when the photo
  under the pointer is back in its place. When the pointer leaves, the number is told to change
  back, with a delay of 1,000,000 seconds. The comments in `site/sass/style.scss` have the rest.
- **Both photos of a pair move,** each about half of the way. The one under the pointer alone would
  go twice as far, and the dog between two others would have nowhere to go: to clear both of them it
  would have to leave the desktop.
- **The pointer meets a box that does not move** (`.spot`), and the photo moves in it. A photo that
  slides away from under the pointer would lose it, and come back, and lose it again.
- **For a reader who has asked for less motion,** the order changes at once, and stays as well.

## Why not the alternatives

- **A script.** It could run the very algorithm of the program, with any number of photos, and let
  the visitor drag them. But the content security policy, the checks and the privacy page all rest
  on the site having no scripts, and four pairs do not need one.
- **The order changes back when the pointer leaves.** It needs no memory, only one number for each
  photo. But then every photo that the pointer has passed slides out a second time by itself, and
  the program does not do that.
- **The photo on top fades in, or its `z-index` waits a little.** Two sheets of paper do not go
  through each other, so either still looks wrong in the moment of the change.

## Consequences

- The numbers for how far the photos slide belong to their places. If a photo of the first screen
  moves, turns or gets another size, they have to be found anew, and a new overlap is a new pair.
  [website.md](../website.md#writing-it) says what to look at.
- The pairs must not form a ring, or their order could contradict itself. Now they hang together
  like a tree, with the dog in the middle.
- The photos are in a layer of their own (`will-change` of `.desk`), apart from the wallpaper
  ([lessons](../lessons.md#the-site)).
- A browser without `@property` shows the photo on top at once, as before. One without `:has()`
  raises only the photos that nothing lies on. Both are old by now, and were not tried.
