# 0047. Interfaces are implemented in public

Accepted, 2026-12. The owner chose it on 2026-12-11, after CLion had marked 47 lines of
`application.hpp`.

## Context

Lower layers call upwards through small interfaces, such as `PhotoDeskListener` and
`CropCanvasHost`. Five classes implemented them by private inheritance and declared their
overrides private: `Application`, `PhotoDesk`, `PhotoEditors`, `PhotoEditors::DefaultStyleEditor`
and `CropBoardWindow`. Only the class itself could then give itself out as the interface, and no
other code could call those functions on it.

CLion 2026.3 warns about every such override, because it changes the visibility of a public
function of the interface to private (`CppOverrideWithDifferentVisibility`). It also marks the
word `private` before a base class as redundant, since a class inherits privately anyway
(`CppRedundantBaseClassAccessSpecifier`). In `application.hpp` alone, that was 43 warnings and
4 hints, and the five classes have 89 such overrides. The program had no bug there: every call
went through the interface.

## Decision

**A class implements such an interface by public inheritance**, and declares the overrides in its
public section, under a comment with the name of the interface.

## Why not the alternatives

- **Switching the two inspections off in CLion.** The repository does not keep `.idea`, so the
  setting would hold for one computer, as
  [decision 0045](0045-three-checks-of-clang-tidy-are-switched-off-in-the-editors.md) says. On
  2026-12-11, CLion 2026.3 did not take the severities of these inspections from `.editorconfig`
  (`resharper_cpp_override_with_different_visibility_highlighting` and the like).
- **`// ReSharper disable` comments in the files.** The code has no comments for tools, and every
  new class with an interface would need them again.
- **A member for each interface that passes every call on to the class.** That is one more
  function for each of the 89 overrides, to keep a protection that the code needs little.

## Consequences

- The code that owns such an object can call these functions on it, and convert it to the
  interface, which the compiler used to refuse. Each object has one owner: `main.cpp` has the
  `Application`, which has the `PhotoDesk` and the `PhotoEditors`, which have the Crop Boards and
  the `DefaultStyleEditor`. Calls from there go through the public functions of the class, as
  before.
- No check of the repository looks for private interfaces. CLion warns about one again.
