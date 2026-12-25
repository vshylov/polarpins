The icons of the toolbars and of the contents of the help.

Drawn for Polar Pins. Every icon is drawn three times, because a drawing that
is only made larger has its edges between the pixels, and they blur:

16/  for a toolbar icon of 16 px, and of 32 and 64: a scale of 100%, 200% and
     400%.
20/  for 20, 40 and 80 px: 125%, 250% and 500%.
24/  for 24, 48 and 96 px: 150%, 300% and 600%.

In each drawing every straight edge lies on a whole pixel of its grid. Where
two grids go into a size, as 16 and 24 into 48 px, the program takes the larger
one, which has more detail. A size that no grid goes into a whole number of
times, as 28 px at 175%, takes the largest drawing that is not larger than it,
and its edges are a little softer (core::IconGridFor).

tools\draw_toolbar_icons.py writes these files: change an icon there, run it,
look at the drawings in a browser, and build the program.

The program draws them with the SVG support of Direct2D
(render::SvgPainter), which knows shapes, paths, gradients and clip paths, and
no text, filters, masks or style sheets. A drawing has a viewBox and no size
of its own, so that it fills the size it is drawn at.
