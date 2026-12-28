# 0031. Ten more language files of the interface, and which of them name a font

Accepted, 2026-12. The pictures were made on a hidden desktop at a display scale of 125%, on a
Windows 11 in English (`en-US`) without any language pack.
Since [decision 0032](0032-the-help-in-every-language-of-the-interface.md) each of these languages
has a help page of its own. Models have read the texts again since ([decision
0103](0103-a-model-read-the-texts-of-every-language-again.md), [decision
0104](0104-a-second-model-read-the-texts-of-every-language.md), [decision
0117](0117-two-more-models-read-the-chinese-japanese-and-korean-texts.md), [decision
0120](0120-a-ukrainian-model-read-the-ukrainian-texts.md)), and the owner, a native speaker, has
read the Ukrainian ones.

## Context

On 2026-12-06 the owner decided to add nine languages in three steps
([decision 0028](0028-windows-take-their-widths-from-their-texts.md)). This record is about the
second step: the texts of the interface, with the help still in English.

The texts were written by an AI model, Claude Fable 5.2, in the words that Windows itself uses
in each language. No native speaker has read them. The owner decided on the languages and on the
two kinds of Portuguese. The other choices below were made while the files were written, and
they are written down so that nobody undoes one without knowing why. The owner can change any
of them.

## Decision

**Ten language files are built in beside the Russian one, each under the English name of its
language.**

| File | Name in the list | `Locale=` | `Font=` |
| --- | --- | --- | --- |
| `chinese_simplified` | Chinese (Simplified), in its own writing | `zh-CN, zh-SG, zh-Hans` | `Microsoft YaHei UI` |
| `french` | Français | `fr` | |
| `german` | Deutsch | `de` | |
| `italian` | Italiano | `it` | |
| `japanese` | Japanese, in its own writing | `ja` | `Yu Gothic UI` |
| `korean` | Korean, in its own writing | `ko` | `Malgun Gothic` |
| `portuguese_brazil` | Português (Brasil) | `pt-BR` | |
| `portuguese_portugal` | Português (Portugal) | `pt-PT, pt` | |
| `spanish` | Español | `es` | |
| `ukrainian` | Ukrainian, in its own writing | `uk` | |

- **The name of a file never changes.** It is what the options save as `Language=` and what
  `--language=` takes.
- **A language is listed under the name that its speakers call it by.** The list is in the order
  of the numbers of the letters, as before: Latin names, then Cyrillic ones, then Japanese,
  Chinese and Korean.
- **Simplified Chinese is for `zh-CN`, `zh-SG` and `zh-Hans`.** A Windows in Traditional Chinese
  gets English, as [decision 0029](0029-a-new-profile-starts-in-the-language-of-windows.md) says.
- **The help of these ten is the English one:** each names `HelpBrowser.Page=help.htm`.
  `polarpins_help_shots` makes no help pictures for a language that shares the English page,
  because they would take the names of the English ones.
- **Japanese, Chinese and Korean name a font.** Each window was pictured with and without the
  font:
  - Japanese without one: the texts looked as they do with the font, but the headings of the
    sections did not. They were thin and widely spaced, in other letters than the texts under
    them. With `Font=Yu Gothic UI` they are in its semibold.
  - Chinese without one: within one word, some characters were heavier than their neighbors.
    Windows took those that Japanese also has from a Japanese font and the others from
    Microsoft YaHei. The headings were thin. With `Font=Microsoft YaHei UI` every character is
    from that font, and the headings are bold.
  - Korean looked the same with and without `Font=Malgun Gothic`: Windows takes the Korean
    letters from that font either way, and the headings were bold. Only the Latin letters and
    the digits changed, by a pixel here and there. So at first it named none. Then the owner
    started the program in Japanese and changed the language to Korean: the Japanese captions
    in the list of the Photo Manager were no longer smoothed, because Windows took their
    letters from MS UI Gothic. Drawn in Malgun Gothic they are smoothed, and the owner decided
    that Korean names it.
- **The words are those of Windows:** for the options, the properties, the clipboard, the
  notification area, and for buttons such as OK and Cancel. A translation that Windows has no
  word for follows the Russian file, which the owner has read.
  - "Photo Manager" is a manager of photos in each language. "Crop Board" is a photo editor, as
    in Russian: a board for cropping means nothing in these languages.
  - French has a no-break space before a colon, a semicolon, a question mark and an
    exclamation mark, and inside its quotation marks, so that a line never begins with one of
    them.
  - Japanese, Chinese and Korean have the letter of the keyboard access in brackets after the
    text, as `(&F)`, the way Windows does it.
  - A Chinese label ends in the narrow colon that the dialogs of Windows use. A sentence keeps
    the wide one.
- **The installer offers the same languages**, with the pages that Inno Setup has in each. It
  does not hand its language over: the program asks Windows itself, as a portable copy does.

## Why not the alternatives

- **No font for Korean,** because its own letters look the same with one and without. That was
  the first choice. It left a Japanese or Chinese text in a Korean window to the font of
  Windows, which on a Windows in English is not smoothed: see above.
- **Fonts by a table in the program.** See decision 0028: a language file knows its language.
- **Files named by the code of the language,** `de.ini` or `pt-BR.ini`. `russian` is in the
  profiles of those who use it, and in the documents as `--language=russian`.
- **`zh` for Simplified Chinese.** Readers of Traditional Chinese would get a writing that is
  not theirs, where decision 0029 gives them English.
- **"Crop Board" and "Photo Manager" left in English,** as names. The Russian file translates
  them, and a menu would be in two languages.
- **Shorter translations where a window grows.** The windows take the room that the texts need.
  A few texts of the toolbar of the Crop Board are the shorter of two that are equally usual,
  as "Appliquer" in French.
- **Pictures of the help in each language now.** They belong to the third step, with the help.

## Consequences

- The tests open every dialog in each of the ten languages, with no test of their own, and
  compare every text with `strings.inc`: its placeholders and the letters of its keyboard access.
- `EveryLanguageOfWindowsGetsItsBuiltInLanguage` asks the catalog for the names that Windows
  has for these languages, and `BuiltInLanguagesNameTheFontsThatTheyNeed` keeps the table above.
- Menus, tooltips and title bars are in the font of Windows. On a Windows in English, the menus
  in Chinese therefore still have characters from two fonts, and where Meiryo UI is not
  installed, the menus in Japanese and most characters of those in Chinese are not smoothed at
  display scales under 200%: Windows takes them from MS UI Gothic. The owner saw this on
  2026-12-06 and took it for a small thing, because a Windows in Japanese or Chinese should show
  its menus in a font of that language. None has been tried:
  [roadmap.md](../roadmap.md#known-limits).
- A text in another language than the interface is in the font of the interface. In a language
  that names no font, such as English or German, that is the font of Windows, and a Japanese
  caption in the list of the Photo Manager is not smoothed there either.
- The lists of languages in the README, the changelog, the site, both help pages and the
  installer have to follow when a language is added:
  [architecture.md](../architecture.md#14-where-to-change-what).
- The smoke test that puts a language file of its own into a new profile gives it a name that
  comes before those of the built-in ones. Three of them name a country, as `zh-CN`, and of two
  files for the same language of Windows the first by its name is taken.
- What nobody has tried, above all that no native speaker has read the texts, is in
  [the roadmap](../roadmap.md).
