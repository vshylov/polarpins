"""Fills the CSV file that Partner Center exported for the Store listings of Polar Pins.

    python tools/store_listings/fill_listings.py FOLDER PICTURES [OPTIONS]

FOLDER    the folder to import, with the one .csv file that Partner Center exported
PICTURES  the pictures for the page, as <language>/<number>.png:
          tools/make_store_screenshots.ps1 makes them

The texts come from packaging/store/listing/<language>.md and packaging/store/submission.md, and
go into the column of each language. The pictures are copied to FOLDER/screenshots/<language>,
and their cells name them with the name of FOLDER in front, as Partner Center wants it. Nothing
is written into the column "default", and a cell that this script does not fill stays as it is:
so does the row ReleaseNotes, "What's new in this version".

The options: with --check nothing is written, and the file is compared with what the script
would write. --no-pictures and --no-terms are for an import in small steps: the texts alone, and
the terms of the license left out. Partner Center took nothing larger in 2026-12, see
submission.md, "Importing the listings". verify_listings.py reads the result back in another way.
"""
import pathlib
import re
import shutil
import sys

import listing_table
from listing_table import LANGUAGES_FROM, fail

import check_repo  # In tools, which listing_table has put into the path.

MARK = re.compile(r"^(?:- |\d+\. )")
# The parts of a listing file, as their headings name them.
SHORT = "Short description"
DESCRIPTION = "Description"
FEATURES = "Features"
SEARCH_TERMS = "Search terms"
CAPTIONS = "Screenshot captions"
NEEDED = (SHORT, DESCRIPTION, FEATURES, SEARCH_TERMS, CAPTIONS)
# Partner Center: how many, and how long each may be.
LIMITS = {name: check_repo.LISTING_LIMITS[name] for name in (FEATURES, SEARCH_TERMS, CAPTIONS)}
LONGEST_DESCRIPTION = check_repo.LISTING_LIMITS[DESCRIPTION][1]
LONGEST_SHORT_DESCRIPTION = check_repo.LISTING_LIMITS[SHORT][1]
# In submission.md: the heading of the terms, and the fence of the block that has them.
TERMS_HEADING = "### Additional license terms\n"
TERMS_BEGIN = "\n```text\n"
TERMS_END = "\n```\n"
WORDS_OF_SEARCH_TERMS = 21
SMALLEST = (1366, 768)
LARGEST_FILE = 50 * 1024 * 1024
OPTIONS = {"--check", "--no-pictures", "--no-terms"}


def listing(path):
    """The parts of a listing file: the description as it is, the others line by line."""
    parts = {}
    name = None
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith("## "):
            name = line[3:]
            parts[name] = []
        elif name:
            parts[name].append(line)
    for name, lines in parts.items():
        if name == DESCRIPTION:
            parts[name] = "\r\n".join(lines).strip("\r\n")
        else:
            parts[name] = [MARK.sub("", line) for line in lines if line.strip()]
    for name in NEEDED:
        if not parts.get(name):
            fail(f"{path.name} has no {name}")
    if len(parts[SHORT]) != 1:
        fail(f"{path.name}: the short description is not one line")
    return parts


def within_limits(path):
    """The parts of a listing file, which Partner Center would take."""
    parts = listing(path)
    for name, (most, longest) in LIMITS.items():
        if len(parts[name]) > most:
            fail(f"{path.name}: {name} has more than {most} lines")
        if any(len(line) > longest for line in parts[name]):
            fail(f"{path.name}: {name} has a line of more than {longest} characters")
    if (len(parts[DESCRIPTION]) > LONGEST_DESCRIPTION
            or len(parts[SHORT][0]) > LONGEST_SHORT_DESCRIPTION):
        fail(f"{path.name}: a description is too long")
    words = sum(len(term.split()) for term in parts[SEARCH_TERMS])
    if words > WORDS_OF_SEARCH_TERMS:
        fail(f"{path.name}: the search terms have {words} words")
    return parts


def submission():
    """What is the same in every language: the terms, the copyright line and the developer."""
    text = listing_table.SUBMISSION.read_text(encoding="utf-8")
    # The terms are the first block of text after their heading.
    heading = text.find(TERMS_HEADING)
    begin = text.find(TERMS_BEGIN, heading) if heading >= 0 else -1
    end = text.find(TERMS_END, begin + len(TERMS_BEGIN)) if begin >= 0 else -1
    rights = re.search(r"^\| Copyright and trademark info \| \| (.+?) \|$", text, re.M)
    developer = re.search(r"^\| Developed by \| \| (.+?) \|$", text, re.M)
    if end < 0 or not (rights and developer):
        fail(f"{listing_table.SUBMISSION.name} lacks the terms, the copyright line or the "
             "developer")
    terms = text[begin + len(TERMS_BEGIN):end]
    return terms.replace("\n", "\r\n"), rights.group(1), developer.group(1)


def checked_picture(picture):
    if not picture.is_file():
        fail(f"there is no {picture}")
    width, height = listing_table.size_of_png(picture)
    if width < SMALLEST[0] or height < SMALLEST[1]:
        fail(f"{picture} has {width} x {height} pixels")
    if picture.stat().st_size > LARGEST_FILE:
        fail(f"{picture} is larger than 50 MB")
    return picture


class Table:
    """The rows of the file while they are filled."""

    def __init__(self, rows):
        self.rows = rows
        self.head = rows[0]
        if self.head[:LANGUAGES_FROM] != listing_table.FIRST_COLUMNS:
            fail(f"the first columns are {self.head[:LANGUAGES_FROM]}")
        self.row_of = {row[0]: row for row in rows[1:] if row[0]}
        # The cells that had another text, and the pictures to copy: from where and to where.
        self.replaced = []
        self.copies = []

    def put(self, field, column, value):
        if field not in self.row_of:
            fail(f"the file has no row {field}")
        row = self.row_of[field]
        if row[column] not in ("", value):
            self.replaced.append(f"{field} / {self.head[column]}: {row[column][:40]!r}")
        row[column] = value

    def put_all(self, prefix, column, values):
        for number, value in enumerate(values, start=1):
            self.put(f"{prefix}{number}", column, value)

    def put_pictures(self, column, stem, captions, pictures, folder):
        for number, caption in enumerate(captions, start=1):
            picture = checked_picture(pictures / stem / f"{number}.png")
            inside = f"screenshots/{stem}/{number}.png"
            self.copies.append((picture, folder / inside))
            self.put(f"DesktopScreenshot{number}", column, f"{folder.name}/{inside}")
            self.put(f"DesktopScreenshotCaption{number}", column, caption)


def as_made(result, raw, copies):
    return result == raw and all(
        target.is_file() and target.read_bytes() == source.read_bytes()
        for source, target in copies)


def main():
    given = sys.argv[1:]
    arguments = [argument for argument in given if argument not in OPTIONS]
    if len(arguments) != 2:
        fail("usage: fill_listings.py FOLDER PICTURES [--check] [--no-pictures] [--no-terms]")
    folder, pictures = (pathlib.Path(argument).resolve() for argument in arguments)
    file = listing_table.file_of(folder)
    raw = file.read_bytes()
    table = Table(listing_table.rows_of(raw, file.name))

    files = listing_table.listing_files()
    languages = table.head[LANGUAGES_FROM:]
    if sorted(languages) != sorted(files):
        fail(f"the columns {sorted(languages)} are not the listings {sorted(files)}")
    terms, rights, developer = submission()

    for column, tag in enumerate(languages, start=LANGUAGES_FROM):
        path = files[tag]
        parts = within_limits(path)
        table.put("Description", column, parts[DESCRIPTION])
        table.put("ShortDescription", column, parts[SHORT][0])
        table.put("DevStudio", column, developer)
        table.put("CopyrightTrademarkInformation", column, rights)
        if "--no-terms" not in given:
            table.put("AdditionalLicenseTerms", column, terms)
        table.put_all("Feature", column, parts[FEATURES])
        table.put_all("SearchTerm", column, parts[SEARCH_TERMS])
        if "--no-pictures" not in given:
            table.put_pictures(column, path.stem, parts[CAPTIONS], pictures, folder)

    result = listing_table.bytes_of(table.rows)
    if "--check" in given:
        same = as_made(result, raw, table.copies)
        print("The file and the pictures are as this script makes them" if same
              else "The file or a picture differs from what this script makes")
        sys.exit(0 if same else 1)
    for source, target in table.copies:
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
    file.write_bytes(result)
    for line in table.replaced:
        print(f"replaced {line}")
    print(f"{file.name}: {len(languages)} languages, {len(table.copies)} pictures, "
          f"{len(result)} bytes")


if __name__ == "__main__":
    main()
