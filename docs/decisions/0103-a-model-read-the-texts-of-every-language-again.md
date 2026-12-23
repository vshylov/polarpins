# 0103. A model read the texts of every language again

Accepted, 2026-12. The owner asked for the review on 2026-12-23, and named the Russian label of the
alignment of a caption as an example. On the same day he chose the word of Windows for the window
of the settings in every language, and "Exit" for the item that ends the program. The other
choices below are those of the model, and the owner has not answered them yet.

It replaces one point of
[decision 0062](0062-the-window-of-the-settings-is-called-settings-in-english.md): the language
files no longer keep their word for options as the name of that window.
[Decision 0104](0104-a-second-model-read-the-texts-of-every-language.md) follows up on it later on
the same day, and replaces what its consequences say about the Ukrainian and Korean words of
Windows 11.

## Context

- An AI model wrote the translations ([0031](0031-ten-more-languages-of-the-interface.md),
  [0032](0032-the-help-in-every-language-of-the-interface.md),
  [0035](0035-polish-is-built-in.md), [0036](0036-czech-is-built-in.md)). The owner has read the
  Russian texts. No native speaker has read the others.
- The English texts changed after the translations were made: the window of the settings got
  another name ([0062](0062-the-window-of-the-settings-is-called-settings-in-english.md)), and nine
  texts were reworded before the program went to the Microsoft Store.
- For this review, one model per language read the language file, the help page, the text for the
  Store and the four texts of Setup against the English ones, and wrote a list of edits, each with
  its reason. The model of the session read the English and the Russian texts itself, accepted or
  refused each edit of the lists, and applied them with a script. The lists are in
  `out/translations-review`, which is not in the repository.

## Decision

- **About 300 edits went in, in all fourteen languages.** Most are a word that Windows has
  otherwise, two names for one thing, a pronoun that points at the wrong word, or a sentence that
  follows the English or the Russian one word for word.
- **Russian has the words of Windows for the alignment of a caption and for flipping a picture.**
  The label of the alignment is the noun that Word has, and its two outer buttons name the left
  and the right edge. The two items of the Crop Board flip a picture with the verb of Paint. The
  option of the screen resolution has the verb that the list of features of the help already had.
- **In Russian and Ukrainian, the two options that bring photos forward name the photos that are
  selected with the word of "Select all".** The status bar keeps the other word, as that of File
  Explorer does.
- **Spanish says "mouse".** Windows in Spanish has this word in every country, Spain included, and
  the file follows Windows in its other words. "Ratón" is the word of Spain alone.
- **German writes "Foto-Editor" with a hyphen,** as "Foto-Manager" and as Windows writes
  "Video-Editor". No access letter of a German menu is an umlaut: Windows has "Ö&ffnen" and
  "Ü&bernehmen".
- **German and Japanese write "ZIP" in capitals** in the help and for the Store, as their language
  files and Windows do.
- **The window of the settings has the word that Windows has for its settings, in every
  language,** and so has its item in the menu of the icon: "Einstellungen", "Paramètres",
  "Configuración", "Impostazioni", "Ustawienia", "Nastavení", "Configurações" in Brazil and
  "Definições" in Portugal, and the words of Japanese, Korean and Chinese. Eleven files had their
  word for options there, which 0062 had left to someone who speaks the language. Each of the
  eleven reviews asked for the word of Windows, and each pointed out that the messages of its file
  already use that word for what the window holds. The owner chose it. The menus of the Photo
  Manager and of the Crop Board keep the word for options, as in English. Russian and Ukrainian
  have one word for both, as before.
- **The item that ends the program is "Exit",** and no longer "Close", which is what closes a
  window while the program goes on. Each language has the word that its programs have for that
  item: "Beenden", "Quitter", "Salir", "Esci", "Sair", "Zakończ", "Ukončit", and the words of
  Russian, Ukrainian, Japanese, Korean and Chinese. The reviews named them. The owner chose it.
  `ItemThatEndsTheProgramIsNotNamedAsOneThatClosesAWindow` holds the English text to "Exit", and
  every language file to another word than that of the item that closes the help window.
- **The short texts on the toolbar of the Crop Board stay,** as 0031 and 0035 say. The Polish
  review asked for the longer one.
- **A test holds the English page to the texts of the interface.** The page had an option as
  "Allow dropping photos to desktop", which no menu has, and the test that compares the names
  passed it over. `EnglishHelpQuotesTheInterfaceAndLittleElse` takes whatever the page quotes for a
  text of the interface, or for one of seven other things that it lists.

## Why not the alternatives

- **The edits as the reviews gave them, without reading them.** A review does not know what was
  decided before. Eleven of the lists asked for what 0062 had left to a speaker of the language,
  which went in only when the owner had chosen it, and one for what 0035 had refused.
- **"Quit" for the item that ends the program.** "Exit" is what programs for Windows have.
- **One model for all languages.** The pages are 500 KB together, and a reader of one language
  keeps its words in mind.
- **Letting each review change the files.** A list of edits can be read, refused in part, applied
  again and kept. The script keeps the signature and the line ends of the files, and applies an
  edit only where its old text stands exactly once.
- **"Alignment:" for the English label "Align:".** The longer label moves the three buttons out of
  the column of the other rows, and the English window would look different.
- **The Ukrainian status bar with the word of "Select all".** File Explorer in Ukrainian has the
  two words as the program does.

## Consequences

- **Still no native speaker has read the texts,** and the documents go on saying so. A model that
  reads what a model wrote finds what it would not write itself, not what a reader of the language
  would stumble over.
- **Two things that a review could not see on a Windows in its language are left as they were:**
  what Windows 11 in Ukrainian calls the accent color and its page of startup apps, and what
  Windows 11 in Korean calls that page. [roadmap.md](../roadmap.md#languages) has them.
- **The pictures of the help that show a changed text were made again,** at 200% in Windows
  Sandbox. [tried.md](../tried.md#the-texts-of-every-language-read-again) says which.
- **The help pages of the eleven languages speak of the window of the settings,** and say that
  "the same settings" are in the "Options" menus, as the English page does since 0062.
- **Whoever reads a translation again starts with the decisions:** 0031, 0035, 0036, 0062 and this
  one say which words are a choice.
