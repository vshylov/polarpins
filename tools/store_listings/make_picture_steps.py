"""Makes the folders that bring the pictures of the Store listings into Partner Center, one
language at a time, after the texts have been imported.

    python tools/store_listings/make_picture_steps.py TEXTS FULL PICTURES OUTPUT

TEXTS     the folder with the .csv file of the texts alone, as it was imported:
          fill_listings.py --no-pictures --no-terms makes it
FULL      the folder with the .csv file that has everything, which verify_listings.py has checked
PICTURES  the pictures for the page, as <language>/<number>.png
OUTPUT    where the folders go: NN-<language>, each with one .csv file and its pictures

A folder is imported with "Import folder", in the order of the numbers. Its file has the texts as
they were imported, the pictures of its own language, and the captions of its language and of
those before it: an empty cell of a text takes the text away in Partner Center, and an empty cell
of a picture leaves the picture there as it is. The last folder has only a file, for "Import
.csv": everything but the pictures, with the terms of the license.
verify_picture_steps.py checks the folders.
"""
import copy
import pathlib
import re
import shutil
import sys

import listing_table
from listing_table import LANGUAGES_FROM, fail

# English first, then the two that the owner reads, then the others by their names.
FIRST = ["en-us", "ru", "uk"]
PICTURE = re.compile(r"^DesktopScreenshot(\d+)$")
CAPTION = re.compile(r"^DesktopScreenshotCaption(\d+)$")
TERMS = "AdditionalLicenseTerms"


def write(path, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(listing_table.bytes_of(rows))


def step_of(base, whole, done, source_folder, folder):
    """The rows of the file of a folder, whose pictures are copied into it. Returns the rows and
    the number of the pictures."""
    head = base[0]
    tag = done[-1]
    rows = copy.deepcopy(base)
    count = 0
    for row, source in zip(rows, whole):
        if CAPTION.match(row[0]):
            for earlier in done:
                row[head.index(earlier)] = source[head.index(earlier)]
        picture = PICTURE.match(row[0])
        if picture and source[head.index(tag)]:
            file = f"{picture.group(1)}.png"
            folder.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source_folder / file, folder / file)
            row[head.index(tag)] = f"{folder.name}/{file}"
            count += 1
    return rows, count


def main():
    if len(sys.argv) != 5:
        fail("usage: make_picture_steps.py TEXTS FULL PICTURES OUTPUT")
    texts, full, pictures, output = (pathlib.Path(argument).resolve() for argument in sys.argv[1:])
    name = listing_table.file_of(texts).name
    base = listing_table.read(texts)
    whole = listing_table.read(full)
    head = base[0]
    if head != whole[0] or [row[:3] for row in base] != [row[:3] for row in whole]:
        fail("the two files do not have the same rows and columns")
    if output.exists():
        fail(f"{output} is there already: remove it first")
    folders = {path.name.lower(): path for path in pictures.iterdir() if path.is_dir()}
    tags = head[LANGUAGES_FROM:]
    if sorted(tags) != sorted(folders):
        fail(f"the columns {sorted(tags)} are not the folders {sorted(folders)}")
    order = FIRST + sorted(tag for tag in tags if tag not in FIRST)

    done = []
    for step, tag in enumerate(order, start=1):
        done.append(tag)
        folder = output / f"{step:02}-{folders[tag].name}"
        rows, count = step_of(base, whole, done, folders[tag], folder)
        write(folder / name, rows)
        print(f"{folder.name}: {count} pictures")

    # Last, without pictures: every caption once more, and the terms of the license.
    rows = copy.deepcopy(base)
    for row, source in zip(rows, whole):
        if CAPTION.match(row[0]) or row[0] == TERMS:
            row[LANGUAGES_FROM:] = source[LANGUAGES_FROM:]
    last = output / f"{len(order) + 1:02}-terms"
    write(last / name, rows)
    print(f"{last.name}: the file alone")


if __name__ == "__main__":
    main()
