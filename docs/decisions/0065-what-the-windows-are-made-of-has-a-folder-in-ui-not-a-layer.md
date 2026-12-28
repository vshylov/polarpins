# 0065. What the windows are made of has a folder in `ui`, not a layer of its own

Accepted, 2026-12. The owner chose it on 2026-12-14, from four ways that he was shown.
Since [decision 0115](0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md) `fugue_icons`
is `toolbar_icons`.

## Context

`src/ui` had 70 files in one folder, with half of the code of the program. Fourteen of its 35
names are what the windows are made of: the colors and the drawing that they share, the look of
the standard controls, the menu bar, the status bar, the toolbar icons, and the three bases of
the windows. The other 21 are the windows of the program, and what they share with `app`: the
texts, the commands, the menus, the file dialogs and the clipboard. The folder did not say which
is which, so someone new to the code could not see what a window is built on and what is another
window.

The fourteen already knew none of the windows. Of the rest of their layer they included two
files: the texts, and `clipboard` for the pictures among the files that are dropped on a window.

The aim was sources that are easier for a developer from outside to find their way in.

## Decision

- **The fourteen names are in `src/ui/toolkit`,** and are included as `ui/toolkit/...`. They stay
  in the library `polarpins_ui` and in the namespace `polarpins::ui`.
- **The toolkit includes none of the windows.** Of the files of `ui` outside its folder it may
  include `ui/strings.hpp` and `ui/clipboard.hpp`, and `tools/check_repo.py` refuses any other
  (`TOOLKIT_INCLUDES`).
- **A new file goes into the toolkit** if several windows are made of it and it knows none of
  them. Anything else stays beside the windows.
- **Nothing but the paths has changed.** The files were moved as they were, and in every source
  only the lines that include them or name their paths in a comment differ.

## Why not the alternatives

- **One folder, as before.** The table in [the architecture](../architecture.md) names the groups,
  but the folder does not, and nothing kept a control from including a window.
- **A folder for every purpose,** such as the desktop, the editors, the Photo Manager and the
  help. Most of them would have two or three names, which the beginnings of the names already
  say: `photo_`, `crop_`, `help_`. The borders can be argued about: `photo_editors` needs the
  desk, and the windows of the messages, of the settings and of the progress belong to none. Every
  new window would start with the question where it goes.
- **A layer of its own between `render` and `ui`.** A layer cannot include the one above it, so
  `strings` would go down with it, and with `strings` every text of the program: the type of a
  text is made from the table in `strings.inc`, and the bases of the windows keep such texts, to
  read them again when the language changes. The texts are what someone from outside changes
  most often, and nobody would look for those of the Photo Manager in a toolkit. A layer also says
  that it stands without the program, and this one does not: `SdiWindow` picks the pictures out
  of the files that are dropped on it, and `fugue_icons` lists the icons of the toolbars of this
  program. Every layer has a namespace of its own, so the new one would either share
  `polarpins::ui` or change several hundred lines that name what moved. And nothing would be
  checked better: all the libraries share one include path, so in both ways only
  `tools/check_repo.py` stops a wrong `#include`.
- **Two folders, one for the controls and one for the bases of the windows.** They include each
  other: `DialogWindow` makes the controls, and `tool_button.cpp` takes the conversion of colors
  from `dialog_window.hpp`.

## Consequences

- **The texts and the clipboard stay beside the windows.** `src/ui/strings.inc` is where it was,
  as `AGENTS.md` and the tests of the languages say.
- **Whoever makes the toolkit a layer later** has to take the texts and the dropped pictures out
  of it first, which changes the code and not only the paths.
- The tests of the toolkit stay in `tests/integration` with the others, under the names that they
  had.
