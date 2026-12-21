The notification area icon: the outline of an instant photo hanging on a pin.

Drawn for Polar Pins. It is the application icon retold the way Windows 11
draws its own glyphs beside the clock: one color, a thin stroke, no shading.
The colorful application icon looked out of place among them.

tray-16.svg  16 px. A 1 px stroke on the pixel grid.
tray-20.svg  20 and 40 px. A 1.25 px stroke, the weight of the system glyphs
             at 125 %.
tray-24.svg  24 and 48 px. A 1.5 px stroke.
tray-32.svg  32 px. A 2 px stroke.

Each drawing leaves about a pixel of air above and below, as the system
glyphs do, so the icon is as tall as its neighbors.

The drawings are white. tools\make_icon.ps1 renders them with Microsoft Edge
and writes two icons that differ only in the ink:

resources\tray-on-dark.ico   white, for a dark taskbar
resources\tray-on-light.ico  near black, for a light taskbar

The program picks one by the theme of the taskbar and changes it when the
theme changes. Run the script after changing a drawing and look at
out\icon\preview.png before committing the icons.
