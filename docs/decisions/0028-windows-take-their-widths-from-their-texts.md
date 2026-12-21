# 0028. Windows take their widths from their texts, and a language file can name its font

Accepted, 2026-12. The numbers are from the tests and from pictures of the windows on a hidden
desktop at a display scale of 100%.

## Context

Polar Pins had two languages, English and Russian, and its windows were fitted to them by hand:
the labels of the properties had a column of 56 logical pixels, a button was 75 or 100 wide, and
the columns of a status bar ended where a number of that length ends.

On 2026-12-06 the owner decided to add Ukrainian, German, Spanish, Japanese, French, Portuguese
as in Brazil and as in Portugal, Italian, Korean and Simplified Chinese, in three steps: the code
first, then the texts of the interface, then the help. This record is about the first step.

Two things stood in the way.

- **A longer text was cut.** Every text of the program was made longer by as much as a
  translation can be, and the windows were opened with them. The color chooser, the options, the
  progress window, both windows of the properties and the status bar had 78 texts between them
  that were cut or lay under their neighbors. A cut text in a language that nobody here reads
  looks plausible, so nobody would have reported it.
- **The font is that of Windows,** which is Segoe UI on a Windows in a European language. It has
  no Japanese, Chinese or Korean letters. Windows then takes each of them from another font, with
  heights and widths that do not belong to the rest. A Windows in one of those languages shows
  its own messages in a font made for it, such as Yu Gothic UI.

## Decision

**A window measures its texts and takes the room that they need. The widths that it had are its
least widths, so the windows look in English and in Russian as they did.**

- `DialogWindow::TextWidth` gives the width of a text in logical pixels, and `ButtonWidth` that of
  a button for its captions: the text and `kButtonTextMargin`, 7 logical pixels, at each side,
  and never less than the usual width. The margin is the one that the longest caption had, the
  Russian one of "Defaults" in its button of 100.
- **The properties and the default style:** the column of the labels, the row with the alignment,
  the titles of the sections and the three buttons decide the width. The values keep their 248
  logical pixels, so a slider is as long as it was.
- **The color chooser** is as wide as the "Preview" box and the two buttons beside it need, and
  at least as wide as before.
- **The options** count the titles of their sections and their two buttons with the rows.
- **The progress window** keeps its width. Its button grows for "Cancel" and for what it says
  once it is pressed, and the bar gives way.
- **A status bar** moves the end of a column for a text that is wider than the column, with the
  usual gap after the text, and the next columns only as far as they must
  (`core::LayoutStatusColumns`).
- A window lays itself out again when the language changes, and the progress window now follows
  the language too.

**The tests open the windows in a language that nobody speaks, and in every language that is
built in.** The made-up one has every text of `strings.inc` with words added that mean nothing,
by the shares that guides for translators give: three times the length up to 10 letters, twice
up to 20, and so on down to 1.3 times above 70. `test::CheckTextRoomAsLanguagesChange` in
`tests/integration/text_room.hpp` then looks at every label, push button and check box of a window:
its text fits with the margin of its kind, no other control lies on it, and it lies inside its
parent. A language that is added to the program is tried by the same tests, with no test of its
own.

**A language file can name the font of the interface: `Font=` under `[Main]`.** If Windows has a
font of that name, the dialogs, the windows with bars (the Photo Manager, the Crop Board and the
help) and the progress window show their texts in it, at the size and weight of the font of
Windows. Without the key, or without the font, they use the font of Windows as before. The font
changes with the language, without a restart.

## Why not the alternatives

- **Wider windows for every language.** English and Russian would get empty room, and the next
  language could still be longer than whatever was chosen.
- **Texts that end in three dots, or a smaller font.** The cut text is the fault, and small
  letters are the last thing that Japanese or Chinese need.
- **Labels in two lines.** The rows would differ in height from language to language, and every
  window would need a second layout, in height.
- **The translations themselves as the test.** There are none yet, and the test should fail
  before a translator sees a cut text, not after. The built-in languages are tried as well.
- **A table of fonts by language in the program.** Languages also come as files from users. The
  file knows its language, and a translator knows the font.
- **Asking Windows for the font of a language.** It tells the font of its own language only.
- **Always the font of Windows.** That is right on a Windows in the same language, and wrong for
  someone who chooses Japanese on an English one.

## Consequences

- With the made-up language the properties are 63 logical pixels wider than in English, the
  default style 23 and the options 207. A real language will need less.
- A window that grows with a change of the language keeps its top left corner. Nothing moves it
  back if it then reaches over the edge of the screen.
- The buttons of the message windows keep their 75 logical pixels: "Yes", "No" and "OK" fit also
  in the made-up language, and the test will say when a real one does not.
- Menus, tooltips, title bars and the file dialogs are drawn by Windows and keep its font. On a
  Windows in another language than the one chosen in Polar Pins, they are the place where a
  foreign letter can still look out of place.
- A window with bars makes its bars again for another font, as for another display scale, which
  takes longer than new texts alone. It does so only when the font changes.
- A name of 32 letters or more cannot be the name of a font in Windows, and is ignored.
- A window that draws a text itself, a list and a toolbar are outside the check of
  `text_room.hpp`. A toolbar sizes its buttons for their texts. The Crop Board opens as wide as
  its toolbar, 293 logical pixels wider with the made-up language, and a toolbar that is wider
  than its window goes on in a second row.
- The pictures of the help are as they were. All 22 pictures with windows and menus in English
  and in Russian were made from the code before and after, at 100%, and are the same pixel for
  pixel.
- Starting in the language of Windows is a change of its own, and so are the translations.
- What was tried is in [tried.md](../tried.md#room-for-the-texts-of-other-languages-than-english-and-russian), and what was not in
  [the roadmap](../roadmap.md).
