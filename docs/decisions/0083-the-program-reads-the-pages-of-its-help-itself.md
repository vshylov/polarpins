# 0083. The program reads the pages of its help itself, the first step to a help without a browser

Accepted, 2026-12. The owner chose it on 2026-12-19. The steps that follow are
[decision 0084](0084-direct2d-and-directwrite-draw-the-page-of-the-help.md) and
[decision 0085](0085-the-help-shows-its-page-without-a-browser.md).
Since [decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) a page names a picture as
a scene that the program draws, with its width and its height, and no file.

## Context

The help shows its page in WebView2
([decision 0005](0005-help-in-webview2-on-its-own-thread.md)). On 2026-12-18 that was measured
with the real program, on a hidden desktop and with a profile of its own, three times: the page
was there 2.4 to 2.7 s after the help was asked for, of which the window took 0.04 s. The
browser ran in six processes that took 155 MB, beside a program that takes 4.5 MB, and it left
12 MB of data in 201 files. Where the WebView2 Runtime is missing, there is no help at all
([decision 0038](0038-windows-10-from-version-1703.md)).

A page of the help asks little of a browser: 172 blocks of text and 13 pictures, in 15 kinds of
tags with 12 classes, and nothing that moves. Selecting text, zooming and the menu of the browser
are turned off.

A prototype outside the repository drew the real pages with DirectWrite and Direct2D. It was
compared with headless Edge, which has the engine of WebView2, in panes of 1000, 700 and 440 px.
On the English and the Russian page each of the 185 blocks had the same lines and lay at most
0.08 px from where the browser has it, on a page 19,000 px high. Of the 36 layouts of the other
twelve pages, 29 were the same block by block, and in seven a block or two had one line more or
less: in all three of the Japanese page, in two of the Chinese one, and in one each of the
Italian page and the Portuguese one of Brazil. The prototype showed its page 0.1 s after it was started, laid a page out in 8 ms, 35 ms
for the Japanese one, and took 26 MB.

The owner tried its window on 2026-12-19, at 125% and at 100% over Remote Desktop, and on a
computer with a display of 360 Hz. He found that it scrolls more smoothly than the help in
WebView2, and chose to bring it into the program in steps:

1. a reader of the pages in `core`;
2. the drawing and the window, with Direct2D for the page, the pictures as JPEG XR and PNG files,
   and WebView2 out of the program;
3. what a screen reader needs.

This record is about the first step.

## Decision

- **`core::ReadHelpPage` reads a page into blocks of text and pictures** (`HelpPage`): the kind
  of each block, its text with the bold words, the keys and the links in it, and for a picture
  its file, its width and what it stands on.
- **The pages stay as they are, in a small part of HTML, and the reader knows all of that part
  and nothing else.** A tag, an attribute or a class that it does not know is a problem, which
  names its line. So is a block that is not closed, or that stands where it cannot. The reader
  still reads the rest of the page.
- **No page of the program may have a problem.** The test
  `HelpPagesAreReadByTheProgramWithoutAProblem` reads every built-in page.
- **The help window still shows its page in WebView2** in this step. The program does what it
  did.

## Why not the alternatives

- **Markdown.** It has nothing for six things that the pages need: the anchor of a heading, a
  key, the kind and the width of a picture, a note, the kind of a list, and the language of a
  block. With marks of our own for them it is a dialect that GitHub shows no better than HTML.
  Its reader would be the longer one, since Markdown has several ways to write the same thing.
  The fourteen pages would have to be written again, and the tests that compare them.
- **A format of our own.** The pages would have to be written again as well. The old help and the
  new one could not show the same file, which is how the prototype was compared with the browser,
  and how the second step will be.
- **A reader that takes what it knows and says nothing.** A page that has lost a table still
  looks plausible, so nobody would report it. That is why a test compares the classes of the
  pages with the style sheet, too.
- **A reader of HTML as a browser has it,** which closes tags by itself and knows hundreds of
  them. The pages are written for this program, so the reader can ask them to be exact, and say
  where they are not.
- **A library that reads HTML or Markdown.** A new dependency, for fourteen files of our own.
- **Reading the pages when the program is built,** into a form that needs no reader. The build
  would need Python or a program of its own for it, and a test would still have to say where a
  page is wrong.

## Consequences

- A page can have the tags, attributes and classes that `src/core/help_page.cpp` names. For
  anything else, such as a table, teach the reader first, and from the second step on the code
  that draws.
- The pages are built into the program, so the reader is none of those that
  [decision 0041](0041-the-readers-of-files-from-elsewhere-are-fuzzed.md) fuzzes. Its unit tests
  give it pages that end too early and tags that are not closed, and a long page with a problem
  on every other line, which must not take longer than its length.
- The pages have the same blocks in every language, with as many keys, bold words and links in
  each: `HelpPagesHaveTheSameBlocksInEveryLanguage`. A link to the web may lead to a page of
  the same site in the language of the reader, as the license of the icons does in Russian.
- `core::ParseHelpContents` still reads the contents, which are a comment before the page. The
  headings that the reader finds are the topics of the contents, in the same order:
  `HelpTopicsAreTheHeadingsThatTheProgramReads`.
- Nothing in the program calls the reader until the second step. Decisions 0005 and 0057 stand
  until then, and that step gets a record of its own.
- What the prototype found, for the step that draws:
  - **Windows does not read WebP everywhere.** In Windows Sandbox, a Windows 11 without the
    programs of the Store, WIC opened none of the 13 pictures of a page (`0x88982F8B`). It reads
    JPEG XR and PNG files always, with their transparency, which 128 of the 130 pictures have.
    As JPEG XR the 60 pictures that are packed with losses took 4.8 MB, against 5.5 MB as WebP,
    and were nearer to the pictures as they were made: 38.5 dB against 36.6 dB. Nobody has
    looked at them yet. The 70 without losses took 2.6 MB as PNG, against 0.8 MB as WebP.
  - **The browser counts in 64ths of a pixel and drops the rest.** A line of 14 px times 1.55 is
    21.6875 px high. With 21.7 px the end of the page was 5 px lower.
  - **DirectWrite breaks lines by older rules of Unicode.** It broke inside `Ctrl+V` and after
    the slash of an address, and not between `”` and `(`. A word joiner (U+2060) and a zero
    width space (U+200B) in the text of the layout make up for it. The space of zero width goes
    before the space, which otherwise takes room at the end of its line.
  - **For Japanese letters DirectWrite takes Yu Gothic UI, and the browser Yu Gothic,** whose
    kana are wider: 35 to 65 blocks of the Japanese page had other lines until the font was
    named. The browser also closes up two marks of the full width that meet, and DirectWrite
    does not.
  - **WebView2 smooths the letters of this page in gray, without ClearType.**
  - **The cubic filter of WIC leaves a bright rim** where a picture that is made smaller ends
    in clear pixels. Fant does not.
