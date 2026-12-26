#!/usr/bin/env python3
"""Checks the parts of the repository that no compiler looks at.

- links: every relative link in a Markdown file leads to a file, and to a
  heading of it if the link names one.
- layers: the code of a layer includes only the layers below it, and the core
  includes nothing of Windows. What the windows are made of, in src/ui/toolkit,
  includes none of the windows (docs/architecture.md).
- build: every source file is named in CMakeLists.txt. A test that is missing
  there is never run, and nothing else would say so. A header ends in .hpp:
  analyzers take a .h file for C (docs/decisions/0046). A file of unit tests has
  the name of the source of the core that it tests, so that the tests of a
  source are found by its name (tests/README.md).
- notes: every program that CMakeLists.txt builds, but for PolarPins itself, is
  given a note for its icon, and resources/notes has it (docs/decisions/0078).
  A program without one has the plain icon of Windows, and nothing else would
  say so.
- language: the sources and documents are in English. Other alphabets belong in
  the translations, the help and the data of the tests.
- notices: every C++ source begins with the notice of the license. The license
  has additional terms, and each source has to say where they are.
- actions: every action of a workflow is pinned to a commit, with its version
  in a comment. A tag can be moved to other code, and some actions are given
  secrets. Dependabot updates the commit and the comment together.
- package: the manifest of the package for the Microsoft Store names en-US first,
  then one language of Windows for every file of resources/languages, as the
  file names them, and no other. The Store shows these as the languages of the
  program, and nothing else would say that a new language is missing there. It
  also asks for a description in each of them, so packaging/store/listing has a
  file for each, with the parts of the English one and within the limits of the
  Store. The license terms in packaging/store/submission.md have NOTICE.txt in
  them word for word, as buyers read them there and not in the file.
- site: the templates, the pages and the style sheet of the site have nothing
  that its content security policy refuses: a script or a style that is written
  into a page, a frame, a form, a `<base>`, sound, video, a font, or anything
  from elsewhere. `zola serve` sends no policy, so such a page looks right until
  it is published.

Python's standard library is all this needs.

    python tools/check_repo.py              checks the repository
    python tools/check_repo.py --self-test  checks the checks, with made-up files
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from textwrap import dedent

ROOT = Path(__file__).resolve().parent.parent

# From the lowest layer to the highest one.
LAYERS = ("core", "win", "render", "ui", "app")
# What the windows of the ui layer are made of has a folder of its own, and knows none of the
# windows. Of the rest of its layer it includes only these: the texts, and the files that are
# dropped on a window (docs/decisions/0065).
TOOLKIT = "ui/toolkit/"
TOOLKIT_INCLUDES = ("ui/strings.hpp", "ui/clipboard.hpp")
INCLUDE =re.compile(r'^\s*#\s*include\s+(?:"([^"]+)"|<([^>]+)>)', re.MULTILINE)
# Headers of the C++ standard library have no extension. These are all the core may use.
STANDARD_HEADER = re.compile(r"^[a-z_]+$")

SOURCE_FOLDERS = ("src", "tests", "tools")
SOURCE_SUFFIXES = {".cpp", ".hpp", ".inc", ".rc", ".manifest"}
C_HEADER_SUFFIXES = (".h", ".h.in")
# The tests of src/core/photo_list.cpp are in tests/unit/test_photo_list.cpp. Other files of
# the folder, as the headers that several of them share, have other names.
UNIT_TESTS = re.compile(r"tests/unit/test_(\w+)\.cpp")

# A program of the build, and the note that it is given for its icon. A name can have a variable
# in it: the fuzz targets are made in a loop. A comment begins with a hash, so it is not found.
PROGRAM = re.compile(r"^[ \t]*add_executable\(\s*([\w${}]+)", re.MULTILINE)
NOTE = re.compile(r"^[ \t]*polarpins_note\(\s*([\w${}]+)\s+([\w-]+)\s*\)", re.MULTILINE)
# Only the program itself has a photo for its icon.
THE_PROGRAM = "PolarPins"
NOTES = "resources/notes/"

# The letters of the languages of the program that English does not share: Cyrillic ones, the
# signs and the kana of Japanese, Chinese characters, Korean syllables, and the wide forms of
# punctuation. Latin letters with accents say nothing, English has them too.
OTHER_ALPHABETS = re.compile(
    "[" + "".join(f"{chr(first)}-{chr(last)}" for first, last in (
        (0x400, 0x4FF), (0x3000, 0x30FF), (0x3400, 0x9FFF), (0xAC00, 0xD7AF), (0xFF00, 0xFFEF),
    )) + "]")
# Where text in another language belongs: the translations, the help pages of the other
# languages, which are help_ru.htm and the like, the messages of the installer, the texts of the
# page in the Store and the words in its pictures, and the data of tests.
OTHER_LANGUAGES = (
    "resources/languages/",
    "resources/help/help_",
    "packaging/windows/polarpins.iss",
    "packaging/store/listing/",
    "tools/store_shots/captions.toml",
    "tests/",
)
TEXT_SUFFIXES = {
    ".cpp", ".css", ".hpp", ".htm", ".html", ".inc", ".ini", ".iss", ".js", ".json", ".manifest",
    ".md", ".properties", ".ps1", ".py", ".rc", ".scss", ".svg", ".toml", ".txt", ".yaml", ".yml",
}

FENCE = re.compile(r"^(```|~~~).*?^\1[^\n]*$", re.MULTILINE | re.DOTALL)
INLINE_CODE = re.compile(r"`[^`\n]*`")
LINK = re.compile(r"!?\[[^\]]*\]\(\s*<?([^)\s>]+)(?:[>\s][^)]*)?\)")
HTML_LINK = re.compile(r"""<(?:img|a)\b[^>]*?\b(?:src|href)=["']([^"']+)["']""")
OTHER_SCHEME = re.compile(r"^[a-z][a-z0-9+.-]*:", re.IGNORECASE)
HEADING = re.compile(r"^#{1,6}[ \t]+(\S.*)$", re.MULTILINE)

# Section 7 of the license asks for a notice in the source files.
NOTICE = (
    "// Copyright (C) 2026 Vladimir Shylov",
    "// SPDX-License-Identifier: GPL-3.0-only",
    "// NOTICE.txt has the additional permission and terms under section 7.",
    "",
)
NOTICE_SUFFIXES = (".cpp", ".hpp", ".hpp.in", ".inc", ".rc")

USES = re.compile(r"^[ \t-]*uses:[ \t]*(\S+)(.*)", re.MULTILINE)
COMMIT = re.compile(r"^[0-9a-f]{40}$")

PACKAGE_MANIFEST = "packaging/windows/AppxManifest.xml"
PACKAGE_LANGUAGE = re.compile(r'<Resource\s+Language="([^"]*)"\s*/>')
# The language of the texts in the program itself, which has no file.
BUILT_IN_LANGUAGE = "en-US"
LANGUAGE_FILE = re.compile(r"resources/languages/[^/]+\.ini")
# The languages of Windows that a language file is for, in its section [Main].
LOCALES = re.compile(r"^Locale=(.*)$", re.MULTILINE)
# The texts of the page in the Store, a file for each language of the package. The limits are
# those of Partner Center: how many lines a part has at most, and how many characters a line.
LISTINGS = "packaging/store/listing/"
SUBMISSION = "packaging/store/submission.md"
LICENSE_TERMS = "NOTICE.txt"
LISTING_MARK = re.compile(r"^(?:- |\d+\. )")
LISTING_LIMITS = {
    "Short description": (1, 270),
    "Description": (None, 10000),
    "Features": (20, 200),
    "Search terms": (7, 30),
    "Screenshot captions": (10, 200),
}
LISTED_ADDRESS = re.compile(r"https?:|\bwww\.|\w\.com\b")

SITE_SOURCES = ("site/templates/", "site/content/", "site/sass/")
SASS_SUFFIX = ".scss"
# The policy of the site, in infra/website.cfn.yaml, allows a page only the style sheets, the
# pictures and the scripts of the site itself. These lists have to follow it.
REFUSED = ("style", "iframe", "object", "embed", "form", "base", "audio", "video")
# A script is a file of the site, which the page names. The policy refuses one that is written
# into the page, as it refuses an attribute such as `onclick`.
WRITTEN_SCRIPT = "the site allows no script that is written into a page"
LOADING = ("src", "srcset", "poster")
ELSEWHERE = ("http:", "https:", "//", "data:")
# What a browser does not read as a part of the page: Tera's comments, statements and
# expressions, and the comments of HTML.
TERA = re.compile(r"\{#.*?#\}|\{%.*?%\}|\{\{.*?\}\}|<!--.*?-->", re.DOTALL)
# A value in quotes can have ">" and blanks in it.
IN_QUOTES = r""""[^"]*"|'[^']*'"""
# A tag, from its "<" and a letter to its ">". The names in it are that of the element and then
# those of its attributes.
TAG = re.compile(rf"""<([a-z](?:{IN_QUOTES}|[^>"'])*)>""", re.IGNORECASE)
NAME = re.compile(rf"""([^\s"'<>/=]+)(?:\s*=\s*({IN_QUOTES}|[^\s"'<>]+))?""")
# An address ends at a blank or a comma: `srcset` has several, and a picture that is written
# into the page as `data:` shows what it is before its first comma.
ADDRESS = re.compile(r"""[^\s,"']+""")
MARKDOWN_IMAGE = re.compile(r"!\[[^\]]*\]\(\s*<?([^)\s>,]+)")
# A string and an address without quotes are kept: "//" in them does not begin a comment.
SASS_STRING = r""""(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'"""
SASS_COMMENT = re.compile(
    rf"""({SASS_STRING}|url\(\s*[^\s"')][^)\n]*)|/\*.*?\*/|//[^\n]*""", re.DOTALL | re.IGNORECASE
)
STYLE_URL = re.compile(r"""url\(\s*["']?([^"')\s,]*)""", re.IGNORECASE)
STYLE_IMPORT = re.compile(r"@import\b[^;{}]*", re.IGNORECASE)
IMPORTED = re.compile(r"""["']([^"'\n]*)["']""")
FONT_FACE = re.compile(r"@font-face\s*\{[^}]*\}", re.IGNORECASE)


def repository_files(root: Path) -> list[str]:
    """The tracked files and the new ones that are not ignored."""
    output = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"],
        cwd=root, check=True, capture_output=True,
    ).stdout.decode("utf-8")
    return sorted({name for name in output.split("\0") if name and (root / name).is_file()})


def read(root: Path, name: str) -> str:
    return (root / name).read_text(encoding="utf-8-sig")


def line_of(text: str, position: int) -> int:
    return text.count("\n", 0, position) + 1


def blank(match: re.Match[str]) -> str:
    """Blanks in place of a piece of a text, so that the line numbers stay."""
    return re.sub(r"[^\n]", " ", match.group())


def anchors(markdown: str) -> set[str]:
    """The anchors GitHub gives to the headings."""
    found: set[str] = set()
    for line in HEADING.findall(FENCE.sub("", markdown)):
        heading = line.rstrip().rstrip("#")  # without the closing hashes
        text = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading).replace("`", "").replace("*", "")
        slug = re.sub(r"[^\w\- ]", "", text.strip().lower()).replace(" ", "-")
        unique, number = slug, 0
        while unique in found:
            number += 1
            unique = f"{slug}-{number}"
        found.add(unique)
    return found


def link_targets(text: str) -> list[tuple[int, str]]:
    """Where each link of a Markdown text is, with its target, for the links within the
    repository."""
    targets = [(m.start(), m.group(1)) for m in LINK.finditer(text)]
    targets += [(m.start(), m.group(1)) for m in HTML_LINK.finditer(text)]
    return [(position, target) for position, target in targets if not OTHER_SCHEME.match(target)]


def missing_target(root: Path, name: str, target: str) -> str | None:
    """What is missing that a link of the file leads to, if anything."""
    path, _, anchor = target.partition("#")
    file = (root / name).parent / path if path else root / name
    if not file.exists():
        return f"there is no {target}"
    if not anchor or file.suffix != ".md":
        return None
    if anchor not in anchors(file.read_text(encoding="utf-8-sig")):
        return f"there is no heading for {target}"
    return None


def check_links(root: Path, files: list[str]) -> list[str]:
    problems = []
    for name in files:
        # The pages of the site have their own links, which Zola checks.
        if not name.endswith(".md") or name.startswith("site/"):
            continue
        text = INLINE_CODE.sub(blank, FENCE.sub(blank, read(root, name)))
        for position, target in link_targets(text):
            missing = missing_target(root, name, target)
            if missing:
                problems.append(f"{name}:{line_of(text, position)}: {missing}")
    return problems


def include_problem(layer: str, own: str | None, system: str | None) -> str | None:
    """Why a file of the layer cannot include the header, if it cannot. A header is either one
    of the program's own, in quotes, or one of the system, in angle brackets."""
    if layer == "core" and system and not STANDARD_HEADER.match(system):
        return f"the core cannot include <{system}>"
    included = own.split("/")[0] if own and "/" in own else None
    if included in LAYERS and LAYERS.index(included) > LAYERS.index(layer):
        return f"{layer} cannot include {own}"
    return None


def toolkit_problem(name: str, own: str | None) -> str | None:
    """Why the file cannot include the header of the program, if that is because the file is
    one of the toolkit and the header is not."""
    if not name.startswith("src/" + TOOLKIT) or not own or not own.startswith("ui/"):
        return None
    if own.startswith(TOOLKIT) or own in TOOLKIT_INCLUDES:
        return None
    return f"the toolkit cannot include {own}"


def check_layers(root: Path, files: list[str]) -> list[str]:
    problems = []
    for name in files:
        parts = name.split("/")
        if parts[0] != "src" or len(parts) < 3 or Path(name).suffix not in {".cpp", ".hpp"}:
            continue
        layer = parts[1]
        if layer not in LAYERS:
            problems.append(f"{name}: {layer} is not one of the layers")
            continue
        text = read(root, name)
        for match in INCLUDE.finditer(text):
            problem = (include_problem(layer, *match.groups())
                       or toolkit_problem(name, match[1]))
            if problem:
                problems.append(f"{name}:{line_of(text, match.start())}: {problem}")
    return problems


def check_build(root: Path, files: list[str]) -> list[str]:
    build = read(root, "CMakeLists.txt")
    named = set(re.findall(r"[\w./-]+", build))
    core = {Path(name).stem for name in files if name.startswith("src/core/")}
    problems = []
    for name in files:
        if not name.startswith(tuple(f"{folder}/" for folder in SOURCE_FOLDERS)):
            continue
        if Path(name).suffix in SOURCE_SUFFIXES and name not in named:
            problems.append(f"{name}: not in CMakeLists.txt")
        if name.endswith(C_HEADER_SUFFIXES):
            problems.append(f"{name}: a header ends in .hpp")
        tests = UNIT_TESTS.fullmatch(name)
        if tests and tests[1] not in core:
            problems.append(f"{name}: src/core has no {tests[1]}.cpp or {tests[1]}.hpp")
    return problems


def check_notes(root: Path, files: list[str]) -> list[str]:
    build = read(root, "CMakeLists.txt")
    notes = {match[1]: match for match in NOTE.finditer(build)}
    problems = []
    for match in PROGRAM.finditer(build):
        if match[1] != THE_PROGRAM and match[1] not in notes:
            where = f"CMakeLists.txt:{line_of(build, match.start(1))}"
            problems.append(f"{where}: {match[1]} has no note for its icon")
    for match in notes.values():
        icon = f"{NOTES}{match[2]}.ico"
        if icon not in files:
            problems.append(f"CMakeLists.txt:{line_of(build, match.start(2))}: there is no {icon}")
    return problems


def check_language(root: Path, files: list[str]) -> list[str]:
    problems = []
    for name in files:
        if Path(name).suffix not in TEXT_SUFFIXES or name.startswith(OTHER_LANGUAGES):
            continue
        text = read(root, name)
        match = OTHER_ALPHABETS.search(text)
        if match:
            problems.append(f"{name}:{line_of(text, match.start())}: not in English")
    return problems


def check_notices(root: Path, files: list[str]) -> list[str]:
    start = "\n".join(NOTICE) + "\n"
    return [
        f"{name}: does not begin with the notice of the license"
        for name in files
        if name.endswith(NOTICE_SUFFIXES) and not read(root, name).startswith(start)
    ]


def check_actions(root: Path, files: list[str]) -> list[str]:
    problems = []
    for name in files:
        if not name.startswith(".github/workflows/"):
            continue
        text = read(root, name)
        for match in USES.finditer(text):
            reference, rest = match.groups()
            if reference.startswith("./"):
                continue  # a part of this repository
            where = f"{name}:{line_of(text, match.start(1))}"
            commit = reference.rpartition("@")[2]
            if not COMMIT.match(commit):
                problems.append(f"{where}: {reference} is not pinned to a commit")
            elif not re.search(r"#\s*v\d", rest):
                problems.append(f"{where}: {reference} has no version in a comment")
    return problems


def check_package(root: Path, files: list[str]) -> list[str]:
    if PACKAGE_MANIFEST not in files:
        return []
    named = PACKAGE_LANGUAGE.findall(read(root, PACKAGE_MANIFEST))
    problems = []
    if named[:1] != [BUILT_IN_LANGUAGE]:
        problems.append(f"{PACKAGE_MANIFEST}: its first language is not {BUILT_IN_LANGUAGE}")
    # Windows does not tell capital letters from small ones in the name of a language.
    without_file = {tag.lower(): tag for tag in named[1:]}
    for name in files:
        if not LANGUAGE_FILE.fullmatch(name):
            continue
        locales = LOCALES.search(read(root, name))
        mine = [tag.strip().lower() for tag in locales.group(1).split(",")] if locales else []
        if not any(without_file.pop(tag, None) for tag in mine):
            problems.append(f"{PACKAGE_MANIFEST}: names no language of {name}")
    problems += [f"{PACKAGE_MANIFEST}: {tag} is the language of no file of resources/languages"
                 for tag in without_file.values()]
    if {SUBMISSION, LICENSE_TERMS} <= set(files) and \
            read(root, LICENSE_TERMS).strip() not in read(root, SUBMISSION):
        problems.append(f"{SUBMISSION}: its license terms do not have the text of {LICENSE_TERMS}")
    return problems + check_listings(root, files, named)


def listing_parts(text: str) -> dict[str, list[str]]:
    """The lines of each part, without the marks of lists and without empty lines."""
    parts: dict[str, list[str]] = {}
    lines: list[str] = []
    for line in text.splitlines():
        if line.startswith("## "):
            lines = parts.setdefault(line[3:], [])
        elif line.strip():
            lines.append(LISTING_MARK.sub("", line))
    return parts


def listing_problems(parts: dict[str, list[str]], first: str,
                     expected: dict[str, list[str]]) -> list[str]:
    problems = []
    for part, (most, longest) in LISTING_LIMITS.items():
        lines = parts.get(part, [])
        if not lines or len(lines) != len(expected.get(part, lines)):
            problems.append(f"{part} has {len(lines)} lines, not those of {first}")
        if most and len(lines) > most:
            problems.append(f"{part} has more than {most} lines")
        # The description is one text, and each line of the others is a text of its own.
        texts = lines if most else ["\n".join(lines)]
        if any(len(text) > longest for text in texts):
            problems.append(f"{part} has more than {longest} characters")
    if LISTED_ADDRESS.search("\n".join(parts.get("Description", []))):
        problems.append("the Store wants no address of a site in Description")
    return problems


def check_listings(root: Path, files: list[str], languages: list[str]) -> list[str]:
    wanted = [f"{LISTINGS}{tag}.md" for tag in languages]
    present = {name: listing_parts(read(root, name)) for name in files if name.startswith(LISTINGS)}
    problems = [f"there is no {name}" for name in wanted if name not in present]
    for name, parts in present.items():
        if name in wanted:
            problems += [f"{name}: {problem}" for problem in
                         listing_problems(parts, wanted[0], present.get(wanted[0], {}))]
        else:
            problems.append(f"{name}: the package does not name this language")
    return problems


def without_tera(match: re.Match[str]) -> str:
    """Blanks for a comment or a statement. An expression stays as dots in its braces: what it
    becomes is known only to Zola, so an address that begins with one is not judged."""
    piece = match.group()
    if not piece.startswith("{{"):
        return blank(match)
    return "{{" + re.sub(r"[^\n]", ".", piece[2:-2]) + "}}"


def loads(element: str, key: str) -> bool:
    """Whether a browser loads what the attribute names. A link is only followed by a reader."""
    return key in LOADING or (key in ("href", "xlink:href") and element not in ("a", "area"))


def elsewhere(shown: str, text: str, addresses: list[tuple[int, int]]) -> list[tuple[int, str]]:
    """Those of the addresses that are not files of the site, as the file shows them."""
    return [
        (start, f"the site loads only its own files, not {shown[start:end]}")
        for start, end in dict(addresses).items()  # `@import url("...")` is found twice
        if text[start:end].lower().startswith(ELSEWHERE)
    ]


def written_script(element: str, attributes: list[re.Match[str]]) -> bool:
    """Whether the tag is a script that names no file: then the page itself has the script."""
    return element == "script" and not any(
        one.group(1).lower() == "src" and one.group(2) for one in attributes)


def refused_in_page(shown: str, markdown: bool) -> list[tuple[int, str]]:
    """What a template or a page has that the site does not allow, and where."""
    text = INLINE_CODE.sub(blank, FENCE.sub(blank, shown)) if markdown else shown
    text = TERA.sub(without_tera, text)
    found, addresses = [], []
    for tag in TAG.finditer(text):
        names = NAME.finditer(text, *tag.span(1))
        element = next(names).group(1).lower()
        attributes = list(names)
        if element in REFUSED:
            found.append((tag.start(), f"the site allows no <{element}>"))
        elif written_script(element, attributes):
            found.append((tag.start(), WRITTEN_SCRIPT))
        for attribute in attributes:
            key = attribute.group(1).lower()
            if key == "style" or re.fullmatch(r"on[a-z]+", key):
                found.append((attribute.start(), f"the site allows no {key} attribute"))
            elif attribute.group(2) and loads(element, key):
                addresses += [one.span() for one in ADDRESS.finditer(text, *attribute.span(2))]
    if markdown:
        addresses += [image.span(1) for image in MARKDOWN_IMAGE.finditer(text)]
    return found + elsewhere(shown, text, addresses)


def refused_in_style_sheet(shown: str) -> list[tuple[int, str]]:
    """The same for a style sheet."""
    text = SASS_COMMENT.sub(lambda match: match.group(1) or blank(match), shown)
    addresses = [url.span(1) for url in STYLE_URL.finditer(text)]
    for statement in STYLE_IMPORT.finditer(text):
        addresses += [name.span(1) for name in IMPORTED.finditer(text, *statement.span())]
    # Fonts are not pictures: the policy refuses them from the site itself, too.
    fonts = [
        (url.start(), "the site allows no font files, not even its own")
        for face in FONT_FACE.finditer(text)
        for url in STYLE_URL.finditer(text, *face.span())
    ]
    return fonts + elsewhere(shown, text, addresses)


def check_site(root: Path, files: list[str]) -> list[str]:
    problems = []
    for name in files:
        if not name.startswith(SITE_SOURCES) or not name.endswith((".html", ".md", SASS_SUFFIX)):
            continue
        text = read(root, name)
        if name.endswith(SASS_SUFFIX):
            found = refused_in_style_sheet(text)
        else:
            found = refused_in_page(text, markdown=name.endswith(".md"))
        problems += [f"{name}:{line_of(text, where)}: {what}" for where, what in sorted(found)]
    return problems


CHECKS = {
    "links": check_links,
    "layers": check_layers,
    "build": check_build,
    "notes": check_notes,
    "language": check_language,
    "notices": check_notices,
    "actions": check_actions,
    "package": check_package,
    "site": check_site,
}


def run(root: Path, files: list[str]) -> dict[str, list[str]]:
    return {name: check(root, files) for name, check in CHECKS.items()}


def self_test() -> int:
    """Every check has to find its planted mistakes and nothing else."""
    pinned = "uses: actions/checkout@" + "a" * 40
    header = "#pragma once\n"
    russian = chr(0x41F) + chr(0x440)
    # One sign of each of the other alphabets, after a word with an accent, which is fine.
    others = {"kana": chr(0x30D8), "chinese": chr(0x7B80), "korean": chr(0xD55C),
              "wide": chr(0xFF1A)}
    listing = ("# Polar Pins\n\n## Short description\n\nPhotos.\n\n## Description\n\n{text}\n\n"
               "## Features\n\n- One\n- Two\n\n## Search terms\n\n- {term}\n\n"
               "## Screenshot captions\n\n1. One\n")
    files = {
        "README.md": "# Title\n\n## Part `one`: *done*\n\n[a](docs/a.md) [b](docs/a.md#the-end)"
                     " [c](#part-one-done) [d](https://example.com/x)\n"
                     "```\n[in code](nowhere.md)\n```\n`[also](nowhere.md)`\n"
                     "<img src=\"missing.png\" alt=\"\">\n",
        "docs/a.md": "# A\n\n## The end\n\n## The end\n\n[up](../README.md#nothing)"
                     " [again](#the-end-1) [lost](b.md)\n",
        # In the files of the site, each mistake stands beside something alike that is fine.
        "site/content/page.md": dedent("""\
            [zola](@/other.md) [out](https://example.com/) ![own](photo.jpg)
            ![theirs](https://example.com/photo.jpg) `<script>` {{ video(poster="<embed>") }}
            ```
            <iframe src="https://example.com/"></iframe>
            ```
            <img src="photo.jpg" style="width: 9em">
            """),
        "site/templates/index.html": dedent("""\
            {# No <script>, and no style="left: 0". #}<!-- <iframe src="//example.com/"> -->
            {% for part in text | split(pat="<form>") %}{% endfor %}<area href="//example.com/">
            <link rel="icon" href="{{ cached(url='https://example.com/icon.svg') }}">
            <a href="https://example.com/" title="1 > 0, style='x' onclick=y" data-style="x">out</a>
            <img src="{{ one.url }}?h={{ h }}" srcset="{{ two.url }} 1.5x, //example.com/a.png 2x"
              {%- if a > b %} STYLE="top: 0"{% endif %} alt="">
            <svg stroke-width="2"><use href="#a"/><image xlink:href="//example.com/b.png"/></svg>
            <button class="on" title="on > off" onclick="go()">Go</button>
            <Script src="{{ x }}" defer></Script><script>go()</script><style>p { margin: 0 }</style>
            <iframe src=http://example.com/></iframe><object></object><embed><form></form>
            <audio></audio><video poster='data:image/png;base64,AA'></video><base href="/">
            <link rel="stylesheet" href="https://example.com/{{ name }}.css">
            <script src="clock.js"></script><script src="//example.com/a.js"></script><script src>
            """),
        "site/sass/style.scss": dedent("""\
            // No @import "https://example.com/a.css" and no url(data:image/png;base64,AA) here.
            /* Nor url(//example.com/a.png). */
            @use "sass:math";
            @import "parts", "https://example.com/b.css";
            @import url("//example.com/c.css");
            @font-face { font-family: "A"; src: local("A"), url("fonts/a.woff2"); }
            .a { content: "//"; background: url(images/a.svg), url( 'DATA:image/png;base64,AA' ); }
            .b { background: url(http://example.com/d.png); clip-path: url(#clip); } // url(//c.d)
            """),
        "src/core/good.cpp": '#include "core/good.hpp"\n#include <vector>\n',
        "src/core/good.hpp": header,
        "src/core/bad.cpp": "#include <vector>\n#include <windows.h>\n",
        "src/app/no_notice.rc": NOTICE[0] + "\n",
        "src/app/no_notice.hpp.in": header,
        "src/render/bad.cpp": '#include "core/good.hpp"\n#include "ui/window.hpp"\n',
        "src/app/good.cpp": '#include "ui/window.hpp"\n#include "resource.hpp"\n',
        "src/ui/window.hpp": header,
        "src/ui/strings.hpp": header,
        "src/ui/toolkit/button.hpp": header,
        "src/ui/toolkit/good.cpp": '#include "ui/toolkit/button.hpp"\n#include "ui/strings.hpp"\n'
                                   '#include "render/good.hpp"\n',
        "src/ui/toolkit/bad.cpp": '#include "ui/toolkit/button.hpp"\n#include "ui/window.hpp"\n'
                                  '#include "app/good.hpp"\n',
        "src/ui/good.cpp": '#include "ui/toolkit/button.hpp"\n#include "ui/window.hpp"\n',
        "src/ui/old.h": header,
        "src/app/old.h.in": header,
        "src/extra/new.cpp": "\n",
        "tests/test_forgotten.cpp": f"// {russian}\n",
        "tests/unit/test_good.cpp": "\n",
        "tests/unit/test_lost.cpp": "\n",
        "tests/unit/good_data.hpp": header,
        "tools/note.py": f"# {russian}\n",
        "resources/languages/russian.ini": f"[Main]\nLocale=ru-RU, ru\n[Strings]\nA={russian}\n",
        "resources/languages/japanese.ini": f"[Strings]\nA={others['kana']}\n",
        # Russian is named, in other letters than its file has. Japanese is not.
        PACKAGE_MANIFEST: '<Resources>\n  <Resource Language="en-GB"/>\n'
                          '  <Resource Language="RU"/>\n  <Resource Language="de"/>\n'
                          '</Resources>\n',
        LISTINGS + "en-GB.md": listing.format(text="Photos.\n\nMore.", term="photo"),
        # A line less than in English, a term that is too long, and an address.
        LISTINGS + "de.md": listing.format(text="Mehr: https://example.com", term="F" * 31),
        LISTINGS + "fr.md": listing.format(text="Photos.\n\nPlus.", term="photo"),
        LICENSE_TERMS: "The name of the author stays.\n",
        SUBMISSION: "The name of the author may go.\n",
        "docs/accents.md": f"A caf{chr(0xE9)} in M{chr(0xFC)}nchen.\n",
        "CMakeLists.txt": "src/core/good.cpp src/core/good.hpp src/core/bad.cpp src/render/bad.cpp"
                          " src/app/good.cpp src/ui/window.hpp src/ui/old.h src/extra/new.cpp"
                          " src/ui/strings.hpp src/ui/toolkit/button.hpp src/ui/toolkit/good.cpp"
                          " src/ui/toolkit/bad.cpp src/ui/good.cpp"
                          " src/app/no_notice.rc tests/unit/test_good.cpp"
                          " tests/unit/test_lost.cpp tests/unit/good_data.hpp\n"
                          # The program needs no note and the tests have theirs. The tool has
                          # none, and the one of the fuzz targets is not there.
                          "add_executable(PolarPins WIN32 src/app/good.cpp)\n"
                          "add_executable(polarpins_tests\n    tests/unit/test_good.cpp)\n"
                          "polarpins_note(polarpins_tests unit-tests)\n"
                          "# add_executable(polarpins_old src/app/good.cpp)\n"
                          "add_executable(polarpins_tool EXCLUDE_FROM_ALL src/app/good.cpp)\n"
                          "    add_executable(polarpins_${name} ${source})\n"
                          "    polarpins_note(polarpins_${name} fuzz-targets)\n",
        NOTES + "unit-tests.ico": "",
        ".github/workflows/ci.yml": f"steps:\n  - {pinned}  # v7.0.1\n  - {pinned}\n"
                                    "  - uses: actions/cache@v5\n  - uses: ./.github/local\n",
    }
    for alphabet, sign in others.items():
        files[f"tools/{alphabet}.py"] = f"# Caf{chr(0xE9)}\n# {sign}\n"
    for name in files:
        if name.endswith(NOTICE_SUFFIXES) and "no_notice" not in name:
            files[name] = "\n".join(NOTICE) + "\n" + files[name]
    own = "the site loads only its own files, not"
    german = f"{LISTINGS}de.md"
    expected = {
        "links": {"README.md:10: there is no missing.png",
                  "docs/a.md:7: there is no heading for ../README.md#nothing",
                  "docs/a.md:7: there is no b.md"},
        "layers": {"src/core/bad.cpp:6: the core cannot include <windows.h>",
                   "src/render/bad.cpp:6: render cannot include ui/window.hpp",
                   "src/ui/toolkit/bad.cpp:6: the toolkit cannot include ui/window.hpp",
                   "src/ui/toolkit/bad.cpp:7: ui cannot include app/good.hpp",
                   "src/extra/new.cpp: extra is not one of the layers"},
        "build": {"tests/test_forgotten.cpp: not in CMakeLists.txt",
                  "tests/unit/test_lost.cpp: src/core has no lost.cpp or lost.hpp",
                  "src/ui/old.h: a header ends in .hpp",
                  "src/app/old.h.in: a header ends in .hpp"},
        "notes": {"CMakeLists.txt:7: polarpins_tool has no note for its icon",
                  f"CMakeLists.txt:9: there is no {NOTES}fuzz-targets.ico"},
        "language": {"tools/note.py:1: not in English"} |
                    {f"tools/{alphabet}.py:2: not in English" for alphabet in others},
        "notices": {"src/app/no_notice.hpp.in: does not begin with the notice of the license",
                    "src/app/no_notice.rc: does not begin with the notice of the license"},
        "actions": {f".github/workflows/ci.yml:3: {pinned[6:]} has no version in a comment",
                    ".github/workflows/ci.yml:4: actions/cache@v5 is not pinned to a commit"},
        "package": {f"{PACKAGE_MANIFEST}: its first language is not en-US",
                    f"{PACKAGE_MANIFEST}: names no language of resources/languages/japanese.ini",
                    f"{PACKAGE_MANIFEST}: de is the language of no file of resources/languages",
                    f"{SUBMISSION}: its license terms do not have the text of {LICENSE_TERMS}",
                    f"there is no {LISTINGS}RU.md",
                    f"{LISTINGS}fr.md: the package does not name this language",
                    f"{german}: Description has 1 lines, not those of {LISTINGS}en-GB.md",
                    f"{german}: Search terms has more than 30 characters",
                    f"{german}: the Store wants no address of a site in Description"},
        "site": {f"site/content/page.md:2: {own} https://example.com/photo.jpg",
                 "site/content/page.md:6: the site allows no style attribute",
                 f"site/templates/index.html:5: {own} //example.com/a.png",
                 "site/templates/index.html:6: the site allows no style attribute",
                 f"site/templates/index.html:7: {own} //example.com/b.png",
                 "site/templates/index.html:8: the site allows no onclick attribute",
                 f"site/templates/index.html:9: {WRITTEN_SCRIPT}",
                 "site/templates/index.html:9: the site allows no <style>",
                 "site/templates/index.html:10: the site allows no <iframe>",
                 f"site/templates/index.html:10: {own} http://example.com/",
                 "site/templates/index.html:10: the site allows no <object>",
                 "site/templates/index.html:10: the site allows no <embed>",
                 "site/templates/index.html:10: the site allows no <form>",
                 "site/templates/index.html:11: the site allows no <audio>",
                 "site/templates/index.html:11: the site allows no <video>",
                 f"site/templates/index.html:11: {own} data:image/png;base64",
                 "site/templates/index.html:11: the site allows no <base>",
                 f"site/templates/index.html:12: {own} " + "https://example.com/{{ name }}.css",
                 f"site/templates/index.html:13: {own} //example.com/a.js",
                 f"site/templates/index.html:13: {WRITTEN_SCRIPT}",
                 f"site/sass/style.scss:4: {own} https://example.com/b.css",
                 f"site/sass/style.scss:5: {own} //example.com/c.css",
                 "site/sass/style.scss:6: the site allows no font files, not even its own",
                 f"site/sass/style.scss:7: {own} DATA:image/png;base64",
                 f"site/sass/style.scss:8: {own} http://example.com/d.png"},
    }
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        for name, text in files.items():
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / name).write_text(text, encoding="utf-8")
        found = run(root, sorted(files))
    failed = False
    for name, problems in found.items():
        if set(problems) == expected[name] and len(problems) == len(expected[name]):
            print(f"ok     {name}")
            continue
        failed = True
        print(f"FAIL   {name}")
        for problem in sorted(set(problems) - expected[name]):
            print(f"  unexpected: {problem}")
        for problem in sorted(expected[name] - set(problems)):
            print(f"  not found:  {problem}")
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--self-test", action="store_true", help="check the checks themselves")
    if parser.parse_args().self_test:
        return self_test()
    found = run(ROOT, repository_files(ROOT))
    for name, problems in found.items():
        print(f"{name}: {f'{len(problems)} problem(s)' if problems else 'ok'}")
        for problem in problems:
            print(f"  {problem}")
    return 1 if any(found.values()) else 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.exit(main())
