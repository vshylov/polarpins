# 0099. The package for the Microsoft Store has a profile of its own

Accepted, 2026-12. The owner chose it on 2026-12-22, after a trial of the program in a package.

## Context

The Microsoft Store takes an MSIX package and signs it. The program of 0.6.0 ran from one
([tried.md](../tried.md#a-package-for-the-microsoft-store)), but Windows redirects what a package
writes into `%APPDATA%` and into the registry:

- A new profile went into a folder of the package, and was deleted with it. A profile that another
  copy had made in `%APPDATA%` was used in its place, and with both the package saw a mixture of
  the two.
- "Start with Windows" wrote an entry that Windows never looked at.
- The log, which lay beside the program, could not be written.
- Windows closed the program for an update only after half a minute, and did not start it again.

## Decision

- **The program is the same file everywhere.** It asks Windows whether it runs from a package.
- **The profile of a package is in `LocalState\PolarPins`**, the folder that Windows keeps for its
  data and does not redirect, with the log in it
  ([0100](0100-the-log-is-in-the-folder-of-the-profile.md)). A profile in `%APPDATA%` is left alone,
  and photos move from one copy to the other with a backup.
- **"Start with Windows" turns on the startup task** that the manifest names. A thread of its own
  asks Windows about it, because the answer comes when Windows likes. The settings wait for it for
  a quarter of a second at most.
- **What the user has set in Windows counts.** Windows lists the task in its settings. One that was
  turned on there is not turned off by a profile that says otherwise, and the settings of the
  program show it. One that was turned off there can only be turned on there.
- **The program ends when Windows asks for its files** (`ENDSESSION_CLOSEAPP`), in every copy, and a
  package asks to be started again after an update.

## Why not the alternatives

- **One profile for all copies, without the redirection of files.** The photos would stay when the
  package is removed. But it needs the capability `unvirtualizedResources`, which Microsoft has to
  approve, and Windows 10 version 2004. People have a few photos, seldom change from one kind of
  copy to the other, and have the backup for it.
- **The redirected `%APPDATA%`.** It needs no code, but it can mix two profiles.

## Consequences

- **Uninstalling the package deletes the photos.** The help says so, and the page in the Store has
  to say so, too. The installer still leaves the profile.
- `PolarPinsStartup`, the id of the task, is in the manifest and in `src/app/application.cpp`.
- The identity of the package in the Store comes from Partner Center, see
  [releasing.md](../releasing.md#the-package-for-the-microsoft-store).
