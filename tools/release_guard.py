#!/usr/bin/env python3
"""Checks a release tag before anything is built, and writes the release notes.

The release workflow trusts nothing but this. A release is refused if

1. the tag is not vX.Y.Z, or vX.Y.Z-suffix for a rehearsal;
2. X.Y.Z is not the version in CMakeLists.txt, which the program, its file and
   its installer take theirs from;
3. CHANGELOG.md has nothing under "## [X.Y.Z]". Only a rehearsal may use
   "## [Unreleased]" instead.

The notes go to notes.md in the current folder, which git ignores. Under GitHub
Actions the version and whether this is a rehearsal become outputs of the step.

    python tools/release_guard.py --tag v1.2.3
    python tools/release_guard.py --self-test
"""

from __future__ import annotations

import argparse
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TAG = re.compile(r"v(\d+\.\d+\.\d+)(?:-([0-9A-Za-z][0-9A-Za-z.]*))?")
VERSION = re.compile(r"^project\(PolarPins\s+VERSION\s+(\d+\.\d+\.\d+)\s", re.MULTILINE)
NOTES = "notes.md"


class Refused(Exception):
    """Why there cannot be a release, for the log of the workflow."""


def parse_tag(tag: str) -> tuple[str, bool]:
    """The version of the tag, and whether it is a rehearsal."""
    match = TAG.fullmatch(tag)
    if not match:
        raise Refused(f"the tag {tag!r} is neither vX.Y.Z nor vX.Y.Z-suffix")
    return match.group(1), match.group(2) is not None


def project_version(cmake: str) -> str:
    match = VERSION.search(cmake)
    if not match:
        raise Refused("CMakeLists.txt has no project(PolarPins VERSION X.Y.Z ...)")
    return match.group(1)


def section(changelog: str, name: str) -> str:
    """The text under "## [name]", up to the next version or the links at the end."""
    match = re.search(rf"^## \[{re.escape(name)}\][^\n]*\n(.*?)(?=^## \[|^\[[^\]]+\]: |\Z)",
                      changelog, re.MULTILINE | re.DOTALL)
    return match.group(1).strip() if match else ""


def release_notes(changelog: str, version: str, rehearsal: bool) -> str:
    notes = section(changelog, version)
    if not notes and rehearsal:
        notes = section(changelog, "Unreleased")
        if notes:
            notes = f"> A rehearsal of {version}, with what is not released yet.\n\n{notes}"
    if not notes:
        raise Refused(f'CHANGELOG.md has nothing under "## [{version}]"')
    return notes + "\n"


def run(tag: str) -> None:
    version, rehearsal = parse_tag(tag)
    project = project_version((ROOT / "CMakeLists.txt").read_text(encoding="utf-8"))
    if version != project:
        raise Refused(f"the tag is of {version}, but CMakeLists.txt says {project}")
    notes = release_notes((ROOT / "CHANGELOG.md").read_text(encoding="utf-8"), version, rehearsal)
    Path(NOTES).write_text(notes, encoding="utf-8")
    outputs = f"version={version}\nrehearsal={str(rehearsal).lower()}\n"
    print(outputs, end="")
    if output_file := os.environ.get("GITHUB_OUTPUT"):
        with open(output_file, "a", encoding="utf-8") as file:
            file.write(outputs)


def self_test() -> int:
    cmake = "cmake_minimum_required(VERSION 3.25)\nproject(PolarPins VERSION 1.2.3 LANGUAGES CXX)\n"
    changelog = ("# Changelog\n\n## [Unreleased]\n\n- Next.\n\n## [1.2.3] - 2027-01-02\n\n"
                 "### Added\n\n- A thing.\n\n## [1.2.2] - 2027-01-01\n\n## [1.2.1] - 2026-12-31\n\n"
                 "- The first.\n\n[1.2.3]: https://example.com\n")
    failed = False

    def check(name: str, passed: bool) -> None:
        nonlocal failed
        failed = failed or not passed
        print(f"{'ok    ' if passed else 'FAIL  '} {name}")

    def refuses(name: str, action) -> None:
        try:
            action()
        except Refused:
            check(name, True)
        else:
            check(name, False)

    check("a release tag", parse_tag("v1.2.3") == ("1.2.3", False))
    check("a rehearsal tag", parse_tag("v1.2.3-rc.1") == ("1.2.3", True))
    for tag in ("1.2.3", "v1.2", "v1.2.3-", "v1.2.3 ", "v1.2.3\n", "v1.2.3-a b"):
        refuses(f"the tag {tag!r} is refused", lambda tag=tag: parse_tag(tag))
    check("the version of the project", project_version(cmake) == "1.2.3")
    refuses("a project without a version is refused", lambda: project_version("project(PolarPins)"))
    check("the notes of a version", release_notes(changelog, "1.2.3", False)
          == "### Added\n\n- A thing.\n")
    check("notes end before the links", release_notes(changelog, "1.2.1", False) == "- The first.\n")
    refuses("a version without notes is refused", lambda: release_notes(changelog, "1.2.2", False))
    refuses("a missing version is refused", lambda: release_notes(changelog, "9.9.9", False))
    rehearsal = release_notes(changelog, "9.9.9", True)
    check("a rehearsal may use what is not released", "- Next." in rehearsal
          and rehearsal.startswith("> A rehearsal of 9.9.9"))
    refuses("a rehearsal needs some notes", lambda: release_notes("# Changelog\n", "1.2.3", True))
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--tag")
    group.add_argument("--self-test", action="store_true")
    arguments = parser.parse_args()
    if arguments.self_test:
        return self_test()
    try:
        run(arguments.tag)
    except Refused as reason:
        print(f"No release: {reason}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
