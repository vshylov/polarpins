# 0057. A browser of the help that does not take a handler is closed

Accepted, 2026-12. The owner chose it on 2026-12-13.
[Decision 0085](0085-the-help-shows-its-page-without-a-browser.md) replaces it: since 2026-12-19
the help has no browser, and no text for a missing one.

## Context

The help shows its page in WebView2
([decision 0005](0005-help-in-webview2-on-its-own-thread.md)). When the browser is ready,
`HelpWindow::Browser::OnReady` gives it a filter and seven handlers:

- The filter and the handler of requests give it the page, which is in the program and is asked
  for from the made-up site `https://polarpins-help.example/`.
- Two handlers keep the web out of the window: a link to the web goes to the default browser.
- With three more the contents follow the page, the page comes to its topic after a change of
  the language, and "Backward" and "Forward" are gray when there is nowhere to go.
- The last one gives the keys of the window to it while the keyboard is in the page.

Each of these eight calls says whether the browser took it, and none of the answers was read.
The inspections of CLion named them on 2026-12-13. Nobody has seen a browser refuse one. It
would if its process ended while it started.

What the window shows then was tried with a program that was built without the first two: the
page of the browser itself about a site whose address cannot be found, with a "Refresh" button
that finds it no better.

## Decision

**If the browser does not take one of the eight, the help closes it and shows the text that it
has for a missing browser** (`strings::kHelpRuntimeMissing`), as it does when the browser cannot
be made at all.

## Why not the alternatives

- **Leaving it.** The page about a site that cannot be found tells the user nothing that helps,
  and it is in the language of the browser. Without the two handlers that keep the web out, a link
  of the help would open a site inside the help window, which has no address and no way to stop.
- **A text of its own.** It would have to be written in fourteen languages for a failure that
  nobody has seen. What the user can do is in the text that there is: open the help again, and
  install the runtime if that does not help.
- **Asking only the first four,** without which there is no page, or the web comes in. The window
  would then have a page that its contents do not follow, or keys that do nothing, and every
  handler would need a reason of its own. With one rule the browser is the help only with all of
  them.
- **Starting the browser again.** The user does that by opening the help again, and sees why.

## Consequences

- A handler that `OnReady` gets later goes through `must` there, like these.
- The settings that `OnReady` gives the browser before, such as no menu of its own and no
  developer tools, are still given as far as the browser has them, and their answers are still not
  read: without one of them the help is the help.
- **No test reaches this.** The tests have the help without its browser, see
  [the lessons](../lessons.md#the-help-and-its-pages). It was tried once with the real
  browser and a refusal that was made up: see
  [what was tried](../tried.md#a-browser-of-the-help-that-does-not-take-a-handler).
