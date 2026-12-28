# 0035. Polish is built in, on the lines of the other translations

Accepted, 2026-12. The owner asked for a Polish translation on 2026-12-07.
[Decision 0103](0103-a-model-read-the-texts-of-every-language-again.md) replaces one point: since
2026-12-23 the window of the settings is "Ustawienia", the word of Windows, and the menus keep
"Opcje". Since [decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) the program draws
the pictures of the help itself, and no language has picture files.

## Context

After decisions [0031](0031-ten-more-languages-of-the-interface.md),
[0032](0032-the-help-in-every-language-of-the-interface.md) and
[0034](0034-setup-names-fonts-and-a-dark-picture.md) the program had eleven language files, each
with a help page and pictures of its own, and Setup offered the same languages. Those records say
how a built-in language is made, and Polish follows them. This record has what is particular to
Polish.

The texts and the page were written by an AI model, Claude Fable 5.2, in the words that Windows
itself uses in Polish. No native speaker has read them. The owner decided that there is a Polish
translation. The other choices below were made while it was written, and they are written down
so that nobody undoes one without knowing why. The owner can change any of them.

## Decision

**Polish is the twelfth built-in language file, with its help page, its pictures and its texts
in Setup.**

| File | Name in the list | `Locale=` | `Font=` | Page | `lang` | Pictures | In Setup |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `polish` | Polski | `pl` | | `help_pl.htm` | `pl` | `_pl` | `pl`, `Polish.isl` |

- **It names no font,** in the program or in Setup. Segoe UI has every Polish letter, so the
  windows, the menus and the pages of Setup are in the font of Windows, as in German.
- **"Photo Manager" is "Menedżer zdjęć" and "Crop Board" is "Edytor zdjęć",** a manager of
  photos and a photo editor, as in the other languages (decision 0031). Both are written with a
  capital letter where they name the window.
- **A photo is "zdjęcie" and a picture is "obraz",** everywhere: the photo is the thing on the
  desktop, and the picture is what it shows, as in English.
- **The words are those of Windows in Polish:** "Opcje", "Właściwości", "Schowek", "obszar
  powiadomień", "Anuluj", "Przesuń na wierzch" and "Przesuń na spód", "Przerzuć w poziomie",
  "Wstecz" and "Dalej". The texts speak to the reader as Windows does, with "Kliknij" and
  "Wybierz".
- **A number of photos never stands before its noun.** Polish has three forms of a noun after a
  number: 1 zdjęcie, 2 zdjęcia, 5 zdjęć. The program has one text for every number, so the
  number comes after a colon or in brackets: "Zdjęcia: 5", "te zdjęcia (5)", "...i jeszcze 5.".
  The Russian file does the same.
- **No access letter of a menu has a diacritic.** On a Polish keyboard such a letter is typed
  with AltGr, and whether an open menu takes it has not been tried. A plain letter can always be
  pressed. "Pomo&c" has the letter that programs in Polish usually give their Help menu.
- **The toolbar of the Crop Board says "Zastosuj"** and its menu "Zastosuj zmiany", the shorter
  of two for the button, as in German and French.
- **The help page marks a name of the interface with the Polish quotation marks,** the low one
  and the high one, and has an en dash with spaces where the English page has an em dash. Keys
  are named as the menus name them (decision 0032), and the arrow keys in Polish words.
- **Every other help page names Polish in its own list of languages,** at its place in the
  alphabet of that language. Portuguese has two words for it: "polonês" on the page of Brazil
  and "polaco" on that of Portugal.

## Why not the alternatives

- **A word-for-word "Crop Board".** A board for cropping means nothing in Polish either.
- **The form of the noun chosen by the number.** That takes rules for plurals in the code, and a
  place for three forms in a language file. Russian and Ukrainian need the same and do without.
- **"Ustawienia" for the options.** Windows calls its own settings so. The English text is
  "Options", which a program in Polish calls "Opcje", and the help would otherwise speak of the
  settings of Windows and of the program in one word.

## Consequences

- The tests take the new file and page as they take the others: every text, its placeholders and
  access letters, the dialogs in the language, the letters of the real menu bars, the page
  against the English one and against the language file. `BuiltInLanguagesFollowEnglish` and
  `EveryLanguageOfWindowsGetsItsBuiltInLanguage` have a line for Polish. The second had `pl-PL`
  as an example of a language that the program does not have. That is Czech now.
- The program file is 7.9 MB, where it was 7.4 MB. The nine pictures take 0.41 MB of that, as
  decision 0032 expected for a language, and the page and the language file the rest. The help
  has 121 pictures now.
- A change of the help touches thirteen pages now, and a change of a window that a picture shows
  makes thirteen pictures again.
- What nobody has tried, above all that no native speaker has read the texts, is in
  [the roadmap](../roadmap.md).
