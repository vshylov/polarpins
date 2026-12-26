# 0048. The rules of SonarQube Cloud that were left after the review of 2026-12-11 are switched off

Accepted, 2026-12. The owner chose it on 2026-12-11. Since
[decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) the windows of the pictures
of the help, with the interfaces that they implement, are in `src/ui/help_scenes.cpp` and no
longer in `tools/help_shots`: `cpp:S1238` is off for that file instead.

## Context

On 2026-12-11 SonarQube Cloud had 192 open issues on `main`, all of them code smells. Each was
checked against the code. 82 were answered in the code, in pull request 71 of the repository from
before the opening ([decision 0081](0081-the-public-repository-begins-with-one-commit.md)). The
other 110 follow 20 rules
whose advice would make the code wrong, or no clearer:

- **Limits of size**, 34 issues: `cpp:S107` (more than 7 parameters, 7), `cpp:S1188` (a lambda of
  more than 20 lines, 6), `cpp:S1448` (more than 35 methods, 6), `cpp:S1820` (more than 20 fields,
  4), `cpp:S3776` (cognitive complexity over 25, 7) and `cpp:S134` (more than three levels of
  nesting, 4). A window handles many messages and keeps its controls in its own fields, and most
  of the functions over a limit paint a control or handle the messages of a window, which reads
  best in one piece.
- **`cpp:S5817`** wants `const` on 30 methods. Each of them changes what it reaches through a
  handle or a pointer: a window, a menu, a WIC object or a window that it holds. C++ allows
  `const` there, but it would say that the method changes nothing.
- **`cpp:S3574`** calls the return type of 10 lambdas redundant. They are callbacks of WinAPI and
  WebView2, and `-> BOOL` or `-> HRESULT` is the type that the callback has to return.
- **`cpp:S3642`** wants `enum class` for 6 unscoped enums. They are the ids of commands and
  controls, which WinAPI takes and gives as `int`: a scoped enum would need a cast at every use.
- **`cpp:S6168`** wants `std::jthread`, 8 times. Its destructor only joins, but these threads wait
  until their owner sets a flag and wakes them, so the program would wait for them for ever. This
  was already the reason in [decision 0013](0013-sonar-rules-about-style.md).
- **`cpp:S5213`** wants a template instead of `std::function`, twice in `core`. The callbacks are
  passed to functions in other files, which a template would move into the headers.
- **`cpp:S1238`** wants 10 arguments passed by reference, in `src/app/application.cpp` and in
  `tools/help_shots`. They implement interfaces that take the lists by value: the window that made
  a list may change it during the call, as [decision 0012](0012-sonar-rules-that-do-not-fit.md)
  says of the list of photos to delete.
- **Rules wrong in one place only**, one issue each unless said otherwise:
  - `cpp:S1709` wants the three conversions of `strings::Text` explicit. A text of the interface
    goes to WinAPI as it is, so `SetWindowTextW(window, text)` needs no cast.
  - `cpp:S5018` wants a `noexcept` move of `IniDocument`. The move of the hash map of MSVC may
    allocate, so `noexcept` could end the program when memory is short.
  - `cpp:S6045` wants a transparent hash for the index of `IniDocument`. Each lookup is by a name
    in lower case, which is a string of its own anyway.
  - `cpp:S6178` wants `starts_with` in `IsSupportedPictureName`. It compares a pattern whole: as a
    beginning, `*.jp` would match `*.jpg`.
  - `cpp:S954` wants `<gdiplus.h>` at the top of `src/render/gdiplus.hpp`, but the header needs
    `min` and `max` declared before it.
  - `cpp:S5962` wants the thread of the help joined. It is detached when the browser hangs, so
    that the program can still exit, and it owns its state.
  - `cpp:S5008` wants another type than `void*` for the pixels of a DIB section, which GDI gives
    as `void*`.
  - `cpp:S1181` wants a narrower exception in `tools/help_shots`, where nothing may be thrown
    through the loop of a menu while its picture is taken.

## Decision

**`sonar-project.properties` ignores these 20 rules**, beside those of decisions 0012, 0013,
[0033](0033-the-sonar-rule-about-words-in-picture-descriptions.md) and
[0043](0043-two-sonar-rules-about-buckets-are-switched-off-for-the-stacks.md). The limits of size,
`cpp:S5817`, `cpp:S3574`, `cpp:S3642`, `cpp:S6168` and `cpp:S5213` are ignored in every file. The
others only where they were wrong: `cpp:S1238` in `src/app/application.cpp` and `tools/help_shots`,
`cpp:S1181` in `tools/help_shots`, and each of the rest in its one file.

## Why not the alternatives

- **Changing the code until the rules pass.** That is what the 82 other issues got. For these
  110 the code would be wrong, as with `cpp:S6168` or `cpp:S1238`, or would say something false,
  as with `cpp:S5817`.
- **Accepting each issue in SonarQube Cloud.** The reason would not be next to the code, and each
  new window would bring more issues of the same rules.
- **Switching off every rule in every file.** Where a rule was wrong in one file only, it still
  finds a copy, a cast or a `noexcept` forgotten by mistake elsewhere.

## Consequences

- SonarQube Cloud no longer counts the size of functions and classes, also in new code. A review
  has to notice when one grows too large.
- A file that is renamed loses the rules ignored by its name: then move them in
  `sonar-project.properties` too.
- Another rule is switched off only with a new record that says why.
