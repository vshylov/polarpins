# 0041. The code that reads files from elsewhere is fuzzed with the libFuzzer of MSVC

Accepted, 2026-12. The owner asked for it on 2026-12-08, before the repository is opened.

## Context

A backup can come from anywhere, and so can a language file put into the profile.
[SECURITY.md](../../SECURITY.md) names the code that reads them as the part that matters most:
the Zip archive, the Deflate data in it, and the INI text of a profile or a language. The unit
tests feed it inputs that someone thought of, such as an archive cut short. Nothing had tried the
inputs that nobody thinks of, and nothing had watched the memory while they were read.

## Decision

- **libFuzzer and AddressSanitizer of MSVC.** Both come with Visual Studio, so there is no new
  dependency (see [AGENTS.md](../../AGENTS.md)). libFuzzer changes the inputs to reach more of the
  code; AddressSanitizer stops at the first read or write outside the memory of an object.
- **Five fuzz targets in `tests/fuzz`:** `inflate`, `zip` (a backup as the program reads it),
  `zip_writer` (written and read back), `profile` and `language`. Each also checks rules that
  must hold for any input, such as that a profile read and saved again is saved the same, and
  stops when one is broken.
- **They are outside the usual build.** `polarpins_fuzzed` compiles `core` and the decoding of
  text again with both tools, and `tools/fuzz.ps1` builds the targets in Release and runs them.
  They take `polarpins_code`, not `polarpins_build`: with the protections of
  [decision 0040](0040-the-program-file-asks-windows-for-its-protections.md) they could not load
  the library of AddressSanitizer.
- **The inputs to start from are made at every run, not kept in the repository:** each target
  makes some with the code of the program when `POLARPINS_FUZZ_SEEDS` names a folder, .NET packs
  Deflate data and archives, and the built-in language files are copied. They follow the formats
  when these change. What libFuzzer finds stays in `out\fuzz`.
- **An input that stops a target becomes a test** in `tests` before the code is fixed, as for any
  other fault.
- **CI runs each target for 30 seconds** in every pull request that changes code, and on `main`,
  in a job of its own beside the build. The owner chose it on 2026-12-08, from the four ways
  below.

## Why not the alternatives

- **The libFuzzer of Clang, or AFL++.** Clang would be another compiler to install, and AFL++ on
  Windows is a project of its own. The libFuzzer of MSVC reports less (`ft:` instead of `cov:`,
  see [lessons](../lessons.md#fuzzing)) but needs nothing.
- **The fuzz targets in the usual build and in `ctest`.** Every build would compile `core` twice,
  once more with both tools, and the tests would need the library of AddressSanitizer beside them.
- **Inputs kept in the repository.** They would be binary files that nobody reads, and they would
  have to be made again whenever a format changes.
- **Only building the targets in CI.** About a minute, and a change of `core` could not break
  them unnoticed, but nothing would be fuzzed unless someone ran the script.
- **A longer run once a week.** It could come in addition one day. Alone it would find a fault
  days after the change that brought it.
- **Nothing in CI.** The targets would be compiled only when someone ran the script.
- **The whole program under AddressSanitizer.** GDI+, WIC and WebView2 run in it, and the code
  that reads files from elsewhere is in `core`, where it can be fed directly and much faster.

## Consequences

- On 2026-12-08 each target ran for five minutes on an Intel Core i7-1360P, and again after the
  fixes, and `profile` once more. They stopped at three faults, which are fixed now, each with a
  test:
  - `profile`: `Angle=3` followed by a hundred more threes fit a double but not a float, became
    infinite and then an angle that was not a number. No clamp takes such a value away. Now a
    number of a profile that is not finite or larger than 1,000,000,000 counts as missing, also
    in a color or `CropRatio`, where `nan` and `1e999` had been read as they were.
  - `profile`, in the second round: `[00001]` and `[00000001]` are two sections but one number,
    and both were read as photos. Two photos with one number would share a thumbnail, and the
    program finds a photo by its number. Now the second section is not read.
  - `zip_writer`: a last name in the list of entries that ended like the pointer to the record of
    a large archive (ZIP64) made the whole archive unreadable. The reader now uses the last record
    alone when the pointer leads nowhere and that record needs nothing more.
  No target found a wrong access to memory.
- Fuzzing is random, so CI can stop at a fault that a pull request did not bring.
  [ci.md](../ci.md) says what to do then. Its inputs are not kept from run to run: each run starts
  from those that the script makes.
- Half a minute finds only the faults that come quickly. Run the script for longer after a change
  of the code that reads these files.
