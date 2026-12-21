# 0060. The commands have one list, and each place does them its own way

Accepted, 2026-12. The owner chose it on 2026-12-14.

## Context

A thing that the program is asked to do had up to three names. "Add photos" from the Photo
Manager was `kCmdOpen`, the number of the menu item, the button and the key in
`photo_manager.cpp`. The window told the program `ManagerCommand::AddPhotos`. And
`Application::OnManagerCommand` turned that into `MenuCommand::AddPhotos`, the name that the
menus of the photos and of the tray icon had, to put the command off as they do. Ten commands
were in both `ManagerCommand` and `MenuCommand`, and `MenuCommand` also had two that no popup
menu offers, because it was the list of the commands that are put off as well.

## Decision

- **Every command has one name, in `ui::Command` of `src/ui/commands.hpp`,** whoever asks for it:
  the menu of a photo, the menu of the tray icon or the Photo Manager.
- **An item, a button or a key that asks the program for something has the number of its
  command** (`CommandId`). The Photo Manager has no names of its own for them.
- **What is the business of a window alone keeps numbers of its own,** from `kFirstOwnCommand`
  on: closing the window, selecting all, its options, its help. The commands of a Crop Board
  are all of that kind.
- **Each place still does a command in its own way.** `Application` has one function for the
  menu of a photo, one for the menu of the tray icon, one for the commands that were put off
  and one for the Photo Manager, as before.

## Why not the alternatives

- **One function in `Application` that does every command, whoever asks.** The same command is
  not the same thing everywhere. "Delete" from the menu of a photo is put off until the handler
  of that photo's window has returned, and is for one photo. From the Photo Manager it is done
  at once, for the whole selection. "Properties" opens beside the photo for its menu, and in the
  middle of the Photo Manager for that window. One function would have to keep every such
  difference, and what a menu on a photo of the real desktop does is tried only by a person.
- **A table that describes each command once,** with its text, its key and its icon, as
  `strings.inc` describes the texts. A command has another text in each place: "Add new photos..."
  on a photo, "Add photos..." beside the clock, "Open from files..." in the Photo Manager, with
  an access letter that is free in that menu, and "Open" on its toolbar. The table would need an
  exception for nearly every line.
- **Leaving the lists as they were.** A new command for a photo and for the Photo Manager had
  to be added to three lists, and a reader had to know that `kCmdOpen`, `ManagerCommand::AddPhotos`
  and `MenuCommand::AddPhotos` are one thing.

## Consequences

- **The commands for the grips stay three.** `ResizeAndRotate` turns them on if they were off
  and off if they were on, and that is what the item and the key of the Photo Manager have as
  their number. The window knows what its selection has, and tells the program
  `EnableResizeRotate` or `DisableResizeRotate`.
- **A window hands on only what it offers.** `PhotoManagerWindow::OnCommand` names every command
  that it hands on. The number of another command, sent to the window, does nothing.
- **The numbers of the commands are below `kFirstOwnCommand`,** which is 200, and a
  `static_assert` beside the list says so for its last command. The Photo Manager numbers its
  own items from 200, the Crop Board from 300 and the help from 400.
- **A new command is added** to `Command`, to each menu that offers it, and to each function of
  `Application` that it can come to. `docs/architecture.md` lists the places.
