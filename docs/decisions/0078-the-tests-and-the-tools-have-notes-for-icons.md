# 0078. The tests and the tools have notes for icons

Accepted, 2026-12. The owner chose it on 2026-12-17 from three drawn variants.

## Context

The folder of the build has `PolarPins.exe` and up to ten other programs: three with tests, five
fuzz targets and two tools. `polarpins_integration_tests` and `polarpins_help_shots` had the icon of
Polar Pins, because their windows need it, so three files looked the same. The others had the plain
icon that Windows gives to a program without one.

## Decision

- **Each of them has a note on a pin for its icon,** with a sign of what it does. The tests and the
  fuzz targets are on green paper, the tools on yellow paper. Only `PolarPins.exe` has a photo.
- **The five fuzz targets share one,** a die. Their names tell them apart.
- **The note is the icon with the number 1.** The two programs that have the icon of Polar Pins for
  their windows keep it, as number 101. Explorer shows the one with the lowest number.

## Why not the alternatives

- **A photo of its own for each,** with a flask, a camera and so on in it. It was the most colorful
  one, but still a photo on a pin, like the icon of the program, and at 16 and 20 pixels the subject
  could hardly be seen.
- **The icon of the program with a small round sign in its corner.** It differs the least from
  `PolarPins.exe`, and at small sizes the sign covers most of the photo.

## Consequences

- A new test program or tool needs a call of `polarpins_note` in `CMakeLists.txt`, and a drawing if
  none of the six fits.
- Nothing of this is in `PolarPins.exe`. Tests check that its first icon is the photo, and that the
  programs of the integration tests and the smoke tests begin with a note.
