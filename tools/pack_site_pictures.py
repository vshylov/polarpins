#!/usr/bin/env python3
"""Packs the pictures of the program that the README and the site show.

The program draws the pictures of its help itself, and tools/make_screenshots.ps1 has it draw
them into PNG files. The README and the site show some of them, as WebP files:

    python tools/pack_site_pictures.py out/screenshots/200 site/pictures/screenshots

The site is in every language of the program, and shows a picture that has words in the
language of each page. The program draws such a picture for every language, as
photomanager_wnd_de.png, and the copy is in the folder of that language of the site:
de/photomanager_wnd.webp. English has no folder: its copies are those of the README.
site/zola.toml names the languages and the pictures that have words.

A copy is packed without losses and with them, and the smaller file stays. Nothing is written
unless every picture could be packed. Then the copies that the folders of the languages had
before, and that are no longer wanted, are deleted.

The pictures have to be those of 200%: the site takes them to have two pixels to each logical
one.

This needs Pillow, which nothing else in the repository does but tools/make_help_ground.py and
tools/make_help_photos.py: python -m pip install pillow. tools/make_screenshots.ps1 runs this
script.
"""

from __future__ import annotations

import argparse
import io
import os
import re
import sys
import tomllib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

try:
    from PIL import Image, features
except ImportError:
    sys.exit("Packing the pictures needs Pillow: python -m pip install pillow")

ROOT = os.path.realpath(Path(__file__).parent.parent)
# The pictures that README.md and the site show: see SHOWN in tools/site_assets.py.
ON_THE_WEB = ("cropboard_wnd", "photo_wnd_grip", "photo_wnds", "photomanager_wnd",
              "properties_wnd", "tray_icon_menu")
# The site shows the same pictures at 82. The text of a window showed no difference from the PNG
# file at 90, at one pixel of the picture to one of the screen.
WEBP_QUALITY = 90
# How many pixels of a picture the site takes for a logical one.
PIXELS = 2
# The lower rows of a picture that its copy leaves out, in logical pixels. The menu of the icon
# stands on a piece of a taskbar, and the page that shows it draws a taskbar of its own under
# it, of another color.
CUT = {"tray_icon_menu": 48}

SITE_CONFIG = Path(ROOT, "site", "zola.toml")
LANGUAGE_FILES = Path(ROOT, "resources", "languages")
# What a language file says of itself: the languages of Windows that it is for, and its help
# page, after which the program names the pictures of that language: help_pt_br.htm.
LOCALES = re.compile(r"^Locale=(.*)$", re.MULTILINE)
HELP_PAGE = re.compile(r"^HelpBrowser\.Page=help(\w*)\.htm$", re.MULTILINE)


def in_repository(folder: Path) -> Path:
    """The folder as a whole path on a drive, which has to be in the repository.

    The script writes over the pictures of the site, and agents run it. The pictures are made
    in out/screenshots.
    """
    resolved = os.path.realpath(folder)
    if not re.fullmatch(r"[A-Za-z]:\\[^\"]*", resolved) or not resolved.startswith(ROOT + os.sep):
        raise SystemExit(f"{folder} is not a folder of the repository")
    return Path(resolved)


def endings_of(languages: set[str]) -> dict[str, str]:
    """What the program adds to the name of a picture in each language of the site, as "_pt_br"
    for "pt-br". The site names a language as Windows does, and the program after its help
    page: the language file has both."""
    endings = {}
    for file in sorted(LANGUAGE_FILES.glob("*.ini")):
        text = file.read_text(encoding="utf-8-sig")
        locales, page = LOCALES.search(text), HELP_PAGE.search(text)
        if locales and page:
            mine = {tag.strip().lower() for tag in locales.group(1).split(",")} & languages
            endings |= dict.fromkeys(mine, page.group(1))
    without = sorted(languages - set(endings))
    if without:
        sys.exit(f"No language file names a help page for {', '.join(without)}")
    return endings


def copies_wanted(source: Path, site: Path) -> dict[Path, tuple[Path, int]]:
    """Every copy that the site and the README want, with the PNG file that it is made of and
    the rows of pixels that it leaves out at the lower edge."""
    config = tomllib.loads(SITE_CONFIG.read_text(encoding="utf-8"))
    worded = config.get("extra", {}).get("worded", [])
    unknown = sorted(set(worded) - set(ON_THE_WEB))
    if unknown:
        sys.exit(f"{SITE_CONFIG.name} names pictures that are not packed: {', '.join(unknown)}")
    wanted = {site / f"{name}.webp": (source / f"{name}.png", name) for name in ON_THE_WEB}
    for language, ending in endings_of(set(config.get("languages", {}))).items():
        for name in worded:
            wanted[site / language / f"{name}.webp"] = (source / f"{name}{ending}.png", name)
    return {copy: (picture, CUT.get(name, 0) * PIXELS) for copy, (picture, name) in wanted.items()}


def as_webp(source: Path, cut: int) -> bytes:
    """The smaller of the two WebP files. Method 6 is the slowest and packs best."""
    with Image.open(source) as opened:
        picture = opened.convert("RGBA")
    if cut >= picture.height:
        raise ValueError(f"{source.name} is not high enough to lose {cut} rows")
    picture = picture.crop((0, 0, picture.width, picture.height - cut))
    files = []
    for options in ({"lossless": True, "quality": 100}, {"quality": WEBP_QUALITY}):
        out = io.BytesIO()
        picture.save(out, "WEBP", method=6, **options)
        files.append(out.getvalue())
    best = min(files, key=len)
    with Image.open(io.BytesIO(best)) as back:
        if back.size != picture.size:
            raise ValueError(f"{source.name} has another size after packing")
    return best


def pack_folder(source: Path, site: Path) -> None:
    wanted = copies_wanted(source, site)
    missing = sorted({picture.name for picture, _ in wanted.values() if not picture.is_file()})
    if missing:
        sys.exit(f"The site shows pictures that {source} does not have: {', '.join(missing)}")
    # Every picture is packed before the first one is written.
    with ProcessPoolExecutor() as pool:
        copies = list(pool.map(as_webp, *zip(*wanted.values())))
    for copy, data in zip(wanted, copies):
        copy.parent.mkdir(parents=True, exist_ok=True)
        copy.write_bytes(data)
    # What a folder of a language had before, and no page shows any more.
    for old in site.glob("*/*.webp"):
        if old not in wanted:
            old.unlink()
            print(f"Deleted {old.relative_to(site).as_posix()}, which no page shows")
    for folder in site.iterdir():
        if folder.is_dir() and not any(folder.iterdir()):
            folder.rmdir()
    print(f"{len(copies)} copies for the site: {sum(map(len, copies)) // 1024} KB")


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Packs the pictures of the program that the README and the site show.")
    parser.add_argument("source", type=Path, help="the folder of the PNG files, made at 200%%")
    parser.add_argument("site", type=Path, help="the folder for the copies as WebP files")
    arguments = parser.parse_args()
    if not features.check("webp"):
        sys.exit("This Pillow cannot write WebP files")
    pack_folder(in_repository(arguments.source), in_repository(arguments.site))


if __name__ == "__main__":
    main()
