# CI and SonarQube Cloud

## What is checked

`.github/workflows/ci.yml` runs for every pull request and every push to `main`:

| Job | What it does |
| --- | --- |
| Repository | Runs `tools/check_repo.py`: links, the index of the decision records and what a record says of the one that it changes, layers, the build list, the names of headers and of the files of unit tests, the notes that the test programs and the tools have for icons, language, the notices of the license, pinned actions, the languages that the package for the Store names, what the policy of the site refuses, and the texts and pages of the site in every language. Runs `tools/format.py --check`: the C++ sources are formatted as `.clang-format` says. Checks these checks, the release guard and the hooks of Claude Code (`tools/claude_hooks.py`), too. Finds out whether anything but documents has changed. |
| Build and test | Builds Release with the presets of `CMakePresets.json`, which make warnings errors, and runs all the tests, the integration tests and the smoke tests side by side. Builds the tools that have the program draw the pictures of its help into files, too, and makes the installer, which can be downloaded for a week. `release.yml` builds with the same presets |
| Coverage | Builds Debug and measures coverage against the minimums in `tools/coverage.ps1` |
| Analysis | Sends the code and the coverage to SonarQube Cloud, after "Coverage" |
| Fuzzing | Runs `tools/fuzz.ps1 -Seconds 30`: builds the fuzz targets and runs each for half a minute. If one stops, the inputs that stopped it and the logs can be downloaded for a week (`fuzz-crashes`) |
| CI result | Succeeds only if all the others but "Analysis" did, or were not needed. It is the check that [`main` requires](#protecting-main). |

- **Documents only:** a pull request that changes nothing but `docs/` and the `.md` files at the top
  is not built. If the list of files cannot be read in full, it is built.
- **Windows** jobs run on `windows-2025`. The newest Visual Studio is found with `vswhere`, so a
  new image can bring a new compiler, and with it new warnings, which are errors here. Fix them, or
  turn a warning off in the code with a reason. Labels with the year of Visual Studio in them, such
  as `windows-2025-vs2026`, go away with the next one.
- **The screen** of a runner is smaller than that of most computers, and its scale is 100%. A window
  that does not fit looks as if it had not been painted, so tests that compare what is on the screen
  keep their windows inside it and check that (`IsWhollyOnScreen`).
- **The minutes** on the runners of GitHub cost nothing for a public repository. Until 2026-12-21
  this one was private, and its minutes were limited, so the jobs have short time limits. They
  still end a job that hangs.
- **Time.** The runners of a public repository have four processors, those of a private one two. The
  compiler takes the files side by side, the code of the tests is not optimized, the two slow test
  programs run side by side, and the build for the coverage uses precompiled headers, see
  [decision 0075](decisions/0075-the-tests-are-built-for-speed-of-building-and-run-side-by-side.md).
  "Build and test" does without those headers, so that it notices a missing `#include`.
- **The tools for the pictures of the help** (`polarpins_help_shots` and `polarpins_sandbox_session`)
  are built, not run. The usual build leaves them out, so in 2026-12 a change of the Photo
  Manager broke the first one and nobody noticed. The program draws the pictures itself now
  ([decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md)), and the
  integration tests have it draw each one (`test_help_scenes.cpp`): that it is there, in both
  palettes and near the size that the pages say. Only a person can say whether a picture looks
  right. After a change of what the site shows, or of the size of a window or a menu in the
  help, somebody still has to run `tools/make_screenshots.ps1` and look at the pictures.
- **The probes** (`polarpins_probes`, which is all the targets of `tools/probes`) are built in the
  same step, and not run either. The usual build leaves them out as well, and SonarQube Cloud
  does not analyze their C++
  ([decision 0126](decisions/0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md)),
  so this step is what keeps a probe compiling without warnings. They take the numbers of
  messages and commands from the headers of the program: a change of those shows here. That a
  probe still finds the windows of the program shows only when somebody runs it, with
  `tools/probe_in_sandbox.ps1`.
- **Fuzzing is random.** Each run starts from the same inputs, but libFuzzer changes them in
  another way every time, so it can stop at a fault that the pull request did not bring, and pass
  when it runs again. Do not run it again until it passes: download `fuzz-crashes`, see the fault
  with `build\Release\polarpins_fuzz_NAME.exe FILE`, and make it a test, as
  [tests/README.md](../tests/README.md#fuzzing) says. Its inputs are not kept from run to run.
- **The format of the sources** is checked with the clang-format of the Linux image, and the step
  begins with its version. Versions can differ in what they make of the same lines, and this one
  decides, see
  [decision 0059](decisions/0059-the-sources-are-formatted-by-clang-format.md). The step prints
  the beginning of what it would change in each file. If a new image wraps lines in another way
  that nothing in the pull request touched, format the sources with that version, in a pull
  request of its own.
- **Actions are pinned** to commits. Dependabot proposes updates once a month.
- **Clang-Tidy does not run in CI.** `.clang-tidy` says which of its checks CLion, Visual Studio
  and clangd run in the editor, see
  [decision 0045](decisions/0045-three-checks-of-clang-tidy-are-switched-off-in-the-editors.md).
- **The pointer** is not seen in CI: Windows tells nothing of its shape there, and the test that
  it does not flicker while the photos come prints "not checked". Run the smoke tests on a
  computer with a person at it to check that.
- **A session that nobody is connected to** is not tried in CI. Its tests,
  `tools/tests_in_sandbox.ps1 -Disconnected`, need Windows Sandbox, which Windows Server does not
  have. See [tests/README.md](../tests/README.md).

`release.yml` is described in [releasing.md](releasing.md), and `site.yml` in
[website.md](website.md). For a pull request that changes the site, `site.yml` also opens the
built pages in the Chrome of the runner, at many window widths and with letters of two sizes, and
fails if texts lie over each other or leave the window, or if a picture that has to be seen
whole is cut off: `tools/site_widths.py`, see
[website.md](website.md#measuring-it). It is not a part of "CI result".

## Protecting main

Two rulesets protect `main` and the release tags since 2026-12-21, when the repository became
public. GitHub protects the branches and tags of a private repository only on a paid plan, so
nothing protected them before. The rulesets are the files in `.github/rulesets`, which the owner
turned on once, from the top folder of the repository:

```powershell
gh api --method POST repos/vshylov/polarpins/rulesets --input .github/rulesets/main.json
gh api --method POST repos/vshylov/polarpins/rulesets --input .github/rulesets/release-tags.json
gh api repos/vshylov/polarpins/rules/branches/main
```

The last command lists the rules that apply to `main`. GitHub does not read these files by itself,
so a ruleset is changed in its file and on GitHub together:
`gh api repos/vshylov/polarpins/rulesets` lists their ids, and `--method PUT` with `rulesets/<id>`
replaces one. Sending the same file with `POST` again would make a second copy.

| Ruleset | Applies to | Forbids |
| --- | --- | --- |
| `main` | the default branch | deleting it, pushes that rewrite its history, and every commit on which "CI result" has not succeeded |
| `release tags` | tags `v*`, except those with a hyphen | deleting, moving or rewriting them |

- **Nobody can bypass them**, the owner included. A change reaches `main` through a pull request
  whose "CI result" has succeeded. A commit pushed straight to `main` is refused, unless "CI result"
  has already succeeded on it in another branch. The pull request needs no approval, and it need
  not be up to date with `main`.
- **"CI result" is the only required check.** It already knows which jobs a change needed and
  whether they succeeded, so jobs can be added or renamed without touching the ruleset. It has to
  come from GitHub Actions (`integration_id` 15368), so that no other app can report a check of that
  name. The quality gate of SonarQube Cloud is not required, see
  [decision 0011](decisions/0011-ci-does-not-wait-for-the-sonar-quality-gate.md).
- **A tag with a hyphen**, such as `v0.6.0-rc1`, is a rehearsal for `tools/release_guard.py`, so it
  can still be deleted afterwards, as [releasing.md](releasing.md) asks.

## SonarQube Cloud

The settings are in `sonar-project.properties`. The analysis runs only if the repository has the
secret `SONAR_TOKEN`. Without it the job "Analysis" says so in a notice and succeeds. That is also
what happens for forks and for Dependabot, which do not get the secret.

To set it up, the owner:

1. imports the repository in SonarQube Cloud, where its key becomes `vshylov_polarpins`. If it is
   not in the list, the SonarQube Cloud app on GitHub has no access to it yet. New code is
   **Previous version**. With a number of days, all the code would be new at first, and the first
   analysis would fail the quality gate. A project stays with the repository that it was imported
   from: for another repository, it is deleted and imported again, see
   [lessons.md](lessons.md#build-and-tools);
2. turns off the **automatic analysis** under *Administration > Analysis Method* at once, because it
   starts by itself when the project is imported. While it is on, the analysis of CI fails. It also
   cannot use the coverage or how the code is compiled;
3. makes a token under *My Account > Security*, and stores it without showing it in a command line
   or a file: `gh secret set SONAR_TOKEN --repo vshylov/polarpins` asks for it. The free plan has
   no tokens for one project, only personal ones, which can do what the owner can. A token without
   an end date is removed after 60 days without use, so give it one, of up to a year. When it has
   ended, the analysis fails: make a new token and store it in the same way.

How it works:

- The analysis needs the commands of the compiler. Only Ninja writes them down, so CI configures the
  project again with Ninja, into `out/compile-db`, without building it. The analysis then runs in
  the environment that `tools/msvc_env.ps1` sets. It includes the test programs in the commands, but
  only the folders in `sonar.sources` are analyzed.
- **The C++ of `tools/probes` is not to be analyzed:** `sonar.exclusions` names the `.cpp` and
  `.hpp` files of that folder, see
  [decision 0126](decisions/0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md).
  A probe tries one thing, and no test, no workflow, no release and no picture depends on it. The
  scripts of the folder stay in the analysis, like the rest of `tools`. The line "Excluded
  sources" in the log of the job "Analysis" says which patterns the scanner has read, and the
  line "files ignored because of inclusion/exclusion patterns" how many files they took. On
  the pull request with the first probes, in 2027-01, those were the five files of C++ of the
  folder, and SonarQube Cloud had its script and none of them: see
  [what was tried](tried.md#the-probes-of-the-touches-and-of-the-help-kept-as-tools).
- **The C# in `tools` is not analyzed.** The scanner of CI cannot read it, and says so in a
  warning of its log. `tools/setup_shots/driver.cs` and `tools/desk_trial/desk.cs` are counted as
  files, and that is all: Windows PowerShell compiles them when a trial runs, and a reviewer reads
  them before a pull request.
- SonarQube Cloud keeps what it found in each C++ file, and analyzes only the files that have
  changed: two to six minutes. When GitHub gives the job another version of its image than the
  last run on `main` had, nothing of that fits, and all the files are analyzed again, for 9 to 19
  minutes. That happened to 4 of 31 runs in 2026-12. A job cannot choose its image, and for some
  days GitHub hands out the old one and the new one in turns.
- **"CI result" does not wait for the analysis**, see
  [decision 0076](decisions/0076-ci-result-does-not-wait-for-the-analysis.md). To see what
  SonarQube Cloud says of a pull request, wait for the check "Analysis" before merging it. When
  the analysis itself fails, that check is red, and so is the run on `main`.
- Coverage comes from `out/coverage/sonar.coveragexml`, which `tools/coverage.ps1` writes in the
  format of Visual Studio.
- CI passes the version from `CMakeLists.txt` as `sonar.projectVersion`. New code on `main` is
  then what has changed since the version was last raised.
- **CI does not wait for the quality gate**, see
  [decision 0011](decisions/0011-ci-does-not-wait-for-the-sonar-quality-gate.md). SonarQube Cloud
  shows it on its own pages and on a pull request. On the free plan the gate is always "Sonar way".
  It judges only new code and wants 80% of it covered. Check its issues against the code before you
  follow them: some are wrong for code that uses WinAPI.
- Its rules take a general `catch`, of `...` or of `std::exception`, only where nothing may
  leave: in a function that is `noexcept`, or with a handler that never returns. The functions
  that end the program after an exception, and those that make an error of what a task throws,
  are `noexcept` for that
  ([decision 0049](decisions/0049-an-exception-that-cannot-go-on-ends-the-program-with-a-line-in-the-log.md)).
  An empty `throw;` is taken only in a handler itself, so `win::DescribeException` throws what
  `std::current_exception` gives it again.
- 34 rules are switched off in `sonar-project.properties`, 13 of them only in some folders or
  files, see decisions [0012](decisions/0012-sonar-rules-that-do-not-fit.md),
  [0013](decisions/0013-sonar-rules-about-style.md),
  [0033](decisions/0033-the-sonar-rule-about-words-in-picture-descriptions.md),
  [0043](decisions/0043-two-sonar-rules-about-buckets-are-switched-off-for-the-stacks.md),
  [0048](decisions/0048-the-sonar-rules-left-after-the-review-are-switched-off.md) and
  [0097](decisions/0097-the-sonar-rule-about-pseudorandom-numbers-is-switched-off.md). Switch off a
  rule there, not in the settings of SonarQube Cloud. A rule ignored in one file has to follow
  that file when it is renamed.
- The project has been public since 2026-12, so everyone can read
  [its results](https://sonarcloud.io/summary/new_code?id=vshylov_polarpins) without signing in, and
  the README shows the quality gate of `main`. If the project is ever private again, that badge no
  longer shows it.
- The free plan analyzes `main` and the pull requests into `main`, but no other branches. Its limit
  of 50,000 lines is for the code of private projects, and does not count Polar Pins.
