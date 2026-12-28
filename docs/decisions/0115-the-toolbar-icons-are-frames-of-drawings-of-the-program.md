# 0115. The toolbar icons are frames of drawings of the program's own

Accepted, 2026-12. The owner asked on 2026-12-25 whether icons of the program's own could take
the place of the Fugue icons, as drawings, so that no display scale blurs them. He had a trial
built that drew the drawings in the program, and chose after its measurements that the program
reads frames of them. The model that wrote the code drew the icons. The owner looked at them on
2026-12-26 and found them excellent, but for the book and the page of the contents of the help,
which were drawn again as he asked.
It replaces what [decision 0007](0007-own-chrome-and-controls.md) says of the toolbar icons.

## Context

The toolbars and the contents of the help showed Fugue icons: a picture of 16 pixels for a
scale of 100%, and one of 32 pixels that every other size was made from
([decision 0007](0007-own-chrome-and-controls.md)). At 125%, the scale of the owner, an icon of
20 pixels came from 32 and was a little soft. The icons were drawn for light windows, and on
the dark bars of [decision 0112](0112-a-dark-palette-in-the-tones-of-windows-11.md) the dark
ones among them all but vanish. They are the work of others, under Creative Commons Attribution
3.0, which every place that names the program's parts has to say.

## Decision

- **The icons are drawn for Polar Pins,** as SVG files that `tools/draw_toolbar_icons.py`
  writes. Each is drawn three times, for a grid of 16, 20 and 24 pixels, with every straight
  edge on a whole pixel of its grid: a drawing that is only made larger has its edges between
  the pixels.
- **The program reads frames, and draws no drawings.** A frame is a PNG file of one icon at one
  size. There is one for each size that an icon of 16 logical pixels has at the scales that
  Windows offers from 100% to 400%: 16, 20, 24, 28, 32, 36, 40, 48, 56 and 64 pixels
  (`core::kIconFrames`). An icon of another size, as at a custom scale, is made from the next
  larger frame (`core::IconFrameFor`, `core::ResampleIcon`).
- **`polarpins_icon_frames` draws the frames,** with the SVG support of Direct2D, when the
  script runs. A frame comes from the drawing whose grid goes into its size a whole number of
  times, the larger of two that do: 16 for 100%, 200% and 400%, 20 for 125% and 250%, 24 for
  150% and 300%.
- **An image list gets straight colors** (`core::StraightAlpha`). It multiplies the colors by
  their opacity itself, and with the premultiplied pixels that it used to get, every pixel that
  was neither clear nor opaque came out too dark.
- **A disabled button on the dark bars shows a shade of its icon** (`core::MakeShade`), in the
  color of its text and the clearer the darker the icon is there. It showed the shape of the
  icon, and the shape of a clipboard or of a sheet of paper is a blot. A contrast theme keeps
  the shapes, which no theme makes hard to see, and on the light bars the toolbar still grays
  the icon itself.

## Why not the alternatives

- **Drawing the SVG files in the program,** with Direct2D, at whatever size a toolbar needs.
  This was built first. Every size is exact then, and the repository has no made files. But a
  list of five icons of 20 pixels took 7 ms where it had taken 0.35 ms, and 19 ms in place of
  6 ms the first time in a process. In Windows Sandbox the first drawing alone took 45 ms. It
  brings `D3D10Warp.dll`, `d3d11.dll`, `dxgi.dll` and `XmlLite.dll` into the process, and
  about 3 MB of private memory stayed after it, in a program that waits in the notification
  area for days. The Photo Manager opened that much later, and in a full run in Windows
  Sandbox the smoke test `RestoredPhotosHaveTheirTilesAtOnce`, which wants the Photo Manager to
  be open before the restored photos are loaded, failed both times, where `main` passed. And
  Direct2D reads SVG only since Windows 10 1703, the oldest that the program supports, where
  nobody has tried it.
- **One drawing for each icon,** made larger for every scale. Of a drawing for 16 pixels,
  every edge is between two pixels at 125%, and every second one at 150%.
- **A reader of SVG of the program's own, drawn by GDI+,** which the program has loaded
  anyway. Much code in the program for what a tool does once, before the build.
- **Frames by Microsoft Edge,** as `tools/make_icon.ps1` makes the icon of the program. The
  look of the trial was judged as Direct2D draws it. A tool of the repository needs nothing
  but Windows and the build, and is built and checked with everything else.
- **Fewer frames,** for 100%, 125%, 150% and 200% alone. The frames of all ten sizes take
  212 KB. Made from a larger frame, an icon is as soft as the Fugue icons were.

## Consequences

- The program has nothing of Fugue Icons anymore: their files are gone, and their authors and
  their license are no longer named in `NOTICE.txt`, the README, the help, the site and the
  texts for the Store. The credits of the help name the photos of its pictures now. What
  [decision 0093](0093-the-files-are-signed-by-signpath-foundation-once-it-accepts-polar-pins.md)
  left to ask SignPath Foundation, whether a part under Creative Commons Attribution 3.0 is in
  the way of its terms, is no question anymore.
- The repository has 170 frames that a script makes. Change an icon in
  `tools/draw_toolbar_icons.py` and run it: it writes the drawings and the frames, removes
  those of an icon that is no more, and shows every frame on a light and on a dark bar in
  `out/toolbar-icons/preview.png`. With `--check` it only says what differs. Nothing in the
  build or in CI notices a frame that is older than its drawing.
- A frame of one Windows may have other bytes on another for the same pixels. With Pillow the
  script compares the pixels, and leaves such a frame as it is.
- The program is 178 KB larger. A list of five icons takes 0.17 ms to make, and 6 ms the first
  time in a process, as before: at 125% less than it took, since the frame needs no resizing.
- The frames of 28, 36 and 56 pixels, for 175%, 225% and 350%, come from the drawing for 24,
  which no whole number makes that large. Their edges are a little softer. A drawing for a
  grid of 28 would mend 175% and 350%.
- For a scale that Windows adds, give `core::kIconFrames` and `FRAMES` of the script its size.
  Above the largest frame an icon is made from that one.
- A drawing can use only what Direct2D knows: shapes, paths, gradients and clip paths, and no
  text, filters, masks or style sheets. Its root has a `viewBox` and no size, or the drawing
  would not fill its frame.
- The tests: `IconHasAFrameForEveryScaleOfWindows`, `EveryToolbarIconHasAFrameOfEverySize`,
  `ToolbarIconIsTheFrameOfItsSize`, `ToolbarIconOfASizeWithoutAFrameIsMadeFromTheNextLargerOne`,
  `ToolbarIconHasItsStraightEdgesOnWholePixels`, which fails if the script takes the drawing of
  another grid, `ShadeOfAnIconShowsWhatIsInItAndItsSilhouetteDoesNot` and
  `CropBoardToolbarShadesTheIconsOfDisabledButtonsOnTheDarkBars`.
- What was tried, and what a person still has to look at, is in
  [tried.md](../tried.md#the-icons-of-the-toolbars-drawn-for-the-program).
