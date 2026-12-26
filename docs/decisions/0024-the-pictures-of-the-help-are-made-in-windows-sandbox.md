# 0024. The pictures of the help are made in Windows Sandbox, over Remote Desktop of our own

Accepted, 2026-12. Since
[Decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) the program draws the
pictures of its help itself, when it shows them, and its menus by its own table. The sandbox
still makes the pictures of the site, which are drawn at 200%, and the sizes that the pages
say.

## Context

The help has its pictures at a scale of 200%. Menus come out right only in a session of Windows
that began at the scale they are made at: after a change of the scale, a line of a menu is lower
and the menu narrower ([lessons](../lessons.md), "DWM, themes and contrast"). The owner works at
125%, so every time the pictures were made he had to set 200%, sign out, sign in, and set the
scale back afterwards. He asked whether that could be done without touching his screen, first in
Docker.

## Decision

- **`tools/make_screenshots.ps1 -Scale 200` makes the pictures in Windows Sandbox.**
  `tools/shots_in_sandbox.ps1` starts a sandbox without a window, turns on Remote Desktop in it,
  adds a user with a password made up for the run, and a task that runs `polarpins_help_shots`
  when that user signs in and then signs out. The pictures come back through a shared folder, and
  the sandbox is thrown away with the user. A run takes about a minute.
- **`polarpins_sandbox_session`, a program of our own, signs in.** It holds the Remote Desktop
  control of Windows (`mstscax.dll`) in a window that DWM cloaks beyond the edge of the screen,
  sets the scale of the session and the size of its screen, takes the password on its standard
  input and waits until the other side signs out. Nothing appears on the screen, and nothing has
  to be clicked.
- **Without `-Scale` the script works as before,** at the scale of the main monitor, in the
  session it runs in.

On 2026-12-05 the 22 pictures made this way were the same, pixel for pixel, as those made on the
computer of the owner after signing in at 200%. The screen here was at 125% meanwhile.

## Why not the alternatives

- **Docker.** Windows containers have images of Windows Server without a desktop: no DWM, themes
  or Explorer, so neither the frames nor the menus would look like Windows 11. Linux containers do
  not run the program.
- **A virtual machine of Hyper-V, or a second user on this computer.** The owner did not want
  either. A machine needs an image of Windows, its license and its updates. A second user has to
  sign in at this computer, which disturbs the person at it as much.
- **The window of Windows Sandbox itself.** Its scale follows the monitor it is on, and its
  configuration has no setting for one.
- **Remote Desktop Connection (`mstsc`) with a file of settings.** It warns about an unknown
  remote connection, because the file is not signed, and waits for a click. Its window shows up on
  the screen too, and it asks for the password unless it is saved among the credentials of the
  user.
- **The control on a hidden desktop,** where the program makes the pictures. `Connect` fails there
  with `E_OUTOFMEMORY`, also with a larger heap for the desktop.
- **Changing the scale and signing out and in.** That is what the owner wanted to stop doing.

## Consequences

- Windows Sandbox has to be turned on once, as an administrator, and Windows restarted. It needs
  Windows Pro, Enterprise or Education and virtualization. Whether a sandbox that the owner has
  open lets the script start another one has not been tried.
- The sandbox runs the build of Windows that the computer has as its base: 26100 Enterprise inside
  26300 Pro in 2026-12. The pictures still matched. Another update may change them, so compare the
  pictures before you keep them, as the script asks anyway.
- The pictures are made while Windows in the sandbox is still starting the session. In one of the
  first three runs, while a full build and the tests ran on the computer as well, the Photo
  Manager came out with the frame of an inactive window, so
  `polarpins_help_shots` now makes the frame active again before every capture
  ([lessons](../lessons.md), "DWM, themes and contrast").
- The session shares nothing with the computer: no clipboard, drives, printers or sound. A picture
  copied on the computer once made Paste available on the Crop Board in the sandbox.
- The password is in the command that sets up the sandbox, on this computer, for a moment. It opens
  only the sandbox, which is reachable from this computer alone and lives for about a minute.
- The Remote Desktop control and the sandbox are parts of Windows, so nothing new is shipped or
  downloaded. Neither tool is a part of the program or of its usual build.
