# 0120. A Ukrainian model read the Ukrainian texts

Accepted, 2026-12. On 2026-12-28 the owner, who speaks Ukrainian, doubted the Ukrainian texts of
the site after [decision 0119](0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md),
and asked for a model made for Ukrainian to be consulted about them, the language file and the
help page: MamayLM Gemma 3 12B IT v2.0, which the owner runs on a computer of their own. What went
in and what was refused is the choice of the model of the session, Claude Opus 5.6. The owner can
change any of it.

It follows up on
[decision 0117](0117-two-more-models-read-the-chinese-japanese-and-korean-texts.md). It changes
some of the Ukrainian wording of
[decision 0119](0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md).

## Context

- Beside the Russian pages, the Ukrainian pages of the site turned out to follow them sentence by
  sentence, not the English ones: the same clause about the codecs, the same verb for wiping a
  folder, the same "branch" of the registry, an installer that Edge "holds". They were correct
  for the most part, and they read as a translation from Russian. The language file and the help
  page are older and have none of this.
- One word had been argued about: "source code" has two usual names in Ukrainian, and a third
  one. Nobody can say that one of them is wrong.
- Before it was asked about our texts, the model was given 25 pairs of a right phrase and a
  common mistake or a Russian turn of phrase. It chose the right one in all 25, when each pair was
  shown in both orders and the two answers were averaged. In four of them, one of the two orders
  alone gave the wrong one.

## Decision

- **45 changes went in:** 34 on the site, 8 in the help page and 3 in the language file. Every one
  was read against the English text and the program.
- **The Russian turns of phrase are gone from the site**, among them the sentence about the codecs,
  which the owner had pointed at. It now says "and also WebP and HEIC, if Windows has the codecs
  installed", and the help has the same words. The model wrote the same sentence when it
  translated the English one without seeing ours.
- **Mistakes that the reading found:** a missing comma between two clauses on the privacy page and
  one in the message about a file that is not a backup, the wrong case after "as for every
  developer", a relative clause that put Wikimedia Commons into the public domain in place of the
  photo, a description of the privacy page that promised to say why nothing is sent, and a text
  of the home page that offered to change the text of the caption for several photos at once,
  which the program does not do.
- **Two messages say that a photo could not be added**, as the messages beside them do, where they
  said that it may not be added.
- **"Source code" keeps the name that the site and the help had**, the one of the article in the
  Ukrainian Wikipedia, of KDE and of F-Droid. The other usual name is that of Microsoft, Mozilla,
  VLC and Signal, and of the Ukrainian copyright law as a law firm quotes it. It is also the word
  for a day off, which the site shows as the caption of a photo, and the original of a picture is
  called something else on the same page now, so that the two are not mixed up.
- **The words of Windows stay as they were.** The model asked for other words for the mouse
  pointer, File Explorer, a thumbnail and the settings. The pages of Microsoft in Ukrainian have
  the words of our files.

## Why not the alternatives

- **What the model says about a word.** It told the owner that one name of "source code" is the
  better one, and told this session that the other is, in four answers of four, with a reason
  that is the wrong way round. It answers a question about terms by its wording.
- **Its edits as it gave them.** Four readings of 530 texts gave 1,038 proposals. Most replace a
  right word with another one, some break the access keys of the menus or shorten "photo" to a
  colloquial word, and its explanations of grammar are often invented. About fifteen led to a
  change, some of them in other words. The other changes are those of the model of the session.
- **The site translated anew by the model.** It was tried. The result follows the English word for
  word, calls the grip of a photo a seizure in one place, and made up a whole page for a text of four
  words.

## Consequences

- **A native speaker has read the Ukrainian texts now**: the owner, on the same day, after the
  changes. The site in every language, the README, `CONTRIBUTING.md`, the form for translations and
  the descriptions for the Microsoft Store say so. The other eleven languages have still not been
  read by one.
- **The Ukrainian text for the Microsoft Store was read by the owner alone**, and not by the model.
  It has the older wording about the codecs, which is not wrong.
- **The Russian home page made the same promise about the text of the caption of several photos**,
  and so did those in Chinese, Czech, French, German, Italian, Korean, Polish, Spanish and both
  kinds of Portuguese. The English sentence could be read either way, and only the Japanese one was
  right. The owner had all of them corrected on the same day, the English one too, which 0119 had
  left as it was: they name the font and the color of the caption, and not its text.
- **Whoever asks a small model about wording** asks it to choose between two short phrases, in both
  orders, and does not ask it for the name of a term or for a rule. On whole paragraphs its choice
  says next to nothing: it saw no difference between a sentence with and without the comma that it
  needs.
