# 0046. Headers end in .hpp

Accepted, 2026-12. The owner chose it on 2026-12-10, so that analyzers no longer find C in the
project.

## Context

All the code is C++20, but its headers ended in `.h`: 118 files in `src`, `tests` and `tools`, and
`src/app/version.h.in`. Tools that judge a file by its name take `.h` for C. On 2026-12-10,
SonarQube Cloud counted 4,190 lines of the project as C and 23,052 as C++, and GitHub showed
859 bytes of C among the languages of the repository.

## Decision

**A header ends in `.hpp`**, and the template that CMake fills in ends in `.hpp.in`. The files
were renamed in one change, and every `#include`, `CMakeLists.txt` and the documents were changed
with them; nothing else in them changed. `tools/check_repo.py` refuses a `.h` or `.h.in` file in
`src`, `tests` and `tools`, and `AGENTS.md` says so.

## Why not the alternatives

- **Telling the analyzers that `.h` is C++**, with `sonar.c.file.suffixes` and
  `sonar.cpp.file.suffixes` for SonarQube Cloud and `.gitattributes` for GitHub. Every other tool
  would need a setting of its own, and the name of a file would still say C to a person.
- **`.hh` or `.hxx`.** They say C++ just as well, but `.hpp` is the most common, and the editors
  and analyzers that the project uses know it.

## Consequences

- `resource.hpp` and `version.hpp` must hold nothing but `#define` lines and comments. `rc.exe`
  reads only the preprocessor lines of an included `.h` or `.c` file, but all of any other file,
  as a resource script. [lessons.md](../lessons.md#build-and-tools) has the error it gives.
- SonarQube Cloud keeps its issues by the path of a file. The issues of the headers that the owner
  accepted or marked as false positives may come back on the `.hpp` files and need the same answer
  again.
- The history of a header goes on under its new name: `git log --follow`.
- Headers of Windows and of the WebView2 SDK keep their `.h`, such as `<gdiplus.h>`, which
  `render/gdiplus.hpp` includes.
