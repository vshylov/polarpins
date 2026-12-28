# 0075. The tests are built without optimization, and two of their programs run side by side

Accepted, 2026-12. The owner chose it on 2026-12-17, after a report on where the time of CI goes.

## Context

A run of CI took 18 minutes, the median of 40 runs in 2026-12. The runners of a private repository
have two processors, and the jobs used one of them:

- `cmake --build --preset release -- /v:m` left out the `/m` of the preset, because options after
  `--` take the place of `nativeToolOptions`. `tools/coverage.ps1` had no `/m` at all.
- `/m` alone saves little. MSBuild builds projects side by side, and those of the layers wait for
  each other, with their files one after another.
- Two thirds of the time of the Release build went into the three test programs, and half of that
  into optimizing them.
- The integration tests and the smoke tests ran one after the other, although both mostly wait:
  the smoke tests took 98 seconds, and a processor worked for 26 of them.

## Decision

- **The compiler takes the files of a project side by side** (`/MP`), and the presets say
  `"jobs": 0`, which stays in force when options follow after `--`.
- **The code of the tests is not optimized in Release** (`/Od`, in `polarpins_test_code`). The
  libraries and the program are built as before, so the tests still test what is shipped.
- **`ctest` and `tools/coverage.ps1` run the integration tests and the smoke tests side by side.**
  The unit tests run alone, because some of them compare times.
- **Only `tools/coverage.ps1` uses precompiled headers** (`POLARPINS_PRECOMPILED_HEADERS`).

With `/MP` and `/Od` only in the projects of Visual Studio: Ninja runs compilers side by side by
itself, and `cl` would warn there that `/Od` takes the place of `/O2`.

## Why not the alternatives

- **Precompiled headers in every build.** The Release build would take less time still. But a
  source that lacks an `#include` then compiles all the same, and nothing would notice it.
- **Ninja instead of MSBuild.** With the same settings it was faster by a tenth or so. The README tells
  people to build with the presets, and CI should build as they do.
- **A cache of compiled files** (ccache, sccache). Half of the last 60 merges would have
  compiled 15 files of 210 or fewer. But it is one more program to trust, and it does not go together with
  precompiled headers.
- **Larger runners.** GitHub has them for organizations only. A public repository gets four
  processors instead of two, and these settings use them.

## Consequences

- Measured on an Intel Core i7-1360P with two of its processors, as a runner has: the Release build
  from 427 to 210 seconds, the Debug build of `coverage.ps1` from 288 to 84, and the rest of that
  script from 230 to 151, with as many lines covered. On all its processors a clean Release build
  took 64 seconds instead of 230.
- A test of the integration tests must not need anything that a smoke test changes, or the other
  way around. What both use is the folder `%TEMP%\PolarPinsTests`, see
  [lessons](../lessons.md#files-and-disks-in-a-test).
- A debugger shows the code of the tests as it is written, also in Release.
