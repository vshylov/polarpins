# 0032. The help is in every language of the interface, with its own pictures

Accepted, 2026-12. The pictures were made in Windows Sandbox at a display scale of 200%, on a
Windows 11 in English (`en-US`) without any language pack.
Since [decision 0085](0085-the-help-shows-its-page-without-a-browser.md) the help has no browser,
and the terms of Microsoft for WebView2 are gone from the pages. Since [decision
0116](0116-the-program-draws-the-pictures-of-its-help.md) the program draws the pictures of a page
itself, in its language: no language has picture files of its own, and `tools/pack_help_pictures.py`
is gone. That the help has a page in every language holds.

## Context

On 2026-12-06 the owner decided to add nine languages in three steps
([decision 0028](0028-windows-take-their-widths-from-their-texts.md)). This record is about the
third: the help. After the second step
([decision 0031](0031-ten-more-languages-of-the-interface.md)) the ten new language files named
the English page, so a reader of the German interface got a help that called every menu by
another name than the one on the screen. On 2026-12-07 the owner confirmed that every language
gets its page and its own pictures.

The pages were written by an AI model, Claude Fable 5.2: one copy of it for each language
translated the English page, with a list of every name of the interface that the page quotes, as
the language file has it. No native speaker has read them. The owner decided that there are
pages and pictures in each language. The other choices below were made while the pages were
written, and they are written down so that nobody undoes one without knowing why. The owner can
change any of them.

## Decision

**Every built-in language has a help page of its own, and its own pictures of the windows and
menus.**

| Language file | Page | `lang` of the page | Its pictures end with |
| --- | --- | --- | --- |
| `chinese_simplified` | `help_zh_cn.htm` | `zh-Hans` | `_zh_cn` |
| `french` | `help_fr.htm` | `fr` | `_fr` |
| `german` | `help_de.htm` | `de` | `_de` |
| `italian` | `help_it.htm` | `it` | `_it` |
| `japanese` | `help_ja.htm` | `ja` | `_ja` |
| `korean` | `help_ko.htm` | `ko` | `_ko` |
| `portuguese_brazil` | `help_pt_br.htm` | `pt-BR` | `_pt_br` |
| `portuguese_portugal` | `help_pt_pt.htm` | `pt-PT` | `_pt_pt` |
| `russian` | `help_ru.htm` | `ru` | `_ru` |
| `spanish` | `help_es.htm` | `es` | `_es` |
| `ukrainian` | `help_uk.htm` | `uk` | `_uk` |

- **A page is named by the code of its language,** in small letters and with an underscore, as
  `help_ru.htm` was. What follows `help` in the name is the end of the names of its pictures, so
  `help_pt_br.htm` shows `options_wnd_pt_br.webp`. The language files keep their English names
  (decision 0031): a page is found through `HelpBrowser.Page=`, never by the name of the file.
- **The `lang` of a page is one of the names that its language file gives for `Locale=`.** The
  browser chooses by it the font of a character that Japanese and Chinese share, and where a
  line may break. A test compares the two.
- **A page calls every menu, button and option what its language file calls it.** A test takes
  the names that the English page quotes, finds the texts of `strings.inc` that they are, and
  looks for the translation of each on the page of every language. It found more than sixty such
  names. So a change of a text of the interface that the help quotes fails until the page
  follows.
- **Each page marks a name of the interface the way its language does:** “ ” in English,
  Italian, Chinese and the Portuguese of Brazil, « » in Russian, Ukrainian, Spanish, French
  (with its no-break spaces) and the Portuguese of Portugal, the low and the high marks of
  German, the corner brackets of Japanese, and [ ] in Korean.
- **Keys are named as the menus name them:** `Ctrl+V`, `Shift`, `Enter`, `Delete`. The names of
  the keys in the menus come from the code and are the same in every language, though a German
  keyboard says `Strg` and a French one `Maj`. A page says in its own words which the arrow keys
  are.
- **The terms of Microsoft for WebView2 stay in English** on every page, as the license asks for
  them word for word, and the page says that the two license files are in English. The links to
  the licenses lead to their English pages, but for the one that the Russian page had already.
- **No page uses the trade mark** for instant photos: each has a plain word for them, as the
  English one has.
- **The headings of the Japanese, Chinese and Korean pages are in the font of the text.** Sitka,
  the font of the headings, has no letters of these languages. The browser took a serif of its
  own choice instead, which for Chinese was SimSun, thin and of another kind than the text under
  it. The name of the program on the cover stays in Sitka.
- **Nine pictures show texts of the interface, and each language has its own nine.** The four
  that show only photos are shared, as before. `tools/make_screenshots.ps1` makes them all in
  one run, and nothing in it names a language: it makes pictures for every language whose page
  is not the English one.
- **In the pictures, the menus of Japanese, Chinese and Korean are in the font that the language
  file names for the windows.** A menu is in the font of Windows, and a Windows in one of these
  languages has such a font there, while the Windows of the sandbox is in English. Its first
  pictures had rows of empty boxes for the Japanese and Chinese menus: it has the fonts, but it
  has lost the list that links them to Segoe UI. With that list, the menus come out as on the
  computer, where the Japanese ones are in a font that is not smoothed at most scales
  ([the roadmap](../roadmap.md#known-limits)). So `polarpins_help_shots --menu-fonts` sets
  the font of the menus for as long as the pictures of a language are made. The switch changes
  a setting of the whole session of Windows, so only the sandbox gets it. The English and the
  Russian menus came out the same with it, byte for byte.
- **Everything else in the pictures is as a Windows in English shows it.**
  `tools/shots_in_sandbox.ps1` gives the sandbox the lists of font links and of font
  substitutes of the computer, which it lacks:
  [lessons.md](../lessons.md#windows-sandbox-and-remote-desktop). Without them, the Japanese
  caption of the sample in the default style window was tiny, in the letters of a Korean font.
  With them, the captions of the three languages are the same as on the computer at 100%.
- **Every page begins with the signature of UTF-8.** The program reads the list of topics out of
  the page, and without the signature it takes the bytes for the code page of Windows:
  [lessons.md](../lessons.md#shell-and-encoding).

## Why not the alternatives

- **The English help for the new languages,** as after the second step. Then the help names
  menus that the reader does not have. That is why it was only a step.
- **Translated pages with the English pictures.** The pictures are the part of the help that is
  compared with the screen. [Decision 0020](0020-the-pictures-of-the-help-are-webp-files.md)
  made the pictures small enough to have them in every language, and counted on it.
- **One page with the texts in a table,** filled in by the program or when it is built. The help
  is prose, and its sentences are not built the same way in every language. Twelve whole pages
  can be read and corrected by someone who knows one language. The tests keep their topics,
  anchors, links and pictures the same.
- **The help of a language as a file beside the program, or fetched from the site.** See
  decisions [0008](0008-one-statically-linked-program-file.md) and 0020: one file, and nothing
  to download.
- **The same quotation marks on every page.** A German or Japanese reader would see marks that
  their language does not use, on every other line.
- **The key names of each keyboard,** such as `Strg+V`. The menu beside the help would say
  `Ctrl+V`.
- **Headings of the three languages in a serif of their own,** such as Yu Mincho. Which serifs
  a Windows has depends on its language, and the text of the interface is in a sans serif in
  all three.

## Consequences

- A change of the help now touches twelve pages, and a change of a window that a picture shows
  makes twelve pictures again. `AGENTS.md` and the template of a pull request say so. The tests
  see a page that was left behind in its topics, anchors, links, pictures and names of the
  interface. They do not see a sentence that was changed in English only.
- New tests: `HelpPagesSayWhichLanguageTheyAreIn`,
  `HelpPagesCallTheInterfaceWhatTheirLanguagesDo` and
  `HelpPagesBeginWithTheMarkOfTheirEncoding`. Those that compare the pages with the English
  one, their pictures with their language and the built-in files with the pages took the ten
  new pages without a change.
- The program file is 7.4 MB, where it was 3.0 MB. The ten pages take 0.4 MB of that and their
  90 pictures 4.1 MB, about 0.41 MB for a language:
  [decision 0020](0020-the-pictures-of-the-help-are-webp-files.md) expected 0.45. All 112
  pictures take 5.2 MB as WebP files and 29.8 MB as PNG files.
- A run of `tools/make_screenshots.ps1 -Scale 200` takes about three minutes, where the 22
  pictures took one. `tools/pack_help_pictures.py` now packs with every processor: one after
  another, 112 pictures took longer than all the rest.
- A translation that someone adds as a file still gets the English help, unless its file names
  another page: [CONTRIBUTING.md](../../CONTRIBUTING.md).
- The pictures show the menus as a Windows in each language should show them, which nobody has
  seen on such a Windows. Everything else in them is as on a Windows in English at 200%. So
  the Chinese caption of the sample in the default style window has characters from two fonts,
  which is among the [known limits](../roadmap.md#known-limits): a Windows in Chinese should
  take them from one.
- The pictures are still made at 200% only, and a screen at a lower scale shows them reduced.
  In Korean, Japanese and Chinese, where a letter has many strokes, their texts suffer more
  from that than Latin or Cyrillic ones. The owner saw it in the Korean pictures at 100% and
  125% and decided on 2026-12-07 to leave them as they are: a second set made at 100% would
  add about 1.7 MB to the program, see the [known limits](../roadmap.md#known-limits).
- Six of the 22 older pictures changed as well. In the options, in English and in Russian, the
  list of languages is wider than it was when they were made. The Photo Manager in both
  languages, `mass_operations` and `blended_thumbs` differ from the older files by a few shades
  where their photos are, which nobody can see. Why was not looked for: the program has changed
  since 2026-12-04, when these four were made, and two runs in a row gave the same files.
- A new language needs a page, nine pictures, a line for each of them in
  `resources/content.rc`, and its place in the lists of languages:
  [architecture.md](../architecture.md#14-where-to-change-what).
- What nobody has tried, above all that no native speaker has read the pages, is in
  [the roadmap](../roadmap.md).
