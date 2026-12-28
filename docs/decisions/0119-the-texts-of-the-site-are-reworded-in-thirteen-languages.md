# 0119. The texts of the site are reworded in thirteen languages

Accepted, 2026-12. On 2026-12-28 the owner read the Russian and the Ukrainian pages of the site
and asked for all the translated texts of the site to be rewritten so that each language sounds
natural rather than translated from English.

It follows up on
[decision 0118](0118-the-site-is-in-every-language-of-the-program.md), and changes one point of
what [website.md](../website.md#languages) said about Italian.
[Decision 0120](0120-a-ukrainian-model-read-the-ukrainian-texts.md) changes some of its Ukrainian
wording, and [decision
0121](0121-a-translated-privacy-page-promises-what-the-english-one-promises.md) some of its wording
in all thirteen languages: the rewording had changed what the privacy pages promise, and they say
again what the English one says.

## Context

- The first translations of the site ([0118](0118-the-site-is-in-every-language-of-the-program.md))
  followed the English sentences closely. In English, "Your photos, pinned to your desktop" plays
  on the name of the program and on pinning items in Windows. Translated word for word into
  languages whose word for the desktop means a desk or a table, it spoke of pinning or nailing
  photos to a table (in Russian, Ukrainian and Chinese), or used a word for posting public
  notices (*fotografias afixadas* in European Portuguese).
- Other sentences carried over English word order and habits: subject pronouns at the head of
  headings in Russian, Ukrainian, Polish and Czech, "Portable copy" translated as a copy rather
  than a portable version in Russian, Spanish, Italian and both kinds of Portuguese, tautologies
  such as "The installer installs Polar Pins", second-person pronouns repeated throughout
  Japanese and Korean, a word for mandatory rules in place of "Good to know" in Chinese, and
  impersonal forms (*Le proprie foto*, *Mettere la prima foto sul desktop*) right above buttons
  in the second person (*Scarica*, *Ottienilo*) on the Italian pages.

## Decision

- **The texts of `site/texts` and the pages of `site/content` are reworded in all thirteen
  translated languages** by Gemini 4 Carbon, while the English files stay as they are.
- **The headline of the first screen puts the photos directly on the desktop**, without the
  English participle and comma where "pinned to a desk" clashes with the image of a desk or
  sounds stiff, and the lead compares them to paper photos on a desk, as the help pages and the
  descriptions for the Microsoft Store already do.
- **Every language uses its own usual words for software on the web**: "portable version" where
  "portable copy" is an English turn of phrase, "system requirements" on the page for
  downloading, "statistics" rather than "numbers" on the privacy page, and natural Japanese,
  Korean and Chinese prose without repeated second-person pronouns.
- **The Italian pages address the reader in the second person singular** (*le tue foto*, *metti la
  tua prima foto sul desktop*), matching the buttons of the site (*Scarica*, *Ottienilo*, *Vai al
  contenuto*), the menus of the program (*Aggiungi foto...*, *Seleziona immagini*) and Setup,
  while the built-in Italian help keeps the impersonal style of Windows documentation.
- **The names of the program's windows, menus and options, the confirmed words of Windows, the
  captions of the photos, the links, the tags and the placeholders stay as they were.**

## Why not the alternatives

- **Changing the English headline too.** In English "pinned to your desktop" is idiomatic and
  ties the headline to the name Polar Pins, and the layout of the English pages has already been
  measured and compared across releases.
- **Keeping impersonal forms on the Italian site to match the Italian help.** On a web page with
  imperative download buttons right beneath each heading, *Le proprie foto* and infinitive calls
  to action read like an administrative form rather than a product page.
- **Rewording only `site/texts` and leaving `site/content` as it was.** The lower half of the
  page for downloading, the credits and the privacy page are part of the same site and had the
  same calques.

## Consequences

- **The captions of the photos and the screenshots of the windows do not change.** Only the prose
  of `site/texts` and `site/content` in the thirteen languages changes.
- **The owner knows Russian and Ukrainian** and can judge those two directly; the other eleven
  languages have still not been read by native speakers, and the home page goes on saying so.
