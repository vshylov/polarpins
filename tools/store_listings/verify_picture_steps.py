"""Checks the folders of make_picture_steps.py against the sources.

    python tools/store_listings/verify_picture_steps.py TEXTS PICTURES OUTPUT

TEXTS     the folder with the .csv file of the texts alone, as it was imported
PICTURES  the pictures for the page, as <language>/<number>.png
OUTPUT    the folders that make_picture_steps.py has made

Fails if a folder is not what its place in the order asks for.
"""
import hashlib
import pathlib
import re
import sys

import listing_table
from listing_table import LANGUAGES_FROM

import check_repo  # In tools, which listing_table has put into the path.

PICTURE = re.compile(r"^DesktopScreenshot(\d+)$")
CAPTION = re.compile(r"^DesktopScreenshotCaption(\d+)$")
TERMS = "AdditionalLicenseTerms"
CAPTIONS = "Screenshot captions"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def rows_of_step(folder):
    """The rows of the file of a folder, which ends as an export does: with no line end."""
    file = listing_table.file_of(folder)
    raw = file.read_bytes()
    if raw.endswith(b"\n"):
        listing_table.fail(f"{file} ends with a line end")
    return listing_table.rows_of(raw, file.name)


def caption_of(captions, language, number):
    return captions[language][number - 1] if number <= len(captions[language]) else ""


class Steps:
    """What the folders are compared with."""

    def __init__(self, texts, pictures, output):
        self.base = listing_table.read(texts)
        self.head = self.base[0]
        self.pictures = pictures
        self.output = output
        self.listings = listing_table.listing_files()
        self.captions = {
            tag: check_repo.listing_parts(path.read_text(encoding="utf-8"))[CAPTIONS]
            for tag, path in self.listings.items()}
        submission = listing_table.SUBMISSION.read_text(encoding="utf-8")
        self.terms = submission.split("```text\n", 1)[1].split("\n```", 1)[0]

    def languages(self):
        return enumerate(self.head[LANGUAGES_FROM:], start=LANGUAGES_FROM)

    def picture_problem(self, folder, tag, number, value):
        """The picture that a cell names has to be the one of the set."""
        file = self.output / value
        source = self.pictures / self.listings[tag].stem / f"{number}.png"
        if not file.is_file() or digest(file) != digest(source):
            return [f"{folder.name}: {value} is not the picture of the set"]
        return []

    def wanted(self, step, field, language, imported):
        """What the cell of a language has to have in the file of a folder with pictures: step
        is the folder, its language and the languages up to it, and imported is what the cell had
        when the texts went in."""
        folder, tag, done = step
        caption = CAPTION.match(field)
        if caption:
            number = int(caption.group(1))
            return caption_of(self.captions, language, number) if language in done else ""
        picture = PICTURE.match(field)
        if picture:
            number = int(picture.group(1))
            mine = language == tag and number <= len(self.captions[tag])
            return f"{folder.name}/{number}.png" if mine else ""
        return imported

    def row_problems(self, step, row, old):
        """The problems of a row of such a file, and how many pictures the row names."""
        folder, tag, _ = step
        problems = []
        shots = 0
        picture = PICTURE.match(row[0])
        for column, language in self.languages():
            value = row[column]
            if picture and value:
                shots += 1
                problems += self.picture_problem(folder, tag, int(picture.group(1)), value)
            if value != self.wanted(step, row[0], language, old[column]):
                problems.append(f"{folder.name}: {row[0]} / {language} is {value[:30]!r}")
        if row[:LANGUAGES_FROM] != old[:LANGUAGES_FROM]:
            problems.append(f"{folder.name}: the first columns of {row[0]} changed")
        return problems, shots

    def step_problems(self, folder, tag, done):
        """A folder with the pictures of one language, after those of the languages in done."""
        problems = []
        rows = rows_of_step(folder)
        if len(rows) != len(self.base):
            problems.append(f"{folder.name}: another number of rows")
        mine = len(self.captions[tag])
        shots = 0
        for row, old in zip(rows, self.base):
            found, named = self.row_problems((folder, tag, done), row, old)
            problems += found
            shots += named
        files = sorted(path.name for path in folder.iterdir())
        pictures = [name for name in files if name.endswith(".png")]
        if (shots != mine or len(files) != mine + 1
                or pictures != [f"{number}.png" for number in range(1, mine + 1)]):
            problems.append(f"{folder.name}: {shots} pictures in the file, files {files}")
        return problems

    def last_problems(self, last):
        """The last folder: a file alone, with every caption and the terms of the license."""
        problems = []
        rows = rows_of_step(last)
        if len(rows) != len(self.base):
            problems.append(f"{last.name}: another number of rows")
        for row, old in zip(rows, self.base):
            caption = CAPTION.match(row[0])
            for column, language in self.languages():
                if caption:
                    wanted = caption_of(self.captions, language, int(caption.group(1)))
                elif row[0] == TERMS:
                    wanted = self.terms.replace("\n", "\r\n")
                else:
                    wanted = old[column]
                if row[column] != wanted:
                    problems.append(f"{last.name}: {row[0]} / {language} is {row[column][:30]!r}")
        if len(list(last.iterdir())) != 1:
            problems.append(f"{last.name} has more than its file")
        return problems


def main():
    if len(sys.argv) != 4:
        listing_table.fail("usage: verify_picture_steps.py TEXTS PICTURES OUTPUT")
    texts, pictures, output = (pathlib.Path(argument).resolve() for argument in sys.argv[1:])
    steps = Steps(texts, pictures, output)
    folders = sorted(path for path in output.iterdir() if path.is_dir())
    problems = []
    done = []
    for folder in folders[:-1]:
        tag = folder.name.split("-", 1)[1].lower()
        done.append(tag)
        problems += steps.step_problems(folder, tag, done)
    last = folders[-1]
    problems += steps.last_problems(last)

    print(f"{len(folders) - 1} folders with pictures in the order {', '.join(done)}; "
          f"then {last.name}")
    print("\n".join(problems[:40]) if problems else "No problems")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
