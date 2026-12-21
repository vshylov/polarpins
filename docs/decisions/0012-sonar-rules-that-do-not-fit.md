# 0012. Four rules of SonarQube Cloud are switched off where they do not fit

Accepted, 2026-12. [Decision 0013](0013-sonar-rules-about-style.md) switches off `cpp:S1186` in
every file, not only in `tools/help_shots`.

## Context

The first analysis by SonarQube Cloud ([ci.md](../ci.md#sonarqube-cloud)) found 819 issues. They
were checked against the code in 2026-12: none of the bugs and vulnerabilities was real, and many
of the other issues follow rules that cannot be met in this code, or should not be.

Two rules are wrong for every file of a program on plain WinAPI:

- **`cpp:S3630`** asks for something safer than `reinterpret_cast`, 87 times. Windows passes
  handles and pointers as `WPARAM`, `LPARAM` and `LRESULT`, and a cast is the only way back. A
  helper would only hide it.
- **`cpp:S3806`** wants a header such as `<Windows.h>` written in the case of its file on disk, 71
  times. The program is built only on Windows, where the case of a file name does not matter.

Two more are wrong for `tools/help_shots`, which makes the pictures of the help and is not part of
the program:

- **`cpp:S112`** wants exceptions of its own types, 32 times. The tool stops at the first error and
  prints it, so no one catches one type rather than another.
- **`cpp:S1186`** wants a comment in every empty method, 17 times. They are the delegates that the
  windows need, and there is nothing for them to do while a picture is taken.

## Decision

**`sonar-project.properties` ignores these rules with `sonar.issue.ignore.multicriteria`:** the
first two in every file, the other two in `tools/help_shots`. The other rules stay on.

## Why not the alternatives

- **Accepting each issue in SonarQube Cloud.** That is 207 issues, and every new window would bring
  more of them.
- **The same in the settings of SonarQube Cloud**, or a quality profile without the rules. The
  reason would not be next to the setting, and a change would not go through a pull request.
- **Leaving `tools/help_shots` out of the analysis.** The other rules fit the tool as well as the
  program.
- **Changing the code until the rules pass.** It would be harder to read, and would work no better.

## Consequences

- The issues of these rules are not counted, also in new code.
- The rules that are still on are often wrong here too, so check each issue against the code before
  you follow it. For example, `cpp:S1238` would pass the list of photos to delete by reference, but
  the window that holds the list changes it while the photos are deleted.
- Another rule is switched off only with a new record that says why.
