# 0040. The program file asks Windows for Control Flow Guard, shadow stacks and libraries from System32 only

Accepted, 2026-12. The owner asked for it on 2026-12-08, before the repository is opened, and
tried the result on Windows 11 and Windows 10 the same day.

## Context

Windows protects a program only as far as its file asks for it, and the linker writes what it
asks for. On 2026-12-08 `dumpbin` of a Release build of `main` at `0f405f2` showed that
`PolarPins.exe` had the usual flags of a 64-bit program, a random address at every start and no
code run from data, but not these three:

- **Control Flow Guard.** The C runtime was built for it, but the program was not linked with
  `/guard:cf`, so Windows did not turn it on. With it, an indirect call, such as a virtual method
  or a window procedure, can only go to the start of a function.
- **Shadow stacks** (`/CETCOMPAT`). Where the processor has them, it keeps a second copy of every
  return address and stops the program when a return goes elsewhere.
- **Libraries from System32 only** (`/DEPENDENTLOADFLAG:0x800`). The program imports `DWrite.dll`
  and `UxTheme.dll`, which are not among the KnownDLLs that Windows keeps ready. Windows looked for
  them beside the program first. A test proved it: a copy of the program loaded the copies of
  both that lay beside it. A portable copy in Downloads would do the same with any file of that
  name there, and run the code in it.

## Decision

**`polarpins_build` in `CMakeLists.txt` compiles and links every program with `/guard:cf`, and
links them with `/CETCOMPAT` and `/DEPENDENTLOADFLAG:0x800`.** That includes the tests and the
tools.

**`tests/smoke/test_program_file.cpp` checks the file and the program:** the flags in the headers
of `PolarPins.exe`, and that a copy of it, with copies of the libraries of Windows that it imports
beside it, loads none of them from there. The second test checks what Windows does, not only the
flag, since Windows reads the flag only from Windows 10 version 1607.

**`tools/coverage.ps1` builds without the last flag** (`-DPOLARPINS_LIBRARIES_FROM_SYSTEM32=OFF`).
Microsoft.CodeCoverage.Console adds `static_covrun64.dll` to the programs that it instruments and
puts it beside them. With the flag they cannot find it and do not start. There the test of the
file expects no flag, and the test of the loaded libraries prints that it did not check anything.

## Why not the alternatives

- **`SetDefaultDllDirectories` when the program starts.** The libraries that a program imports
  are loaded before any of its code runs, so it would come too late for them. It would also
  change where the code of others in the process, such as shell extensions in the file dialog,
  looks for its libraries.
- **Loading `DWrite.dll` and `UxTheme.dll` later**, by delay loading or `LoadLibraryExW` with
  `LOAD_LIBRARY_SEARCH_SYSTEM32`. It would cover these two, but not the next library that someone
  imports.
- **Leaving it as it was.** For the copy that Setup installs it would matter little: whoever can
  put a library into its folder could replace the program as well. But the portable copy is
  usually started from Downloads, where every downloaded file lands, also one that the user never
  opens.
- **`/sdl` and `/Qspectre`.** `/sdl` adds checks at run time and turns some warnings into errors,
  in code that already builds at `/W4` without warnings. `/Qspectre` matters where code of others
  runs in the process and could read its memory, as in a browser, which is not so here. Neither
  was tried.

## Consequences

- On 2026-12-08, on an Intel Core i7-1360P with Windows 11 build 26300, where Windows turned on
  both Control Flow Guard and shadow stacks, the same bench before and after took:
  decoding 80 pictures 580 and 584 ms, drawing 45 photos with captions 544 and 558 ms, and
  drawing the five pictures of a new profile 45.6 and 45.8 ms (the median of nine rounds, in
  three runs each). Control Flow Guard alone cost less than 1%; the shadow stacks cost the rest,
  about 0.3 ms of a photo's 12 ms.
- **A library beside the program is never loaded,** in any build but that of `coverage.ps1`. The
  program must stay one file ([decision 0008](0008-one-statically-linked-program-file.md)).
- The flag covers only what the program imports. A library loaded with `LoadLibraryW` by its
  name alone, or by delay loading, is still looked for beside the program: load it with
  `LoadLibraryExW` and `LOAD_LIBRARY_SEARCH_SYSTEM32`.
- Windows 10 before version 1607 ignores the flag, and shadow stacks need a processor and a
  Windows that have them. Nothing changes there, and the program still starts.
