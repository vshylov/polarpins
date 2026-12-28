# 0014. The site shows a desktop, which its style sheet draws

Accepted, 2026-12. Since
[0107](0107-the-site-has-one-script-for-the-clock-of-its-taskbar.md) the site has one script, for
the clock of its taskbar, and its policy allows scripts that are files of the site.
The site has been looked at in Firefox and on a phone since: see [what has been
tried](../tried.md#the-site).

## Context

The home page was a column: a picture of the help with four photos, six cards of words, and three
windows of the program, each beside its text. It said what Polar Pins does, but hardly showed it:
the photos lay on the plain background of the page, not on a desktop and under windows. The owner
asked for a much better design.

The site has no scripts and loads nothing from other sites. The content security policy in
`infra/website.cfn.yaml` allows only the style sheet and the pictures of the site itself, so a page
can have neither a script nor a style of its own ([website.md](../website.md)).

## Decision

**The first screen of the site is a desktop**: a wallpaper, seven photos in their frames, and a
taskbar with the icon of the program near the clock. The owner chose this in 2026-12 from three
directions, after a mock-up that showed it as it is built.

- **The wallpaper is a drawing made for the site**, the polar night of the icon of the program.
- **The style sheet draws a photo as the program does**: the paper, its wider lower edge with the
  caption, and the shadow. The place, the size and the angle of every photo are in the style sheet,
  under the name of a class. The photos are small copies of those in the pictures of the help.
- **The windows of the program stand on pieces of the same desktop**, with photos behind them. They
  are the pictures of the help.
- **What moves is CSS**: the photos land one after another, a photo rises under the pointer, and
  the three layers of the drawing "wallpaper, photos, windows" move apart. How a photo comes out
  on top is in [0073](0073-the-photos-of-the-first-screen-change-places-as-paper-does.md). For a
  reader who has asked Windows for less motion, the photos are in their places from the start, and
  what changes under the pointer changes at once.
- **The headings are in a serif font that Windows has**, Sitka or Georgia. The site loads no fonts.
  The captions of the photos were texts in fonts of Windows, too, and are pictures now:
  [0074](0074-the-captions-of-the-site-are-pictures.md).
- **The page for downloading** offers the installer and the portable copy as two cards, and shows
  the first steps beside the menu of the icon.

## Why not the alternatives

- **A wall**: a cork board with pins and handwritten captions. It would show a wall, and the
  program shows a desktop. A visitor should see what they get.
- **Polishing what was there**: better fonts, spacing and backgrounds for the same column. It is
  the least work, but the site would still tell and not show.
- **Photos in frames as pictures made by the program**, with `tools/help_shots`. They would be
  exact. But every photo, size and angle would be a picture to make again, and the photos could
  not overlap, land or rise each on its own. This was not tried.
- **A script** that lets the visitor drag the photos. The site has none, and the privacy page and
  the policy say so.

## Consequences

- The frames on the site are an imitation. If the program draws its photos differently one day,
  `.pin` in `site/sass/style.scss` has to follow, or the site shows what the program does not do.
- A template cannot place anything with a `style` attribute: the real site drops it, and the page
  looks right only on the computer it is written on. See [the lessons](../lessons.md#the-site).
- The photos are files of the repository now, in `site/pictures`, and not only parts of the
  pictures of the help. They stay under their own terms, which `README.txt` there names.
- Zola makes smaller copies of all pictures, in three sizes. The home page shows more pictures
  than before and loads less: 0.3 MB on a screen at 100% and 0.9 MB at 200%, where it was 3 MB.
- The site was looked at in Edge only. See the [roadmap](../roadmap.md) for what was not tried.
