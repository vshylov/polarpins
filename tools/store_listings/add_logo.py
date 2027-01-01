"""Adds the icon of the program as the "App tile icon" of every Store listing.

    python tools/store_listings/add_logo.py EXPORT ICON OUTPUT

EXPORT  the folder with the .csv file that Partner Center has just exported
ICON    the picture of 300 x 300 pixels, a PNG file
OUTPUT  the folder to import with "Import folder": the file of the export with the row
        StoreLogo300x300 filled in for every language, and the picture beside it

Every other cell stays as Partner Center wrote it, the addresses of the pictures as well.
"""
import pathlib
import shutil
import sys

import listing_table
from listing_table import LANGUAGES_FROM, fail

FIELD = "StoreLogo300x300"
SIDE = 300


def main():
    if len(sys.argv) != 4:
        fail("usage: add_logo.py EXPORT ICON OUTPUT")
    export, icon, output = (pathlib.Path(argument).resolve() for argument in sys.argv[1:])
    file = listing_table.file_of(export)
    raw = file.read_bytes()
    rows = listing_table.rows_of(raw, file.name)
    if listing_table.size_of_png(icon) != (SIDE, SIDE):
        fail(f"{icon} is no PNG file of {SIDE} x {SIDE} pixels")
    if output.exists():
        fail(f"{output} is there already: remove it first")

    found = [row for row in rows if row[0] == FIELD]
    if len(found) != 1:
        fail(f"the file has {len(found)} rows {FIELD}")
    for column in range(LANGUAGES_FROM, len(rows[0])):
        found[0][column] = f"{output.name}/{icon.name}"

    # An export ends its last row as it likes: keep what it did.
    result = listing_table.bytes_of(rows, last_line_end=raw.endswith(b"\n"))
    output.mkdir(parents=True)
    (output / file.name).write_bytes(result)
    shutil.copyfile(icon, output / icon.name)
    print(f"{output.name}: {len(rows[0]) - LANGUAGES_FROM} languages, {len(result)} bytes")


if __name__ == "__main__":
    main()
