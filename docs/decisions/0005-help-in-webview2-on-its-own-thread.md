# 0005. The help is built in and shown in WebView2, on its own thread

Accepted, 2026-11.
[Decision 0085](0085-the-help-shows-its-page-without-a-browser.md) replaces it: since 2026-12-19
the help has no browser. Of this record, the thread of the help is left.

## Context

The help is a window with contents, a search and pages of HTML in several languages. It has to work
without a connection and without files beside the program
([0008](0008-one-statically-linked-program-file.md)). Links to the web in it have to work too, but
must not become a way to start other programs.

## Decision

- **WebView2** shows the page in `HelpWindow`. If its runtime is missing, the window says so.
- **A thread of its own.** `HelpHost` runs the window, with its own COM apartment and message loop.
  The state they share belongs to both, so the thread can outlive `HelpHost`. At exit the program
  waits for it for 3 seconds.
- **Built-in pages.** The browser is sent to `https://polarpins-help.example/`, a site that does not
  exist. `WebResourceRequested` answers from the resources of the program, and only with the page
  and CSS, JavaScript, WebP and SVG files (`core::ResolveHelpRequest`). Any other request for this
  site fails as not found. The page is sent with `no-store`, because every language has the same
  address.
- **A closed world.** Nothing but the help opens in the window. The browser's context menu,
  developer tools, zooming, own keys and drops of files are off.
- **Links to the web** open in the default browser if two things are true: WebView2 puts the click
  or the key down to the user, and `core::IsWebLink` accepts the address, which means HTTPS only.
  `ShellExecute` runs from a posted message, not from the handler of an event.

## Why not the alternatives

- **The UI thread.** A window of the browser's process inside the help would join the input queue
  that the photos share with Explorer. A busy browser could then freeze the desktop
  ([0002](0002-nothing-slow-on-the-ui-thread.md)).
- **Pages in files.** The program would not be one file any more.
- **Trusting `IsUserInitiated` alone.** It rests on the browser's idea of user activation. In a test
  in 2026-11, `ExecuteScript`, which the search uses, switched that on by itself, and six seconds
  later it was off again. So a script that runs soon after a click or `ExecuteScript` counts as the
  user. The check of the address is what protects the user, and it must stay strict.
- **Opening more kinds of links.** `mailto:`, `file:` and `ms-settings:` would start other programs,
  and the help needs no plain `http:`. A test requires that every link of the help to the outside
  passes `IsWebLink`.
- **Calling `ShellExecute` in the event handler.** It may dispatch messages, which a handler of a
  WebView2 event must not do.

## Consequences

- `ui::strings` and the palette are read on two threads: keep them safe for that.
- The data of the browser is in `%LOCALAPPDATA%\PolarPins\WebView2`, or in the folder of the
  profile with `--profile` and in a portable copy. Without a folder the browser does not start: it would make one
  beside the program.
- The UI thread can ask for a topic at any moment of the help thread, also while a window is
  opening or closing. `HelpHost` decides for each of them where the topic goes, see "How threads
  talk" in [architecture](../architecture.md#7-threads).
- Handlers of WebView2 may run after the window has gone. `HelpWindow` marks its end in a shared
  flag (`alive_`) that those for starting the browser check first.
- All pages must have the same topics. Tests compare the contents, the anchors, the links and the
  pictures, and the text of the WebView2 license with the one in the SDK.
- How to test the help with real clicks, and how topics get their scroll position, is in
  [lessons](../lessons.md).
