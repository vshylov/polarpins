# 0109. A screen reader puts the reader at a place of the help page

Accepted, 2026-12. It replaces one point of
[decision 0088](0088-screen-readers-read-the-help-page-as-text.md): "The page has no selection and
no caret."

## Context

NVDA was tried with the help for the first time on 2026-12-24. It read the parts of the page well.
Asked to read from the cursor to the end ("say all"), it stopped after four or five lines.

NVDA reads on line by line. When its voice reaches a line, it puts the cursor there with
`ITextRangeProvider::Select`, and only then asks for the next line. The page refused that with
`UIA_E_INVALIDOPERATION`, as it had nothing to select, and the error ended the reading. The lines
that were heard are those that NVDA had asked for before the voice reached the first one.

Also, whoever stopped the reading could not go on from there: `GetSelection` always gave the
beginning of what the pane shows.

UI Automation has one call for a selection and for a caret: `Select` on an empty range moves the
insertion point, and `GetSelection` gives an empty range where it is.

## Decision

- **The page has a place of reading, which only a screen reader sets.** `Select` on a range of the
  text takes the place where the range begins (`HelpPaneAccess::PutReaderAt`), brings its line into
  the pane and succeeds. `GetSelection` gives that place as an empty range.
- **Nothing is drawn for it.** The page moves along with the voice, and that is all that can be
  seen.
- **The place lasts until the reader moves about the page by hand:** with a key that scrolls, Tab,
  the wheel, the scroll bar, a topic, the way back or forward, or the next place of a search. From
  then on `GetSelection` gives the beginning of what the pane shows, as before. It does so also
  when the page does not move, as with Home at its top: whoever presses Home and has the page read
  wants to hear it from there.
- **It stays when the pane gets another size, and in another language,** whose page has the same
  blocks: there it is the beginning of the same block. A page with other blocks has no place.
- **`get_SupportedTextSelection` still says that no text can be selected,** and adding to a
  selection or taking from it is still refused. `GetSelection` never gives a text, and a program
  that reads "single" there may expect the text back that it has selected.

## Why not the alternatives

- **`Select` that succeeds and does nothing.** NVDA would read to the end, but the pane would stay
  where it was, and whoever stops the reading would have to begin again at the top of the pane.
- **A real selection, or a caret that is drawn and moved with the arrow keys.** The arrow keys
  scroll the page, as in a browser. A caret would change that for everyone.
- **To keep the place while the pane still shows it, also after a scroll by hand.** After Home, or
  after a topic was opened in the contents, reading would go on from the old place whenever that
  happened to be in the pane, and not from where the reader went.

## Consequences

- The tests read the page as NVDA does, line by line to its last words, also in a pane of two
  lines, where a paragraph does not fit. They move by hand with keys, the wheel, the scroll bar,
  topics and a search, and try another size and another language.
- NVDA reads the page to its last words, and goes on where it was stopped. Narrator has its frame
  where it had it before ([what has been tried](../tried.md#the-help-for-screen-readers)).
- No event says that the place has moved. NVDA needs none to read on, but a braille display may not
  follow the voice. What the event would make Narrator do has not been tried.
