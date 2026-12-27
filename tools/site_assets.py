#!/usr/bin/env python3
"""Copies the pictures and icons of the program into the site.

The site shows some pictures of the help. The program draws them itself and
has no files of them, so tools/make_screenshots.ps1 has it draw them, and
tools/pack_site_pictures.py keeps copies as WebP files in
site/pictures/screenshots, for the site and for the README. Git ignores the two
folders that this script fills. Run it before Zola:

    python tools/site_assets.py
    zola --root site serve

site/static/images  the icons and the wallpaper: the pages show them as they are
site/screenshots    the pictures of the help: Zola makes smaller copies of them
                    for the pages, see site/templates/macros.html. Those that
                    have words are there in every language of the site, in a
                    folder for each but English
"""

from __future__ import annotations

import re
import shutil
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RESOURCES = ROOT / "resources"
SITE = ROOT / "site"
IMAGES = SITE / "static" / "images"
SCREENSHOTS = SITE / "screenshots"
SHOWN = ("photo_wnd_grip", "photomanager_wnd", "cropboard_wnd", "properties_wnd", "tray_icon_menu")
PNG = b"\x89PNG\r\n\x1a\n"
# The groups of the wallpaper that a copy of it leaves out, by their ids: all of the ground, or
# only the two small peaks at its left, which are a group in the ground.
GROUND = "ground"
FOOTHILLS = "foothills"
# Where a group begins and where one ends.
GROUP = re.compile(r"<g\b|</g>")


def largest_frame(icon: bytes) -> bytes:
    """The 256-pixel frame of an icon file, which is a PNG file."""
    _, kind, count = struct.unpack_from("<HHH", icon)
    if kind != 1:
        raise ValueError("not an icon")
    for index in range(count):
        width, _, _, _, _, _, size, offset = struct.unpack_from("<BBBBHHII", icon, 6 + 16 * index)
        frame = icon[offset:offset + size]
        if width == 0 and frame.startswith(PNG):  # 0 stands for 256
            return frame
    raise ValueError("the icon has no PNG frame of 256 pixels")


def without(wallpaper: str, group: str) -> str:
    """The wallpaper without one of its groups, and without the groups in that group."""
    opening = f'<g id="{group}">'
    start = wallpaper.find(opening)
    if wallpaper.count(opening) != 1:
        raise ValueError(f"the wallpaper has to have one group with the id {group}")
    depth = 0
    for tag in GROUP.finditer(wallpaper, start):
        depth += -1 if tag.group() == "</g>" else 1
        if depth == 0:
            # The white space before the group goes with it, so that no empty line is left.
            return wallpaper[:start].rstrip() + wallpaper[tag.end():]
    raise ValueError(f"the group {group} of the wallpaper does not end")


def main() -> None:
    for folder in (IMAGES, SCREENSHOTS):
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir(parents=True)
    packed = SITE / "pictures" / "screenshots"
    for name in SHOWN:
        shutil.copy(packed / f"{name}.webp", SCREENSHOTS)
    # A folder has the pictures of one language, and the pages of that language show them all.
    for language in sorted(folder for folder in packed.iterdir() if folder.is_dir()):
        shutil.copytree(language, SCREENSHOTS / language.name)
    shutil.copy(RESOURCES / "icons" / "app" / "app-256.svg", IMAGES / "icon.svg")
    # The white drawing of the icon in the notification area: the taskbar of the pages is dark.
    shutil.copy(RESOURCES / "icons" / "tray" / "tray-32.svg", IMAGES / "tray.svg")
    shutil.copy(RESOURCES / "app.ico", IMAGES / "favicon.ico")
    (IMAGES / "icon.png").write_bytes(largest_frame((RESOURCES / "app.ico").read_bytes()))
    wallpaper = (SITE / "pictures" / "wallpaper.svg").read_text(encoding="utf-8")
    (IMAGES / "wallpaper.svg").write_text(wallpaper, encoding="utf-8", newline="\n")
    # For the places that are too low for the mountains.
    (IMAGES / "sky.svg").write_text(without(wallpaper, GROUND), encoding="utf-8", newline="\n")
    # For the first screen, where the words stand beside the photos: its left has no peaks.
    (IMAGES / "peaks.svg").write_text(without(wallpaper, FOOTHILLS), encoding="utf-8", newline="\n")
    for folder in (IMAGES, SCREENSHOTS):
        files = sum(file.is_file() for file in folder.rglob("*"))
        print(f"{files} files in {folder.relative_to(ROOT).as_posix()}")


if __name__ == "__main__":
    main()
