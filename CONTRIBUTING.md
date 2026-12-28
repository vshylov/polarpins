# Contributing

Thank you for your interest in Polar Pins. Everyone who takes part follows the
[code of conduct](CODE_OF_CONDUCT.md).

Polar Pins is written by its owner alone, so that its license can still be changed
([decision 0094](docs/decisions/0094-only-the-owner-changes-polar-pins.md)). Pull requests are
not accepted, but your help is welcome as an issue:

- **Bugs and ideas.** The forms ask for what is needed to find the cause, such as the build of
  Windows, the monitors and their display scales.
- **Security problems** should be reported privately, see [SECURITY.md](SECURITY.md).
- **Translations.** The built-in translations other than the Russian one, of the interface and of
  the help, were written by an AI model, and of these a native speaker has read only the Ukrainian
  ones yet. If you speak Chinese, Czech, French, German, Italian, Japanese, Korean, Polish,
  Portuguese, Spanish or Ukrainian and a text reads wrong, please fill in the form
  [Translation](https://github.com/vshylov/polarpins/issues/new?template=translation.yml): the
  text, where the program shows it, and what it should say. You dedicate what you write there to
  the public domain, under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), so that
  it can be used in Polar Pins under any terms, without attribution.

Without an account at GitHub, write to [support@polarpins.com](mailto:support@polarpins.com). The
help of the program names both ways, under "Feedback".

## Trying a translation

A translation can be tried without building anything. Copy
[resources/languages/russian.ini](resources/languages/russian.ini) to the `languages` folder of
your profile, `%APPDATA%\PolarPins`, under another name, and translate the texts. The name of the
language is at its top. A line `Locale=` below it says which languages of Windows it is for, such
as `de` or `pt-BR`, so that a new installation on such a Windows starts in it. A line `Font=` names
the font for the windows of the program, if the language needs another one than Windows has. The
line `HelpBrowser.Page=` names the page of the help that the language shows, and `help.htm` is the
English one. Then choose the language in the settings. The windows take the width that the texts
need.

A file in the `languages` folder of your profile with the name of a built-in one, such as
`german.ini`, takes its place, so you can try your wording at once.

## Your own copy

Polar Pins is under the [GPL, version 3 only](README.md#license), with the additional permission
and the additional terms in [NOTICE.txt](NOTICE.txt). You may change it and share your version on
these terms, marked as different from the original.

[README.md](README.md) says how to build the program, and [tests/README.md](tests/README.md)
describes the tests. The rules of the code are in [AGENTS.md](AGENTS.md), for people and for AI
agents alike. [docs](docs/README.md) has the architecture, the decisions and the lessons.
