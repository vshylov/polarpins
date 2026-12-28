# 0018. The help stands on the desktop, and a wide pane shows the pictures beside the text

Accepted, 2026-12. [Decision 0025](0025-the-text-of-the-help-stays-in-the-middle.md) replaces
what it says about a pane from 1000 px: the sheet is in the middle of a wide pane too, and the
pictures are in the text. The form of a topic and the second picture of the four photos, which
the consequences below name, went with that.
Since [decision 0084](0084-direct2d-and-directwrite-draw-the-page-of-the-help.md) and [decision
0085](0085-the-help-shows-its-page-without-a-browser.md) the program lays the page out and draws it
itself, with the numbers of `core/help_look`: it has no style sheet, no script and no SVG file any
more, and the wallpaper is a picture that `tools/make_help_ground.py` makes of the file of the site.

## Context

The page of the help was one column, at most 700 px wide, at the left edge of its pane. In the
window as it opens, the pane is about 447 px wide, and the column filled it. In a maximized window
the rest of the pane, more than half of it, was empty. The page also looked plain beside the site,
which shows a desktop since [decision 0014](0014-the-site-shows-a-desktop.md). The owner asked
for a better look.

The help is two pages that are written by hand, a style sheet and a script, all built into the
program ([decision 0005](0005-help-in-webview2-on-its-own-thread.md)). The pane can be as narrow as
200 px and as wide as the screen. Contrast themes have to keep working, and so do the search, the
addresses of the topics and the script that makes the pictures.

## Decision

**The help stands on the desktop of the site**, and what a pane shows depends on its width. The
owner chose this in 2026-12 from three directions, after mock-ups of each in a picture of the
owner's own help window.

- **Up to 760 px** the text is one column, as before. The name of the program is on a cover with
  the night sky. Each picture stands on a piece of the desktop: a menu or a window on the sky,
  photos on the wallpaper with its mountains, and the menu of the icon on a taskbar that goes
  from edge to edge.
- **From 760 px** the text is a sheet, 760 px wide, in the middle of the wallpaper.
- **From 1000 px** the sheet keeps to the left, between 520 and 720 px wide, and the rest of the
  pane is the desktop. The picture of a topic leaves the sheet for the desktop and stays in view
  while the topic is read. The sub-topics of a window that have no picture of their own belong to
  the topic of the window, so its picture stays beside all of them. The first topic shows the four
  photos there, which come again further down.
- **The headings are in Sitka**, as on the site. A key is drawn as a key, the first steps are
  counted on the heads of pins, and four paragraphs are notes: two to keep in mind, and two about
  what cannot be undone.
- **The wallpaper is the file of the site**, `site/pictures/wallpaper.svg`, which
  `resources/content.rc` builds into the program. Where only the sky is wanted, the style sheet
  asks for a view of the same file that ends above the mountains. The icon on the cover is
  `resources/icons/app/app-48.svg`. `core::ResolveHelpRequest` serves SVG files for this.

## Why not the alternatives

- **A sheet in the middle** of a pale pane, with small pictures beside the text that flows around
  them. It is calm and light, but a wide pane would still be mostly empty, and a large window
  would still push its text out of view.
- **Polishing what was there**: the same column in the middle, with better fonts. It is the least
  work and leaves two empty halves in place of one.
- **A copy of the wallpaper for the help.** Two drawings that must stay the same would differ one
  day. Moving the drawing to `resources` and letting the site copy it, as it does with the
  pictures of the help, would be tidier, but it changes how the site is built for no gain that a
  reader can see. This was not tried.
- **Three files** for the wallpaper, the sky and the wallpaper without its small peaks, as the
  site has them. The site makes them with a script when it is built. The program has no such
  step, and a view of one file does the same in the help.
- **Every key of a combination as its own key**, `Ctrl` + `V`, as the mock-ups showed. The search
  of the help looks for a word inside one piece of text, so it would no longer find "Ctrl+V". A
  combination is one key instead. Teaching the search to look across elements would be a change
  of its own.
- **A script that moves the pictures.** `position: sticky` in the style sheet does it, and the
  page stays right when the script fails.

## Consequences

- A topic has a form now: `<div class="topic">` with its heading, its picture and
  `<div class="words">`. [architecture.md](../architecture.md#12-files-built-into-the-program)
  describes it. A topic outside this form has no margins in a wide pane.
- **A change of the wallpaper of the site changes the help.** Anything light in the upper part of
  the drawing would be behind the white letters of the cover.
- The help is dark where it was white: about half of a maximized window. A topic without a
  picture has the bare wallpaper beside it, and a short topic with a tall picture leaves the
  sheet blank below its text. The owner saw both in the mock-ups.
- The picture of the four photos is on the page twice. The script that makes the pictures sets the
  width of both.
- With a contrast theme the page has no wallpaper: the theme gives the text its own background,
  so the style sheet takes every drawing away and draws lines in their place.
- The program is larger by the two drawings, 16 KB.
- Edge and the real window were tried at a scale of 125% only. See the
  [roadmap](../roadmap.md) for what was not tried.
