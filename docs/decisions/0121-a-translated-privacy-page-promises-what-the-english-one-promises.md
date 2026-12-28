# 0121. A translated privacy page promises what the English one promises

Accepted, 2026-12. On 2026-12-28 the owner asked for the changes of
[decision 0119](0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md) and
[decision 0120](0120-a-ukrainian-model-read-the-ukrainian-texts.md) to be looked at, and for every
translation, help page, text of the site and text for the Microsoft Store to be read once more.
The reading found that the privacy page had changed its meaning in all thirteen translated
languages. The owner had that corrected first, with the plain mistakes of the other texts of the
site, and then the other remarks of the reading as well, but for those that a model can only guess
at.

It follows up on [decision 0118](0118-the-site-is-in-every-language-of-the-program.md). It changes
some of the wording of
[decision 0119](0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md).

## Context

- The rewording of 0119 was free, as it was meant to be. On the home page that made the sentences
  natural. On the privacy page it also changed what they say, and in the same places in every
  language, since one model had reworded them all.
- Microsoft now gave the author "aggregate data" or "summaries", where the English page has "a part
  of it". The list under that very sentence has reports of failures with a part of what the
  program had in memory, every purchase with its city and postal code, and reviews with a name.
- A portable version "wrote nothing to the registry", where the English page has "makes no startup
  entry". The code of the program writes nothing else there, but Windows keeps entries of its own
  about any program that runs, and the English page does not promise that much.
- "Only" and "exclusively" had come into four sentences: what the installed program stores, what
  the author sees of a purchase, what the author uses all this for, and what Amazon Web Services
  does with an IP address, which is a promise for someone else.
- The folder of the version from the Microsoft Store had become "isolated", the log held "error
  codes", the report of a failure turned into a "memory dump" in the middle of its item, and the
  item about reviews no longer said which part everyone can read and which the author sees.
- The description of the page, which search engines show, promised to say "why nothing is sent" in
  German and Russian, as the Ukrainian one had done before 0120, and named a "privacy policy" in
  the ten other languages.
- Before 0119 every one of these sentences had said what the English one says.
- Every language had also added that the profile holds the look of the photos. That is true, and
  the English page did not say it, nor that it holds their captions, which are the words of the
  user.
- The site named some things otherwise than the help does, although
  [website.md](../website.md#languages) asks for the words of the program: the version from the
  Microsoft Store was an "edition" and a "copy" beside a "version", a backup was "exported" where
  the menu backs up, and the photos on the desktop were "images" in three languages.
- The language files, the help pages, the texts for the Microsoft Store and those of Setup had no
  difference in meaning in any of the fourteen languages, and every name of a window, of a menu
  item or of an option that the site quotes was that of its language file.

## Decision

- **A translated privacy page says what the English one says, sentence by sentence.** It adds no
  promise and leaves none out: no "only", "exclusively", "fully", "isolated" or "aggregate" that
  the English sentence does not have. How a sentence sounds is free, and what it promises is not.
- **The sentences that had drifted have the meaning again that they had before 0119**, in the
  words and the form of address that 0119 chose, on all thirteen pages.
- **The English page names the captions and the looks of the photos** among what the profile
  holds, and every translation with it. Where a translation says something true that the English
  page does not, the English page is the one to change.
- **The site takes the words of the help and of the language file.** The version from the
  Microsoft Store is a "version" throughout, a profile is backed up with the verb of the menu,
  what lies on the desktop is a photo, and the settings, the wallpaper and the main monitor have
  the names of the help. What 0119 chose on purpose stays: the portable version, the headings of
  the privacy page, and the form of address of the Italian site.
- **The mistakes in the other texts of the site are corrected.** Windows was a "registered"
  trademark in Italian and both kinds of Portuguese, where the sentence of Microsoft has a
  trademark. The price in the Store was "symbolic" in Polish, Spanish and Portuguese as in Brazil.
  The Chinese and the Japanese home page let the density of the shadow be set, which the program
  does not do. The Polish one had lost "rename" and let a file that never changes be changed, and
  the Polish license asked for a list of the changes where it asks for a mark. The Japanese list
  of the languages gave the interface and the help to Russian alone, a Korean sentence removed
  the program "cleanly" beside one that says its data stay, and three Chinese ones did something
  "with one click". A German heading had lost its subject, an Italian text about the installer
  read as an order, and in both kinds of Portuguese it was the installer that could be removed.
  The windows followed the "mode of Windows" in German, Russian, Spanish and Ukrainian, where
  they follow that of the apps. Five languages had lost that one touch screen was tried, and not
  touch screens.
- **Nine sentences outside the site are corrected, too**: four of the help, in Italian, Korean
  and Polish, four of the texts for the Microsoft Store, in Chinese, French, Korean and Portuguese
  as in Brazil, and one of Setup, in Portuguese as in Portugal. Two Russian messages say that a
  photo could not be added, as the Ukrainian ones do since 0120.
- **`packaging/store/submission.md` says that the owner has read the Ukrainian description**, as
  [tried.md](../tried.md#the-site-in-every-language) already did.

## Why not the alternatives

- **Taking the privacy pages of 0118 back.** They were right, but they call the portable version
  a copy and have the headings that 0119 replaced, so the rest of the site would not match them.
- **Leaving the pages, since the English one counts where they differ.** A reader of the German
  page reads the German page. One that promises more than the author can keep is worse than one
  that sounds stiff.
- **Correcting what a model can only guess at.** Three things wait for someone who speaks the
  language or has a Windows in it: the Polish headline, whose word for "right on" also reads as
  "straight"; the Chinese heading of "Good to know", which the text for the Store now shares; and
  the name of a page of the settings of Windows in Italian, Korean and Portuguese as in Portugal.
  [roadmap.md](../roadmap.md#the-site) has them. Matters of taste were left as they are.
- **The words of the line above for a short label.** Two fingers "scale" a photo in Chinese,
  German, Polish and Spanish, beside a wheel that "changes the size": the label has no room for
  more.

## Consequences

- **`tools/check_repo.py` does not see such a difference.** It compares links, tags, placeholders
  and what is in backquotes, not meaning. Whoever rewords a page that makes promises reads it
  against the English one afterwards, and looks for the words above:
  [lessons.md](../lessons.md#the-site) has it.
- **A model did this reading, not people.** Claude Fable 5.2 read the English, Russian and
  Ukrainian texts, and a copy of it read each of the eleven other languages beside the English
  texts and then corrected its pages. Still no native speaker has read those eleven, and the site
  goes on saying so.
- **The words of Windows that the pages quote are as they were.**
