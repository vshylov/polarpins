# 0059. The C++ sources are formatted by clang-format, and CI checks it

Accepted, 2026-12. The owner chose it on 2026-12-13.
Since [decision 0115](0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)
`fugue_icons.cpp` is `toolbar_icons.cpp`.

## Context

`.clang-format` had been in the repository from the start, for the editors, and nothing ran it.
The rule was to follow the code around, with lines of about 100 characters. On 2026-12-13:

- Formatting every source with it would have changed 167 of the 325 files, in 500 places.
- In 46 files it would have put `<windows.h>` behind headers of Windows that need it.
  `src/app/command_line.cpp`, for one, did not compile then. So "Reformat File" in CLion or in
  Visual Studio could break the build, and nothing said so.
- 120 lines in 61 files were longer than 100 characters, and the same kind of call was wrapped in
  several ways.

## Decision

- **clang-format lays out the C++ sources** of `src`, `tests` and `tools`, as `.clang-format`
  says. `python tools/format.py` formats them, and with `--check` it only names those that are not
  formatted.
- **CI checks it** in the job "Repository", before anything is built, with the clang-format of
  its image.
- **`<windows.h>` stays the first of its block of includes,** which `IncludeCategories` says. The
  other settings are as they were.
- **What is laid out by hand as a table stays so,** between `// clang-format off` and
  `// clang-format on`, with the reason after the first. Eight places have them: the tables of
  cases in `color.cpp`, `pixel_buffer.cpp` and `fugue_icons.cpp`, the keys of the Photo Manager
  and of the help window, two tables of the tests, and the texts in two parts of
  `test_file_io.cpp`.
- **One commit formatted all the sources at once:** 149 files, with 1,557 lines in place of
  1,511. It is in the history of the archive, which the public repository does not have
  ([decision 0081](0081-the-public-repository-begins-with-one-commit.md)).

## Why not the alternatives

- **The settings for the editors only,** with `<windows.h>` put right. Formatting a whole file
  would still have changed lines that a task has nothing to do with, in nearly half of the files,
  so every change would have needed care to format only its own lines, and the code would have
  gone on drifting from the settings.
- **No `.clang-format`.** CLion and Visual Studio then format with a style of their own, which is
  further from the code.
- **Checking only the lines that a pull request changes.** A file would have had two layouts for
  years, and clang-format wraps a statement as a whole, so a change of one line would have
  rewritten its neighbors anyway.
- **Other settings.** With `<windows.h>` first, the settings changed 459 places. 22 variants of
  them were tried on that day, and only one changed clearly less: `AlignTrailingComments: Leave`,
  with 431, which would have left the alignment of comments to hand.
  `LambdaBodyIndentation: OuterScope` changed 490, and with the LLVM style as the base 516.
  `AllowShortCaseLabelsOnASingleLine` changed 561, and `BinPackArguments: false` 938. A penalty
  of 5 for a break before the first argument changed 458. Larger penalties for it and for a break
  after `=` were tried together with the setting for lambdas, and changed from 489 to 599.

## Consequences

- **The clang-format of CI decides.** Versions can differ in what they make of the same lines.
  On 2026-12-13, 19.1.5 of Visual Studio 2022, 22.1.3 of Visual Studio 2026 and the one of CLion
  2026.3.1 made the same of all 325 files. [ci.md](../ci.md) says what to do when a new image
  brings a version that does not.
- **Nothing but the layout changed.** Apart from white space, the commit put five blocks of
  includes in another order, wrapped two comments at other words and joined the lines of one
  macro in another way. The program was built without a warning and passed all the tests.
- **A line is at most 100 characters long,** not about 100.
- **clang-format does not always choose the layout that a person would.** A long lambda as an
  argument can end up far to the right. Give it a name, or shorten the statement, and keep
  `// clang-format off` for tables.
- **`git blame` skipped the commit** while the repository had its history, as
  `.git-blame-ignore-revs` named it. The public repository begins after it, so the file was
  removed before.
- **SonarQube Cloud counts the formatted lines as new code** until the version is next raised.
- A new source needs nothing: `tools/format.py` takes every `.cpp` and `.hpp` file of the three
  folders that Git knows or would add.
