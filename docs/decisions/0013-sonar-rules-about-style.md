# 0013. Seven rules of SonarQube Cloud that ask for another style are switched off

Accepted, 2026-12.

## Context

After [decision 0012](0012-sonar-rules-that-do-not-fit.md), SonarQube Cloud still had 595 open
issues, all of them code smells. They were checked against the code in 2026-12, and none was a
bug. Half of them follow rules that want another style than the one the code is written in, or
that WinAPI does not allow:

- **`cpp:S5827`** wants `auto` where a cast names the type, 99 times. Every one of them is a number,
  as in `const int size = static_cast<int>(text.size())`: 55 `float`, 26 `int`, 8 `DWORD` and a
  few others. The code writes the type of a number on the left and uses `auto` mostly for handles
  and pointers.
- **`cpp:S6004`** wants a variable that only an `if` uses declared in the `if` itself, 60 times. The
  code seldom does that: usually the value has a line of its own above the test.
- **`cpp:S6177`** wants `using enum` in a `switch`, 28 times. The code never uses it, and a `case`
  names its enum in full.
- **`cpp:S3358`** wants no `?:` inside another, 24 times. The code writes a choice by state as a
  chain of `?:`, one line per state, like a table, for example the colors of a check box in
  `src/ui/toolkit/check_box.cpp`.
- **`cpp:S5945`** wants `std::array` or `std::string` instead of C arrays, 54 times. They are buffers
  that WinAPI fills, arrays that GDI+ reads by pointer and count, and constant tables whose length
  the compiler counts.
- **`cpp:S6022`** wants `std::byte`, 10 times. WinAPI and GDI+ take `BYTE` pointers, so a cast to
  `BYTE` would still be needed.
- **`cpp:S1186`** wants a comment in every empty method. Decision 0012 switched it off in
  `tools/help_shots`. In the program there are 21 more: 20 are methods of the base windows
  `DialogWindow`, `SdiWindow` and `MessageWindow` that a window overrides when it needs them, and
  doing nothing is what they are for. One is a task's empty callback for when it is done.

## Decision

**`sonar-project.properties` ignores these rules in every file**, beside the rules of decision
0012. `cpp:S1186` is now ignored everywhere, not only in `tools/help_shots`.

## Why not the alternatives

- **Changing the code until the rules pass.** About 300 places would be written in another style
  than the code around them. [AGENTS.md](../../AGENTS.md) asks to follow the code around you, so
  the next change would bring the old style back.
- **Accepting each issue in SonarQube Cloud.** That is 296 issues, and every new window would
  bring more of them.
- **The same in the settings of SonarQube Cloud.** For the reasons in decision 0012.

## Consequences

- The issues of these rules are not counted, also in new code. The style of the code is kept by
  review, as before.
- The other rules stay on. Check each of their issues against the code before you follow it, as
  decision 0012 says: some of the advice would break the program. `cpp:S6178` would match
  `*.jp` with `*.jpg` in `IsSupportedPictureName`. `cpp:S6168` asks for `std::jthread`, whose
  destructor only joins, but these threads sleep until their owner sets a flag and wakes them:
  without that, the program would wait for them for ever. `cpp:S6009` would pass a `wstring_view`
  where WinAPI needs the terminating zero.
- Another rule is switched off only with a new record that says why.
