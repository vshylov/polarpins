# 0090. Nothing removes what WebView2 left, because no version with it was released

Accepted, 2026-12. The owner chose it on 2026-12-19, before the first release. It replaces what
[decision 0085](0085-the-help-shows-its-page-without-a-browser.md) says about the data that
WebView2 left.

## Context

Until 2026-12-19 the help showed its page in WebView2, which kept its data in
`%LOCALAPPDATA%\PolarPins\WebView2`, or in a folder `WebView2` of the profile where the profile is
not that of the account. When WebView2 went, decision 0085 had the program delete that folder
when it starts, on a thread of its own, and Setup delete it when the program is uninstalled.

No version of Polar Pins has been released yet, so no user has such a folder. Only the builds of
the owner, of the agents and of the tests have made one. The owner chose on 2026-12-19 to have
that code taken out: code that deletes the files of a folder that the program does not use may
raise questions when the Microsoft Store certifies the program.

## Decision

- **The program deletes nothing that WebView2 left.** `app::RemoveOldBrowserData` and
  `app::OldBrowserDataRemoval` are gone, with the thread that ran it and its lines in the log, and
  `ProfilePlace` no longer names the folder.
- **Uninstalling does not delete it either.** Setup has no lines for `%LOCALAPPDATA%` any more.
- **The program has nothing in `%LOCALAPPDATA%`,** so `win::LocalDataDirectory` is gone.
- **`WebView2` is no longer a name that the program makes in a profile** (`core::IsNameInProfile`):
  it does not make that folder.

## Why not the alternatives

- **Keeping the removal for the computers that ran a build with WebView2.** Those are the
  computers of the owner and of the tests, where the folder can be deleted by hand.
- **Keeping `WebView2` in `IsNameInProfile`, for a folder `Data` that a build with WebView2 left.**
  A profile there has a `photos.ini` and is taken whatever else it has. Only a folder with no
  list yet and that folder in it is now left alone, as the files of something else.

## Consequences

- A folder `WebView2` that a build of 2026-12 left stays where it is, and nothing reads it. It
  is in `%LOCALAPPDATA%\PolarPins`, or in a profile of `--profile=` or of a portable copy.
- The smoke test of the help still checks that the program makes no such folder in its profile.
- If a version ever has data outside the profile again, it needs a way to remove it of its own.
