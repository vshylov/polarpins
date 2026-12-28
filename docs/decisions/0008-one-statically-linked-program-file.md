# 0008. The program is one statically linked file

Accepted, 2026-11.
Since [decision 0085](0085-the-help-shows-its-page-without-a-browser.md) the program has no
loader of WebView2 and needs no WebView2 Runtime: what this record says about them is history.
[Decision 0100](0100-the-log-is-in-the-folder-of-the-profile.md) replaces what it says about the
place of the log: `PolarPins.log` is in the folder of the profile, not beside the program.

## Context

Polar Pins should be able to run from any folder, without being installed and without other files
beside it. It needs a C++ runtime, the loader of WebView2, the help, the translations and the icons.

## Decision

- **The C++ runtime is linked statically** (`CMAKE_MSVC_RUNTIME_LIBRARY` is `MultiThreaded`).
- **The WebView2 loader is linked statically** (`WebView2LoaderStatic.lib`). CMake downloads the SDK
  from NuGet at configuration time, in a fixed version and with its SHA-256. It is the only external
  dependency.
- **All data files are resources** (`resources/content.rc`, found through `win::FindContent`).
- **The program is 64-bit (x64) only.** The loader comes from the `x64` folder of the SDK.
- What the program writes goes to the profile and to local data. Only the log goes beside the
  program. The startup entry in the registry is made only if it is turned on.

How a release is put together is in [releasing](../releasing.md).

## Why not the alternatives

- **The dynamic C++ runtime** needs the Visual C++ Redistributable on the computer, or its DLL
  files beside the program.
- **`WebView2Loader.dll`** would be a second file. Without it the program would not start, or would
  have to load it by hand.
- **Help and language files beside the program** could be lost or mixed with those of another
  version. A translation can still be added or replaced, in the `languages` folder of the profile.

## Consequences

- The WebView2 **Runtime** is not part of the program. Windows 11 has it. Where it is missing, the
  help window says so and everything else works.
- The license of the loader requires its text to come with the program. The text is in the credits
  of both help pages, and the test `HelpPagesShowTheLicenseOfWebView2` compares it with
  `LICENSE.txt` of the SDK.
- To change the version of the SDK, change the version in the URL and the SHA-256 in
  `CMakeLists.txt`. Then run the tests, and copy the license text again if it has changed.
- Every built-in file makes the program larger, so tests fail for one that nothing uses. The
  pictures of the help, made at a scale of 200%, were 6.2 MB of 7.9 MB as PNG files. As WebP files
  they take 1.0 MB, and the program 2.7 MB:
  [decision 0020](0020-the-pictures-of-the-help-are-webp-files.md), which also says why a
  language is not a DLL of its own.
- A built-in page, picture or translation changes only with a new build. `.gitattributes` gives
  these files the same bytes in every checkout.
- A running `PolarPins.exe` cannot be replaced. Close the program before building
  (`PolarPins.exe --quit`).
- The folder of the program may not be writable. Then there is no log, and everything else works.
