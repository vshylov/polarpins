"""Puts pictures of the screen on a sheet, and says what differs between them.

For the pictures that tools/video_frames.ps1 takes out of a recording of the screen, and for
those that tools/desk_in_sandbox.ps1 brings back in its folder "frames".

    python tools/frame_sheets.py changes FRAMES SHEET [--threshold 0.6] [--columns 4] [--width 470]
    python tools/frame_sheets.py strip FRAMES PREFIX SHEET [--columns 3] [--width 620]
    python tools/frame_sheets.py photos PHOTOS_INI BEFORE DURING SHIFT_X SHIFT_Y [--scale 1]

changes  prints for every picture of the folder how much it differs from the one before, and
         puts the first one and each that differs by more than the threshold on the sheet.
strip    puts the pictures whose names begin with PREFIX on the sheet, in the order of their
         names, each under the rest of its name.
photos   says for each photo of a profile, from the lowest to the highest, whether the picture
         DURING shows the same at the center of the photo as the picture BEFORE. SHIFT_X and
         SHIFT_Y are the place of the left top corner of the pictures on the screen, and
         --scale is how many pixels of a picture one pixel of the screen takes: 0.5 for the
         pictures of tools/desk_in_sandbox.ps1, whose notes say where their part of the
         screen begins.

The extension of SHEET says what kind of picture it is to be. Needs Pillow.
"""

import argparse
import pathlib
import sys

from PIL import Image, ImageChops, ImageDraw, ImageStat

PICTURES = {".bmp", ".img", ".jpeg", ".jpg", ".png"}
# The room for the name over a picture, and the room that the center of a photo needs.
LABEL = 16
EDGE = 4


def full_path(text):
    return pathlib.Path(text).resolve()


def one_or_more(text):
    number = int(text)
    if number < 1:
        raise argparse.ArgumentTypeError("has to be 1 or more")
    return number


def pictures_of(folder, sheet, prefix=""):
    """The pictures of the folder whose names begin so, in the order of their names.

    Without the sheet itself, which an earlier run may have left among them.
    """
    names = sorted(path for path in folder.iterdir()
                   if path.suffix.lower() in PICTURES and path.name.startswith(prefix)
                   and path != sheet)
    if not names:
        sys.exit(f"{folder} has no pictures whose names begin with '{prefix}'")
    return names


def narrowed(path, width):
    picture = Image.open(path).convert("RGB")
    return picture.resize((width, picture.height * width // picture.width))


def save_sheet(cells, columns, sheet):
    """Saves the pairs of a name and a picture in rows, and returns the size of the sheet."""
    columns = min(columns, len(cells))
    rows = (len(cells) + columns - 1) // columns
    cell_width, cell_height = cells[0][1].size
    result = Image.new("RGB", (columns * cell_width, rows * (cell_height + LABEL)), "white")
    draw = ImageDraw.Draw(result)
    for index, (label, picture) in enumerate(cells):
        x = (index % columns) * cell_width
        y = (index // columns) * (cell_height + LABEL)
        draw.text((x + 4, y + 2), label, fill="black")
        result.paste(picture, (x, y + LABEL))
    result.save(sheet)
    return result.size


def changes(arguments):
    names = pictures_of(arguments.frames, arguments.sheet)
    chosen = []
    previous = None
    for name in names:
        picture = narrowed(name, arguments.width)
        change = 0.0
        if previous is not None:
            change = sum(ImageStat.Stat(ImageChops.difference(picture, previous)).mean) / 3
        if previous is None or change > arguments.threshold:
            chosen.append((name.stem, picture))
        print(f"{name.stem} {change:6.2f}" + ("  *" if change > arguments.threshold else ""))
        previous = picture
    width, height = save_sheet(chosen, arguments.columns, arguments.sheet)
    print(f"{len(chosen)} of {len(names)} pictures on the sheet, {width}x{height}")


def strip(arguments):
    names = pictures_of(arguments.frames, arguments.sheet, arguments.prefix)
    cells = [(name.stem[len(arguments.prefix):], narrowed(name, arguments.width))
             for name in names]
    width, height = save_sheet(cells, arguments.columns, arguments.sheet)
    print(f"{len(cells)} pictures on the sheet, {width}x{height}")


def photos_of(ini):
    """The photos of a list of photos, from the lowest to the highest."""
    data = ini.read_bytes()
    text = data.decode("utf-16" if data[:2] in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig")
    found = []
    current = None
    for line in text.splitlines():
        if line.startswith("[") and line.endswith("]"):
            current = {}
            if line != "[Format]":
                found.append(current)
        elif current is not None and "=" in line:
            key, value = line.split("=", 1)
            current[key] = value
    return sorted(found, key=lambda photo: int(photo.get("OrderNum", 0)))


def same_at(before, during, x, y):
    """Three places near the center, against the noise of a video."""
    votes = 0
    for dx, dy in ((0, 0), (-3, 2), (3, -2)):
        one = before.getpixel((x + dx, y + dy))
        other = during.getpixel((x + dx, y + dy))
        votes += sum(abs(a - b) for a, b in zip(one, other)) < 60
    return votes >= 2


def photos(arguments):
    before = Image.open(arguments.before).convert("RGB")
    during = Image.open(arguments.during).convert("RGB")
    width = min(before.width, during.width)
    height = min(before.height, during.height)
    row = ""
    for photo in photos_of(arguments.ini):
        x = round((float(photo.get("Position.X", 0)) - arguments.shift_x) * arguments.scale)
        y = round((float(photo.get("Position.Y", 0)) - arguments.shift_y) * arguments.scale)
        if not (EDGE <= x < width - EDGE and EDGE <= y < height - EDGE):
            row += " "
        elif same_at(before, during, x, y):
            row += "."
        else:
            row += "x"
    inside = len(row) - row.count(" ")
    print(f"{inside} of {len(row)} photos have their centers in the pictures. From the lowest "
          "to the highest, . is the same and x another:")
    for start in range(0, len(row), 50):
        print(f"{start:4d}  {row[start:start + 50]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    commands = parser.add_subparsers(dest="command", required=True)

    command = commands.add_parser("changes")
    command.add_argument("frames", type=full_path)
    command.add_argument("sheet", type=full_path)
    command.add_argument("--threshold", type=float, default=0.6)
    command.add_argument("--columns", type=one_or_more, default=4)
    command.add_argument("--width", type=one_or_more, default=470)
    command.set_defaults(run=changes)

    command = commands.add_parser("strip")
    command.add_argument("frames", type=full_path)
    command.add_argument("prefix")
    command.add_argument("sheet", type=full_path)
    command.add_argument("--columns", type=one_or_more, default=3)
    command.add_argument("--width", type=one_or_more, default=620)
    command.set_defaults(run=strip)

    command = commands.add_parser("photos")
    command.add_argument("ini", type=full_path)
    command.add_argument("before", type=full_path)
    command.add_argument("during", type=full_path)
    command.add_argument("shift_x", type=int)
    command.add_argument("shift_y", type=int)
    command.add_argument("--scale", type=float, default=1.0)
    command.set_defaults(run=photos)

    arguments = parser.parse_args()
    arguments.run(arguments)


if __name__ == "__main__":
    main()
