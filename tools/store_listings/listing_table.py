"""What the scripts of this folder share: the file of the Store listings as Partner Center
exports it, and where the sources of the listings are in the repository.

The file is a CSV file in UTF-8 with a byte order mark and the line ends of Windows. It has a row
for each field, and after the columns "Field", "ID", "Type (Type)" and "default" a column for
each language. packaging/store/submission.md, "Importing the listings", says what goes where.
"""
import csv
import io
import pathlib
import sys

BOM = b"\xef\xbb\xbf"
FIRST_COLUMNS = ["Field", "ID", "Type (Type)", "default"]
# The number of the first column of a language.
LANGUAGES_FROM = len(FIRST_COLUMNS)

ROOT = pathlib.Path(__file__).resolve().parents[2]
LISTINGS = ROOT / "packaging" / "store" / "listing"
SUBMISSION = ROOT / "packaging" / "store" / "submission.md"
# The scripts take the limits of a listing from tools/check_repo.py, and those that check read
# the listings as it does: after this module, they can import it.
sys.path.insert(0, str(ROOT / "tools"))


def fail(text):
    sys.exit(f"{pathlib.Path(sys.argv[0]).name}: {text}")


def file_of(folder):
    """The one .csv file of a folder."""
    files = sorted(folder.glob("*.csv"))
    if len(files) != 1:
        fail(f"{folder} has {len(files)} .csv files, not one")
    return files[0]


def rows_of(raw, name):
    """The rows of a file that has these bytes."""
    if not raw.startswith(BOM):
        fail(f"{name} does not begin as an export does")
    return list(csv.reader(io.StringIO(raw[len(BOM):].decode("utf-8"), newline="")))


def read(folder):
    """The rows of the one .csv file of a folder."""
    file = file_of(folder)
    return rows_of(file.read_bytes(), file.name)


def bytes_of(rows, last_line_end=False):
    """The file of these rows. An export of the listings has no line end after its last row."""
    out = io.StringIO(newline="")
    csv.writer(out, lineterminator="\r\n").writerows(rows)
    text = out.getvalue() if last_line_end else out.getvalue().removesuffix("\r\n")
    return BOM + text.encode("utf-8")


def listing_files():
    """The files of the listings by the names of their columns, which have small letters."""
    return {path.stem.lower(): path for path in LISTINGS.glob("*.md")}


def size_of_png(path):
    """The width and the height of a PNG file."""
    with path.open("rb") as file:
        head = file.read(24)
    if head[:8] != b"\x89PNG\r\n\x1a\n" or head[12:16] != b"IHDR":
        fail(f"{path} is no PNG file")
    return int.from_bytes(head[16:20], "big"), int.from_bytes(head[20:24], "big")
