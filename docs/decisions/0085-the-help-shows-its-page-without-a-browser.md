# 0085. The help shows its page without a browser, and WebView2 is out of the program

Accepted, 2026-12. The owner chose it on 2026-12-19. It replaces
[decision 0005](0005-help-in-webview2-on-its-own-thread.md), of which the thread of the help is
left, and [decision 0057](0057-a-help-browser-that-does-not-take-a-handler-is-closed.md).
[Decision 0090](0090-nothing-removes-what-webview2-left.md) replaces what it says about the data
that WebView2 left: since then nothing removes it, because no version with WebView2 was
released.

## Context

The owner chose a help without a browser, in steps
([decision 0083](0083-the-program-reads-the-pages-of-its-help-itself.md)): the program reads its
pages, then it draws them
([decision 0084](0084-direct2d-and-directwrite-draw-the-page-of-the-help.md)), and with this
step the window shows what is drawn, and WebView2 goes.

A browser did more for the help than draw a page. It scrolled, followed links, kept the way back
and forward, took the keys, found words, and showed the page again in another language. All of
that is the work of the program now. A browser also read the page to a screen reader, which the
owner left for a step of its own.

WebView2 left its data in a folder of every profile, 12 MB in 200 files on 2026-12-18. The owner
chose on 2026-12-19 that the program deletes that folder itself, once, on a thread of its own.

## Decision

- **`ui::HelpPane` is the page in the help window**: a child window of the program that has a
  `render::HelpPageView`. The window reads its page with `core::ReadHelpPage` and gives it to
  the pane, with the files of the page from the resources of the program. The page is laid out
  and drawn before the window is shown, at the size that the pane is going to have
  (`HelpPane::DrawAhead`), so the window comes with its page: the first drawing takes a tenth
  of a second, most of it for the wallpaper.
- **The pane scrolls as the prototype did, which the owner tried.** The wheel and the keys take
  the page to its place in steps of 10 ms, each three tenths of the way that is left. The box of
  the scroll bar takes it there at once. A notch of the wheel is 100 px where Windows has three
  lines for it, an arrow key 40 px, a page seven eighths of the pane, as the browser had them.
- **A link is followed with the mouse or with the keyboard.** Tab and Shift+Tab go through the
  links, from the first one where the page is, and around at the ends. Enter follows the one
  that has the frame. A link to the web goes to the default browser, and only over HTTPS, as
  before (`core::IsWebLink`): nothing else of a page opens anything.
- **The way back and forward is that of a browser** (`core::HelpHistory`): a topic that is
  opened from another one makes the place that is left a stop, the same topic again makes none,
  and a reader comes back to the place as it was left.
- **The reader stays where they are** when the pane gets another width or scale, and when the
  language changes: at the topic if the pane was where the topic opens, and else at the same
  part of the same block (`core::HelpPlace`). The pages of all languages have the same blocks.
- **The search marks every place that has the words,** in either case, with Windows turning
  capital letters into small ones (`LCMapStringEx`), and a space that does not break counts as
  a space. It finds words across bold letters, keys and links, which the script of the page did
  not. The mark that it goes to comes to the middle of the pane.
- **The help keeps its thread** (`HelpHost`). Reading a page, laying it out and decoding its
  pictures take some tenths of a second together, which the thread of the photo windows does not
  have ([decision 0002](0002-nothing-slow-on-the-ui-thread.md)).
- **WebView2 is out.** The build downloads nothing. The program has no loader of the SDK, and so
  no terms of it to show: the pages lost that text, the reader the `<pre>` that it was in, and
  the README, `NOTICE.txt` and the site their lines about it. Windows needs no WebView2 Runtime
  for the help, and the text for a missing one is gone from every language. The style sheet and
  the script of the pages are gone as well: `core/help_look` has the numbers.
- **The program removes the data that WebView2 left** (`app::RemoveOldBrowserData`), when it
  has opened its profile, on a thread of its own, and writes a line in the log. Only the folder
  `EBWebView` goes, which is all that WebView2 made, then the folder `WebView2` if nothing else
  is in it, and for the profile of the account the folder in `%LOCALAPPDATA%` that was made for
  it alone. Uninstalling still removes that folder, for a version that never ran again.

## Why not the alternatives

- **Keeping WebView2 for a Windows where the new help fails.** Direct2D, DirectWrite and WIC are
  parts of every Windows that the program runs on. Two ways to show the help are twice the work
  with every change of a page, and the second one would hardly ever run.
- **A page that scrolls at once with the wheel.** The owner compared the prototype with the
  browser on two computers and found it smoother.
- **The contents following the page as it scrolls.** They showed the topic that was opened
  last, as a browser showed the address of the last link, and they still do. The owner was
  asked on 2026-12-19 and said that they should not follow: the contents are bookmarks.
- **Leaving the old data where it is.** Nothing would ever remove it from the profile of a
  portable copy or of `--profile`, and from an installed program only uninstalling would.
- **Removing it in Setup.** A portable copy has no Setup.
- **Removing the whole folder `WebView2`.** A folder that `--profile` names can be anybody's,
  and a file there that WebView2 did not make is not the program's to delete
  ([decision 0071](0071-a-folder-data-beside-the-program-is-its-profile.md)).
- **Keeping the style sheet, to look at a page in a browser.** It would say how the page looks
  in a place that nothing checks. A page still opens in a browser, as plain text, without the
  pictures that are JPEG XR files.
- **Keeping `<pre class="license">` in the reader for a text to come.** No page has one, so
  nothing would draw it in a test.

## Consequences

- The help needs nothing that Windows does not have, and shows on a Windows 10 without the
  WebView2 Runtime. Screen readers get nothing of the page until the next step: with the
  browser they read it.
- **Measured** with the program on a hidden desktop and a profile of its own, at a display
  scale of 125%, on 2026-12-19, five times: the help window was shown with its page 156 to
  172 ms after it was asked for. At first the window was shown after 63 ms with its page laid
  out, and drew it then, in 118 to 138 ms: the owner saw an empty pane while the window
  appeared, so the page is drawn first now, and painted again 9 to 26 ms after the window is
  there. In WebView2 the page was there after 2.4 to 2.7 s. With its help just opened the
  program had 21 to 22 MB of its own, in one process, and 67 MB after every topic had been
  opened, in a window of 938 by 700 pixels: the view keeps each picture as it has drawn it,
  and the wallpaper at the sizes that it has needed, until the window closes. In a maximized
  window of 2578 by 1398 pixels that was 95 MB. With WebView2 the program had 4.5 MB, and the
  browser 155 MB more in six processes.
- The program file is 10.30 MB, against 9.08 MB: 1.03 MB more for the pictures in kinds that
  every Windows reads
  ([decision 0086](0086-the-pictures-of-the-help-are-png-and-jpeg-xr-files.md)), 0.19 MB for
  the wallpaper and the logo as pictures, and 0.06 MB more of code than the loader of
  WebView2 and what set the browser up, less the style sheet and the script.
- A profile that the real browser had used lost its 10.7 MB in 179 files at the next start,
  and kept everything else.
- `HelpWindow` can be tested whole. Its tests open it with its page on a hidden desktop, follow
  links, search and change the language. With the browser the tests had the window without its
  page, and the code that set the browser up ran in no test: the quality gate of SonarQube Cloud
  was red for a change there ([decision 0011](0011-ci-does-not-wait-for-the-sonar-quality-gate.md)).
- `core/help_contents` lost the addresses of a made-up site, the headers and the string for a
  script. `ProfilePlace::browserFolder` and `core::kBrowserFolder` stay, for the folder to
  remove and for a profile that still has it (`IsNameInProfile`).
- A page has no `<link>` and no `<script>`. For anything new in a page, teach the reader and the
  view: there is no browser to fall back on.
- The wallpaper and the logo of the page are pictures, made from their drawings by
  `tools/make_help_ground.py`. The pictures are in
  [decision 0086](0086-the-pictures-of-the-help-are-png-and-jpeg-xr-files.md).
