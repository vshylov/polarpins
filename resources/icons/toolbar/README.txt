The icons of the toolbars and of the contents of the help.

Drawn for Polar Pins.

drawings/  The icons as drawings, SVG files. Every icon is drawn three times,
           for a grid of 16, 20 and 24 pixels, because a drawing that is only
           made larger has its edges between the pixels, and they blur. In
           each drawing every straight edge lies on a whole pixel of its grid.
16/ ... 64/  The frames that are built into the program: every icon as a PNG
           file of that size. These are the sizes of an icon of 16 logical
           pixels at the display scales of Windows from 100% to 400%.

A frame comes from the drawing whose grid goes into its size a whole number of
times, the larger of two that do: the drawing for 16 gives the frames of 16,
32 and 64 pixels, the one for 20 those of 20 and 40, and the one for 24 those
of 24 and 48. No grid goes into 28, 36 and 56 pixels, the sizes at 175%, 225%
and 350%. Their frames come from the drawing for 24, and their edges are a
little softer.

The program draws no drawings: it reads the frame of the size it needs, and at
a size that has no frame it makes the icon from the next larger one
(core::IconFrameFor). docs\decisions\0115 says why.

tools\draw_toolbar_icons.py writes the drawings and has polarpins_icon_frames
draw the frames, with Direct2D. Change an icon there, run it, look at
out\toolbar-icons\preview.png, and build the program. A drawing uses only what
the SVG support of Direct2D knows: shapes, paths, gradients and clip paths, and
no text, filters, masks or style sheets.
