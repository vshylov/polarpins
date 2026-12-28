# 0056. The folders of the profile are named as the program file, without a space

Accepted, 2026-12. The owner decided it on 2026-12-13, before the first release.
Since [decision 0085](0085-the-help-shows-its-page-without-a-browser.md) the help has no browser,
and since [decision 0090](0090-nothing-removes-what-webview2-left.md) the program has nothing in
`%LOCALAPPDATA%`: `win::LocalDataDirectory` is gone, and the uninstaller removes no folder there.
The name of the folder of the profile holds.

## Context

The profile was in `%APPDATA%\Polar Pins`, and the data of the help browser in
`%LOCALAPPDATA%\Polar Pins\WebView2`: the folders had the name of the program, with its space.
The program file, its log and its mutex are named `PolarPins` instead.

People type the path of the profile: after `--profile=`, in a terminal, in a script that copies
the profile, or in the address bar of Explorer. A path with a space has to be put in quotes there,
and without them the program takes the part before the space for the whole path and leaves the
rest out. `--profile=` then names a folder `Polar`, and the program starts there with a new
profile, which looks as if the photos were lost.

## Decision

**The profile is in `%APPDATA%\PolarPins`, and the data of the help browser in
`%LOCALAPPDATA%\PolarPins\WebView2`.** The folders are named as the program file is.
`win::DefaultProfileDirectory` and `win::LocalDataDirectory` take the name from one constant, and
the uninstaller removes the local folder by the same name.

What a user reads keeps the name of the program with its space: the windows, the help, Setup, the
entry in the Start menu, the startup entry in the registry and the name of a backup file.

## Why not the alternatives

- **Keeping `Polar Pins`.** Windows itself has spaces in its folders, and quotes are enough. But
  the quotes are easy to forget, and what follows is a profile that seems to have lost its photos.
- **Reading the old folder too, or moving it.** Nobody has used the program yet, so no profile is
  in the old folder except those of its author and of tests. The code to find and move it would
  have to be kept and tested for good.
- **Renaming the folder of the installed program,** `Programs\Polar Pins`, too. Nobody types it:
  the Start menu and the startup entry lead to the program, and Setup chooses the folder.

## Consequences

- A profile in `%APPDATA%\Polar Pins` is no longer read. The program starts with a new profile, as
  for a new user. To keep the old one, rename its folder to `PolarPins` while the program is
  closed. The old local folder, `%LOCALAPPDATA%\Polar Pins`, has only data of the browser and can
  be deleted.
- After the first release the name cannot be changed like this again: the program would then have
  to move the profile of every user, or read both folders.
- A test requires the name of both folders.
- A portable copy has both in a folder `Data` beside the program instead, see
  [0071](0071-a-folder-data-beside-the-program-is-its-profile.md).
