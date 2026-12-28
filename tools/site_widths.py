#!/usr/bin/env python3
"""Measures the pages of the site at many window widths, in a browser without a window.

A page can be right at the widths at which it was looked at and wrong between them. In windows
993 to about 1120 px wide, the names in the drawing of the three layers once lay over the words
beside it. So this builds the site in both of its states, before a release and after one, opens
every page in Chrome or Edge at about 27 widths from 320 to 1920 px, among them both sides of
every `@media` rule of the style sheet, and reports

- two texts that lie over each other,
- a text that ends outside the window,
- a picture that has to be seen whole and is cut off by its box,
- a sentence in a column so narrow that a line holds a word or two,
- a page that is wider than its window,
- a page that shows no text, or asks for a file that is not there.

It does so twice: with the letters that a browser comes with, 16 px high, and with the largest
that Chrome and Edge let a reader choose in their settings, 24 px. A page in `rem` grows with
them, and what is in pixels or in parts of the window does not.

site_widths.js does the measuring. docs/website.md says what counts as a text, and what the
check does not see. It needs Zola and Chrome or Edge, and of Python only the standard library.
It copies the pictures of the site first, as tools/site_assets.py does.

    python tools/site_widths.py                 measures the site
    python tools/site_widths.py --self-test     checks the check, with made-up pages
    python tools/site_widths.py --letters 20    only with letters of this size, 1 px or more
    python tools/site_widths.py --browser PATH  with this Chrome or Edge, not the first one found
"""

from __future__ import annotations

import argparse
import contextlib
import functools
import html
import io
import itertools
import json
import math
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from collections.abc import Iterator
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from textwrap import dedent
from typing import Any

import site_assets

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "site"
SCRIPT = Path(__file__).with_suffix(".js")
HARNESS = "site_widths.html"
# The page that does the measuring. It is a part of this tool: the policy of the site allows no
# frames and no script that is written into a page, so the pages are served here without the
# policy.
HARNESS_PAGE = """\
<!doctype html>
<html lang="en">
<meta charset="utf-8">
<title>The widths of the site</title>
<link rel="icon" href="data:,">
<body>
<script id="plan" type="application/json">{plan}</script>
<script type="module" src="{script}"></script>
</body>
</html>
"""

# The windows that every page is opened in, by their widths in the pixels of a page: phones,
# tablets, laptops at 125% and 150%, and large screens. Between 993 and 1199 the two columns of
# the home page have the least room. Both sides of every `@media` rule are added to these.
WIDTHS = (
    320, 360, 375, 390, 414, 480, 540, 600, 640, 720, 768, 820, 900, 1024, 1093, 1152, 1199,
    1280, 1366, 1440, 1536, 1680, 1920,
)
# Every window is this high. The first screen of the home page also follows the height.
HEIGHT = 800
# The picture boxes of the pages: the desktop, a piece of one, the drawing of the three layers
# and the taskbar. A text is cut to such a box if the box hides what leaves it. A new box of
# this kind has to be named here. The last one is no picture: the name beside the icon in the
# bar at the top goes to a second line where the bar has no room for it, and its box shows only
# the first.
BOXES = (".desk", ".stage", ".scene3d", ".taskbar", ".brand")
# Texts that are kept out of the window on purpose, until the keyboard reaches them.
PARKED = (".skip",)
# Pictures of words, each of one line: the captions of the photos. A reader reads them, so they
# are measured like texts, and a line of the report names them by their `alt` texts.
LETTERED = ("figcaption img",)
# The pictures that a page has to show whole: the windows of the program that stand on a piece
# of the desktop from their title bars to their lower edges. A box that is too low or too
# narrow for such a picture hides a part of it: in windows 527 to 576 px wide, the Photo
# Manager once lost half of its title bar. Other pictures are cut off on purpose and are not
# named here: a photo at the edge of a piece of the desktop, and the Crop Board and the
# properties, of which a page shows the upper parts.
WHOLE = (".manager .shot", ".arrange .grip", ".corner .shot")
# A picture is cut off if it loses more than this many pixels at one of its sides.
CUT_OFF = 1
# How many pixels two texts may share in each direction. Lines may touch, and the rectangle of
# a turned text has corners with nothing in them.
SHARED = 2
# A text is outside the window if it ends more than this many pixels beyond it.
OUTSIDE = 0.5
# A text of at least so many words is a sentence. Its column is too narrow for it if it has
# fewer words to a line than the second number, all of its lines taken together, while the
# column has less than this part of the window: one that has more cannot be much wider. With
# larger letters, the words beside a picture once had one word in a line: nothing lay over
# anything there, so nothing was found.
SENTENCE = 8
WORDS_IN_LINE = 2
PART_OF_WINDOW = 0.5
# The sizes of the letters that the pages are measured with, in pixels: what a browser gives a
# text whose page names no size. The first one is that of every browser as it comes. The second
# one is "Very large", the most that the settings of Chrome and Edge offer. In a `@media` rule
# an `em` and a `rem` are both this size, whatever the page makes of its own letters.
LETTERS = (16, 24)

# The two states of the site, and the folder that each one is built into.
BEFORE, AFTER = "before a release", "after a release"
FOLDERS = {BEFORE: "before", AFTER: "after"}
RELEASE = re.compile(r'^release *= *"([^"\n]*)"[ \t]*$', re.MULTILINE)
# The version that the pages show while `release` is still empty. It has a digit more than
# the first versions will have, so the texts with it are a little longer.
MADE_UP_RELEASE = "1.10.0"
# A page that only sends the reader on to another one has nothing to measure.
REDIRECT = re.compile(r"""http-equiv=["']?refresh""", re.IGNORECASE)

MEDIA = re.compile(r"@media([^{]*)\{")
LIMIT = re.compile(r"\(\s*(min|max)-width\s*:\s*([0-9.]+)(px|em|rem)\s*\)")
FINDINGS = re.compile(r'<pre id="findings">(.*?)</pre>', re.DOTALL)

# Chrome and Edge, as they are named on the path, and where Windows keeps them.
BROWSER_NAMES = (
    "google-chrome", "google-chrome-stable", "chromium", "chromium-browser", "microsoft-edge",
    "microsoft-edge-stable", "chrome", "msedge",
)
PROGRAM_FOLDERS = ("ProgramFiles(x86)", "ProgramFiles", "LocalAppData")
BROWSER_FILES = ("Microsoft/Edge/Application/msedge.exe", "Google/Chrome/Application/chrome.exe")
# Seconds that the browser has for all the pages, with letters of one size. It needs about 45.
TIMEOUT = 300
# The browser prints its page when nothing is left to do and no time is left to wait. The
# pages wait for nothing, so this many milliseconds pass at once.
BUDGET = 60_000

KINDS = ("blank", "wider", "outside", "cut", "squeezed", "over")
# How large a fault is: one number, in pixels or in lines, or the width and the height of what
# two texts share.
Size = tuple[float, ...]


class Failure(Exception):
    """The check could not be made. This says nothing about the site."""


class Handler(SimpleHTTPRequestHandler):
    server: Server
    # The script of the measuring page is a module, which a browser runs only if it is sent as
    # JavaScript. Python asks Windows for the type of `.js`, and its registry can name another.
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map, ".js": "text/javascript"}

    def log_message(self, format: str, *args: Any) -> None:  # noqa: A002, the name of the base
        """Every picture of every page at every width would be a line."""

    def end_headers(self) -> None:
        # The page that measures has the same address for every size of the letters, and another
        # plan. A browser that kept it would follow the plan of the size before. The pages of
        # the site stay the same, and it may keep them.
        if self.path == f"/{HARNESS}":
            self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def send_error(self, code: int, message: str | None = None, explain: str | None = None) -> None:
        self.server.missing.append(self.path)
        super().send_error(code, message, explain)


class Server(ThreadingHTTPServer):
    """Serves a folder to this computer only, and notes what was asked for and is not there."""

    def __init__(self, folder: Path, handler: type[Handler]) -> None:
        self.missing: list[str] = []
        super().__init__(("127.0.0.1", 0), functools.partial(handler, directory=str(folder)))

    @property
    def address(self) -> str:
        return f"http://127.0.0.1:{self.server_address[1]}"

    def handle_error(self, request: Any, client_address: Any) -> None:
        """A browser that leaves a page drops what it was still loading. That is no error."""
        if not isinstance(sys.exc_info()[1], ConnectionError):
            super().handle_error(request, client_address)


@contextlib.contextmanager
def serving(folder: Path, handler: type[Handler] = Handler) -> Iterator[Server]:
    """Serves the folder while the block runs. The port is taken first: the site is built for
    the address that it is then read from."""
    folder.mkdir()
    server = Server(folder, handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    try:
        yield server
    finally:
        server.shutdown()
        server.server_close()


@contextlib.contextmanager
def scratch_folder() -> Iterator[Path]:
    """A folder for the built site and for the profile of the browser, removed afterwards."""
    folder = Path(tempfile.mkdtemp(prefix="polarpins-site-widths-"))
    try:
        yield folder
    finally:
        # The helpers of a browser let go of their files a moment after it has ended.
        for _ in range(50):
            shutil.rmtree(folder, ignore_errors=True)
            if not folder.exists():
                break
            time.sleep(0.1)


def find_browser(named: str | None) -> str:
    """The browser to use: the one that is named, or the first Chrome or Edge that is found."""
    if named:
        found = shutil.which(named)
        if not found:
            raise Failure(f"{named} is not a program")
        return found
    on_the_path = (shutil.which(name) for name in BROWSER_NAMES)
    in_programs = (
        Path(os.environ[folder]) / file
        for folder in PROGRAM_FOLDERS if folder in os.environ
        for file in BROWSER_FILES
    )
    for candidate in itertools.chain(on_the_path, in_programs):
        if candidate and Path(candidate).is_file():
            return str(candidate)
    raise Failure("no Chrome or Edge was found. Name one with --browser")


def states(config: str) -> dict[str, str]:
    """The configuration of the site for each of its two states."""
    versions = RELEASE.findall(config)
    if len(versions) != 1:
        raise Failure('site/zola.toml has to have one line of the form `release = "1.0.0"`')
    after = versions[0] or MADE_UP_RELEASE
    return {
        state: RELEASE.sub(lambda _, version=version: f'release = "{version}"', config)
        for state, version in ((BEFORE, ""), (AFTER, after))
    }


def build(config: Path, address: str, folder: Path) -> None:
    """Lets Zola build the site with this configuration, for this address, into the folder."""
    zola = shutil.which("zola")
    if not zola:
        raise Failure("Zola is not on the path, see docs/website.md")
    done = subprocess.run(
        [zola, "--root", str(SITE), "--config", str(config), "build", "--base-url", address,
         "--output-dir", str(folder)],
        capture_output=True, encoding="utf-8", errors="replace", check=False,
    )
    if done.returncode:
        raise Failure(f"Zola did not build the site:\n{done.stdout}{done.stderr}".rstrip())


def pages_of(folder: Path) -> list[str]:
    """The pages of a built site, as their addresses on it."""
    pages = []
    for file in folder.rglob("*.html"):
        if not REDIRECT.search(file.read_text(encoding="utf-8")):
            name = file.relative_to(folder).as_posix()
            pages.append("/" + name.removesuffix("index.html"))
    return sorted(pages)


def both_sides(css: str, letters: int) -> set[int]:
    """The widths at both sides of every `@media` rule about the width of the window: the last
    one before the rule changes what a page looks like, and the first one after. A rule in `em`
    or `rem` changes at another width for a reader with letters of another size."""
    sides: set[int] = set()
    for rule in MEDIA.findall(css):
        for limit, number, unit in LIMIT.findall(rule):
            pixels = float(number) * (1 if unit == "px" else letters)
            # `max-width` holds up to its limit, and `min-width` from its limit on.
            last = math.floor(pixels) if limit == "max" else math.ceil(pixels) - 1
            sides.update((last, last + 1))
        if "width" in LIMIT.sub("", rule):
            raise Failure(f"the check cannot read the widths of `@media {rule.strip()}`")
    return sides


def widths_for(css: str, letters: int, basic: tuple[int, ...] = WIDTHS) -> list[int]:
    """The widths to open the pages at, for a reader with letters of this size."""
    return sorted(set(basic) | both_sides(css, letters))


def built_site(scratch: Path, server: Server) -> tuple[dict[str, list[str]], str]:
    """Builds both states of the site where the server finds them. Gives the pages of each
    state and the style sheet, for the widths to open them at."""
    with contextlib.redirect_stdout(io.StringIO()):
        site_assets.main()
    pages = {}
    for state, config in states((SITE / "zola.toml").read_text(encoding="utf-8")).items():
        # A copy of the configuration, outside the repository: nothing in it is changed.
        written = scratch / f"{FOLDERS[state]}.toml"
        written.write_text(config, encoding="utf-8", newline="\n")
        folder = scratch / "served" / FOLDERS[state]
        build(written, f"{server.address}/{FOLDERS[state]}", folder)
        pages[state] = pages_of(folder)
    sheets = (scratch / "served" / FOLDERS[BEFORE]).rglob("*.css")
    return pages, "".join(sheet.read_text(encoding="utf-8") for sheet in sheets)


def answer_of(browser: str, address: str, profile: Path, widest: int,
              letters: int) -> dict[str, Any]:
    """Opens the address in the browser, without a window, and gives what its page then says.
    The browser is set to letters of this size, as a reader sets it under "Font size"."""
    command = [
        browser,
        # No window. The browser prints the page when it has nothing more to do, and ends.
        "--headless=new", "--dump-dom", f"--virtual-time-budget={BUDGET}",
        f"--blink-settings=defaultFontSize={letters}",
        # A profile of its own, which goes away with the scratch folder.
        f"--user-data-dir={profile}", "--no-first-run", "--no-default-browser-check",
        "--disable-extensions", "--disable-sync", "--disable-component-update",
        "--disable-background-networking",
        # No name of another computer is found: the browser reaches only this one.
        "--host-resolver-rules=MAP * ~NOTFOUND , EXCLUDE 127.0.0.1",
        # One pixel of a page is one of the screen, whatever the scale of this screen is. The
        # scroll bars stay: with one, a window leaves its page the least room.
        "--force-device-scale-factor=1", f"--window-size={widest + 100},{HEIGHT + 200}",
        address,
    ]
    try:
        done = subprocess.run(command, capture_output=True, timeout=TIMEOUT, check=False)
    except subprocess.TimeoutExpired as late:
        told = said(late.stderr)
        raise Failure(f"the browser was not done after {TIMEOUT} seconds{told}") from late
    except OSError as error:
        raise Failure(f"{browser} did not start: {error}") from error
    found = FINDINGS.search(done.stdout.decode("utf-8", errors="replace"))
    if not found:
        raise Failure(f"the browser printed no findings{said(done.stderr)}")
    answer: dict[str, Any] = json.loads(html.unescape(found.group(1)))
    if "error" in answer:
        raise Failure(f"the script of the check failed in the browser:\n{answer['error']}")
    return answer


def said(errors: bytes | None) -> str:
    """The last lines that the browser wrote about itself, for a message."""
    lines = (errors or b"").decode("utf-8", errors="replace").splitlines()[-15:]
    return "".join(f"\n  {line}" for line in lines)


def measure(browser: str, scratch: Path, server: Server, pages: dict[str, list[str]],
            widths: list[int], letters: int) -> dict[str, Any]:
    """Lets the browser open every page of every state at every width, with letters of this
    size. Gives its answer, which is whole or a failure: a page that was not measured must not
    look like a page without faults, and neither must one that was measured with other
    letters."""
    # What the pages ask for in vain is noted for each size of the letters.
    server.missing.clear()
    plan = {
        "pages": [
            {"state": state, "page": page, "address": f"/{FOLDERS[state]}{page}"}
            for state, names in pages.items() for page in names
        ],
        "widths": widths, "height": HEIGHT, "boxes": ", ".join(BOXES),
        "parked": ", ".join(PARKED), "lettered": ", ".join(LETTERED),
        "whole": ", ".join(WHOLE), "cutOff": CUT_OFF, "shared": SHARED, "outside": OUTSIDE,
        "sentence": SENTENCE, "wordsInLine": WORDS_IN_LINE, "partOfWindow": PART_OF_WINDOW,
    }
    served = scratch / "served"
    # A "<" is written as its number, so that no text of a page can end the script.
    text = HARNESS_PAGE.format(plan=json.dumps(plan).replace("<", "\\u003c"), script=SCRIPT.name)
    (served / HARNESS).write_text(text, encoding="utf-8", newline="\n")
    shutil.copyfile(SCRIPT, served / SCRIPT.name)
    answer = answer_of(browser, f"{server.address}/{HARNESS}", scratch / "profile", max(widths),
                       letters)
    expected = {(one["state"], one["page"], width) for one in plan["pages"] for width in widths}
    if {(one["state"], one["page"], one["width"]) for one in answer["results"]} != expected:
        raise Failure("the browser did not measure every page at every width")
    if answer["letters"] != letters:
        raise Failure(f"the browser was asked for letters of {letters} px, and its pages have "
                      f"letters of {answer['letters']:g} px")
    return answer


def listed(items: list[str]) -> str:
    """The items as words: "a", "a and b", "a, b and c"."""
    return " and ".join(filter(None, (", ".join(items[:-1]), items[-1])))


def named(found: set[int], measured: list[int]) -> str:
    """The widths as words. Four or more of the measured ones in a row are "320 to 480"."""
    parts: list[str] = []
    row: list[int] = []
    for width in [*measured, None]:
        if width in found:
            row.append(width)
            continue
        parts += [f"{row[0]} to {row[-1]}"] if len(row) > 3 else [str(one) for one in row]
        row = []
    return listed(parts)


def worded(kind: str, first: str, second: str, sizes: list[Size]) -> str:
    """A fault in words, with the largest of the sizes that it has at its widths."""
    if kind == "blank":
        # A page that shows nothing has no faults to find, and must not pass for that reason.
        return "no text is seen"
    most =" x ".join(str(max(1, round(size))) for size in max(sizes, key=math.prod))
    by = "up to " * (len(sizes) > 1) + most
    if kind == "wider":
        return f"the page is {by} px wider than its window"
    if kind == "outside":
        return f'"{first}" ends {by} px outside the window'
    if kind == "cut":
        return f'the picture "{first}" is cut off by {by} px'
    if kind == "squeezed":
        return f'"{first}" is {by} lines of a word or two'
    return f'"{first}" and "{second}" lie over each other, by {by} px'


def in_states(where: dict[str, dict[int, Size]]) -> dict[str, dict[int, Size]]:
    """The widths and sizes of a fault, under what a line has to say about the state. That is
    nothing if the fault shows at the same widths in both states: they then share a line."""
    if len(where) < len(FOLDERS) or len({frozenset(at) for at in where.values()}) > 1:
        return {f", {state}": at for state, at in where.items()}
    first, *others = where.values()
    return {"": {
        width: max([size, *(at[width] for at in others)], key=math.prod)
        for width, size in first.items()
    }}


def problems(answer: dict[str, Any], server: Server, widths: list[int]) -> list[str]:
    """What is wrong, in a line for each page and fault, with the widths at which it shows."""
    faults: dict[tuple[str, int, str, str], dict[str, dict[int, Size]]] = {}
    for result in answer["results"]:
        for found in result["found"]:
            key = (result["page"], KINDS.index(found["kind"]), found.get("a", ""),
                   found.get("b", ""))
            size = tuple(found["by"]) if found["kind"] == "over" else (found["by"],)
            faults.setdefault(key, {}).setdefault(result["state"], {})[result["width"]] = size
    lines = []
    for (page, kind, first, second), where in sorted(faults.items()):
        for state, at in in_states(where).items():
            fault = worded(KINDS[kind], first, second, list(at.values()))
            lines.append(f"{page} at {named(set(at), widths)} px{state}: {fault}")
    states_of = {folder: state for state, folder in FOLDERS.items()}
    for path in sorted(set(server.missing)):
        _, folder, name = path.split("?")[0].split("/", 2)
        state = states_of.get(folder, folder)
        lines.append(f"/{name}, {state}: a page asks for it, and it is not there")
    return lines


def browser_name(agent: str) -> str:
    """The name and the version of the browser, from what it says about itself."""
    for mark, name in (("Edg/", "Edge"), ("Chrome/", "Chrome")):
        found = re.search(re.escape(mark) + r"([0-9.]+)", agent)
        if found:
            return f"{name} {found.group(1)} on {platform.system()}"
    return agent


def check_site(browser: str, sizes: tuple[int, ...]) -> int:
    found: dict[int, tuple[list[int], list[str]]] = {}
    with scratch_folder() as scratch, serving(scratch / "served") as server:
        pages, css = built_site(scratch, server)
        for letters in sizes:
            widths = widths_for(css, letters)
            answer = measure(browser, scratch, server, pages, widths, letters)
            found[letters] = widths, problems(answer, server, widths)
    print(f"{len(pages[BEFORE])} pages {BEFORE} and {len(pages[AFTER])} {AFTER}, in "
          f"{browser_name(answer['browser'])}")
    if answer["standIns"]:
        # Not a fault of the site, but a reason why a text can be wider here than elsewhere.
        absent = listed(sorted(answer["standIns"]))
        print(f"This computer has no {absent}: other fonts stand in for what the pages ask for, "
              "with letters of other widths.")
    for letters, (widths, lines) in found.items():
        print(f"letters of {letters} px, windows of {len(widths)} widths from {widths[0]} to "
              f"{widths[-1]} px: {f'{len(lines)} problem(s)' if lines else 'ok'}")
        for line in lines:
            print(f"  {line}")
    return 1 if any(lines for _, lines in found.values()) else 0


# --- The check of the check: pages with faults that are known, each beside something alike
# that is fine. Nothing in them depends on how wide the letters of a font are: where a number
# is expected, the box of a text puts an edge of the text in its place.

MADE_UP_STYLE = """\
html { font: 20px/30px sans-serif; }
body, p, h2 { margin: 0; font: inherit; }
.at { position: absolute; white-space: nowrap; }
.edge { width: 100px; text-align: right; }
.turned { transform: rotate(90deg); transform-origin: 0 0; }

/* Out of the window to the left: parked on purpose, and not. Out of it at the top. */
.skip, .astray { position: absolute; left: -999px; top: 0; }
.above { left: 300px; top: -20px; }

/* Apart, and in the same place from 700 px on, or up to 480 px. */
.one { left: 20px; top: 20px; }
.two { left: 20px; top: 60px; }
.slim { left: 200px; top: 20px; }
.thin { left: 200px; top: 60px; }
@media (min-width: 700px) { .two { top: 20px; } }
@media (max-width: 30em) { .thin { top: 20px; } }

/* The first text of each pair ends at 120 px. The second one begins 1 px or 3 px before. */
.near-1 { left: 20px; top: 100px; }
.near-2 { left: 119px; top: 100px; }
.rim-1 { left: 20px; top: 140px; }
.rim-2 { left: 117px; top: 140px; }

/* The same downwards, with turned texts: the first one ends at 200 px. */
.post-1 { left: 300px; top: 100px; }
.post-2 { left: 300px; top: 199px; }
.mast-1 { left: 360px; top: 100px; }
.mast-2 { left: 360px; top: 197px; }

/* Lines 6 px apart: of one block, and of two. Then a piece of a line that is moved by hand. */
.tight { left: 20px; top: 200px; line-height: 6px; }
.apart-1 { left: 20px; top: 260px; }
.apart-2 { left: 20px; top: 266px; }
.moved { left: 20px; top: 320px; }
.moved span { position: relative; left: -1em; }

/* In the same place, and not seen. */
.seen { left: 20px; top: 380px; }
.hidden { visibility: hidden; }
.gone { display: none; }
.faint { opacity: 0; }

/* Over "still" while they move: one lands in its own place, and one never ends. */
.still { left: 20px; top: 440px; }
.lands { left: 20px; top: 480px; animation: land 600s 600s backwards; }
.sways { left: 20px; top: 520px; animation: sway 1s infinite; }
@keyframes land { from { transform: translateY(-40px); } }
@keyframes sway { from, to { transform: translateY(-80px); } }

/* One text in two lines: the first one begins at 20 px, the second one 30 px before the
   window. */
.hangs { left: -30px; top: 580px; white-space: pre-line; text-indent: 50px; }

/* A long text in a picture box that hides what leaves it, in one that shows it, and in a box
   that is no picture. Beside each is a text that the long one reaches. */
.stage, .scene3d, .card { position: absolute; left: 20px; width: 200px; height: 40px; }
.stage, .card { overflow: hidden; }
.stage { top: 20px; }
.scene3d { top: 100px; }
.card { top: 180px; }
.stage p, .scene3d p, .card p { left: 100px; top: 0; }
.beside-1, .beside-2, .beside-3 { left: 230px; }
.beside-1 { top: 20px; }
.beside-2 { top: 100px; }
.beside-3 { top: 180px; }

/* A text below each of the two picture boxes, on the lower border of the first one, and
   another text in its place. */
.stage { border-bottom: 12px solid; }
.stage .low, .scene3d .low { left: 0; top: 44px; }
.below-1 { left: 20px; top: 64px; }
.below-2 { left: 20px; top: 150px; }

/* The same two picture boxes at the edge of a window of 400 px: their texts end at 430 px.
   A box hides what leaves it from the inner side of its border on. */
.far-1, .far-2 { left: 300px; width: 90px; }
.far-1 { top: 260px; border-right: 12px solid; }
.far-2 { top: 340px; }
.far-1 p, .far-2 p { left: 0; width: 130px; }

/* A box without a text that is wider than every window. Then what the two states of the page
   have: a text that ends at 425 px before a release and at 500 px after one, and a text that
   is only there after one and ends at 425 px. */
.wide { width: 900px; height: 10px; }
.early, .only { left: 295px; width: 130px; }
.late { left: 370px; width: 130px; }
.early, .late { top: 100px; }
.only { top: 140px; }

/* A page that scrolls: its window leaves it 15 px less. The text ends at 395 px. */
.tall { height: 2000px; }
.bar { left: 0; top: 20px; width: 395px; }

/* A page for larger letters, with "slim" and "thin" of above under other words: they are in
   the same place up to 30em, which is 480 px for a reader with letters of 16 px, and 720 px
   with letters of 24 px. Its box is 22 of the reader's letters wide: the text in it ends at
   372 px, or at 548 px. */
.grows { left: 20px; top: 140px; width: 22em; font-size: medium; text-align: right; }

/* Columns with no room at all: every word is a line of its own. The first text is a
   sentence, and the second one is too short to count. Then sentences of eight words whose
   lines end where the page says: in four lines, which is room enough, and in five. The next
   one is in a column of 250 px, which is more than half of a window of 400 px. The last two
   are Chinese, sixteen characters each, with no blanks: two characters count as a word, so
   four lines of four are room enough, and six lines are not. */
.column, .pairs { top: 20px; }
.column { width: 0; white-space: normal; }
.pairs { white-space: pre-line; }
.column-1 { left: 20px; }
.column-2 { left: 110px; }
.pairs-1 { left: 200px; }
.pairs-2 { left: 300px; }
.pairs-3 { left: 20px; top: 300px; width: 250px; }
.pairs-4 { left: 20px; top: 520px; }
.pairs-5 { left: 200px; top: 520px; }

/* Pictures that have to be seen whole, each in a box of its own that is 40 px high inside.
   Three are too high for a picture box that hides what leaves it: by 20 px, by 1 px, which
   is not worth a line, and by 3 px. Then four that are fine: a picture as high as its box,
   one that is not seen, a photo, which may be cut off, and a picture in a box that shows
   what leaves it. A box that is no picture box hides as much as one that is. The next box
   is 90 px wide, for a picture of 100 px. The last picture is in no box at all, and ends at
   450 px. */
.down-1 { top: 60px; }
.down-2 { top: 130px; }
.down-3 { top: 200px; }
.down-4 { top: 270px; }
.down-5 { top: 340px; }
.down-6 { top: 410px; }
.down-7 { top: 480px; }
.down-8 { top: 550px; }
.down-9 { top: 620px; width: 90px; }
.manager img, .arrange img { position: absolute; left: 0; top: 0; }
.open { position: absolute; left: 350px; top: 690px; }

/* Pictures of words, 100 by 20 px. One lies over a text, beside one that is not seen and a
   photo, which is no text. One is cut off by a picture box, before it reaches the text beside
   the box. The last one ends at 430 px. */
figure { margin: 0; }
.drawn-1, .read-1 { left: 20px; top: 100px; }
.read-2 { left: 230px; top: 20px; }
.drawn-2 { left: 330px; top: 200px; }
"""

MADE_UP_PAGES = {
    "/": """\
        <a class="skip" href="#text">Skip to the text</a>
        <p class="at astray">astray</p>
        <p class="at above">above</p>
        <p class="at one">one</p><p class="at two">two</p>
        <p class="at slim">slim</p><p class="at thin">thin</p>
        <p class="at edge near-1">edge</p><p class="at near-2">near</p>
        <p class="at edge rim-1">rim</p><p class="at rim-2">nick</p>
        <p class="at edge turned post-1">post</p><p class="at turned post-2">pole</p>
        <p class="at edge turned mast-1">mast</p><p class="at turned mast-2">spar</p>
        <h2 class="at tight">two<br><em>lines</em></h2>
        <p class="at apart-1">apart</p><p class="at apart-2">blocks</p>
        <p class="at moved">an <span>odd</span> word</p>
        <p class="at seen">seen</p><p class="at seen hidden">hidden</p>
        <p class="at seen gone">gone</p><div class="faint"><p class="at seen">faint</p></div>
        <p class="at still">still</p><p class="at lands">lands</p><p class="at sways">sways</p>
        <p class="at hangs">in
        out</p>
        """,
    "/boxes/": """\
        <div class="stage"><p class="at">a caption cut off</p><p class="at low">drowned</p></div>
        <p class="at beside-1">beside</p><p class="at below-1">deep</p>
        <div class="scene3d"><p class="at">a name that leaves</p><p class="at low">sunk</p></div>
        <p class="at beside-2">words</p><p class="at below-2">under</p>
        <div class="card"><p class="at">a line cut by its card</p></div>
        <p class="at beside-3">text</p>
        <div class="stage far-1"><p class="at edge">hidden end</p></div>
        <div class="scene3d far-2"><p class="at edge">leaving</p></div>
        """,
    "/edges/": """\
        <div class="wide"></div>
        <p>words</p>
        """,
    "/tall/": """\
        <div class="tall"></div>
        <p class="at edge bar">by the bar</p>
        """,
    "/blank/": """\
        <p class="hidden">nothing to see</p>
        """,
    "/letters/": """\
        <p class="at slim">lean</p><p class="at thin">spare</p>
        <p class="at grows">larger</p>
        """,
    "/columns/": """\
        <p class="at column column-1">it is one word to a line here</p>
        <p class="at column column-2">too short to count</p>
        <p class="at pairs pairs-1">two in
        a row
        is all
        it needs</p>
        <p class="at pairs pairs-2">one in
        a
        row
        is far
        too few</p>
        <p class="at pairs pairs-3">it
        has
        half
        of a
        slim one here</p>
        <p class="at pairs pairs-4">&#x4E00;&#x4E8C;&#x4E09;&#x56DB;
        &#x4E00;&#x4E8C;&#x4E09;&#x56DB;
        &#x4E00;&#x4E8C;&#x4E09;&#x56DB;
        &#x4E00;&#x4E8C;&#x4E09;&#x56DB;</p>
        <p class="at pairs pairs-5">&#x4E00;&#x4E8C;&#x4E09;
        &#x4E00;&#x4E8C;&#x4E09;
        &#x4E00;&#x4E8C;&#x4E09;
        &#x4E00;&#x4E8C;&#x4E09;
        &#x56DB;&#x4E94;
        &#x56DB;&#x4E94;</p>
        """,
    "/pictures/": """\
        <p>pictures</p>
        <div class="stage manager down-1">
        <img class="shot" src="/dot.svg" width="100" height="60" alt="a window 20 px too high"></div>
        <div class="stage manager down-2">
        <img class="shot" src="/dot.svg" width="100" height="41" alt="a window 1 px too high"></div>
        <div class="stage manager down-3">
        <img class="shot" src="/dot.svg" width="100" height="43" alt="a window 3 px too high"></div>
        <div class="stage manager down-4">
        <img class="shot" src="/dot.svg" width="100" height="40" alt="a window that fits"></div>
        <div class="stage manager down-5">
        <img class="shot hidden" src="/dot.svg" width="100" height="60" alt="a hidden window"></div>
        <div class="stage manager down-6">
        <img class="pin" src="/dot.svg" width="100" height="60" alt="a photo at the edge"></div>
        <div class="scene3d manager down-7">
        <img class="shot" src="/dot.svg" width="100" height="60" alt="a window that leaves"></div>
        <div class="card arrange down-8">
        <img class="grip" src="/dot.svg" width="100" height="60" alt="a photo in a low card"></div>
        <div class="stage manager down-9">
        <img class="shot" src="/dot.svg" width="100" height="40" alt="a window 10 px too wide"></div>
        <div class="manager open">
        <img class="shot" src="/dot.svg" width="100" height="40" alt="a window in no box"></div>
        """,
    "/captions/": """\
        <p class="at read-1">read</p>
        <figure class="at drawn-1"><img src="/dot.svg" width="100" height="20" alt="a photo">
        </figure>
        <figure class="at drawn-1"><figcaption>
        <img src="/dot.svg" width="100" height="20" alt="a drawn caption"></figcaption></figure>
        <figure class="at drawn-1"><figcaption class="hidden">
        <img src="/dot.svg" width="100" height="20" alt="a hidden caption"></figcaption></figure>
        <div class="stage">
        <figure class="at"><figcaption>
        <img src="/dot.svg" width="300" height="20" alt="a caption cut off"></figcaption></figure>
        </div>
        <p class="at read-2">free</p>
        <figure class="at drawn-2"><figcaption>
        <img src="/dot.svg" width="100" height="20" alt="a caption that leaves"></figcaption>
        </figure>
        """,
}
# The picture that the made-up pages show: what it shows does not matter.
MADE_UP_PICTURE = ('<svg xmlns="http://www.w3.org/2000/svg" width="10" height="10">'
                   '<rect width="10" height="10" fill="#888"/></svg>\n')
# What "/edges/" has in each state. The second one also asks for a picture that is not there.
MADE_UP_STATES = {
    BEFORE: """\
        <p class="at edge early">later</p>
        """,
    AFTER: """\
        <p class="at edge late">later</p>
        <p class="at edge only">only then</p>
        <img src="missing.png" width="10" height="10" alt="">
        """,
}
MADE_UP_WIDTHS = (400, 800)
# The made-up pages are measured with these letters, whatever the site is measured with: all of
# them with the first size, and then the page for larger letters with the second one.
MADE_UP_LETTERS = (16, 24)
LARGER_PAGE = "/letters/"
# A star stands for a number that depends on the fonts of the computer.
EXPECTED = """\
/ at 400 to 800 px: "above" ends up to * px outside the window
/ at 400 to 800 px: "astray" ends up to 999 px outside the window
/ at 400 to 800 px: "in out" ends up to 30 px outside the window
/ at 400 to 800 px: "an" and "odd" lie over each other, by up to * x * px
/ at 400 to 800 px: "apart" and "blocks" lie over each other, by up to * x * px
/ at 400 to 800 px: "mast" and "spar" lie over each other, by up to * x 3 px
/ at 700 and 800 px: "one" and "two" lie over each other, by up to * x * px
/ at 400 to 800 px: "rim" and "nick" lie over each other, by up to 3 x * px
/ at 400 and 480 px: "slim" and "thin" lie over each other, by up to * x * px
/blank/ at 400 to 800 px: no text is seen
/boxes/ at 400 px: the page is 30 px wider than its window
/boxes/ at 400 px: "leaving" ends 30 px outside the window
/boxes/ at 400 to 800 px: "a line cut by its card" and "text" lie over each other, by up to * x * px
/boxes/ at 400 to 800 px: "a name that leaves" and "words" lie over each other, by up to * x * px
/boxes/ at 400 to 800 px: "sunk" and "under" lie over each other, by up to * x * px
/captions/ at 400 px: the page is 30 px wider than its window
/captions/ at 400 px: "a caption that leaves" ends 30 px outside the window
/captions/ at 400 to 800 px: "read" and "a drawn caption" lie over each other, by up to * x * px
/columns/ at 699, 700 and 800 px: "it has half of a slim one here" is up to 5 lines of a word or two
/columns/ at 400 to 800 px: "it is one word to a line here" is up to 8 lines of a word or two
/columns/ at 400 to 800 px: "one in a row is far too few" is up to 5 lines of a word or two
/columns/ at 400 to 800 px: "THREE THREE THREE THREE TWO TWO" is up to 6 lines of a word or two
/edges/ at 400 to 800 px: the page is up to 500 px wider than its window
/edges/ at 400 px, before a release: "later" ends 25 px outside the window
/edges/ at 400, 480 and 481 px, after a release: "later" ends up to 100 px outside the window
/edges/ at 400 px, after a release: "only then" ends 25 px outside the window
/letters/ at 400 and 480 px: "lean" and "spare" lie over each other, by up to * x * px
/pictures/ at 400 px: the page is 50 px wider than its window
/pictures/ at 400 to 800 px: the picture "a photo in a low card" is cut off by up to 20 px
/pictures/ at 400 to 800 px: the picture "a window 10 px too wide" is cut off by up to 10 px
/pictures/ at 400 to 800 px: the picture "a window 20 px too high" is cut off by up to 20 px
/pictures/ at 400 to 800 px: the picture "a window 3 px too high" is cut off by up to 3 px
/pictures/ at 400 px: the picture "a window in no box" is cut off by 50 px
/tall/ at 400 px: the page is 10 px wider than its window
/tall/ at 400 px: "by the bar" ends 10 px outside the window
/edges/missing.png, after a release: a page asks for it, and it is not there
"""
# The Chinese characters of the last column are written by their numbers, here and in its page.
EXPECTED = EXPECTED.replace("THREE", "\u4e00\u4e8c\u4e09").replace("TWO", "\u56db\u4e94")
# With larger letters, the box leaves the narrow window, and the rule in `em` holds in wider
# windows: 720 px is there because the check then opens both sides of it, and not those of 480.
EXPECTED_LARGER = """\
/letters/ at 400 px: the page is 148 px wider than its window
/letters/ at 400 px: "larger" ends 148 px outside the window
/letters/ at 400 to 720 px: "lean" and "spare" lie over each other, by up to * x * px
"""
# What a command line can say about the letters, and the sizes that are then measured: none
# where the command line has to be refused. A size of 0 once counted as no size at all, and the
# pages were measured with the two usual ones, as if nothing was wrong.
MADE_UP_COMMANDS: dict[str, tuple[int, ...] | None] = {
    "": LETTERS,
    "--self-test": LETTERS,
    "--letters 20": (20,),
    "--letters=18 --browser chrome": (18,),
    "--letters 0": None,
    "--letters -5": None,
    "--letters 20px": None,
    "--letters": None,
}


class OldFiles(Handler):
    """Says of every file that it is a day older than it is. A browser keeps a file for a tenth
    of its age if nothing tells it otherwise, so here it keeps whatever it may keep. With files
    that are new, it did so only when it had been slow to start."""

    def date_time_string(self, timestamp: float | None = None) -> str:
        # Without a time, this is asked for the time of the answer, which stays right.
        return super().date_time_string(None if timestamp is None else timestamp - 24 * 60 * 60)


def made_up_site(scratch: Path) -> dict[str, list[str]]:
    """Writes the made-up pages where the server finds them, in two states that differ in one
    page. Gives the pages of each state."""
    served = scratch / "served"
    (served / "style.css").write_text(MADE_UP_STYLE, encoding="utf-8", newline="\n")
    (served / "dot.svg").write_text(MADE_UP_PICTURE, encoding="utf-8", newline="\n")
    pages = {}
    for state, folder in FOLDERS.items():
        for page, body in MADE_UP_PAGES.items():
            if page == "/edges/":
                body += MADE_UP_STATES[state]
            text =('<!doctype html>\n<html lang="en">\n<meta charset="utf-8">\n'
                    '<title>A made-up page</title>\n<link rel="icon" href="data:,">\n'
                    f'<link rel="stylesheet" href="/style.css">\n<body>\n{dedent(body)}'
                    "</body>\n</html>\n")
            file = served / folder / page.strip("/") / "index.html"
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text(text, encoding="utf-8", newline="\n")
        pages[state] = pages_of(served / folder)
    return pages


def differences(lines: list[str], expected: str, letters: int) -> list[str]:
    """What the lines of a report have too much, and what they lack."""
    wanted = expected.splitlines()
    patterns = [re.escape(line).replace(r"\*", r"\d+") for line in wanted]
    wrong = [f"unexpected: {line}" for line in lines
             if not any(re.fullmatch(one, line) for one in patterns)]
    wrong += [f"not found:  {line}" for line, one in zip(wanted, patterns)
              if not any(re.fullmatch(one, found) for found in lines)]
    if not wrong and len(lines) != len(wanted):
        wrong.append(f"{len(lines)} lines, and not {len(wanted)}")
    return [f"{line}, with letters of {letters} px" for line in wrong]


def self_test(browser: str) -> int:
    """The check has to find the planted faults, with their widths and sizes, and nothing else:
    first on all the made-up pages, then on one of them with larger letters. It also has to
    read the made-up command lines as they are meant."""
    usual, larger = MADE_UP_LETTERS
    with scratch_folder() as scratch, serving(scratch / "served", OldFiles) as server:
        pages = made_up_site(scratch)
        widths = widths_for(MADE_UP_STYLE, usual, MADE_UP_WIDTHS)
        answer = measure(browser, scratch, server, pages, widths, usual)
        lines = problems(answer, server, widths)
        widths = widths_for(MADE_UP_STYLE, larger, MADE_UP_WIDTHS)
        only = {state: [LARGER_PAGE] for state in pages}
        answer = measure(browser, scratch, server, only, widths, larger)
        larger_lines = problems(answer, server, widths)
    try:
        both_sides("@media (width >= 40rem){p{margin:0}}", usual)
        lines.append("a rule about the width that the check cannot read is passed over")
    except Failure:
        pass
    wrong = (differences(lines, EXPECTED, usual)
             + differences(larger_lines, EXPECTED_LARGER, larger))
    print(f"{'FAIL' if wrong else 'ok  '}   the made-up pages, in "
          f"{browser_name(answer['browser'])}")
    for line in wrong:
        print(f"  {line}")
    read = {command: sizes_of(command) for command in MADE_UP_COMMANDS}
    misread = [
        f"`{command}` gives {worded_sizes(read[command])}, and not {worded_sizes(sizes)}"
        for command, sizes in MADE_UP_COMMANDS.items() if read[command] != sizes
    ]
    print(f"{'FAIL' if misread else 'ok  '}   the made-up command lines")
    for line in misread:
        print(f"  {line}")
    return 1 if wrong or misread else 0


def sizes_of(command: str) -> tuple[int, ...] | None:
    """The letters that a command line asks for, or nothing if it is refused."""
    try:
        # A command line that is refused says why, and that is not a part of this report.
        with contextlib.redirect_stderr(io.StringIO()):
            return arguments_of(command.split()).sizes
    except SystemExit:
        return None


def worded_sizes(sizes: tuple[int, ...] | None) -> str:
    """What a command line gives, as words for a message."""
    if sizes is None:
        return "a refusal"
    return f"letters of {listed([str(size) for size in sizes])} px"


def arguments_of(command: list[str] | None = None) -> argparse.Namespace:
    """What a command line asks for: that of this run, if none is given. `sizes` are then the
    letters to measure with."""
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--self-test", action="store_true", help="check the check itself")
    parser.add_argument("--letters", metavar="PX", type=size_of_letters,
                        help="measure only with letters of this size, and not with those of "
                             + listed([str(size) for size in LETTERS]) + " px")
    parser.add_argument("--browser", metavar="PATH", help="the Chrome or Edge to use")
    arguments = parser.parse_args(command)
    arguments.sizes = LETTERS if arguments.letters is None else (arguments.letters,)
    return arguments


def size_of_letters(text: str) -> int:
    """The size that `--letters` names. What is not a whole number from 1 on is refused, with
    the reason: 0 is a size that nobody has, and it must not stand for "no size was named"."""
    try:
        size = int(text)
    except ValueError:
        size = 0
    if size < 1:
        raise argparse.ArgumentTypeError(
            f"{text!r} is not a size of letters, which is a whole number of pixels from 1 on")
    return size


def main() -> int:
    arguments = arguments_of()
    try:
        browser = find_browser(arguments.browser)
        return self_test(browser) if arguments.self_test else check_site(browser, arguments.sizes)
    except Failure as failure:
        print(f"The pages were not measured: {failure}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.exit(main())
