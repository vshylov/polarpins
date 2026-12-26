#!/usr/bin/env python3
"""Packs the pictures of the program that the README and the site show.

The program draws the pictures of its help itself, and tools/make_screenshots.ps1 has it draw
them into PNG files. The README and the site show some of them, as WebP files:

    python tools/pack_site_pictures.py out/screenshots/200 site/pictures/screenshots

A copy is packed without losses and with them, and the smaller file stays. Nothing is written
unless every picture could be packed.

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
from concurrent.futures import ProcessPoolExecutor
from itertools import repeat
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


def in_repository(folder: Path) -> Path:
    """The folder as a whole path on a drive, which has to be in the repository.

    The script writes over the pictures of the site, and agents run it. The pictures are made
    in out/screenshots.
    """
    resolved = os.path.realpath(folder)
    if not re.fullmatch(r"[A-Za-z]:\\[^\"]*", resolved) or not resolved.startswith(ROOT + os.sep):
        raise SystemExit(f"{folder} is not a folder of the repository")
    return Path(resolved)


def as_webp(source: Path, quality: int) -> bytes:
    """The smaller of the two WebP files. Method 6 is the slowest and packs best."""
    with Image.open(source) as opened:
        picture = opened.convert("RGBA")
    files = []
    for options in ({"lossless": True, "quality": 100}, {"quality": quality}):
        out = io.BytesIO()
        picture.save(out, "WEBP", method=6, **options)
        files.append(out.getvalue())
    best = min(files, key=len)
    with Image.open(io.BytesIO(best)) as back:
        if back.size != picture.size:
            raise ValueError(f"{source.name} has another size after packing")
    return best


def pack_folder(source: Path, site: Path) -> None:
    pictures = [source / f"{name}.png" for name in ON_THE_WEB]
    missing = [picture.name for picture in pictures if not picture.is_file()]
    if missing:
        sys.exit(f"The site shows pictures that {source} does not have: {', '.join(missing)}")
    # Every picture is packed before the first one is written.
    with ProcessPoolExecutor() as pool:
        copies = list(pool.map(as_webp, pictures, repeat(WEBP_QUALITY)))
    site.mkdir(parents=True, exist_ok=True)
    for picture, data in zip(pictures, copies):
        (site / f"{picture.stem}.webp").write_bytes(data)
    print(f"{len(copies)} copies for the site: {sum(map(len, copies)) // 1024} KB")


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Packs the pictures of the program that the README and the site show.")
    parser.add_argument("source", type=Path, help="the folder of the PNG files")
    parser.add_argument("site", type=Path, help="the folder for the copies as WebP files")
    arguments = parser.parse_args()
    if not features.check("webp"):
        sys.exit("This Pillow cannot write WebP files")
    pack_folder(in_repository(arguments.source), in_repository(arguments.site))


if __name__ == "__main__":
    main()
