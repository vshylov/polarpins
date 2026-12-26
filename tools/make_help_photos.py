#!/usr/bin/env python3
"""Makes the photos that the program shows in the pictures of its help.

The program draws those pictures itself, and has the photos in them built in: smaller copies
of the files in tools/help_shots/photos, which are as they came. A copy is as large as the
largest scale needs it, 300%, where the program shows it large, and much smaller where it is
only a thumbnail in the Photo Manager.

    python tools/make_help_photos.py

writes resources/help/photos. Run it after a photo has changed, and build the program again.

This needs Pillow: python -m pip install pillow.
"""

from __future__ import annotations

import sys
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    sys.exit("Making the photos needs Pillow: python -m pip install pillow")

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "tools" / "help_shots" / "photos"
TARGET = ROOT / "resources" / "help" / "photos"

# The longer side of each copy, in pixels. On the desktop a photo is up to 290 logical pixels
# long, which are 870 at 300%. The Crop Board shows the Mona Lisa as large as it is, so that
# one stays as it came. A thumbnail of the Photo Manager is 128 logical pixels at most.
LARGE = 900
THUMBNAIL = 480
SIDES = {
    "mona_lisa.jpg": None,
    "houses.jpg": LARGE,
    "dog.jpg": LARGE,
    "sloth.jpg": LARGE,
    "antelope.jpg": THUMBNAIL,
    "gourds.jpg": THUMBNAIL,
    "road.jpg": THUMBNAIL,
    "stairs.jpg": THUMBNAIL,
}
QUALITY = 85


def main() -> None:
    TARGET.mkdir(parents=True, exist_ok=True)
    total = 0
    for name, side in SIDES.items():
        image = Image.open(SOURCE / name).convert("RGB")
        if side and max(image.size) > side:
            scale = side / max(image.size)
            size = (round(image.width * scale), round(image.height * scale))
            image = image.resize(size, Image.Resampling.LANCZOS)
        # Nothing of the file but the pixels: no mark of a camera, a place or a program.
        image.save(TARGET / name, "JPEG", quality=QUALITY, optimize=True, progressive=False)
        written = (TARGET / name).stat().st_size
        total += written
        print(f"{name}: {image.width} x {image.height}, {written // 1024} KB")
    print(f"{total // 1024} KB in all")


if __name__ == "__main__":
    main()
