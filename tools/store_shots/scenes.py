#!/usr/bin/env python3
"""The scenes of the pictures for the page in the Microsoft Store.

tools/make_store_screenshots.ps1 runs this script twice:

    python tools/store_shots/scenes.py prepare FOLDER [--languages de,ja] [--scenes 1,6]
        writes what Windows Sandbox needs: `images`, a profile for each language and each
        arrangement of photos, and plan.json, which session.ps1 follows.
    python tools/store_shots/scenes.py cut CAPTURED OUTPUT
        cuts the finished pictures out of those of the whole screen.

The photos are those of the help, in tools/help_shots/photos, and the words under them are in
captions.toml. Positions are logical pixels of a screen of 1280 x 720 at a scale of 200%, where
the taskbar has the lowest 48.

This needs Python 3.11 and Pillow (python -m pip install pillow).
"""

from __future__ import annotations

import argparse
import json
import math
import os
import re
import sys
import tomllib
from dataclasses import dataclass
from pathlib import Path

try:
    from PIL import Image, ImageFont
except ImportError:
    sys.exit("Making the pictures needs Pillow: python -m pip install pillow")

ROOT = Path(__file__).resolve().parents[2]
PHOTOS = ROOT / "tools" / "help_shots" / "photos"
CAPTIONS = Path(__file__).with_name("captions.toml")
LISTINGS = ROOT / "packaging" / "store" / "listing"
LANGUAGES = ROOT / "resources" / "languages"
COMMANDS = ROOT / "src" / "ui" / "commands.hpp"
MESSAGES = ROOT / "src" / "app" / "main_window_messages.hpp"
# The language of the texts in the program itself, which has no file.
BUILT_IN = "en-US"

SCALE = 2
SCREEN = (1280 * SCALE, 720 * SCALE)
# What a photo on the desktop can show of its picture, and some more for the Crop Board.
LONGEST_SIDE = 2000

HAND, BOOK = "Segoe Print", "Georgia"
FONT_FILES = {HAND: "segoepr.ttf", BOOK: "georgia.ttf"}
LARGEST_FONT = 20  # kMaxFontSize in core/photo.hpp
WHITE, CREAM = "250 250 247", "255 240 205"
WHOLE = "0 0 0 0"


@dataclass(frozen=True)
class Photo:
    """A photo on the desktop, by its middle and its longer side.

    No side is longer than a third of the height of the screen, 240 here: the program sees to
    that (MaxSideLengthFor in core/placement.cpp)."""

    picture: str
    x: int
    y: int
    side: int
    angle: float
    caption: str = ""
    font: str = ""
    size: int = 0
    crop: str = WHOLE
    frame: int = 6
    color: str = WHITE


SHADOW = 8
DOG = Photo("dog", 862, 428, 240, 356, "summer", HAND, 14, crop="0 0.03 1 0.9375")
# From the bottom to the top.
DESK = (
    Photo("road", 236, 150, 240, 355),
    Photo("houses", 162, 336, 240, 7),
    Photo("mona_lisa", 370, 234, 240, 4, "mona_lisa", BOOK, 12),
    Photo("gourds", 322, 454, 240, 356, "october", HAND, 13),
    Photo("stairs", 860, 184, 236, 353),
    Photo("antelope", 1132, 446, 240, 8),
    Photo("sloth", 1030, 246, 240, 4, "sunday", BOOK, 12),
    DOG,
)
# Its last photo is turned and made larger.
GRIP = (
    Photo("road", 366, 214, 236, 354),
    Photo("gourds", 388, 480, 240, 5, "october", HAND, 13),
    Photo("stairs", 1010, 494, 236, 353),
    Photo("sloth", 930, 256, 236, 6, "sunday", BOOK, 12),
    Photo("mona_lisa", 640, 336, 190, 0, "mona_lisa", BOOK, 12),
)
TURNED, GROWN = 348, 236
# Its last photo has its properties open.
STYLE = (
    Photo("gourds", 1010, 486, 240, 5, "october", HAND, 13),
    Photo("houses", 236, 214, 240, 353),
    Photo("dog", 392, 344, 240, 356, "summer", HAND, 18, frame=8, color=CREAM),
)
# Its last photo is on the Crop Board. The head of the dog lies where two lines of the grid
# cross.
CROP = (*DESK[:-1], Photo("dog", 862, 428, 240, 356, "summer", HAND, 14,
                          crop="0.02 0.075 0.75 0.6"))
PROFILES = {"desk": DESK, "grip": GRIP, "style": STYLE, "crop": CROP}

# The part of the screen that a picture shows, pixel for pixel: left, top, width and height. The
# grip, the properties and the menu are small on a whole screen. The Store wants 1366 x 768 or more.
SCENES = {
    1: (0, 0, *SCREEN),  # the desktop
    2: (380, 200, 1792, 1008),  # the grip
    3: (240, 150, 1920, 1080),  # the properties
    4: (0, 0, *SCREEN),  # the Crop Board
    5: (0, 0, *SCREEN),  # the Photo Manager
    6: (960, 540, 1600, 900),  # the menu of the icon near the clock
}


def split(text: str) -> list[str]:
    return [part.strip() for part in text.split(",") if part.strip()]


def read_captions() -> dict[str, dict[str, str]]:
    captions = tomllib.loads(CAPTIONS.read_text(encoding="utf-8"))
    listed = {file.stem for file in LISTINGS.glob("*.md")}
    if listed != set(captions):
        differ = ", ".join(sorted(listed ^ set(captions)))
        sys.exit(f"{CAPTIONS.name} and {LISTINGS.name} do not have the same languages: {differ}")
    return captions


def language_of_program(code: str) -> dict[str, str]:
    """The name of a language in the options of the program, and the font it asks for."""
    if code == BUILT_IN:
        return {"id": "", "font": ""}
    for file in LANGUAGES.glob("*.ini"):
        text = file.read_text(encoding="utf-8-sig")
        locales = re.search(r"^Locale=(.*)$", text, re.MULTILINE)
        if locales and code.lower() in split(locales[1].lower()):
            font = re.search(r"^Font=(.*)$", text, re.MULTILINE)
            return {"id": file.stem, "font": font[1].strip() if font else ""}
    sys.exit(f"No file of {LANGUAGES} is for {code}")


def numbers_of_commands() -> dict[str, int]:
    """The commands by their names, as the smoke tests take them from the same list."""
    text = re.sub(r"//.*", "", COMMANDS.read_text(encoding="utf-8"))
    body = re.search(r"enum class Command[^{]*\{([^}]*)\}", text)
    numbers: dict[str, int] = {}
    number = -1
    for item in split(body[1] if body else ""):
        name, _, value = item.partition("=")
        number = int(value) if value else number + 1
        numbers[name.strip()] = number
    return numbers


def number_of_message(name: str) -> int:
    found = re.search(rf"\b{name} = WM_APP \+ (\d+);", MESSAGES.read_text(encoding="utf-8"))
    if not found:
        sys.exit(f"{MESSAGES} has no {name}")
    return 0x8000 + int(found[1])


def size_of_photo(photo: Photo, side: float, aspect: float) -> tuple[float, float]:
    """The width and the height of a photo, as ComputePhotoSize has them (core/photo_layout.cpp)."""
    edges = side * photo.frame / 100 * 2
    bottom = side * photo.frame / 100 * 1.9
    aspect = min(max(aspect, 0.5), 1.5)
    if aspect <= 1:
        return (side - edges - bottom) * aspect + edges, side
    return side, (side - edges) / aspect + edges + bottom


def grip_of(photo: Photo, side: float, angle: float, aspect: float) -> list[int]:
    """Where the middle of the grip is on the screen, in pixels."""
    reach = size_of_photo(photo, side, aspect)[0] / 2
    turn = math.radians(angle)
    return [round((photo.x + reach * math.cos(turn)) * SCALE),
            round((photo.y + reach * math.sin(turn)) * SCALE)]


def font_size(text: str, font: str, size: int) -> int:
    """The size at which the letters are as large as those of "Hx" at the given one.

    The program fits a caption by the height of its ink. So a word with a mark on a capital
    letter and a letter below the line would have letters half as large as the others."""
    if font not in FONT_FILES:
        return size
    file = Path(os.environ["WINDIR"]) / "Fonts" / FONT_FILES[font]
    letters = ImageFont.truetype(str(file), 1000)

    def height(word: str) -> float:
        _, top, _, bottom = letters.getbbox(word, anchor="ls")
        return bottom - top

    return min(LARGEST_FONT, round(size * height(text) / height("Hx")))


def lines_of_photo(number: int, photo: Photo, words: dict[str, str]) -> list[str]:
    lines = [
        f"[{number:05}]",
        f"Picture={photo.picture}.jpg",
        # The file counts the shadow as a part of the side.
        f"SideLength={photo.side + SHADOW}",
        f"Angle={photo.angle}",
        f"OrderNum={number}",
        f"Position.X={photo.x * SCALE}",
        f"Position.Y={photo.y * SCALE}",
        "ScreenBounds.X=0",
        "ScreenBounds.Y=0",
        f"ScreenBounds.Width={SCREEN[0]}",
        f"ScreenBounds.Height={SCREEN[1]}",
        f"ScreenBounds.Scale={SCALE}",
        f"CropRatio={photo.crop}",
        f"Properties.Frame.Width={photo.frame}",
        f"Properties.Frame.Color={photo.color}",
        f"Properties.Shadow.Width={SHADOW}",
        "Properties.Shadow.Color=0 0 0",
        "Properties.TextAlign=1",
    ]
    if photo.caption:
        text = words[photo.caption]
        font = words.get("font", photo.font)
        lines += [
            f"Properties.Text={text}",
            f"Properties.Font.Name={font}",
            f"Properties.Font.Size={font_size(text, font, photo.size)}",
            "Properties.Font.Color=45 45 60",
        ]
    return lines


def write_ini(file: Path, lines: list[str]) -> None:
    text = "\r\n".join(["[Format]", "Version=2", *lines, ""])
    file.write_text(text, encoding="utf-16", newline="")


def write_profiles(folder: Path, language: str, words: dict[str, str]) -> None:
    for name, photos in PROFILES.items():
        profile = folder / name
        profile.mkdir(parents=True)
        lines = []
        for number, photo in enumerate(photos, 1):
            lines += lines_of_photo(number, photo, words)
        write_ini(profile / "photos.ini", lines)
        # The grid by the rule of thirds, and thumbnails that fill the Photo Manager.
        write_ini(profile / "options.ini", [
            "[Program]", f"Language={language}", "[Photos]", f"IdCounter={len(photos) + 1}",
            "[CropBoard]", "Grid=1", "[PhotoManager]", "ThumbSize=4"])


def write_images(folder: Path) -> dict[str, float]:
    """The pictures of all the photos. Returns how wide each is for its height."""
    folder.mkdir(parents=True)
    aspects = {}
    for name in sorted({photo.picture for photos in PROFILES.values() for photo in photos}):
        with Image.open(PHOTOS / f"{name}.jpg") as picture:
            aspects[name] = picture.width / picture.height
            picture.thumbnail((LONGEST_SIDE, LONGEST_SIDE), Image.Resampling.LANCZOS)
            picture.save(folder / f"{name}.jpg", quality=94)
    return aspects


def prepare(target: Path, languages: list[str], scenes: list[int]) -> None:
    captions = read_captions()
    unknown = set(languages) - set(captions)
    if unknown:
        sys.exit(f"{CAPTIONS.name} does not have {', '.join(sorted(unknown))}")
    if not set(scenes) <= set(SCENES):
        sys.exit(f"The scenes are {min(SCENES)} to {max(SCENES)}")

    aspects = write_images(target / "images")
    planned = []
    for code in languages or captions:
        words = captions[code]
        program = language_of_program(code)
        write_profiles(target / code, program["id"], words)
        planned.append({"code": code, "culture": words["culture"], "menuFont": program["font"]})

    commands = numbers_of_commands()
    turned = GRIP[-1]
    aspect = aspects[turned.picture]
    plan = {
        "scenes": scenes or list(SCENES),
        "languages": planned,
        "photos": {name: len(photos) for name, photos in PROFILES.items()},
        "messages": {"tray": number_of_message("kTrayMessage"),
                     "command": number_of_message("kDeferredCommandMessage")},
        "commands": {"photoManager": commands["PhotoManager"],
                     "properties": commands["Properties"], "crop": commands["Crop"]},
        "turned": {"middle": [turned.x * SCALE, turned.y * SCALE],
                   "from": grip_of(turned, turned.side, turned.angle, aspect),
                   "to": grip_of(turned, GROWN, TURNED, aspect)},
    }
    (target / "plan.json").write_text(json.dumps(plan, indent=1), encoding="utf-8")


def cut(captured: Path, output: Path) -> None:
    count = 0
    for file in sorted(captured.glob("*/[1-9].png")):
        left, top, width, height = SCENES[int(file.stem)]
        folder = output / file.parent.name
        folder.mkdir(parents=True, exist_ok=True)
        with Image.open(file) as screen:
            if screen.size != SCREEN:
                sys.exit(f"{file} is not {SCREEN[0]} x {SCREEN[1]} pixels")
            part = screen.convert("RGB").crop((left, top, left + width, top + height))
            part.save(folder / file.name)
        count += 1
    print(count)  # for tools/make_store_screenshots.ps1


def main() -> None:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    steps = parser.add_subparsers(dest="step", required=True)
    preparing = steps.add_parser("prepare")
    preparing.add_argument("target", type=Path)
    preparing.add_argument("--languages", type=split, default=[])
    preparing.add_argument("--scenes", type=split, default=[])
    cutting = steps.add_parser("cut")
    cutting.add_argument("captured", type=Path)
    cutting.add_argument("output", type=Path)
    options = parser.parse_args()
    if options.step == "prepare":
        prepare(options.target, options.languages, [int(scene) for scene in options.scenes])
    else:
        cut(options.captured, options.output)


if __name__ == "__main__":
    main()
