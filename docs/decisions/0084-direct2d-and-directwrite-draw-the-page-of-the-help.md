# 0084. Direct2D and DirectWrite lay out and draw the page of the help

Accepted, 2026-12. The owner chose it on 2026-12-19. The step that follows is
[decision 0085](0085-the-help-shows-its-page-without-a-browser.md): since then the style sheet
is gone, and `core/help_look` alone has the numbers.
Since [decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) `src/render/title_bar.cpp`
draws with Direct2D as well.

## Context

The owner chose to bring a help without a browser into the program in steps
([decision 0083](0083-the-program-reads-the-pages-of-its-help-itself.md)). The first one reads
the pages. He was asked how to go on, and chose on 2026-12-19:

- Direct2D for the page, which the prototype drew with;
- two steps for what was one: first the code that lays a page out and draws it, with its tests,
  then the window that shows it, with WebView2 out of the program;
- the Japanese page in Yu Gothic, as the browser shows it now;
- the pictures as JPEG XR and PNG files, and copies as WebP files for the site and the README,
  made by the script that makes the pictures;
- the data folder that WebView2 has left is deleted by the program, once, on a thread of its
  own.

This record is about the code that lays out and draws. The last two items and the window belong
to the next step.

The program draws with GDI+ ([decision 0003](0003-gdiplus-for-drawing-wic-for-pictures.md)). It
has DirectWrite lay out a caption and draws the outlines of its letters as paths of GDI+
([decision 0037](0037-captions-are-laid-out-by-directwrite.md)). It had no Direct2D.

## Decision

- **`render::HelpPageView` lays a page out for a pane and draws it into a bitmap of the pane.**
  It gets a `core::HelpPage`. DirectWrite lays the text of every block out, and Direct2D draws,
  with a render target for a device context, in software.
- **The page looks as the browser showed it.** `core/help_look` has the numbers of
  `resources/help/help.css`: the sizes that change with the width of the pane, the room of every
  kind of block, the letters. `core/help_text` puts marks without a width into a text where
  DirectWrite would break a line at another place than the browser. The letters are smoothed in
  gray, by ClearType with its color turned off, and the Japanese page has Yu Gothic for its
  letters.
- **The view gets its files by their names from a function** (`HelpFiles`): a picture as its
  page names it, and the wallpaper and the logo as `wallpaper.jpg` and `logo.png`.
  `render::ImageCodec` decodes each at the size that it is shown in.
- **With a contrast theme the page has the colors of the theme,** and no drawing behind a text,
  as the style sheet has it for `forced-colors`.
- **The view draws what a window will ask of it:** the link under the pointer, a frame around
  the link that the keyboard is on, and what a search has found. Finding the words and moving
  between the links are the work of the window.
- **The help window still shows its page in WebView2** in this step. The program does what it
  did.

## Why not the alternatives

- **GDI+, as for everything else.** It cannot draw a layout of DirectWrite. The captions get
  around that with the outlines of their letters, which nobody has tried at the size of the text
  of a page, 14 and 15 px. Direct2D draws a layout as DirectWrite renders it.
- **GDI for the text.** It lays out nothing: the lines, the bold words and the keys in a smaller
  font would be the work of this code.
- **A render target of a window, or of the graphics card.** The pane already has a bitmap that
  it copies to its window, and a view that draws into it in software draws the same on a hidden
  desktop, over Remote Desktop and in a test. A pane of 1170 by 895 pixels is drawn again in
  9 to 13 ms.
- **The colors of ClearType.** WebView2 smooths the letters of this page in gray, so that is how
  the page has looked. The prototype had a key for the other way, and nobody asked for it.
- **The gray smoothing of Direct2D,** which the view had at first. It has 17 shades for the
  edge of a letter, and 5 at 200%, where the browser has a smooth row of them. The owner tried
  the help in the program on 2026-12-19, saw steps along the letters at 200% and found their
  edges unusual at 125%. Since then ClearType draws the letters with a level of color of zero:
  gray, in more than a hundred shades, and smoothed from top to bottom at every size. How dark
  they are is as Windows has it for the screen. Three lines of text have as much ink as in
  headless Edge within half a percent, at 100%, 125% and 200%, where they had 2 to 6 percent
  more before. A pane is drawn as fast as before: 4 to 5 ms for one of 1150 by 800 pixels at
  125%, and 9 to 10 ms for one of 2200 by 1300 at 200%.
- **Yu Gothic UI for the Japanese page,** which the interface names
  ([decision 0031](0031-ten-more-languages-of-the-interface.md)). Its kana are narrower, and the
  page would have other lines than now. The owner chose the look that the page has.
- **Reading the wallpaper as the drawing that it is.** It has blurs and masks, and a reader of
  SVG for one file is more code than the page itself. A picture of it is made by a script, as the
  icons are made from their drawings.
- **Tests that compare the page with the browser.** The fonts differ between the computers that
  run the tests, and so do the lines. The tests ask what holds with any font. The page was
  compared with headless Edge outside the tests.

## Consequences

- Only `src/render/help_page_view.cpp` uses Direct2D, and `polarpins_render` links `d2d1`. It is
  a part of Windows, as DirectWrite and WIC are.
- **Compared with headless Edge** on 2026-12-19, at panes of 1000, 700 and 440 px: on the
  English and the Russian page each of the 185 blocks has the same lines and lies at most
  0.08 px from where the browser has it. On the Japanese page one block has a line more at each
  width, and on the Chinese one at 1000 px: the browser closes up two marks of the full width
  that meet, such as a bracket after a comma, and DirectWrite does not.
- **Measured** with the English page, a pane of 1170 by 895 pixels at 125% and a topic with many
  keys, three times: the page read and the view made in 100 to 130 ms, the layout 8 to 15 ms, the
  first drawing of the pane with its pictures 47 to 71 ms, the same pane again 9 to 13 ms. The
  process took 28 to 31 MB.
- A view is made and used by one thread, after COM has been started there. It decodes a picture
  when it first draws it, so it is not for the thread of the photo windows
  ([decision 0002](0002-nothing-slow-on-the-ui-thread.md)).
- A number of `core/help_look` and its rule in `help.css` change together, as long as both show
  the page. `tests/unit/test_help_look.cpp` has the numbers that the browser had.
- The tests give the view pictures of one color, as PNG files. The pictures of the program are
  WebP files until the next step, and Windows Sandbox, where the tests run, cannot read them.
- Nothing in the program makes a view until the next step, which has the window, the pictures
  in formats that Windows always reads, the wallpaper and the logo as pictures, the search and
  the keyboard, and takes WebView2 out.
