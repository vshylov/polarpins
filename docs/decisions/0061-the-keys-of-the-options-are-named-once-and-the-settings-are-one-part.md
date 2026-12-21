# 0061. The keys of the options are named once, and the settings are one part of the options

Accepted, 2026-12. The owner chose it on 2026-12-14.

## Context

- **Every key was named twice.** `ReadOptions` named the 29 keys of `options.ini`, each as a
  section and a key, and `WriteOptions` named them again. `ReadStyle` and `WriteStyle` did the
  same for the 13 keys of a photo's look. With another name in one of the two places, an option
  is saved and never read again. No test noticed: with four keys under another name where they
  are written, all three test programs passed.
- **The settings were kept twice.** The Options window got all of `AppOptions` and gave back
  `ui::OptionsValues`, which had nine of its members again. `Application::ApplyOptionValues`
  copied them one by one. A member that someone forgot there would compile, and OK would do
  nothing for it. Only the smoke tests reach `Application`.
- **A new check box in the Options window needed six places:** a member of `AppOptions`, a line
  where the options are read, a line where they are written, a member of `OptionsValues`, the
  window, and a line where the values are copied.

## Decision

- **A function describes a part of a file once, for both directions.** `DescribeOptions` and
  `DescribeStyle` in `core/profile_format.cpp` name each key with the value that it holds. They
  take `FromFile`, which reads the values, or `ToFile`, which writes them.
- **The files stay as they are:** the sections, the keys, their order and how a value is written
  and read.
- **What the Options window shows is `core::Settings`, a part of `AppOptions`.** The window takes
  it and gives it back, and `Application::ApplySettings` takes it over as a whole.
- **Tests keep the format.** One changes every value, writes the file and reads it, as a whole and
  each key by itself. Another compares the names of the keys with those that the profiles of the
  users have: a key that gets another name where it is described comes back all the same, but
  no older profile has it.

## Why not the alternatives

- **Only the tests.** They catch a name that differs, but leave the two lists and the six places.
- **A table of the keys in a file of its own, read through macros,** as `strings.inc` is for the
  texts. A debugger does not step through it, and every exception needs a macro of its own: a
  number within limits, one of several choices, a list of colors.
- **A table of rows with pointers to members.** Many values lie in a part of a part, such as
  `settings.photoManager.dropping`, which one pointer to a member cannot name. Each row would
  need a function, and the table would be longer than the two lists were.
- **The window gives back all of `AppOptions`.** It is not modal. While it is open, the counter
  of the photo numbers, the sizes of the other windows, the recent colors and the default style
  change, and OK would put the old ones back.
- **The rows of the Options window from a table, too.** Five of its fourteen rows are special:
  the check box with a third state, and the four lists, each with choices of its own and three
  of them as wide as each other. How the window then looks is for a person to judge. It can be
  done later.
- **The keys of a photo in `photos.ini` in the same way.** There, writing is not reading the
  other way round: the side in the file counts the shadow, a monitor that no screen could be is
  dropped, the name of a monitor is written only if it has one, and the name of a picture must
  be that of a file. Only the look of the photo, which is the same in both directions, is
  described once.

## Consequences

- **A new setting is added** to `Settings`, to `DescribeOptions` and to `OptionsWindow`, with its
  key in the test `OptionsAreWrittenToTheKeysThatProfilesHave`. `docs/architecture.md` lists the
  places.
- **What only reading does stands in `ReadOptions`,** after the description: the counter of the
  photo numbers is 1 at least.
- **The default style has no key for a caption,** in either direction. Before, a caption was
  read from the file and then thrown away.
- **`PhotoManagerState` is the size of that window only.** What the user chooses for the Photo
  Manager is `Settings::photoManager`, beside what they choose for the Crop Board.
- **OK gives back what the window was shown, with what each row has now.** A setting that had no
  row would stay as it is, and not go back to its built-in value.
- **As before, OK sets all of the settings,** also one that was changed elsewhere while the
  window was open, such as the size of the thumbnails from the menu of the Photo Manager. The
  window does not follow such a change.
- **The name of a key can no longer differ between reading and writing,** but it can still be
  changed by mistake in the one place that has it. The test with the names is what notices.
