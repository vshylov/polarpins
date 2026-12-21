# 0038. Polar Pins is for Windows 10 from version 1703, though only 22H2 has been tried

Accepted, 2026-12. The owner decided it on 2026-12-08, after he had tried the program on
Since [decision 0085](0085-the-help-shows-its-page-without-a-browser.md) the help needs no
WebView2 Runtime, on any Windows.
Windows 10 22H2.

## Context

Setup (`MinVersion=10.0.15063` in `polarpins.iss`), the README, the help in every language and
the site say that Polar Pins needs a 64-bit Windows 10 version 1703 or later, or Windows 11. On
2026-12-08 the owner tried it on a Windows 10 22H2 that had just been installed, and it worked
after two fixes; [what was tried](../tried.md#windows-10-before-version-22h2) says what was seen. Nobody has tried versions 1703
to 21H2. Of those, 1809 and 21H2 are still in use as Windows 10 Enterprise LTSC 2019 and LTSC
2021.

Version 1703 is what the program asks of Windows. On the same day `dumpbin /imports` of a Release
build of the code of `main` at `34cba59` showed nothing newer:

- `OpenThemeDataForDpi` of UxTheme, and `PerMonitorV2` in `app.manifest`, came with 1703;
- `GetDpiForWindow`, `GetDpiForSystem`, `GetSystemMetricsForDpi`, `AdjustWindowRectExForDpi`
  and `SystemParametersInfoForDpi` of User32 came with 1607;
- captions take DirectWrite through `IDWriteFactory2`, from Windows 8.1.

## Decision

- **Polar Pins is for 64-bit Windows 10 version 1703 and later, and Windows 11.** Setup, the
  README, the help and the site say so, as before, and `MinVersion` stays `10.0.15063`.
- **The versions before 22H2 stay in the roadmap as not tried.** Nothing may say that they work
  until someone has tried one.

## Why not the alternatives

- **Only Windows 10 22H2 and Windows 11**, the versions that have been tried. Setup would turn
  away LTSC 2019 and LTSC 2021, which are kept for years where a computer must not change, and
  nothing in the program needs 22H2.
- **Only Windows 11.** It would also turn away 22H2, which works.
- **An older version than 1703.** Windows would refuse to start the program, which imports
  `OpenThemeDataForDpi`.

## Consequences

- The promise rests on what the program imports, and on one try of 22H2. A function of Windows
  that is newer than 1703 and imported directly would keep the program from starting there, with
  no warning from the build or the tests. Look it up before using one, and load it with
  `GetProcAddress` if it is newer. `dumpbin /imports` of the Release build lists what is imported.
- Setup does not install the WebView2 Runtime. Where Windows 10 has none, the program says so
  when the help is opened, and the README names it.
- The roadmap keeps the item on Windows 10 before 22H2, and the list before the first public
  release no longer asks for this decision.
