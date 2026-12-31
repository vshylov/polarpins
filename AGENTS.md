# Working on Polar Pins with an AI agent

Polar Pins puts photos on the Windows desktop. It is a C++20 program on plain WinAPI, with GDI+ for
drawing, WIC for pictures, and DirectWrite and Direct2D for the help. It is one statically linked
file, 64-bit only, and needs nothing but Windows.
These rules apply to every agent. People can use them, too.

## Before you change anything

Read the parts that concern your task, not whole files:

| When you are ... | Read |
| --- | --- |
| starting any task | this file, and the sections of [docs/lessons.md](docs/lessons.md) that fit |
| missing a tool, or setting up a computer | [docs/developing.md](docs/developing.md) |
| changing code | the section of [docs/architecture.md](docs/architecture.md) about it |
| about to do something in another way than now | [docs/decisions](docs/decisions/README.md): it may have been tried |
| writing or running tests | [tests/README.md](tests/README.md) |
| changing a workflow, or the analysis by SonarQube Cloud | [docs/ci.md](docs/ci.md) |
| changing the installer, or making a release | [docs/releasing.md](docs/releasing.md) |
| changing the site or its hosting | [docs/website.md](docs/website.md) |
| looking for work, or about to claim that something works | [docs/roadmap.md](docs/roadmap.md): what has never been tried. [docs/tried.md](docs/tried.md): what has, on what and how |

If a task needs a choice that the owner would want to make, such as another look, a new
dependency, another file format or a change of what users are used to, describe the options and
recommend one **before** you write the code. Once it is decided, and someone could undo it without
knowing why, add a decision record.

## Rules of the code

- **Layers.** `core` <- `win` <- `render` <- `ui` <- `app`: each one includes only those before it.
  `core` uses nothing but the C++ standard library, so anything that can be computed without
  Windows belongs there, with unit tests in the file of `tests/unit` that has the name of its
  source. In `ui`, what the windows are made of is in `src/ui/toolkit`, and includes none of the
  windows.
- **Every source and test file is listed in `CMakeLists.txt`.** A test that is missing there does not
  run, and nothing fails.
- **No warnings** at `/W4`. CI treats them as errors.
- **No new dependencies**, also no DLLs to ship. The program has none but Windows and the C++
  standard library, and the build downloads nothing.
- **The desktop must not freeze.** The photo windows share their input queue with Explorer. Never
  wait, decode pictures or write files on their thread.
- **Every text the user sees** is in `src/ui/strings.inc`, with its translation in every file of
  `resources/languages`. The tests compare them.
- **The help has a page in every language**: `resources/help/help.htm` in English, and a
  `help_*.htm` for each file of `resources/languages`. Change them all, with the names of menus
  and options as the language file has them. The program draws the pictures of a page itself
  (`src/ui/help_scenes.cpp`): if a window or a menu in them has changed its size, or the site
  should show the program as it looks now, run `tools/make_screenshots.ps1`. The tests compare
  the pages.
- **The site is in every language, too.** A text that its templates show is in every file of
  `site/texts`, and a page of `site/content` has a file for each language. Change them all:
  [docs/website.md](docs/website.md#languages) says what a text and a page have to keep, and
  `python tools/check_repo.py` compares them.
- **The profile belongs to the user.** Older profiles must keep working. Change the format version
  only if an older program would misread the file. Never replace or delete a picture before the
  files that name it are safely written: see the decision on profiles and backups.
- **Style.** Follow the code around you. clang-format lays the code out as `.clang-format` says,
  with four spaces and lines up to 100 characters: run `python tools/format.py` before a commit,
  because CI refuses sources that are not formatted. A header ends in `.hpp`, not `.h`, which
  analyzers take for C. A comment says why, or what a reader could not guess. Everything except
  translations and test data is in English, with American spelling, as Windows and the names in
  the code have it (color, center, canceled, license).
- **License.** Polar Pins is under the GPL, version 3 only, with the terms in
  [NOTICE.txt](NOTICE.txt). Every C++ source begins with the same notice: copy it from another one.
  Do not change `LICENSE.txt`, and change the terms only if the owner asks for it. Code, icons or
  pictures by others need the consent of the owner. Name them in `NOTICE.txt`, the README, every
  page of the help and `site/content/credits.md`.

`python tools/check_repo.py` checks the layers, the build list, the names of headers and of the
files of unit tests, the notes that the test programs and the tools have for icons, the language,
the notices, the links in the documents, that the index of the decision records agrees with them
and that a record which another one changes says so, the pinned actions, the languages that the
package for the Store names, that the site has its texts, pages and captions in every language of
the program, and that the site has nothing that its content security policy refuses. It needs
nothing but Python.

`python tools/format.py` formats the C++ sources, and with `--check` it only says which are not
formatted. It needs clang-format, which it finds in the path or in Visual Studio, in the component
"C++ Clang tools for Windows". CLion and Visual Studio format a file with the same settings. A
table that is laid out by hand stays as it is between the comments `// clang-format off` and
`// clang-format on`: say after the first why, as the code does.

## Building and testing

```powershell
cmake --preset default        # in build, with warnings as errors, as CI does
cmake --build --preset release
.\tools\tests_in_sandbox.ps1  # builds, and runs all the tests in Windows Sandbox, in 3 minutes
python tools/format.py        # formats the C++ sources that are not formatted
python tools/check_repo.py
```

**Run all the tests in Windows Sandbox, not on the desktop of the person at the computer.** The
integration tests and the smoke tests open hundreds of windows. Nobody sees them, but while they run
every program of the session stops answering the mouse and the keyboard, for seconds at a time
([decision 0079](docs/decisions/0079-agents-run-the-tests-in-windows-sandbox.md)). While you work on
something, `-Filter CropBoard` runs only the tests with that in their names, in a minute. On the
desktop you may run `polarpins_tests`, which opens no window, and a test or two of the other programs
with `--filter=`. Ask before you run more than that there, as `ctest --preset release` and
`tools/coverage.ps1` do. When you add or remove code, each layer has a minimum of coverage: the job
"Coverage" of CI measures it for every pull request.

Without Windows Sandbox, ask the person when `ctest --preset release` may run. The program runs once
per session: if Polar Pins is running there, the smoke tests are **skipped**, and a skipped test has
checked nothing. Say so.

- **Test with the code.** A bug fix starts with a test that fails. After writing a test, break the
  code on purpose once, to see the test fail.
- **Say what you did not try.** No test shows photos on a real desktop. Win+D, Explorer restarting,
  real mouse gestures, several monitors and other display scales are tried by a person.
  Describe what has to be tried and what it should look like.
- **Measure speed** before and after, with the same pictures, and report both.

## Do not disturb the person at the computer

- Never use the real profile, `%APPDATA%\PolarPins`, or the real startup entry. Start the program
  with `--profile=` and a temporary folder. To look at real data, work on a copy.
- Keep windows off the screen: tests and scripts run the program on a hidden desktop.
  [docs/lessons.md](docs/lessons.md) says how. Many windows there still keep the programs on the
  screen waiting, so whatever opens many of them runs in Windows Sandbox.
- `--quit` closes any copy that runs on the same desktop. Ask before closing one you did not start.
  A start there while a copy runs opens the Photo Manager of that copy, in front of the person.
- Never send input to the real desktop or to Explorer.

## Branches, commits and pull requests

- Work on a branch from a fresh `main`: `feat/`, `fix/`, `refactor/`, `docs/` or `ci/`, and a short
  name. One branch is one task. Moving code and changing what it does are two branches.
- Write what the commit does as a sentence in the imperative, such as "Keep the corners of the crop
  selection inside the picture". Say why in the body, if it is not obvious.
- End the commit message with the model that wrote the code. Take its name from your own
  instructions, not from another commit:

  ```
  Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
  ```

- Use the [template](.github/pull_request_template.md) for a pull request, and name every model
  that worked on it and what it did.
- **Only the owner's work goes in**, so that the owner can still change the license
  ([decision 0094](docs/decisions/0094-only-the-owner-changes-polar-pins.md)). Do not copy code,
  texts or pictures from other programs, forks or issues. A wording from the form Translation may
  be used, as its author has dedicated it to the public domain.
- **A reviewer that did not write the change reads it before the pull request,** if it changes
  more than documents: a subagent or another session, which is given the diff and these rules and
  not what you think of the change. Put right what it finds, or say in the pull request why not
  ([decision 0125](docs/decisions/0125-a-change-of-code-is-reviewed-before-its-pull-request.md)).
- **Only the owner merges.** Unless the owner has asked for exactly that, an agent does not push to
  `main`, push a tag, publish a release, or change settings, secrets or anything in AWS.
- Never commit secrets, personal data, e-mail or IP addresses, or pictures without a known license.
  They would stay in the history even if a later commit removed them.

## A task is done when

- [ ] the build has no warnings, all the tests pass and none was skipped, or the report says which
      was and why;
- [ ] new behavior has tests, and coverage has not fallen below the minimums;
- [ ] `python tools/check_repo.py` and `python tools/format.py --check` pass;
- [ ] a reviewer that did not write the change has read it, unless only documents have changed;
- [ ] the documents say what is true now:

  | What has changed | Update |
  | --- | --- |
  | Anything a user can notice | `CHANGELOG.md`, under `[Unreleased]`, in the user's words |
  | What the help describes | every page of the help, and what its pictures show (`src/ui/help_scenes.cpp`) |
  | What the program does or needs, what has been tried, and where it stores things | `README.md`, and in every language of the site the pages in `site/content` and "Good to know" in `site/texts` |
  | Files, classes, threads or the profile format | `docs/architecture.md` |
  | A choice that someone could undo by mistake | a new record in `docs/decisions` |
  | A trap that will catch someone again | one item in `docs/lessons.md` |
  | What has been tried, such as Windows 10 | `docs/tried.md`, and take it out of `docs/roadmap.md` |
  | Workflows, the installer or the site | `docs/ci.md`, `docs/releasing.md` or `docs/website.md` |

- [ ] the report says what was checked and how, what was not, and what a person has to try.
