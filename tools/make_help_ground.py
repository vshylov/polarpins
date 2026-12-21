#!/usr/bin/env python3
"""Makes the two pictures that the page of the help stands on, from their drawings.

The help shows its page on the desktop of the site, under the icon of the
program. Both are drawings (SVG), and the program draws no drawings: it reads
pictures. Microsoft Edge renders each drawing, as tools/make_icon.ps1 has it
render the icons.

    python tools/make_help_ground.py

resources/help/img/wallpaper.jxr  site/pictures/wallpaper.svg, 3200 by 2000 pixels: twice the
                                  drawing, which a pane of 1600 px at a scale of 200% needs.
                                  The help makes smaller copies for smaller panes.
resources/help/img/logo.png       resources/icons/app/app-48.svg, 352 by 352 pixels with clear
                                  pixels around the shape: eight to each of the 44 px that the
                                  page gives the logo.

Run it when one of the drawings has changed, and build the program. This needs
Microsoft Edge and Pillow (python -m pip install pillow), and Windows itself
packs the wallpaper, in tools/pack_jpeg_xr.ps1.
"""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    sys.exit("Making the pictures needs Pillow: python -m pip install pillow")

ROOT = Path(__file__).resolve().parent.parent
HELPER = ROOT / "tools" / "pack_jpeg_xr.ps1"
TARGET = ROOT / "resources" / "help" / "img"
WALLPAPER = ROOT / "site" / "pictures" / "wallpaper.svg"
LOGO = ROOT / "resources" / "icons" / "app" / "app-48.svg"
# The drawing of the wallpaper in the pixels of a style sheet, and how many pixels of the
# picture each of them gets.
WALLPAPER_SIZE = (1600, 1000)
WALLPAPER_SCALE = 2
# The quality level of the codec of Windows, where 1 loses nothing and 255 the most. The sky
# is a slow change of dark colors, where a loss shows first: at 15 no pixel was more than 14
# steps of 255 off, and the file is a twelfth of the PNG file.
WALLPAPER_QUALITY = 15
LOGO_SIDE = 44
LOGO_SCALE = 8
# Edge makes no window narrower than this, so the logo is cut out of a wider page.
NARROWEST_PAGE = 500
PAGE = ('<!DOCTYPE html><html><body style="margin:0;overflow:hidden">'
        '<img src="{drawing}" width="{width}" height="{height}" style="display:block">'
        '</body></html>')


def edge() -> str:
    for folder in (os.environ.get("ProgramFiles(x86)"), os.environ.get("ProgramFiles")):
        program = Path(folder or "") / "Microsoft" / "Edge" / "Application" / "msedge.exe"
        if folder and program.is_file():
            return str(program)
    sys.exit("Microsoft Edge is needed to render the drawings")


def powershell() -> str:
    found = shutil.which("pwsh") or shutil.which("powershell")
    if not found:
        sys.exit("Packing a JPEG XR file needs PowerShell, which every Windows has")
    return found


def render(work: Path, drawing: Path, size: tuple[int, int], scale: int, clear: bool) -> Image.Image:
    """The drawing as Edge shows it at this size, with `scale` pixels to each of its own."""
    page = work / "page.html"
    page.write_text(PAGE.format(drawing=drawing.as_uri(), width=size[0], height=size[1]),
                    encoding="utf-8")
    shot = work / f"{drawing.stem}.png"
    command = [
        edge(), "--headless=new", "--disable-gpu", "--hide-scrollbars", "--no-first-run",
        f"--user-data-dir={work / 'edge-profile'}", f"--force-device-scale-factor={scale}",
        f"--window-size={max(size[0], NARROWEST_PAGE)},{size[1]}", f"--screenshot={shot}",
    ]
    if clear:
        command.append("--default-background-color=00000000")
    subprocess.run(command + [page.as_uri()], check=True, capture_output=True, timeout=180)
    if not shot.is_file():
        sys.exit(f"Edge did not render {drawing.name}")
    with Image.open(shot) as opened:
        picture = opened.convert("RGBA" if clear else "RGB")
    wanted = (size[0] * scale, size[1] * scale)
    if picture.width < wanted[0] or picture.height != wanted[1]:
        sys.exit(f"The picture of {drawing.name} is {picture.width}x{picture.height}, not "
                 f"{wanted[0]}x{wanted[1]}")
    return picture.crop((0, 0, *wanted))


def main() -> None:
    if sys.platform != "win32":
        sys.exit("Windows packs the wallpaper: this runs on Windows only")
    TARGET.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as scratch:
        work = Path(scratch)
        logo = render(work, LOGO, (LOGO_SIDE, LOGO_SIDE), LOGO_SCALE, clear=True)
        logo.save(TARGET / "logo.png", "PNG", optimize=True)

        source = work / "source"
        source.mkdir()
        render(work, WALLPAPER, WALLPAPER_SIZE, WALLPAPER_SCALE, clear=False).save(
            source / "wallpaper.png", "PNG")
        done = subprocess.run(
            [powershell(), "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(HELPER),
             "-Source", str(source), "-Target", str(TARGET), "-Quality", str(WALLPAPER_QUALITY)],
            capture_output=True, text=True, check=False)
        if done.returncode:
            sys.exit(f"The wallpaper could not be packed:\n{done.stderr or done.stdout}")
    for name in ("wallpaper.jxr", "logo.png"):
        print(f"{name}: {(TARGET / name).stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
