"""Reads the file that fill_listings.py has filled back and compares it with the sources, in
another way than that script does: with the parts as tools/check_repo.py reads them.

    python tools/store_listings/verify_listings.py FOLDER ORIGINAL_CSV PICTURES

FOLDER        the folder that fill_listings.py has filled
ORIGINAL_CSV  the file as Partner Center exported it, kept aside
PICTURES      the pictures for the page, as <language>/<number>.png

Prints a row for each language, with the lengths that Partner Center limits, and the problems.
Fails if there is one.
"""
import hashlib
import pathlib
import re
import sys

import listing_table
from listing_table import LANGUAGES_FROM

import check_repo  # In tools, which listing_table has put into the path.

FILLED = re.compile(r"^(Description|ShortDescription|DevStudio|CopyrightTrademarkInformation|"
                    r"AdditionalLicenseTerms|Feature\d+|SearchTerm\d+|DesktopScreenshot\d+|"
                    r"DesktopScreenshotCaption\d+)$")
TITLE = "Polar Pins"
# How many rows the file has for each.
FEATURES = 20
SEARCH_TERMS = 7
PICTURES = 30
WORDS_OF_SEARCH_TERMS = 21
LINE_END = "\r\n"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def against_export(new, old):
    """What is not as in the file that Partner Center exported, though it should be."""
    problems = []
    if len(new) != len(old) or any(len(a) != len(b) for a, b in zip(new, old)):
        problems.append("the rows or the columns are not those of the export")
    for a, b in zip(new, old):
        if a[:3] != b[:3]:
            problems.append(f"Field, ID or Type changed: {b[:3]} -> {a[:3]}")
        if a[3] != b[3]:
            problems.append(f"default changed in {a[0]}")
        if not FILLED.match(a[0]) and a != b:
            problems.append(f"a row that is not filled has changed: {a[0]}")
    return problems


def cell_of_table(submission, name):
    """The value of a field in the tables of submission.md: the last cell of its row."""
    for line in submission.splitlines():
        cells = [cell.strip() for cell in line.strip("|").split("|")]
        if cells[0] == name:
            return cells[-1]
    return None


def description_problems(tag, text, parts, description):
    """The description: every line of the file, and the empty lines between the paragraphs."""
    problems = []
    wanted = text.split("## Description\n", 1)[1].split("\n## Features", 1)[0].strip("\n")
    if description.replace(LINE_END, "\n") != wanted:
        problems.append(f"{tag}: the description differs")
    if [line for line in description.split(LINE_END) if line.strip()] != parts["Description"]:
        problems.append(f"{tag}: the lines of the description differ")
    rest = description.replace(LINE_END, "")
    if "\n" in rest or "\r" in rest:
        problems.append(f"{tag}: a lone line end in the description")
    if check_repo.LISTED_ADDRESS.search(description):
        problems.append(f"{tag}: an address in the description")
    return problems


def picture_problems(tag, stem, shots, folder, pictures):
    problems = []
    for number, shot in enumerate(shots, start=1):
        there = folder.parent / shot
        if shot != f"{folder.name}/screenshots/{stem}/{number}.png" or not there.is_file():
            problems.append(f"{tag}: picture {number} is {shot}")
        elif digest(there) != digest(pictures / stem / f"{number}.png"):
            problems.append(f"{tag}: picture {number} is not that of the set")
    return problems


class Same:
    """What every language has to have: the terms, the developer and the copyright line."""

    def __init__(self):
        submission = listing_table.SUBMISSION.read_text(encoding="utf-8")
        self.terms = submission.split("```text\n", 1)[1].split("\n```", 1)[0]
        self.developer = cell_of_table(submission, "Developed by")
        self.rights = cell_of_table(submission, "Copyright and trademark info")

    def problems(self, tag, cell):
        problems = []
        if cell["AdditionalLicenseTerms"].replace(LINE_END, "\n") != self.terms:
            problems.append(f"{tag}: the terms differ from submission.md")
        rights = cell["CopyrightTrademarkInformation"]
        if cell["DevStudio"] != self.developer or rights != self.rights:
            problems.append(f"{tag}: the developer or the copyright line")
        if cell["Title"] != TITLE:
            problems.append(f"{tag}: the title")
        return problems


def language_problems(tag, path, cell, same, folder, pictures):
    """The problems of the column of a language, and the row of the table that is printed."""
    text = path.read_text(encoding="utf-8")
    parts = check_repo.listing_parts(text)
    problems = description_problems(tag, text, parts, cell["Description"])
    if [cell["ShortDescription"]] != parts["Short description"]:
        problems.append(f"{tag}: the short description differs")

    def cells(prefix, count):
        return [cell[f"{prefix}{number}"] for number in range(1, count + 1)]

    all_features = cells("Feature", FEATURES)
    features = [value for value in all_features if value]
    search = [value for value in cells("SearchTerm", SEARCH_TERMS) if value]
    captions = [value for value in cells("DesktopScreenshotCaption", PICTURES) if value]
    shots = [value for value in cells("DesktopScreenshot", PICTURES) if value]
    # The features that are filled come first, and no cell between them is empty.
    if features != parts["Features"] or any(all_features[len(features):]):
        problems.append(f"{tag}: the features differ")
    if search != parts["Search terms"]:
        problems.append(f"{tag}: the search terms differ")
    if captions != parts["Screenshot captions"] or len(shots) != len(captions):
        problems.append(f"{tag}: the captions or the number of pictures differ")
    problems += picture_problems(tag, path.stem, shots, folder, pictures)
    problems += same.problems(tag, cell)

    limits = check_repo.LISTING_LIMITS
    words = sum(len(term.split()) for term in search)
    longest = {"short": len(cell["ShortDescription"]),
               "feature": max(map(len, features), default=0),
               "term": max(map(len, search), default=0),
               "caption": max(map(len, captions), default=0)}
    over = (len(cell["Description"]) > limits["Description"][1]
            or longest["short"] > limits["Short description"][1]
            or longest["feature"] > limits["Features"][1]
            or longest["term"] > limits["Search terms"][1]
            or longest["caption"] > limits["Screenshot captions"][1]
            or words > WORDS_OF_SEARCH_TERMS)
    if over:
        problems.append(f"{tag}: over a limit: {longest}, {words} words")
    row = (f"{tag:9} {len(cell['Description']):6} {longest['short']:5} {len(features):5} "
           f"{len(search):5} {words:5} {len(captions):5} {len(shots):5}")
    return problems, row


def main():
    if len(sys.argv) != 4:
        listing_table.fail("usage: verify_listings.py FOLDER ORIGINAL_CSV PICTURES")
    folder, original, pictures = (pathlib.Path(argument).resolve() for argument in sys.argv[1:])
    new = listing_table.read(folder)
    old = listing_table.rows_of(original.read_bytes(), original.name)
    problems = against_export(new, old)

    head = new[0]
    rows = {row[0]: row for row in new[1:] if row[0]}
    same = Same()
    notice = (listing_table.ROOT / "NOTICE.txt").read_text(encoding="utf-8").strip()
    if not same.terms.endswith(notice):
        problems.append("the terms do not end with NOTICE.txt")

    files = listing_table.listing_files()
    print(f"{'language':9} {'descr.':>6} {'short':>5} {'feat.':>5} {'terms':>5} {'words':>5} "
          f"{'capt.':>5} {'pict.':>5}")
    for column, tag in enumerate(head[LANGUAGES_FROM:], start=LANGUAGES_FROM):
        cell = {field: row[column] for field, row in rows.items()}
        found, row = language_problems(tag, files[tag], cell, same, folder, pictures)
        problems += found
        print(row)

    filled = sum(1 for row in new[1:] for value in row[LANGUAGES_FROM:] if value)
    default = sum(1 for row in new[1:] if row[LANGUAGES_FROM - 1])
    print(f"{filled} cells of the languages have a value, {default} of default")
    print("\n".join(problems) if problems else "No problems")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
