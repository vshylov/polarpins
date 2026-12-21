# 0016. The first screen has no small peaks behind its words

Accepted, 2026-12.

## Context

The first screen of the site is a desktop ([0014](0014-the-site-shows-a-desktop.md)). Its
wallpaper covers it and stands on its lower edge. The words are at the left, the photos at the
right. The wallpaper had five peaks: three big ones behind the photos, and two small ones at the
left, 19% and 14% of its height, with white sides.

In a low window the last line of the words, "For 64-bit Windows 10 and 11", is near the lower
edge, and the first small peak reached it. With the usual letters that was so in most windows
lower than about 850 px: at 1440 x 800 px the tip of the peak touched the line, and at
1366 x 650 px the middle of the line was on its white side. In a wide window the wallpaper
grows with the width while the first screen stays 54rem high at most, so from about 2200 px
on the second small peak was behind the last line, and from about 2700 px on the slope of
the nearest big peak was behind the ends of the lines. Small light letters on white cannot be
read. Of 239 windows of all shapes, and with letters of 9 to 24 px, 104 had a very light
part of the wallpaper behind more than 20 pixels of the letters. `tools/site_widths.py` does
not see it: no text lies over another.

## Decision

**Where the words stand beside the photos, the first screen shows the wallpaper without its two
small peaks.** The owner chose this in 2026-12 from three mock-ups.

- The two small peaks are a group of their own in `site/pictures/wallpaper.svg`, `foothills`.
  `tools/site_assets.py` makes `peaks.svg`, the same drawing without that group, as it makes
  `sky.svg` without the whole ground. The first screen shows `peaks.svg`.
- In windows wider than about 136rem, 2170 px with the usual letters, the wallpaper of the
  first screen also sinks behind the taskbar, by 14.75 px for every 100 px of width: as fast
  as the slope of the nearest big peak would rise behind the ends of the lines.
- Where the photos are under the words, up to 62rem, the first screen keeps the whole
  wallpaper on its lower edge: the words are over the sky there. So do the drawing of the
  three layers and the tile "You arrange them by hand".

## Why not the alternatives

- **The whole wallpaper sinks**, as far as the first small peak would reach the last line. The
  drawing would stay as it is, and so would a window of 1440 x 900 px. Elsewhere all peaks
  would be 40 to 240 px lower, the snow would go under the taskbar, and in wide windows the
  northern lights would come down behind the small heading over the title. The rule would have
  to know how high the words are, so a longer text could break it without a sign.
- **A darker shade behind the words.** Nothing would move. The peaks behind the words would
  turn gray, the last line would still cross one, and the northern lights behind the title
  would go dark.
- **Moving the words or the peaks.** The words are where a reader begins, and the big peaks are
  where the photos hide most of them. This was not drawn.

## Consequences

- The left third of the first screen has no peaks in any window with two columns, also where
  nothing was wrong, such as 1440 x 900 px.
- In windows wider than about 136rem the snow at the lower edge of the first screen is behind
  the taskbar, and the northern lights are lower. In windows about 175rem wide and from 54rem
  high, 2880 x 864 px with the usual letters, a soft ribbon of them is behind the comma that
  ends the first line of the title: light, not white, and the title can be read.
- The site has one more file of 11 KB. It is not in the repository: `tools/site_assets.py`
  makes it.
- A new peak, or anything light, in the left half of the wallpaper would be behind the words
  again. So would a longer text on the first screen: its last line would come nearer to the
  lower edge. Nothing measures this for a pull request. Look at the first screen in low and in
  very wide windows after such a change, see [the lessons](../lessons.md#the-site).
- The rule for wide windows follows the drawing and the page. The left side of the big peak at
  850 goes 0.786 units to the right for every unit that it rises, and the lines of the words
  end 5rem to the left of the middle at most: a page of 70rem with words of 30rem. That gives
  the 14.75 px for every 100 px of width, and with them the slope crosses the ends of the
  lines 13.6rem above the lower edge, below the paragraph. Another peak or another width of
  the words needs other numbers.
