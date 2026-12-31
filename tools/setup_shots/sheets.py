"""Puts the pictures of one page of Setup in every language on one sheet, for comparing.

The pictures are those of tools/setup_in_sandbox.ps1, LANGUAGE-NUMBER-PAGE.png. English comes
first, then the other languages by their names. A sheet that an earlier run left in OUT, for a
page that has no picture this time, is taken out once the new ones are made. Needs Pillow.

    python tools/setup_shots/sheets.py PICTURES OUT [COLUMNS]
"""
import pathlib
import re
import sys

from PIL import Image, ImageDraw, ImageFont

# The pictures of the dialog that asks for the language have this in the place of a language.
NO_LANGUAGE = "all"
# And a sheet has this: OUT may be the folder of the pictures, and a sheet is no picture.
SHEET = "sheet"
# A page begins with its number, as in 03-folder.
PAGE = re.compile(r"\d\d-.")
LABEL = 40
GAP = 24
GROUND = (128, 128, 128)


def pages_of(folder):
    """The pictures by page, and for each page by language."""
    pages = {}
    for path in folder.glob("*.png"):
        # No language of the installer has a hyphen in its name.
        language, _, page = path.stem.partition("-")
        if PAGE.match(page) and language.lower() not in (NO_LANGUAGE, SHEET):
            pages.setdefault(page, {})[language] = path
    return pages


def sheet_of(images, columns, font):
    width = max(image.width for _, image in images)
    height = max(image.height for _, image in images)
    rows = (len(images) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * (width + GAP) + GAP,
                              rows * (height + LABEL + GAP) + GAP), GROUND)
    draw = ImageDraw.Draw(sheet)
    for index, (language, image) in enumerate(images):
        x = GAP + (index % columns) * (width + GAP)
        y = GAP + (index // columns) * (height + LABEL + GAP)
        draw.text((x, y), f"{language}  {image.width}x{image.height}", fill=(255, 255, 255),
                  font=font)
        sheet.paste(image, (x, y + LABEL))
    return sheet


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit("usage: sheets.py PICTURES OUT [COLUMNS]")
    folder = pathlib.Path(sys.argv[1])
    out = pathlib.Path(sys.argv[2])
    columns = int(sys.argv[3]) if len(sys.argv) > 3 else 3
    pages = pages_of(folder)
    if not pages or columns < 1:
        sys.exit(f"{folder} has no pictures of Setup, or there is no column for them")
    out.mkdir(parents=True, exist_ok=True)
    font = ImageFont.truetype("segoeuib.ttf", 28)
    made = set()
    for page, by_language in sorted(pages.items()):
        languages = sorted(by_language, key=lambda language: (language != "en", language))
        images = [(language, Image.open(by_language[language]).convert("RGB"))
                  for language in languages]
        target = out / f"{SHEET}-{page}.png"
        sheet_of(images, columns, font).save(target)
        made.add(target)
        print(target, len(images))
    for earlier in out.glob(f"{SHEET}-*.png"):
        if earlier not in made:
            earlier.unlink()


if __name__ == "__main__":
    main()
