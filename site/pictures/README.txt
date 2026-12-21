The pictures that only the site has. Zola makes smaller copies of the photos
for the pages (templates/macros.html), and tools/site_assets.py copies the
wallpaper. The other pictures of the site are those of the help and the icons
of the program, which the same script copies. The captions of the photos are
in ../static/captions, drawn by tools/make_site_captions.ps1.

wallpaper.svg
  The wallpaper of the desktop that the pages show: the polar night of the
  program's icon, drawn for the site. The script also makes two copies of it
  that leave a group out: sky.svg without "ground", and peaks.svg without
  "foothills", the two small peaks at the left, for the first screen.
  The program has this file too: resources/content.rc builds it into the
  help, which shows it behind its text and its pictures. The help shows the
  sky alone with a view of the upper 600 of the 1000 units, so the mountains
  have to stay below that line.

The photos are small copies, 640 pixels on the longer side, of the photos in
the pictures of the help, tools/help_shots/photos.

mona.jpg
  "Mona Lisa, by Leonardo da Vinci, from C2RMF retouched.jpg". Photographed by
  C2RMF, retouched by Dcoetzee.
  https://commons.wikimedia.org/wiki/File:Mona_Lisa,_by_Leonardo_da_Vinci,_from_C2RMF_retouched.jpg
  Marked as in the public domain (Public Domain Mark 1.0), and the retouching
  was released into the public domain. The page notes that using photographs
  of old paintings may be restricted in some countries outside the US.

The others are not photos of real places, animals and people. Image models
made them on 2026-12-16, and dog.jpg and houses.jpg on 2026-12-19: sloth.jpg
is by GPT Image 2.6 of OpenAI, and the owner of Polar Pins made antelope.jpg,
dog.jpg, gourds.jpg, houses.jpg, road.jpg and stairs.jpg with a model of
Google. The dog is cut as the help shows it. Their copies are JPEG files of
quality 88, as Pillow packs them.

The Mona Lisa is under the terms named here, not under the license of Polar
Pins. site/content/credits.md and NOTICE.txt name it, too.
