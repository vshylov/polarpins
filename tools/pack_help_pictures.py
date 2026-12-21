#!/usr/bin/env python3
"""Packs the pictures of the help, and copies of some of them for the site.

The program contains these pictures, and draws them itself, with the codecs that
every Windows has: PNG and JPEG XR. Each picture is packed both ways. It stays a
PNG file, which keeps every pixel, unless the JPEG XR file is less than half as
big. So a menu or a dialog, whose flat colors pack well, loses nothing, and a
picture with a photo in it loses what nobody sees and is some ten times smaller.

    python tools/pack_help_pictures.py out/screenshots/200 resources/help/img/screenshots

Windows itself packs the JPEG XR files, in tools/pack_jpeg_xr.ps1, so this runs
on Windows only.

The README and the site show some of the pictures, and a browser reads no JPEG
XR file. --site names a folder for copies of these pictures as WebP files:

    python tools/pack_help_pictures.py out/screenshots/200 resources/help/img/screenshots
        --site site/pictures/screenshots

A copy is packed without losses and with them, and the smaller file stays.

This needs Pillow, which nothing else in the repository does but
tools/make_help_ground.py: python -m pip install pillow.
tools/make_screenshots.ps1 runs this script.
"""

from __future__ import annotations

import argparse
import csv
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from itertools import repeat
from pathlib import Path

try:
    from PIL import Image, features
except ImportError:
    sys.exit("Packing the pictures needs Pillow: python -m pip install pillow")

HELPER = Path(__file__).resolve().parent / "pack_jpeg_xr.ps1"
ROOT = os.path.realpath(Path(__file__).parent.parent)
# The quality level of the codec of Windows for the colors: 1 loses nothing, 255 the most. At 40
# the pictures were nearer to the PNG files than the WebP files that the help had before.
JPEG_XR_QUALITY = 40
# A JPEG XR file has to be this many times smaller than the PNG file to take its place. Of the
# pictures of 2026-12, those with a photo were at least three times smaller, and every other one
# was larger than its PNG file or nearly as large.
WORTH_THE_LOSS = 2
# The pictures that README.md and the site show: see SHOWN in tools/site_assets.py.
ON_THE_WEB = ("cropboard_wnd", "photo_wnd_grip", "photo_wnds", "photomanager_wnd",
              "properties_wnd", "tray_icon_menu")
# The site shows the same pictures at 82. The text of a window showed no difference from the PNG
# file at 90, at one pixel of the picture to one of the screen.
WEBP_QUALITY = 90
# What a picture of the help can be packed as, here or by an earlier form of this script.
ENDINGS = (".png", ".jxr", ".webp")


def in_repository(folder: Path) -> Path:
    """The folder as a whole path on a drive, which has to be in the repository.

    The script deletes the pictures of a name that it writes in another packing, and agents run
    it. The pictures are made in out/screenshots, and go to the help and the site.
    """
    resolved = os.path.realpath(folder)
    if not re.fullmatch(r"[A-Za-z]:\\[^\"]*", resolved) or not resolved.startswith(ROOT + os.sep):
        raise SystemExit(f"{folder} is not a folder of the repository")
    return Path(resolved)


def powershell() -> str:
    found = shutil.which("pwsh") or shutil.which("powershell")
    if not found:
        sys.exit("Packing JPEG XR files needs PowerShell, which every Windows has")
    return found


def pack_jpeg_xr(source: Path, target: Path) -> dict[str, tuple[int, int]]:
    """Packs every PNG file of the folder, and returns the size of each file in pixels.

    The folder of the pictures is the working folder of PowerShell: nothing that the command
    line of this script had goes on the command line of PowerShell, which takes a word that
    begins with "-" for a parameter.
    """
    done = subprocess.run(
        [powershell(), "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(HELPER),
         "-Source", ".", "-Target", str(target), "-Quality", str(JPEG_XR_QUALITY)],
        cwd=source, capture_output=True, text=True, check=False)
    if done.returncode:
        sys.exit(f"The JPEG XR files could not be packed:\n{done.stderr or done.stdout}")
    return {row["Name"]: (int(row["Width"]), int(row["Height"]))
            for row in csv.DictReader(io.StringIO(done.stdout))}


def as_png(source: Path) -> tuple[bytes, tuple[int, int]]:
    """The picture as the smallest PNG file that Pillow makes, and its size in pixels."""
    with Image.open(source) as opened:
        picture = opened.convert("RGBA" if "A" in opened.getbands() else "RGB")
    out = io.BytesIO()
    picture.save(out, "PNG", optimize=True)
    return out.getvalue(), picture.size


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


def replace(target: Path, stem: str, name: str, data: bytes) -> None:
    """Writes the file, and removes the picture of this name in any other packing."""
    for ending in ENDINGS:
        other = target / (stem + ending)
        if other.name != name:
            other.unlink(missing_ok=True)
    (target / name).write_bytes(data)


def pack_folder(source: Path, target: Path, site: Path | None) -> None:
    pictures = sorted(source.glob("*.png"))
    if not pictures:
        sys.exit(f"There are no PNG files in {source}")
    web = [picture for picture in pictures if picture.stem in ON_THE_WEB] if site else []
    if site and len(web) != len(ON_THE_WEB):
        missing = sorted(set(ON_THE_WEB) - {picture.stem for picture in web})
        sys.exit(f"The site shows pictures that {source} does not have: {', '.join(missing)}")
    # Every picture is packed before the first one is written: the help changes as a whole.
    # Packing is slow, and the help has more than a hundred pictures: every processor packs.
    with tempfile.TemporaryDirectory() as scratch, ProcessPoolExecutor() as pool:
        sizes = pack_jpeg_xr(source, Path(scratch))
        exact = list(pool.map(as_png, pictures))
        copies = list(pool.map(as_webp, web, repeat(WEBP_QUALITY)))
        files = []
        for picture, (png, size) in zip(pictures, exact):
            packed = (Path(scratch) / f"{picture.stem}.jxr").read_bytes()
            if sizes.get(f"{picture.stem}.jxr") != size:
                sys.exit(f"{picture.name} has another size as a JPEG XR file")
            lossy = len(packed) * WORTH_THE_LOSS < len(png)
            files.append((picture, f"{picture.stem}.jxr" if lossy else f"{picture.stem}.png",
                          packed if lossy else png))
    before = after = 0
    print("Name,Width,Height")  # for tools/make_screenshots.ps1
    for (picture, name, data), (_, size) in zip(files, exact):
        replace(target, picture.stem, name, data)
        before += picture.stat().st_size
        after += len(data)
        print(f"{name},{size[0]},{size[1]}")
    print(f"{len(files)} pictures: {before // 1024} KB as they were made, {after // 1024} KB packed,"
          f" {sum(name.endswith('.jxr') for _, name, _ in files)} of them with losses",
          file=sys.stderr)
    if site:
        site.mkdir(parents=True, exist_ok=True)
        for picture, data in zip(web, copies):
            (site / f"{picture.stem}.webp").write_bytes(data)
        print(f"{len(web)} copies for the site: {sum(map(len, copies)) // 1024} KB",
              file=sys.stderr)


def main() -> None:
    parser = argparse.ArgumentParser(description="Packs the pictures of the help.")
    parser.add_argument("source", type=Path, help="the folder of the PNG files")
    parser.add_argument("target", type=Path, help="the folder for the packed files")
    parser.add_argument("--site", type=Path, metavar="FOLDER",
                        help="the folder for copies as WebP files of the pictures that the "
                             "README and the site show")
    arguments = parser.parse_args()
    if sys.platform != "win32":
        sys.exit("Windows packs the JPEG XR files: this runs on Windows only")
    if arguments.site and not features.check("webp"):
        sys.exit("This Pillow cannot write WebP files")
    target = in_repository(arguments.target)
    if not target.is_dir():
        sys.exit(f"There is no folder {arguments.target}")
    site = in_repository(arguments.site) if arguments.site else None
    pack_folder(in_repository(arguments.source), target, site)


if __name__ == "__main__":
    main()
