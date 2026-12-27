# 0104. A second model read the texts of every language

Accepted, 2026-12. Later on 2026-12-23 the owner asked another model to go through all the
translations, the English texts and the help pages once more, and approved its list of changes.

It follows up on
[decision 0103](0103-a-model-read-the-texts-of-every-language-again.md), and replaces what its
consequences say about the Ukrainian accent color and the Ukrainian and Korean pages of startup
apps.
[Decision 0117](0117-two-more-models-read-the-chinese-japanese-and-korean-texts.md) follows up on
it for Chinese, Japanese and Korean.

## Context

- After [decision 0103](0103-a-model-read-the-texts-of-every-language-again.md), one AI model had
  written and reviewed the twelve translations that no native speaker has read. A second model
  from another maker looks with other habits and finds what the first one wrote twice.
- This model read the C++ code that formats the messages, all fourteen language files and help
  pages, the texts of Setup and those for the Microsoft Store, and looked up the official support
  pages of Microsoft in Ukrainian, Polish, European Portuguese and Korean.

## Decision

- **144 edits went in across 39 files, in all fourteen languages.** Three of them were taken back
  before the merge, see Chinese below.
- **No access letter of a menu has a diacritic, in any language,** and `MenuAccessLettersHaveNoMarks`
  holds every language written in Latin letters, and Japanese, Chinese and Korean with `(&F)`, to
  plain `A` to `Z`: `french.ini` still had `&Édition` and `Propri&étés...`, which `Alt+E` does not
  choose in Win32 (`É&dition`, `&Mettre au premier plan` and `&Propriétés...` now). French also has
  `&Tout sélectionner`, in the word order of Windows 11.
- **Polish and Ukrainian name the accent color as Windows 11 in their language does,** according
  to the support pages of Microsoft: `"Kolor wiodący"` in Polish (`"Używaj koloru wiodącego systemu
  Windows"`), where the file had a literal `"koloru akcentu"`, and the Ukrainian word for accent
  color where the file had calqued the Russian `"color of elements"`. The Ukrainian help also
  speaks of startup apps with the word for startup loading rather than that of AutoPlay, and the
  Korean help already had `"startup apps"`. The support pages have both words for the apps, but
  not for the page in the settings of Windows, which has another name there.
- **Ukrainian aligns its caption-alignment buttons and its flip items with Word and Paint,** as
  0103 did for Russian, and drops the Russian `-sya` passive for unreadable files.
- **Japanese and Korean translate "Natural shuffling" by changing the overlap order of photos.**
  Japanese had a compound used for re-roofing, and Korean had the verb for mixing at random, which
  collided with "Randomize".
- **European Portuguese has `"&Acerca de..."`** in its Help menus, as Windows in Portugal writes
  it, where bare `"&Acerca..."` lacked its preposition; Brazilian Portuguese has `"&Abrir a partir
  de arquivos..."`; Italian has `"... e %i in più."` in place of `"... e altri: %i."`, which still
  had a plural word before `1`; and `it.CloseProgram` in Setup addresses the user as `Italian.isl`
  of Inno Setup 7 does (`"Chiudilo ... e riprova"`).
- **Simplified Chinese distinguishes a physical mouse button from an on-screen UI button** in the
  help, and rewords the feature line for the Store whose literal rendering of "and the help in all
  of them" read as "every language is helpful".
- **Simplified Chinese keeps the word of Microsoft for "undo".** The review had put the spelling
  that dictionaries prefer, which differs in the second character, into the question before a
  profile is restored and into two places of the help. It was taken back: the Chinese texts of
  .NET have the other spelling in all 11 places, and the support page of Office about undoing has
  it about 28 times against 2. As 0031 says, the words are those of Windows.
- **Four help pages that still said "program options" for the profile's settings** (`es`, `fr`,
  `ko`, `zh-CN`) and two Portuguese pages that still said `"As mesmas opções"` at the end of the
  Settings sections now use their word for settings, completing 0103.
- **English:** the help says `"does not tax the processor"` instead of the Slavic calque `"does
  not load the processor"`, `"when the backup is finished"` instead of `"when it is ready"`, and
  `"or it was created by a newer version"` instead of `"has made it"`.
- **The disabled text in the default-style window of the five Romance languages stays in the
  feminine** (*la sienne*, *la suya*, *la propria*, *a sua*), agreeing with the section heading
  *Légende / Leyenda / Didascalia / Legenda* right above rather than the row label *Texte / Texto /
  Testo* to its left: the meaning is clear without remaking five more pictures.

## Why not the alternatives

- **Changing `CaptionOfEachPhoto` to the masculine in the five Romance languages.** Both nouns are
  next to the field, the feminine pronoun is understood at once from the heading above, and five
  pictures of the default style window stay untouched.
- **Leaving the four option labels as they were to avoid remaking screenshots.** Those four labels
  were clear mistranslations or calques in the Settings window itself, and `tools/make_screenshots.ps1
  -Scale 200` remakes their four pictures cleanly in Windows Sandbox.

## Consequences

- **Still no native speaker has read the twelve translations,** and no live Windows in Ukrainian,
  Polish or Korean has been looked at directly: the words for the accent color and for startup
  apps come from Microsoft's published support pages in those languages.
- **Four pictures of the Settings window changed** (`uk`, `pl`, `ja`, `ko`).
