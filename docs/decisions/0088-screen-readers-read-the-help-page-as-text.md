# 0088. Screen readers read the page of the help as text

Accepted, 2026-12. The owner chose it on 2026-12-19, as the second of the two steps of
[decision 0087](0087-screen-readers-get-the-help-page-as-a-tree-of-ui-automation.md). That the page
has no caret is replaced by
[decision 0109](0109-a-screen-reader-puts-the-reader-at-a-place-of-the-help.md).

## Context

Since decision 0087 a screen reader gets the page of the help as a tree of parts: headings,
texts, lists, pictures and links. It reads a part as a whole. A browser gave screen readers the
text of a page as well, which they read by letters, words and lines, and from the first word to
the last in one go. The owner chose to give that in a second step.

UI Automation gives a text through the text pattern (`ITextProvider`), and the parts of it
through ranges (`ITextRangeProvider`), which a screen reader moves by letters, words, lines,
paragraphs and the whole text, reads, compares, and asks where they are on the screen. A control
that gives its text is a document, and a document has to give it: the page was a pane in the
first step for that reason.

## Decision

- **`core::HelpReading` is the text of a page as a screen reader reads it**: the text of every
  block in the order of the page, a picture as what it shows, each block a paragraph with a line
  end after it. It knows where every unit begins: a letter (never between the two halves of a
  letter that UTF-16 writes in two), a run of one look (plain, bold, a link), a word with the
  spaces after it, a line, a paragraph, and the whole text. It needs no Windows, and unit tests
  have it.
- **The lines are those of the pane.** `render::HelpPageView` says where the lines of a block
  begin in its text (`LineStartsOf`), and which place of the text is under a point
  (`PlaceAt`). When the pane lays its page out again, for another width or scale, the text gets
  the new lines when a screen reader next asks for it, and the ranges that screen readers hold
  stay where they were. Not with every layout: reading the lines of the English page took about
  6 ms, which made each layout half as long again, and a pane that is being resized lays out
  again and again.
- **The page is a document with its text** (`ui::HelpPaneAccess`, and `ui/help_pane_text` for the
  ranges). A range reads its letters, moves by every unit, says its look (a heading of a level,
  bold, read-only, the language of the page), gives a rectangle for each of its lines that the
  pane shows, the innermost part of the page that holds it, and the links and pictures in it,
  and brings itself into the pane. A screen reader can ask for the text of a part of the tree, and for the
  place under a point of the screen. The text can be searched, in either case.
- **The page has no selection and no caret** (it has a place of reading since
  [decision 0109](0109-a-screen-reader-puts-the-reader-at-a-place-of-the-help.md)). A screen reader
  that asks where the reader is gets the beginning of what the pane shows, and what the pane shows
  is the visible text.
- **No text of the program is added**, and no dependency: the text pattern is a part of UI
  Automation.

## Why not the alternatives

- **The text in `ui` alone.** Where a word, a line and a paragraph begin needs no Windows, and the
  rules of moving by them are easy to get wrong: they are in `core`, where unit tests reach them.
- **Each block a text pattern of its own.** Screen readers read a document from its first word to
  its last; a page of many small documents is read one by one.
- **A picture as a mark in the text with its part beside it,** as some browsers have it. Its
  description in the text is read by every screen reader, and the range of it still has the
  picture as the part that holds it.
- **A selection with the mouse,** which the page never had. A screen reader reads without one.

## Consequences

- A screen reader can read the help line by line and word by word, as it read the page in the
  browser. Narrator's scan mode works on the text of a document.
- The tests ask the text as a screen reader does: the whole text, paragraphs, words and lines as
  the pane shows them and again in a narrower pane, the ends of the text, the endpoints of ranges,
  the letter under a point, the visible text, a link and the text around it, the part that holds
  the text of every part, the look of a heading, a search for words and for a look, and a page
  that is gone. A client of UI Automation
  in the process of the tests and the smoke test, from another process, read the text.
- No test hears a screen reader. What Narrator and NVDA read of the text, and with which keys,
  is for a person to try.
