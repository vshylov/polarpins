# 0003. GDI+ draws the photos, WIC reads and writes the pictures

Accepted, 2026-11. The measurements are from Windows 11 build 26300 in 2026-11. One bench ran the
old and the new code on the same pictures, mostly camera JPEG files of 20 to 30 megapixels.

## Context

A photo is a rotated picture with a soft shadow, a frame, a paper texture and a caption fitted to
its place. It goes into a 32-bit bitmap for `UpdateLayeredWindow`. Pictures come in many formats and
sizes, and are shown at a small fraction of their size. A photo drops its pixels after 10 seconds,
so turning on all grips means decoding and drawing every photo again.

## Decision

- **GDI+ draws** the photos in memory (`render::RenderPhoto`), and the shapes of the program's
  own controls.
- **WIC decodes and encodes** (`render::ImageCodec`), each thread with its own factory. WebP and
  HEIF work if Windows has their codecs.
- **The JPEG decoder reduces first**, to a half, a quarter or an eighth
  (`IWICBitmapSourceTransform`, used through the Fant scaler on the frame). It leaves three times
  the wanted size, and the high-quality cubic scaler does the rest. Only JPEG: it has no
  transparency, which an early reduction would smear into the colors around it.
- **A photo that has its thumbnail** is decoded for its size on the screen alone.

| Task | Before | After |
| --- | --- | --- |
| Starting, 45 photos | 2.8 s | 0.73 s |
| Turning on the grips after a pause, 45 photos | 2.7 s | 0.52 s |
| 180 photos | 10.6 s | 2.1 s |

"After" has these changes and the pool of [0002](0002-nothing-slow-on-the-ui-thread.md). The peak
memory of the bench stayed at about 100 MB.

## Why not the alternatives

At a display scale of 125%, drawing a photo of 267 logical pixels takes 10 to 11 ms: the shadow 3.0,
the frame 1.5, the picture 3.8 and the texture 2.2. At 400 logical pixels it takes 23 ms. What was
tried:

- **Drawing on 2 to 16 threads:** the same total time. GDI+ draws one at a time in a process.
- **A reserve of 2 in the JPEG decoder:** pictures with fine detail differed from the old result by
  up to 4.8 levels of 255 on average. With 3 it is up to 1.6.
- **`CompositingQualityDefault`:** 10.8 ms became 7.2 ms. Only smoothed edges change, by 0.21 levels
  on average and 69 at most. Not adopted: the edges were kept as they are.
- **A shadow without its middle, through clipping:** other pixels in 73% of the cases.
- **A smaller source picture, or another interpolation:** 4.0 ms instead of 4.8 ms, and at most
  0.7 ms less with differences of up to 138 levels.
- **Direct2D** is the obvious next step if drawing has to be faster. It has not been tried, and it
  would mean rewriting the renderer and the drawing of controls.

## Consequences

- More loader threads or a faster decoder no longer help. Drawing is the limit. Measure first.
- A change that alters pixels changes the look of every photo. Compare the pictures, not only the
  times ([lessons](../lessons.md)).
- The picture is scaled before it is cropped. The outermost column or row of a reduced crop is
  therefore slightly mixed with what was cut off. This is a known flaw.
