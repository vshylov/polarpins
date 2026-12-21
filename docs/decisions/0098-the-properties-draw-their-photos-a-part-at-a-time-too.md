# 0098. The properties draw their photos a part at a time too

Accepted, 2026-12. The owner asked for it on 2026-12-21. It takes the place of the last
consequence of [decision 0096](0096-photos-that-change-together-are-drawn-a-part-at-a-time.md).

## Context

[Decision 0096](0096-photos-that-change-together-are-drawn-a-part-at-a-time.md) left the
properties as they were. They change one photo after another, for every step of a slider, every
button, every color that a chooser shows, Defaults and Cancel, and each photo was drawn at once,
about 10 ms. Measured in Windows Sandbox with the 150 photos of 0096, the frame slider of the
properties of all of them: a step kept the thread of the windows, and so the desktop, busy for 1.5
seconds, a drag of 20 steps for 30 seconds, and Cancel for 1.5 seconds.

## Decision

- **The properties change the look of their photos and draw none of them.** `PhotoDesk::SetStyle`
  changes the record and the layout and draws later (`Drawing::Later`), also for a single photo,
  and the program draws the photos as 0096 says: the top one first, 30 ms at a time, letting the
  input go first.
- **A photo that is given the look that it has is not drawn,** and nothing is saved for it. Cancel
  brings back the look from when the window opened, which most photos still have when only some
  were changed, and "Make same" for the style finds photos that are alike already.

## Why not the alternatives

- **Drawing a single photo at once.** It comes one message later, which cannot be seen, as in
  0096, and the properties stay alike for any number of photos.
- **Drawing when the slider is let go.** The photos would no longer follow the slider, which they
  do at once in the properties, and the other controls have no such moment.
- **Going on from the photo where a part stopped.** During a drag the photos on top, which can be
  seen best, would wait as long as those at the bottom.

## Consequences

- A step of the slider took 2 to 8 ms, a drag of 20 steps 0.8 seconds, and Cancel 11 ms, and
  nothing waited longer than 43 ms after them; a step during the drag waited up to 67 ms, behind a
  part of the drawing.
- The slider no longer sticks. Before, with many photos, it often stayed as if the pointer were
  still over it or the button still down. The owner tried for a long time to make it stick again,
  and could not.
- While a slider moves, each step makes all the photos wait again, and the drawing starts from the
  top again: the photos on top follow the slider, and those below catch up when it stops. How long
  that takes for the last one was not measured.
