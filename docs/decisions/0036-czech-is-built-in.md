# 0036. Czech is built in, on the lines of the other translations

Accepted, 2026-12. The owner asked for a Czech translation on 2026-12-07.
[Decision 0103](0103-a-model-read-the-texts-of-every-language-again.md) replaces one point: since
2026-12-23 the window of the settings is "Nastavení", the word of Windows, and the menus keep their
word for options. Since [decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) the
program draws the pictures of the help itself, and no language has picture files.

## Context

After [decision 0035](0035-polish-is-built-in.md) the program had twelve language files, each
with a help page and pictures of its own, and Setup offered the same languages. Decisions
[0031](0031-ten-more-languages-of-the-interface.md),
[0032](0032-the-help-in-every-language-of-the-interface.md) and
[0034](0034-setup-names-fonts-and-a-dark-picture.md) say how a built-in language is made, and
Czech follows them. This record has what is particular to Czech.

The texts and the page were written by an AI model, Claude Fable 5.2, in the words that Windows
itself uses in Czech. No native speaker has read them. The owner decided that there is a Czech
translation. The other choices below were made while it was written, and they are written down
so that nobody undoes one without knowing why. The owner can change any of them.

## Decision

**Czech is the thirteenth built-in language file, with its help page, its pictures and its texts
in Setup.**

| File | Name in the list | `Locale=` | `Font=` | Page | `lang` | Pictures | In Setup |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `czech` | Čeština | `cs` | | `help_cs.htm` | `cs` | `_cs` | `cs`, `Czech.isl` |

- **It names no font,** in the program or in Setup. Segoe UI has every Czech letter, so the
  windows, the menus and the pages of Setup are in the font of Windows, as in Polish.
- **"Čeština" stands after the other Latin names in the list of the options,** between
  "Português (Portugal)" and the Cyrillic names. The list is in the order of the numbers of the
  letters (decision 0031), and a letter with a mark has a larger number than any without one. A
  Czech reader would look for it near the top. On a Windows in Czech a new profile starts in
  Czech by itself, so few have to look. Setup sorts the list of its language dialog as Windows
  does, so there "Čeština" is the first name.
- **It is for `cs` alone.** A Windows in Slovak gets English, unless its user has put Czech
  among the languages of Windows, before English.
- **"Photo Manager" is "Správce fotek" and "Crop Board" is "Editor fotek",** a manager of photos
  and a photo editor, as in the other languages (decision 0031). "Správce" is what Windows calls
  its own managers. "Editor" has a capital letter where it names the window.
- **A photo is "fotka" and a picture is "obrázek",** everywhere: the photo is the thing on the
  desktop, and the picture is what it shows, as in English. "Fotka" is the word of Windows today,
  whose Photos app is "Fotky".
- **The words are those of Windows in Czech:** "Možnosti", "Vlastnosti", "Schránka", "oznamovací
  oblast", "Zrušit", "Odstranit", "Přenést do popředí" and "Přenést do pozadí", "Překlopit
  vodorovně", "Zpět" and "Vpřed", "místní nabídka" for a context menu, and "barva motivu" for the
  accent color. The texts speak to the reader politely, as Windows does, with "Klikněte" and
  "Vyberte".
- **The zoom of the Crop Board is "Zvětšení",** with "Přiblížit" and "Oddálit" for its two
  directions and "Obnovit zvětšení" for 100%.
- **A number of photos never stands before its noun.** Czech has three forms of a noun after a
  number: 1 fotka, 2 fotky, 5 fotek. The program has one text for every number, so the number
  comes after a colon or in brackets: "Fotky: 5", "tyto fotky (5)", "...a ještě 5.". The Russian
  and the Polish file do the same. "Four times" is one word in Czech, so the two texts about a
  picture that is too narrow have the number and "krát" without a space between them.
- **No access letter of a menu has a diacritic.** A Czech keyboard has keys for these letters,
  in the row of the digits, but other keyboards do not, and whether an open menu takes such a
  letter has not been tried. A plain letter can always be pressed. "Nápo&věda" and "Úpr&avy" have
  the letters that programs in Czech usually give their Help and Edit menus.
- **The toolbar of the Crop Board says "Použít změny",** as its menu does. It is not longer than
  the English text, so there was no reason for a shorter one.
- **The help page marks a name of the interface with the Czech quotation marks,** the low one
  and the high one, and has an en dash with spaces where the English page has an em dash. A per
  cent sign follows its number after a no-break space. Keys are named as the menus name them
  (decision 0032), and the arrow keys in Czech words.
- **Every other help page names Czech in its own list of languages,** at its place in the
  alphabet of that language. Portuguese has two words for it: "tcheco" on the page of Brazil and
  "checo" on that of Portugal.

## Why not the alternatives

- **"Fotografie" for a photo.** It is the more formal word, and nearly twice as long in every
  menu. Windows says "fotky", and the help reads as Windows does.
- **The list of languages in the order of an alphabet,** where "Čeština" would come first. Each
  language has its own alphabet, the list has names in five scripts, and the order of Japanese,
  Chinese and Korean would then depend on the Windows that sorts them. It would be a change of
  the list for every language, not a part of adding one.
- **Czech for a Windows in Slovak too.** Most Slovak readers understand Czech, but it is not
  their language, and decision 0029 gives a language that the program does not have English.
- **A word-for-word "Crop Board".** A board for cropping means nothing in Czech either.
- **The form of the noun chosen by the number.** See decision 0035: it takes rules for plurals
  in the code, and a place for three forms in a language file.
- **"Nastavení" for the options.** Windows calls its own settings so. The English text is
  "Options", which Windows in Czech calls "Možnosti", and the help would otherwise speak of the
  settings of Windows and of the program in one word.

## Consequences

- The tests take the new file and page as they take the others: every text, its placeholders and
  access letters, the dialogs in the language, the letters of the real menu bars, the page
  against the English one and against the language file. `BuiltInLanguagesFollowEnglish` and
  `EveryLanguageOfWindowsGetsItsBuiltInLanguage` have a line for Czech.
- Three tests had Czech as their example of a language that is not built in: a file `czech.ini`
  in the profile, and `cs-CZ` as a language of Windows that the program does not have. The file
  is Icelandic now, which also begins with a letter that has a mark, and the language of Windows
  is Slovak.
- The program file is 8.3 MB, where it was 7.9 MB. The nine pictures take 0.41 MB of that, as
  decision 0032 expected for a language, and the page and the language file the rest. The help
  has 130 pictures now.
- A change of the help touches fourteen pages now, and a change of a window that a picture shows
  makes fourteen pictures again.
- What nobody has tried, above all that no native speaker has read the texts, is in
  [the roadmap](../roadmap.md).
