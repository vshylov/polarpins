# 0025. The text of the help stays in the middle of a wide pane, with its pictures in it

Accepted, 2026-12. It replaces what [decision 0018](0018-the-help-stands-on-the-desktop.md) says
about a pane from 1000 px. The rest of that decision stands.
Since [decision 0084](0084-direct2d-and-directwrite-draw-the-page-of-the-help.md) and [decision
0085](0085-the-help-shows-its-page-without-a-browser.md) the program lays the page out itself: it
has no style sheet, and `core::ReadHelpPage` names a class that it does not know.

## Context

Since decision 0018 a pane of 1000 px and wider showed the text as a sheet at its left edge, and
the picture of a topic on the desktop at the right of it, where it stayed in view while the topic
was read. The owner chose this from mock-ups. After a day of use the owner found it neither
pleasant nor handy:

- **The text had gaps.** A topic was as tall as its picture. A short topic with a tall picture,
  such as "Photos on the desktop", left the sheet blank below its words.
- **The reader looked to the left.** In a maximized window the pane is about 1760 px wide, and
  the text began at its left edge, far from the middle of the screen.

The owner asked for the text in the middle, with the wallpaper at both sides.

## Decision

**From 760 px the text is a sheet in the middle of the pane, however wide the pane is, and the
pictures are in the text.**

- **The sheet is 800 px wide.** That is what the widest pictures, 668 px, need to be as large as
  they were made, with their piece of the desktop around them and margins of 48 px. A pane with
  less room has a sheet 48 px narrower than itself, so the desktop shows at both sides from the
  first pixel, 24 px of it at least.
- **A picture stands under its heading**, on a piece of the desktop, as it does in a narrow pane.
- **The page is flat again**: a heading, its picture, the text. The `div` elements that made the
  two columns are gone, and so is the picture of the four photos beside the first topic.
- **Up to 760 px nothing has changed.**

## Why not the alternatives

- **The pictures on the desktop at both sides of a sheet in the middle.** The gaps came from the
  rule that a topic is as tall as its picture, wherever the picture stands. The eyes would still
  leave the text for every picture, now to either side.
- **Small pictures at the side of the sheet, with the text flowing around them.** A short topic
  beside a tall menu needs the next heading below both, which is the same gap in a smaller size.
- **A wider sheet, or one that grows with the pane.** A line of the sheet has about a hundred
  letters already. With more of them the eye loses the way back to the next line.
- **Keeping the `div` elements for a later use.** Markup that no rule needs is copied to every
  new topic, and nobody can say what it is for. A test now compares the classes of the pages
  with those of the style sheet, so neither can keep what the other has lost.

## Consequences

- A maximized window shows more wallpaper than text: the sheet takes 800 of about 1760 px.
- In a wide pane the page is longer than it was, because the pictures take room in the text.
- A topic has no form to keep. The style sheet knows the first heading as
  `.sheet > h2:first-child`: it has no line above it.
- The picture of the four photos is on the page once, so a screen reader meets it once.
- With a contrast theme a wide pane shows the text in the middle of a plain page, with no edge
  around the sheet.
- What was tried is in [tried.md](../tried.md#the-help-on-the-desktop), and what was not in the
  [roadmap](../roadmap.md).
