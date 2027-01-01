# 0126. The probes in C++ are outside the usual build and the analysis by SonarQube Cloud

Accepted, 2027-01. The owner chose it on 2027-01-01.

## Context

A probe is a small program that tries one thing which no test can: it touches a photo with fingers
that Windows makes up, measures how long a window stands without its picture, or counts the memory
that the help leaves behind. Until the end of 2026 the probes were only in `out`, which Git does
not know, on the computer of the owner. The scripts among them that are run again have become
tools since then, with what runs them in Windows Sandbox.

Probes in C++ were left there: some thirty files with over 10,000 lines, in seventeen folders.
Some are versions of one probe, and two are sources for the program of the integration tests.
None has tests. Which of them are worth keeping is decided when they move.

SonarQube Cloud analyzes what is in `tools`, except the C#, which the scanner of CI cannot read.
It analyzes a target in C++ also when the usual build leaves it out, unless the target is kept
out of the commands of the compiler: `polarpins_help_shots` is analyzed so, and two rules are
switched off for its folder. The quality gate judges new code, and the README shows the gate of
`main`.

The analysis of the first tools that came from `out` found four issues (pull request 101). Two, in
PowerShell, were faults, and were put right. The other two gave the new code a security rating of
C, so the gate failed, and the owner marked them "Accepted". No probe in C++ has been analyzed:
nobody knows how many issues they would bring.

## Decision

- **The probes in C++ are in `tools/probes`,** each in a folder of its own. The script that runs
  one in Windows Sandbox is in `tools`, like the other scripts that start a sandbox.
- **Their targets are not a part of the usual build** (`EXCLUDE_FROM_ALL`), as
  `polarpins_help_shots` and `polarpins_sandbox_session` are not.
- **SonarQube Cloud does not analyze the C++ of `tools/probes`.** `sonar.exclusions` in
  `sonar-project.properties` names the `.cpp` and `.hpp` files of the folder, and nothing else. A
  script that lies beside a probe is analyzed like every script in `tools`.
- **A probe is tried again when it moves,** as the scripts were. With the notice of the license,
  the layout of clang-format and the flags of the build it is another program than the one in
  `out`.

A probe is a program on which no test, no workflow, no release and no picture of the help or of
the site depends. The script that runs it does not count, and neither does a step of CI that only
builds it. Everything else that holds for a source holds for a probe: the notice of the license,
the layout of clang-format, its place in `CMakeLists.txt` with a note for its icon, and no
warnings.

## Why not the alternatives

- **In the usual build,** as `polarpins_icon_frames` is. Every build on every computer would
  compile programs that are needed only when their question comes up again.
- **Analyzed,** as `polarpins_help_shots` is.
  [Decision 0012](0012-sonar-rules-that-do-not-fit.md) kept that tool in the analysis, because the
  rules fit it as well as the program. The pictures of the help and of the site depend on it,
  though, and nothing depends on a probe. The gate would judge by a probe the pull request that
  brings it, and `main` until the next version, where the README shows it. Each issue would cost a
  change of a program without tests, a mark that needs the owner's word, or a rule switched off
  for the folder with a record. A probe is tried again when it moves, so that trial would cover
  such changes. What the work would buy is not known, and it would be spent on programs that are
  run by hand, by someone who reads what they print.
- **Targets kept out of the commands of the compiler** (`EXPORT_COMPILE_COMMANDS OFF`), as the
  fuzz targets are. A file would then be analyzed or not by a line of `CMakeLists.txt` for each
  target, which is easy to forget with the next probe, and the settings of the analysis would not
  say what they leave out, or why.
- **A folder of their own beside `tools`,** which `sonar.sources` does not name, as it does not
  name `tests`. The scripts in it would not be analyzed either, and `tools/check_repo.py` and
  `tools/format.py` read only `src`, `tests` and `tools`.
- **Leaving them in `out`.** They are on one computer then. Another session does not find them,
  and writes the probe again.

## Consequences

- What the analysis would find in the C++ of a probe stays unfound. Only the compiler and the
  reviewer of its pull request read it
  ([decision 0125](0125-a-change-of-code-is-reviewed-before-its-pull-request.md)).
- CI has to build the probes, in the step that builds `polarpins_help_shots` and
  `polarpins_sandbox_session`. Otherwise nobody keeps a probe compiling without warnings, not
  even on the pull request that brings it.
- A build does not show that a probe still works. Of fifteen files that were read, two include
  headers of the program. Seven find the program from outside: by the names of the classes of its
  windows, by its texts and by the numbers of its commands. Who takes a probe runs it first, and
  reads what it says with that in mind.
- The folder must not become a way around the analysis. When a test, a workflow, a release or a
  picture begins to depend on a probe, it moves into a folder of `tools` that is analyzed.
- When this record was written, the folder had no file, so the exclusion had not been tried.
  The first pull request with probes showed that it holds: see
  [what was tried](../tried.md#the-probes-of-the-touches-and-of-the-help-kept-as-tools).
