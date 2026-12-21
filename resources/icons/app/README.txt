The application icon: an instant photo of the polar night hanging on a pin.

Drawn for Polar Pins. The icon is drawn several times, because a small frame
cannot keep the detail of a large one:

app-256.svg  256 px. Two photos on one pin, aurora, stars, a caption.
app-48.svg   40, 48 and 64 px. The same without stars and caption.
app-32.svg   32 px. One tilted photo.
app-24.svg   24 px. One upright photo: every edge lies on the pixel grid,
app-20.svg   20 px. so the frame stays sharp. Each of the three is drawn
app-16.svg   16 px. on its own grid.

tools\make_icon.ps1 renders the drawings with Microsoft Edge and writes
resources\app.ico, which is built into the program. Run it after changing a
drawing and look at out\icon\preview.png before committing the icon.

The windows and the program file show this icon. The notification area has
a plain glyph of the same subject, see ..\tray\README.txt.
