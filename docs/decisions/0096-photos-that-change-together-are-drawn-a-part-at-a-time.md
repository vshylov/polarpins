# 0096. Photos that change together are drawn a part at a time

Accepted, 2026-12. The owner chose it on 2026-12-21, after a measurement.
[Decision 0098](0098-the-properties-draw-their-photos-a-part-at-a-time-too.md) replaces its last
consequence, and [decision 0113](0113-the-windows-are-painted-between-the-parts-of-long-work.md)
adds that the windows are painted between the parts.

## Context

On 2026-12-21 the owner noticed that the Photo Manager hangs for a moment while "Randomize"
changes many photos, and less noticeably with "Make same". In Windows Sandbox, 150 photos of 250
logical pixels at 125% kept the thread of the windows busy for 1.4 to 1.6 seconds for every one of
these commands, if the photos had been drawn within the last 10 seconds. Each photo was drawn in
the command itself, about 10 ms each, and that thread shares its input with the desktop: the
mouse and the keyboard of the whole desktop waited too
([decision 0002](0002-nothing-slow-on-the-ui-thread.md)). Photos that had not been drawn for 10
seconds have no pixels, and the loader brought them, 30 ms of photos at a time: then nothing
waited.

## Decision

- **"Make same" and "Randomize" change all the photos at once and draw none of them.** The record
  and the layout of each photo are new, and its window shows it as it was
  (`PhotoWindow::SetAngle`, `SetSideLength` and `SetStyle` with `Drawing::Later`).
- **The program draws them afterwards, 30 ms at a time.** `PhotoDesk::DrawWaiting` draws at least
  one photo, the one on top first, and more until the time is over.
  `Application::DrawWaitingPhotos` comes back for the rest with a message behind the others, or
  with a timer while input waits, which comes after the input, as for the results of the loader.
- **A photo that is drawn for another reason,** as when its pixels come, draws its change with it.
- **A photo that only moves is not drawn at all,** and neither is one that is given the angle or
  the size that it has, since the change before this one.

## Why not the alternatives

- **Drawing faster.** GDI+ draws one photo at a time in a process, and quicker drawing would
  change how the photos look, or need Direct2D: a large change. 150 photos would still take a
  second.
- **Dropping the pixels and letting the loader bring them,** as after 10 seconds. It decodes every
  picture again for nothing, and moves the windows with the old pictures in them first.
- **Drawing the first photos at once and the others later.** One photo comes one message later,
  which cannot be seen, and the commands stay alike for any number.

## Consequences

- The photos change one after another from the top, while the Photo Manager and the desktop
  answer: the command took 1 to 8 ms for 150 photos, and nothing waited longer than 41 ms after it.
  How long it takes until the last photo is drawn was not measured. Clicked again in the meantime,
  a photo that waits is changed again and drawn once.
- Until it is drawn, a photo that waits is found by the mouse where it will be, not where its
  window shows it, for up to a second or two.
- The properties of many photos still drew every photo at once for each change, until
  [decision 0098](0098-the-properties-draw-their-photos-a-part-at-a-time-too.md), which replaces
  this consequence.
