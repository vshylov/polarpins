# 0071. A folder Data beside the program is its profile

Accepted, 2026-12. The owner chose it on 2026-12-16, before the first release.
Three later decisions change points of it. Since [decision
0085](0085-the-help-shows-its-page-without-a-browser.md) there is no data of a help browser, in
`Data` or elsewhere. Since [decision
0099](0099-the-package-for-the-store-has-a-profile-of-its-own.md) a copy in a package of the Store
has its profile in the folder that Windows keeps for it, and does not look for `Data`. Since
[decision 0101](0101-a-second-start-shows-the-photo-manager-of-the-copy-that-runs.md) a second copy
has the running one show its Photo Manager before it ends.

## Context

The releases have a Zip archive that is called the portable copy. That copy kept its profile in
`%APPDATA%\PolarPins`, as the installed program does, so it was portable only in that nothing had
to be installed: on another computer its photos were gone. Whoever wanted them beside the program
had to start it with `--profile=` every time, and a double click on `PolarPins.exe` opened the
other profile.

With `--profile=` the program leaves the startup entry alone. The check box "Start with Windows"
could be used there all the same, and nothing came of it.

## Decision

- **If there is a folder `Data` beside `PolarPins.exe`, the profile is in it,** and so is the data of
  the help browser. `app::FindProfile` decides that once, at the start: the folder of `--profile`
  first, then `Data`, then `%APPDATA%\PolarPins`.
- **The archive of a release has this folder, empty.** Setup does not make one.
- **The folder is taken only if it is free for a profile:** it has a `photos.ini`, or nothing that
  the program does not make in a profile itself (`core::IsNameInProfile`). Otherwise it is left
  alone, and the log says so. A folder that cannot be listed at the moment is taken, and
  `Profile::Open` waits for it and asks, as it does for any profile
  ([0010](0010-a-profile-that-cannot-be-read-or-saved.md)).
- **A portable copy does not start with Windows.** The check box is off there and cannot be used,
  with `--profile=` as well. What the profile says about it is kept.
- **The path of `--profile=` is made a whole one at the start.** A path without a drive is counted
  from the current folder, and a dialog for files can make another folder the current one.

## Why not the alternatives

- **Only describing `--profile=` and a file that starts the program with it.** It is easy to start
  the program itself by mistake, and the photos then seem to be lost.
- **A setting in the program.** It would be in the profile whose place it decides, and the program
  would have to move the pictures while it uses them.
- **Every copy that Setup has not installed keeps its profile beside itself.** Explorer starts a
  program from within a Zip archive by unpacking it alone into a temporary folder. The photos
  would be there, and go with it. Without the folder beside it, such a copy uses `%APPDATA%`.
- **Any folder `Data`, whatever is in it.** The name is common, and the program may lie in Downloads
  or on a drive beside the folder of another program. It would write its `options.ini` there, in
  place of theirs, and remove their folder `restore` when it starts.
- **A name that nobody else has,** such as `PolarPins Data`. It would need no look into the folder,
  but the owner chose the plain name, and looking protects the files of others with any name.
- **The data of the help browser in `%LOCALAPPDATA%` all the same.** It would stay behind on every
  computer that the copy visits.
- **Letting a portable copy start with Windows.** The setting goes with the profile, so the copy
  would put itself into the startup programs of every computer that it is started on.

## Consequences

- The installed program and a portable copy have different photos. Whoever goes from one to the
  other backs the profile up and restores it there. The program does not offer that by itself.
- Only one copy runs in a session. While the installed program runs, a portable copy ends at once
  and says nothing, as any second copy does. The help says that only one runs at a time.
- A new file or folder that the program makes in a profile belongs in `core::IsNameInProfile`.
  Without it a profile whose first start was cut short before its lists were written would not be
  found again.
- After the first release neither the name nor the rule can be changed without losing the photos of
  those who use it.
- An empty folder `Data` beside the installed program makes that one a portable copy, too. Removing
  the program then leaves the folder where it is.
