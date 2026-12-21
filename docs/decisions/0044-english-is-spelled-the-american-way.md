# 0044. English is spelled the American way

Accepted, 2026-12. The owner chose it on 2026-12-09, after an inspection of CLion with British
English showed the two spellings side by side.

## Context

`AGENTS.md` asked for British spelling in everything but the translations and test data. Only the
text for developers followed it: about 600 words in comments, documents, the site and the names of
tests, such as "colour", "centre" and "licence". Everything else was American:

- **What the user sees.** The English texts of the interface came from MyDarlings with "Color:",
  "Center" and "Canceling...", and the help was written in 2026-11 to match them.
- **The names in the code**, about 2300 of them: `core::Color`, `kAlignCenter`, `color_chooser.cpp`.
- **Names that cannot change**: the keys of the profile, such as `Properties.Frame.Color` and
  `SystemAccentColor`, and of the language files, such as `ColorChooser`. Files of the users
  depend on them.
- **Windows, WinAPI and GDI+**, whose English is American: `COLORREF`, "Settings > Personalization
  > Colors".

A comment about a "colour" stood next to a `Color`, and the documents already said "dialog" and
"organization".

## Decision

**All English of the project is spelled the American way**: the interface, the help, the site,
the documents, the comments and the names in the code. The words were respelled in one change;
the meaning of none of them changed. `AGENTS.md` says so.

## Why not the alternatives

- **British everywhere.** The user would have seen new words in the interface and the help, and
  their pictures would have had to be made again. The keys of the profile and of the language
  files, the names in the code and the words of Windows would have stayed American, so the two
  spellings would have met in every file. The help would have had to quote "Personalization" in
  a British page.
- **American for the user, British for developers**, as it was. Two spellings in one repository,
  and a rule that nobody can follow without knowing which file is which.

## Consequences

- Translations, `LICENSE.txt` and the names of others keep their own spelling: `cancelled()` in
  the workflows is a function of GitHub, and the Setup script has French and Czech "Licence".
- Spell checkers with their default settings, such as that of CLion, now agree with the project.
- The records before this one were respelled too. Their decisions are the same.
