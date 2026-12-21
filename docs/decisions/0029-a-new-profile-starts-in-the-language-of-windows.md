# 0029. A new profile starts in the language of Windows

Accepted, 2026-12.

## Context

The first start of Polar Pins was in English on every Windows, and so were the captions of the
five photos that a new profile starts with. Someone with a Russian Windows had to find the
options, in English, to get the Russian that the program has.

On 2026-12-06 the owner decided that the program takes the language of Windows at its first
start. Nine more languages are to come, among them Portuguese as in Brazil and as in Portugal, so
a language of the program has to say which languages of Windows it is for.

## Decision

**A profile that is new, with neither settings nor photos, starts in the language for the first
of the languages that Windows shows its own texts in, in the order of the user's liking, that the
program has one for. If it has none, it starts in English.**

- **Windows names its languages** as `ru-RU` or `pt-BR`
  (`GetUserPreferredUILanguages`, in `win::PreferredUiLanguages`): the one that the user sees, then
  those that Windows falls back to.
- **A language file names the ones it is for** under `[Main]`: `Locale=ru`, `Locale=pt-BR`,
  `Locale=pt-PT, pt`. A name of Windows is looked for as it is, then without its last part, and
  so on: `pt-AO` finds `pt`, and `zh-Hans-CN` finds `zh-Hans`. So the file for Brazil gets Brazil,
  and the file that also names `pt` gets every other country.
- **English is a language too,** though it has no file: it is for `en`, after all the files.
  Someone with an English Windows that falls back to Russian gets English, and someone with a
  French Windows that falls back to Russian gets Russian.
- **The choice is made once.** It is saved as the language of the options, as if the user had
  chosen it there, and Windows is not asked again. The captions of the first photos are in it.
- **`--language=NAME`** on the command line names the language of a new profile instead, by the
  name of its file in whatever case, or `english`. A profile that is there keeps its own.

`core::LanguageForLocales` does the matching and needs no Windows.

## Why not the alternatives

- **Follow Windows at every start, until the user chooses.** It needs a third state of the
  setting beside English and a language, in a file that older versions read as English. And the
  first photos keep the captions that they got at the first start.
- **Follow Windows for every profile that says nothing.** A profile that is there says nothing
  when its user is content with English. It would change its language with the update.
- **The language of the formats** (`GetUserDefaultLocaleName`), or the language of the keyboard.
  They say how dates look and what is typed. The language that Windows itself speaks to the user
  is the one that the user reads.
- **A table of languages in the program**, from `russian` to `ru`. Languages also come as files
  from users, and a file knows what it is for. With the table, a language file put into the
  profile before the first start would never be chosen.
- **The numbers of the languages** (LCID). A file would have to list every country: Windows has
  some twenty for Spanish.
- **The first part of the name alone**, `pt` or `zh`. It cannot tell Brazil from Portugal, nor
  Simplified Chinese from Traditional.
- **A choice that the installer hands over.** The portable copy has no installer. The installer
  can still pass `--language=` when it gets languages of its own.
- **A setting of the environment for the tests,** in place of `--language`. The command line is
  where the program is told how to start, and where someone would look for it.

## Consequences

- A profile that is there keeps its language, also if that is English only because nobody ever
  chose another.
- A start that restores a backup into a new profile takes the language of Windows first, and
  then that of the backup with its other settings.
- A language file that someone puts into the `languages` folder of a profile before its first
  start is chosen if it names the language of that Windows.
- Of two languages for the same language of Windows, the first by the name of its file is
  taken. A test keeps the built-in ones from sharing one.
- Nothing is offered for Chinese alone, so a Windows in Traditional Chinese will get English, not
  Simplified Chinese, unless a file names `zh`.
- The message that the folders of a profile cannot be made is shown before any language is
  known, and stays in English.
- The smoke tests name `--language=english`: they find the windows by their English titles, and
  would fail on a Windows in a language that the program has. One of them puts a language file
  for the language of its own Windows into a new profile, so that it sees the program ask
  Windows, on any computer.
- The log says which language a new profile got, and which languages Windows named.
- What was tried is in [tried.md](../tried.md#a-first-start-on-a-windows-that-is-not-in-english), and what was not in
  [the roadmap](../roadmap.md).
