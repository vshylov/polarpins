# 0054. A monitor of the list that no screen could be counts as none

Accepted, 2026-12. The owner chose it on 2026-12-13 among three ways that he was shown.

## Context

The list of a profile gives every photo a monitor: its origin, its size, its display scale and
its name (`ScreenBounds.*`). The program reckons the place and the size of the photo from that
monitor to the one that shows it (`core::ChooseMonitor`, `core::AdaptPlacement`). That is how a
photo follows a monitor that has another size or scale than it had.

The program writes the monitors that Windows lists. But the list is a file, and one that someone
else has made, by hand or in a backup, or a damaged one, can have any numbers. Every monitor
with a width, a height and a scale above zero was taken for one: a monitor of one pixel, or one
with a scale of a billion.

- **While somebody is connected to the session,** such a photo takes a real monitor, and since
  2026-12-11 a size that this monitor allows. But its place was reckoned from the monitor of the
  list. With a scale of a billion the photo went to the corner of its monitor. From a monitor of
  one pixel it went billions of pixels away, and the program saved that. With "adapt to
  resolution", the scale alone gave the photo the largest or the smallest size that there is.
- **While nobody is connected**
  ([decision 0030](0030-photos-keep-their-monitors-while-nobody-is-connected.md)), a photo keeps
  the monitor that it has, so this one. In a test of 2026-12-11 the layout of such a photo had
  61,928 by 59,026 pixels at a scale of 500. Whether Windows makes a window of that size, and
  what memory it takes, nobody has looked at.

## Decision

**A monitor of the list that no screen could be counts as none when the list is read: the photo
has no monitor, and no name of one** (`core::CouldBeAScreen`, asked in
`core::ReadPhotoRecords`).

- **A photo without a monitor takes the one that it lies on,** which is the nearest to its
  place, **and stays where the list has it.** Nothing is reckoned from a monitor that is none.
  Only its size is held within what its monitor allows. While nobody is connected, it takes the
  stand-in, as decision 0030 has it for a photo without a monitor.
- **The limits are far from the screens that there are,** so that none of those is taken for
  none:

  | | From | To | What Windows has |
  | --- | --- | --- | --- |
  | Width and height, in pixels | 200 | 32,767 | It keeps the places on its virtual screen in 16 bits, so nothing there is beyond 32,767 |
  | Display scale | 0.5 | 10 | It offers 100% to 500% |
  | Origin, each way | -1,000,000 | 1,000,000 | Within 32,768, by the same 16 bits |

- **Only a monitor that is read from a file is asked.** Those that Windows lists are taken as
  they are.
- **The format of the file does not change,** and neither does its version. The list keeps its
  numbers until it is saved. Then the photo has the monitor that it took.

## Why not the alternatives

- **Asking wherever a monitor is used,** in `MonitorBounds::IsValid`. The rule would then hold
  for the monitors that Windows lists as well. A screen beyond the limits, as a later Windows
  may bring one, would get no photos at all. Read from the list, it only is not remembered.
- **Holding the numbers within the limits,** so that a scale of a billion is one of 10. The
  photo would be reckoned from a monitor that never was, to a place that nobody chose.
- **Keeping the name of the monitor.** The photo would go to the monitor of that name, while its
  place, which is not reckoned anew, may lie on another one, and it would have the size for the
  wrong monitor. Where the photo lies is what its place says.
- **Leaving it.** It takes a list that the program has not written. But a photo of such a list
  was moved and saved so, and in a session that nobody is connected to nobody knows what its
  window does.
- **Measuring first** what the program does with such a monitor while nobody is connected, in
  Windows Sandbox, and deciding then. With the rule there is nothing left to measure: no photo
  keeps such a monitor.

## Consequences

- **A real monitor beyond the limits would not be remembered.** Its photos would be read without
  a monitor at each start. They stay where they lie, which is on that monitor as long as the
  monitors are where they were. After a change of the monitors, their places and sizes would not
  be reckoned anew.
- **A photo whose place itself is far from every screen stays there,** as before. "Return to
  screen" in the Photo Manager is for it.
- **A monitor of a list that is within the limits is taken for one, though this computer may
  never have had it.** That is what a monitor that was unplugged is, and the photo follows the
  monitors that there are. While nobody is connected, the photo keeps it: with a monitor of
  32,767 pixels each way its window can be a third of that. The picture of a photo is never
  decoded for more than 4,096 pixels (`core::DisplaySideFor`).
- **While nobody is connected to a session with two monitors, such a photo is moved sideways
  when they come back.** The stand-in that it takes is then as wide as both monitors, and its
  place is reckoned from that to the primary monitor, as decision 0030 has it for every photo
  that has no monitor then. On 2026-12-13 a photo at 640 came back at 366, and the five
  photos of that day stayed on the screen. With one monitor nothing moves.
- **The fuzz target `profile` has the rule** that the monitor of a photo that was read is one
  that a screen could be, or none.
- What was tried is in
  [tried.md](../tried.md#backups-profiles-and-language-files-that-nobody-thought-of).
