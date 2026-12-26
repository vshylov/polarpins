The photos in the pictures of the help, as they came. The program draws those
pictures itself, and has smaller copies of the photos built in:
tools/make_help_photos.py makes them, in resources/help/photos. Run it after a
photo here has changed. src/ui/help_scenes.cpp names the files. The pictures
for the Store are made from the photos here (tools/store_shots), and the site
has smaller copies of them in site/pictures.

Put no photo here that not everyone may share as it is: see
docs/decisions/0072-the-photos-of-the-help-are-made-with-image-models.md.

mona_lisa.jpg
  "Mona Lisa, by Leonardo da Vinci, from C2RMF retouched.jpg", the preview of
  960x1431 pixels. Photographed by C2RMF, retouched by Dcoetzee.
  https://commons.wikimedia.org/wiki/File:Mona_Lisa,_by_Leonardo_da_Vinci,_from_C2RMF_retouched.jpg
  Marked as in the public domain (Public Domain Mark 1.0), and the retouching
  was released into the public domain. The page notes that using photographs
  of old paintings may be restricted in some countries outside the US.

The others are not photos of real places, animals and people. Image models
made them on 2026-12-16, and the dog and the houses on 2026-12-19:

antelope.jpg, gourds.jpg, road.jpg, stairs.jpg
  The owner of Polar Pins made them with a model of Google. Photos from
  Pexels were shown to it as examples, the results that are not much like
  them were chosen, and some of these were edited again. The files are as
  they came, with the mark of their origin (C2PA) in them.

dog.jpg, houses.jpg
  The owner made them again with a model of Google, this time near to the
  photos from Pexels that the pictures of the help had at first: see
  docs/decisions/0089-the-dog-and-the-houses-are-made-again-near-to-the-first-photos.md.
  The files are as they came, with the mark of their origin (C2PA) in them.
  help_scenes.cpp crops the dog.

sloth.jpg
  GPT Image 2.6 of OpenAI (gpt-image-2.6-sunburst, quality "high", 1248x1664)
  made it from this description:

  A contented three-toed sloth hugging a branch in a Costa Rican rainforest,
  its whole upper body in the frame, its face turned to the camera with the
  natural gentle smile of its kind and shining dark eyes. Shaggy, coarse fur
  in which every hair can be seen, long curved claws around the mossy branch.
  Sunlight falls through fresh, vivid green leaves, with soft round highlights
  in the background. Vertical picture, happy and lazy mood. A real photograph
  by an experienced travel and nature photographer, taken with a full-frame
  camera in natural sunlight: crisp detail, tangible texture, rich but
  believable colors, clear separation of the subject from the background, a
  simple and well balanced composition that can be read at the size of a
  thumbnail. Candid and true to life, not an illustration, not CGI, no HDR
  look. No people, no text, no signs, no logos, no watermark, no frame or
  border.
