#!/usr/bin/env python3
"""Formats the C++ sources as .clang-format says, and checks that they are formatted.

The sources are the .cpp and .hpp files in src, tests and tools. Between the comments
`// clang-format off` and `// clang-format on`, what was laid out by hand stays as it is.

clang-format is taken from the path, or else from the newest Visual Studio that has it, with its
component "C++ Clang tools for Windows". CLion and Visual Studio format a file with the same
settings. Versions of clang-format can differ in what they make of the same file: the one that CI
runs decides, see docs/ci.md.

Python's standard library and clang-format are all this needs.

    python tools/format.py              formats the sources that are not formatted
    python tools/format.py --check      changes nothing, and fails if a source is not formatted
    python tools/format.py --self-test  checks the settings and this script, with made-up files
"""

from __future__ import annotations

import argparse
import difflib
import os
import platform
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from itertools import islice
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SETTINGS = ".clang-format"

SOURCE_FOLDERS = ("src", "tests", "tools")
SOURCE_SUFFIXES = (".cpp", ".hpp")
# A package of Linux can have the version in the name of the program: clang-format-18.
NUMBERED_FROM, NUMBERED_TO = 30, 14
# How many lines of what would change in a file --check prints.
SHOWN_LINES = 30


def clang_format() -> str | None:
    """The clang-format of the path, or else that of Visual Studio."""
    names = ["clang-format"]
    names += [f"clang-format-{version}" for version in range(NUMBERED_FROM, NUMBERED_TO - 1, -1)]
    for name in names:
        found = shutil.which(name)
        if found:
            return found
    return clang_format_of_visual_studio()


def clang_format_of_visual_studio() -> str | None:
    """That of the newest Visual Studio that has the component, as tools/msvc_env.ps1 looks."""
    programs = os.environ.get("ProgramFiles(x86)")
    if not programs:
        return None
    vswhere = Path(programs, "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if not vswhere.is_file():
        return None
    studio = subprocess.run(
        [str(vswhere), "-latest", "-products", "*", "-requires",
         "Microsoft.VisualStudio.Component.VC.Llvm.Clang", "-property", "installationPath"],
        check=True, capture_output=True, text=True,
    ).stdout.strip()
    if not studio:
        return None
    processor = "ARM64" if platform.machine().upper() == "ARM64" else "x64"
    tool = Path(studio, "VC", "Tools", "Llvm", processor, "bin", "clang-format.exe")
    return str(tool) if tool.is_file() else None


def version_of(tool: str) -> str:
    return subprocess.run(
        [tool, "--version"], check=True, capture_output=True, text=True,
    ).stdout.strip()


def sources(root: Path) -> list[str]:
    """The C++ files that Git knows, and the new ones that it does not ignore."""
    output = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z", "--",
         *SOURCE_FOLDERS],
        cwd=root, check=True, capture_output=True,
    ).stdout.decode("utf-8")
    return sorted({name for name in output.split("\0")
                   if name.endswith(SOURCE_SUFFIXES) and (root / name).is_file()})


def formatted(tool: str, root: Path, name: str) -> tuple[bytes, bytes]:
    """A file as it is and as clang-format makes it.

    The name tells clang-format the language, and which include is the header of the file itself.
    """
    path = root / name
    before = path.read_bytes()
    result = subprocess.run(
        [tool, f"--style=file:{root / SETTINGS}", f"--assume-filename={path}"],
        input=before, capture_output=True, check=False,
    )
    if result.returncode != 0:
        raise RuntimeError(f"{name}: {result.stderr.decode('utf-8', 'replace').strip()}")
    return before, result.stdout


def unformatted(tool: str, root: Path, names: list[str]) -> dict[str, tuple[bytes, bytes]]:
    """The files that clang-format would change: each as it is and as it would be."""
    with ThreadPoolExecutor() as pool:
        results = list(pool.map(lambda name: formatted(tool, root, name), names))
    return {name: (before, after)
            for name, (before, after) in zip(names, results) if before != after}


def difference(name: str, before: bytes, after: bytes) -> list[str]:
    """The beginning of what would change in a file."""
    lines = difflib.unified_diff(
        before.decode("utf-8", "replace").splitlines(),
        after.decode("utf-8", "replace").splitlines(),
        name, f"{name}, formatted", lineterm="", n=1,
    )
    return list(islice(lines, SHOWN_LINES))


# The made-up files of the self-test: each as it is written, and as it has to come out.
SELF_TEST_FILES = {
    # <windows.h> stays the first of its block, because the headers after it need it, and the
    # others are sorted. The header of the file itself and the other blocks stay where they are.
    "src/ui/sample.cpp": (
        '#include "ui/sample.hpp"\n\n'
        "#include <windows.h>\n#include <shellapi.h>\n#include <commctrl.h>\n\n"
        "#include <string>\n#include <algorithm>\n",
        '#include "ui/sample.hpp"\n\n'
        "#include <windows.h>\n#include <commctrl.h>\n#include <shellapi.h>\n\n"
        "#include <algorithm>\n#include <string>\n",
    ),
    "src/core/sample.hpp": (
        "#pragma once\n\nint  Twice( int value ){return value*2;}\n"
        "class Sample {\npublic:\n  int* value() const {return value_;}\nprivate:\n  int *value_;\n};\n",
        "#pragma once\n\nint Twice(int value) {\n    return value * 2;\n}\n"
        "class Sample {\npublic:\n    int* value() const { return value_; }\n\n"
        "private:\n    int* value_;\n};\n",
    ),
    # What is laid out by hand between the two comments is not touched.
    "tests/test_sample.cpp": (
        "// clang-format off: a table\nconst int kTable[] = {\n    1,   2,\n    30,  40,\n};\n"
        "// clang-format on\n",
        "// clang-format off: a table\nconst int kTable[] = {\n    1,   2,\n    30,  40,\n};\n"
        "// clang-format on\n",
    ),
}


def self_test(tool: str) -> int:
    """The settings give what the code relies on, and the script finds what is not formatted."""
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        shutil.copy(ROOT / SETTINGS, root / SETTINGS)
        for name, (written, _) in SELF_TEST_FILES.items():
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / name).write_bytes(written.encode("utf-8"))
        names = sorted(SELF_TEST_FILES)
        found = unformatted(tool, root, names)
        for name, (_, after) in found.items():
            (root / name).write_bytes(after)
        left = unformatted(tool, root, names)

    failed = False
    for name, (written, expected) in SELF_TEST_FILES.items():
        result = found[name][1].decode("utf-8") if name in found else written
        if result == expected and (name in found) == (written != expected):
            print(f"ok     {name}")
            continue
        failed = True
        print(f"FAIL   {name}")
        for line in difference(name, expected.encode("utf-8"), result.encode("utf-8")):
            print(f"  {line}")
    if left:
        failed = True
        print(f"FAIL   formatted files would change again: {', '.join(sorted(left))}")
    else:
        print("ok     formatted files stay as they are")
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true",
                        help="change nothing, and fail if a source is not formatted")
    parser.add_argument("--self-test", action="store_true",
                        help="check the settings and this script, with made-up files")
    arguments = parser.parse_args()

    tool = clang_format()
    if tool is None:
        print("clang-format was not found, neither in the path nor in Visual Studio")
        return 2
    print(f"{tool}: {version_of(tool)}")
    if arguments.self_test:
        return self_test(tool)

    names = sources(ROOT)
    changes = unformatted(tool, ROOT, names)
    for name, (before, after) in changes.items():
        if arguments.check:
            print(f"not formatted: {name}")
            for line in difference(name, before, after):
                print(f"  {line}")
        else:
            (ROOT / name).write_bytes(after)
            print(f"formatted: {name}")
    if arguments.check:
        print(f"{len(names)} sources, {len(changes)} not formatted")
        return 1 if changes else 0
    print(f"{len(names)} sources, {len(changes)} formatted now")
    return 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.exit(main())
