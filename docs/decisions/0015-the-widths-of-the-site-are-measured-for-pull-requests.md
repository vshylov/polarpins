# 0015. The widths of the site are measured for pull requests, by a tool of its own

Accepted, 2026-12.

## Context

The pages of the site had been looked at 1440, 820 and 390 px wide. In windows 993 to about
1120 px wide, the names in the drawing of the three layers lay over the words beside it, and just
above 576 px they left the window. A laptop screen 1280 pixels wide, at 125%, gives such a window.
Nobody saw it until the site was published ([the lessons](../lessons.md#the-site)).

Looking cannot find this: there are five pages, two states of the site and every width between a
phone and a large screen. A browser can measure it. `tools/site_widths.py` opens every page at 27
widths and compares the rectangles of the texts with each other and with the window
([website.md](../website.md#measuring-it)). It needs Zola and Chrome or Edge.

## Decision

- **The check is a tool of its own**, `tools/site_widths.py`, with the script for the browser beside
  it, and a `--self-test` on made-up pages whose faults are known.
- **`site.yml` runs it for every pull request** that changes the site or the check, as a step of
  the job "Build the site", on Ubuntu with the Chrome that the runner has. Nothing is downloaded
  for it.
- **Publishing does not wait for it.** A push to `main` and a start by hand build and publish the
  site as before, without this step.

The owner chose both, where it runs and where it lives, in 2026-12.

## Why not the alternatives

- **A part of `tools/check_repo.py`**, or a step of its job in `ci.yml`. That check needs nothing
  but Python, so it runs anywhere in a second, also for a change of documents. This one needs a
  browser and Zola, and says nothing about a pull request that does not touch the site.
- **Before publishing as well.** The pages were measured when the pull request was open, and only
  the owner merges. On the runner the pages are set in the fonts of Linux, so a line can be wider
  there than on Windows. A failure for that reason would hold back a corrected sentence.
- **A runner with Windows and Edge**, which has the fonts that the pages ask for. Its minutes
  count twice, and Zola would have to be installed there as well. The same script runs on the
  computer where the site is written, with those fonts.
- **Playwright or Selenium.** Both are new dependencies, and download a browser of their own. The
  command line of Chrome prints a page after its scripts have run, which is all that is needed.
- **By hand only**, as the lesson said before. That is how the fault reached the site.

## Consequences

- A pull request that changes the site has a failed job "Build the site" if a text lies over
  another or leaves its window. The job is not a part of "CI result", so it does not stop a merge:
  look at it before merging.
- The runner has neither Segoe UI nor Sitka: Chrome sets the pages in DejaVu Sans there, in which
  the same words are wider. What passes there can still be wrong in the fonts of Windows, and the
  other way round, and a page has to fit in both. Before a change of the layout is merged, run
  the script on Windows, too. The first run on the runner found names of the three layers that
  left narrow windows in such a font, and their room is counted in `ch` since
  ([the lessons](../lessons.md#the-site)).
- Since 2026-12 the check measures everything twice: with letters of 16 px, and with the 24 px
  that a reader gets from "Very large" in the settings of Chrome and Edge. Pages that were right
  only with the first had reached the site as well. The step takes about twice as long for it.
  The check also reports a sentence in a column so narrow that a line holds a word or two: with
  larger letters there was one, and it passed, because nothing lay over anything in it.
- Since 2026-12 the check also reports a picture that has to be seen whole and is cut off by its
  box. In windows 527 to 576 px wide, the Photo Manager had lost half of its title bar, and the
  check passed, because it compared only texts.
- A change that reaches `main` without a pull request is not measured.
- A new picture box, a picture that has to be seen whole, a text that is parked on purpose, or a
  width that matters has to be named in the script. Its `--self-test` has to pass after every
  change of it.
