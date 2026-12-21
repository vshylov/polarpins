# 0045. Three checks of clang-tidy are switched off in the editors

Accepted, 2026-12. The owner chose it on 2026-12-09, after an inspection of the whole code in
CLion.

## Context

CLion, Visual Studio and clangd run clang-tidy on the code in the editor. CI does not run it. The
repository had no `.clang-tidy`, so each editor ran its own list of checks. The inspection of the
whole code in CLion 2026.3 found 885 warnings of clang-tidy, and three checks gave 790 of them:

- **`misc-misplaced-const`**, 382 times, on `const HWND`, `const HDC` and the other handles. In
  WinAPI a handle is a pointer type, so `const` keeps the variable from changing, not the object
  behind it. That is what the code means: the object belongs to Windows, and a handle does not
  show it.
- **`modernize-use-nodiscard`**, 339 times, on nearly every const member function that returns a
  value.
- **`modernize-use-auto`**, 69 times, where a cast names the type of a number. It is the rule
  `cpp:S5827` of SonarQube Cloud, which [decision 0013](0013-sonar-rules-about-style.md) switched
  off.

They hid the other 95, such as narrowing conversions and fields that a constructor leaves
uninitialized.

## Decision

`.clang-tidy` at the top of the repository lists the checks that CLion 2026.3 runs by default,
without these three, and without four of its list that clang-tidy 24 no longer has.

The checks are written out one by one. CLion takes the checks of a `.clang-tidy` file instead of
its own list, as long as "Prefer .clang-tidy files over IDE settings" is on, which it is by
default. A file that only switched off the three would have left CLion with none of the others.

## Why not the alternatives

- **The settings of CLion.** They hold for one computer, unless the profile of inspections in
  `.idea` is shared, which the repository does not do. Visual Studio and clangd would not read them.
- **A file that only switches off the three checks.** CLion would no longer run any of its own.
- **Changing the code for them.** Taking `const` away from the handles would lose what it says,
  that the variable does not change. `[[nodiscard]]` on more than 300 functions would say little
  about any of them.

## Consequences

- CLion, Visual Studio and clangd run the same 135 checks. clang-tidy 22 of Visual Studio, 23 of
  CLion Nova and 24 of CLion find no error in the file (`--verify-config`) and list the same checks
  (`--list-checks`).
- With the file, the inspection of the whole code in CLion found 93 warnings of clang-tidy, and
  none of the three checks. All remaining warnings in `src/` were subsequently fixed so that
  `src/` builds cleanly under `.clang-tidy`.
- The file does not follow CLion. When a newer CLion adds a check to its list, or clang-tidy
  renames one, compare the file with the list of CLion in its settings of Clang-Tidy. clang-tidy 23
  and 24 already warn that `performance-faster-string-find` is deprecated.
- If "Prefer .clang-tidy files over IDE settings" is off, CLion runs its own list and the three
  checks come back.
- ReSharper C++ in Visual Studio adds its own list after the checks of the file, as its
  documentation says, so it can switch the three on again. There, switch them off in its own
  settings.
