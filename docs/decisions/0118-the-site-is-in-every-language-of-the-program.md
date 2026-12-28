# 0118. The site is in every language of the program

Accepted, 2026-12. The owner asked for it on 2026-12-27, and chose among the options below.
[Decision 0119](0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md) follows up on
it on 2026-12-28 and rewords the translated pages so that they do not follow the English texts
word for word.
[Decision 0121](0121-a-translated-privacy-page-promises-what-the-english-one-promises.md) follows up
on it for the privacy pages, which say what the English one says, sentence by sentence. Since
[decision 0120](0120-a-ukrainian-model-read-the-ukrainian-texts.md) a native speaker has read the
Ukrainian texts as well.

## Context

The program and its help are in fourteen languages
([0031](0031-ten-more-languages-of-the-interface.md),
[0032](0032-the-help-in-every-language-of-the-interface.md)), and so is its page in the Microsoft
Store. The site was in English only. It is built by Zola into pages that never change, it sets no
cookies, and its only script is the clock of a taskbar
([0107](0107-the-site-has-one-script-for-the-clock-of-its-taskbar.md)). Its privacy page is the
privacy policy that the Store asks for, at an address that the Store has. Two of its templates
had their texts written into them, and the captions of its photos are pictures of their words
([0074](0074-the-captions-of-the-site-are-pictures.md)).

## Decision

- **The site has a part for every language of the program**, at `polarpins.com/de/`, `/pt-br/`,
  `/zh-hans/` and so on. English stays where it was, so every address that existed still leads to
  the same page. A language of the site is named as Windows names it, in small letters, and
  `tools/check_repo.py` fails if the site and `resources/languages` do not have the same ones.
  Chinese is `zh-hans`, as the texts for the Store name it: it is for Simplified Chinese
  everywhere, and `zh-cn` would tell a search engine that it is for one country.
- **Zola builds the parts.** A page is `privacy.de.md` beside `privacy.md`. The texts that the
  templates show are in `site/texts`, in one file for each language, and a template reads the file
  of its language with `load_data`. The templates have no texts of their own any more, except the
  page that is not there.
- **A text is a piece of HTML**, with a placeholder in braces where a template writes an address
  or a number. Every language has the same texts, with the same tags and the same placeholders,
  and its pages have the same links and the same names of files. The check compares them all:
  a text that is missing stops the build, but a lost link or key would stop nothing.
- **The visitor chooses the language**, in a menu of the bar at the top that names each language
  in its own words. It is a `<details>` element, so it needs no script. Nobody is sent on by the
  language of their browser. Every page tells search engines where it is in the other languages
  (`hreflang`), so that a search in German finds the German page.
- **All four pages are translated.** A translated privacy page begins by saying that it is a
  translation, and that the English page counts where they differ: that is the one whose address
  the Store has.
- **The page that is not there stays in English.** CloudFront sends the same file for every
  address without a page.
- **The captions of the photos are translated**, so there is a picture of each in every language.
  Japanese, Chinese and Korean captions are in fonts that every Windows has, because the three
  fonts of the captions have no such letters. `tools/make_site_captions.ps1` refuses a caption
  that is wider than its photo.
- **The pictures of the windows of the program are in the language of the page.** The program
  draws them in every language, and the site has a copy of each of the four that have words.
  This was the second step, a day after the texts.
- **A model translated the pages**, one language at a time: Claude Fable 5.2. The words of the
  program are those of the language files and of the help. What Windows says is quoted only where
  its words in that language were confirmed, and described elsewhere. The owner reads Russian. No
  native speaker has read the other languages, and the home page says so.

## Why not the alternatives

- **Sending a visitor on by the language of the browser**, with the function of CloudFront. The
  site sets no cookies, so it could not remember that someone chose English: the home page would
  send them back every time, unless English moved to `/en/`. That would change every address,
  also the one of the privacy policy. It would also need the stack deployed, and a search engine
  that comes from one country would see one language at the home page.
- **A script that sends the visitor on.** It would be a second script, on every page, that reads
  the languages of the visitor: 0107 asks for a reason, and a menu does without.
- **The texts in the configuration**, which Zola's `trans` reads. Fourteen languages with 120
  texts each would be one file of 1,700 lines. A file for each language can be read beside the
  English one, as the language files of the program are.
- **Only the home page and the page for downloading.** What a program stores and sends is what a
  visitor most needs to read in their own language. The English page still counts.
- **The same English captions everywhere.** A caption is the visitor's own words on a photo, and
  the pictures for the Store already had them in every language.
- **The menu of the languages in the footer.** It is the only way to another language, so it is
  where a visitor sees it at once.
- **A page that is not there in every language.** Without a script, nothing can choose among
  them.

## Consequences

- **A change of a text is a change in fourteen files**, as it is for the program. The check names
  what one of them lacks. [website.md](../website.md#languages) says how a text is changed and how
  a language is added.
- **The bar at the top has little room**, and a word such as "Download" is longer in most
  languages. In a narrow window the name beside the icon gives way: it goes to a second line,
  which is not shown. In English that happens in a window of 320 px, and with large letters up
  to 480 px.
- **One word can be as long as an English line.** A title with a word of ten letters or more is
  made as small as that word needs in a narrow window, and any other word that is longer than
  its line is broken. With its 18 letters, the word of Windows for privacy made the title of
  the Russian and of the Ukrainian page half as large as the others, so both have a shorter
  word, which their readers know as well.
- **The site has 57 pages** where it had five, and `tools/site_widths.py` measures them all, in
  both states and with two sizes of letters. On the runner of GitHub the workflow installs fonts
  for Japanese, Chinese and Korean first.
- **The check of the widths counted words by their blanks**, and Chinese and Japanese have none:
  a paragraph of the Chinese privacy page was taken for a sentence with a word to a line. Two of
  their characters now count as a word.
- **The repository has 52 more pictures**, 3.9 MB of WebP files, and
  `tools/make_screenshots.ps1` makes them all anew when a window, a menu or a text in one of
  them changes. The pictures of Chinese, Japanese and Korean show the texts as they were on
  `main` on 2026-12-28, which are reworded since version 0.8.0.
- [What has been tried](../tried.md#the-site-in-every-language) says how the pages were looked at,
  and [the roadmap](../roadmap.md#the-site) what was not tried: a native reader, a phone, and
  every browser but one.
