# The site

polarpins.com is a static site made with [Zola](https://www.getzola.org/) **0.22.1**, in the
[languages of the program](#languages). It has no cookies or analytics, and loads nothing from
other sites. Its only script is the clock of the
taskbar that two of its pages draw, and it can send nothing. The privacy page says so, the content
security policy in `infra/website.cfn.yaml` enforces it, and `tools/check_repo.py` looks for what
the policy would refuse. If one of these changes, all of them have to.

## Writing it

```powershell
python tools/site_assets.py     # copies the pictures of the program, the icons and the wallpaper
zola --root site serve          # http://127.0.0.1:1111
```

| Where | What |
| --- | --- |
| `site/content` | The text of the pages, in a file for each language: `privacy.md` is in English, and `privacy.de.md` in German. The home page has no text there. |
| `site/texts` | The texts that the templates show, in a file for each language: those of the bar at the top, of the home page, and of the upper parts of the page for downloading. |
| `site/templates` | The home page is `index.html`. `download.html` has the two ways to get the program and the first steps, and shows the text of its page under them. `macros.html` makes the pictures, the photos in their frames, the download buttons and the notification area. `base.html` has the bar at the top with the menu of the languages. Only the page that is not there, `404.html`, has its texts in it. |
| `site/sass/style.scss` | The look, with a light and a dark theme, and the place of every photo |
| `site/pictures` | The wallpaper and the photos, with their sources in `README.txt`, and in `screenshots` the pictures of the program that the site and the README show, as WebP files: six of those that the program draws for its help, and in a folder for each other language the four of them that have words |
| `site/static/captions` | The captions of the photos, in a folder for each language, drawn by `tools/make_site_captions.ps1` |
| `site/static/clock.js` | The only script: the clock of the taskbar |
| `site/zola.toml` | `release` is the version that can be downloaded. While it is empty, the site says "Coming soon". `store` is the address of the page in the Microsoft Store. While it is empty, the page for downloading does not mention that copy. `name` is the name of the site in every language: the file has no `title`, which Zola keeps for each language. The tables `[languages]` name the languages. Under `[extra]`, `languages` puts them in the order of their menu, and `unspaced` names those that are written without blanks. |

- **The pages show a desktop.** The wallpaper is a drawing. The style sheet draws the frames of the
  photos, their shadows, and the taskbar. Only the windows of the program are pictures of the help.
  [Decision 0014](decisions/0014-the-site-shows-a-desktop.md) says why.
- **A page has no styles of its own.** The policy allows only the style sheet, so the real site
  drops every `style` attribute, and `zola serve` does not: such a page looks right only on your
  computer. A template gives a photo a class, and the style sheet says under that name how large
  the photo is, where it lies and how it is turned.
  `python tools/check_repo.py` reads the templates, the pages and the style sheet. It fails for a
  `style` attribute, an attribute such as `onclick`, a script that is written into a page, a frame,
  a form, a font, sound or video, and for anything that a page loads from another site or has
  written into it as `data:`.
  It knows the policy only from its own lists, and it reads what is written, not what Zola makes
  of it. So try the built pages with the policy as well: [the lessons](lessons.md#the-site) say
  how.
- **The clock of the taskbar shows the visitor's time**
  ([decision 0107](decisions/0107-the-site-has-one-script-for-the-clock-of-its-taskbar.md)). The
  macro `tray` loads `site/static/clock.js` with the clock, so the home page and the page for
  downloading have a script, and the other pages have none. It writes the time and the date of
  the visitor's computer as the first language of the browser's list writes them, at the
  beginning of every minute.
  - **A page is not told the regional format of Windows.** A browser in American English shows
    `11:38 PM` and `12/23/2026` in every country, whatever the taskbar of Windows says there.
  - **Without the script the clock says 12:00 on 01/12/2026**, as the template has it: in a
    browser that runs no scripts, and while the policy refuses the script.
  - **The script can send nothing.** The policy allows a script only as a file of the site, and
    no connection at all, not even to the site. Keep it so: the privacy page says it.
  - **The clock is as wide as its language makes it**, and never has more than two lines. With
    the date of some languages it is a third wider than in English. Its column of the taskbar
    takes the room that it needs, so in windows narrower than about 400 px the plain icons move
    to the left of the middle. The check of the widths measures the language of its own browser
    only.
  - **A second script needs a reason and a decision record of its own.** What moves on the pages
    is in the style sheet.
- **Zola makes the copies that the pages show.** The macro `webp` asks for three sizes, as WebP: for
  screens with one pixel to a logical one, with one and a half and with two. They land in
  `site/static/processed_images`, which git ignores. Zola names a copy after the path and the size,
  not after what the picture shows. So the macro ends the link with the hash of the source: the
  link changes with the picture, and browsers may keep a copy for long.
- **The pictures of the program** are those that it draws for its help, with two pixels to each
  logical one. The program has no files of them
  ([decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md)), so
  `tools/make_screenshots.ps1 -Scale 200` has it draw them, and `tools/pack_site_pictures.py`
  keeps copies as WebP files in `site/pictures/screenshots` of those that the site and the
  README show: its `ON_THE_WEB` names them. They show the light look. Four of them have words:
  the Photo Manager, the Crop Board, the properties and the menu of the icon, which `worded`
  of `site/zola.toml` names. The program draws those for every language, and the packer keeps a
  copy of each in a folder of that language, as `de/photomanager_wnd.webp`: 52 files of 3.9 MB
  together. The macro `shot` shows the picture of the language of its page, and the site is not
  built if one is missing. The English ones have no folder: the README shows them, too. The
  packer leaves out the lower edge of the menu of the icon, a piece of a taskbar of another
  color than the one that the page draws under it (`CUT`). The script of the site copies the
  pictures that the pages show, named in its `SHOWN`, and the folders of the languages into
  `site/screenshots`, and git ignores them there. The folder is not in `static`, so only the
  smaller copies are published. Some of the WebP files are packed with losses, and Zola packs its
  copies once more. `tools/make_screenshots.ps1 -Scale 200` makes all of them anew, the English
  ones as well: run it when a window or a menu has changed, or a text in one of them.
- **The photos** in `site/pictures` are small copies of the photos in the pictures of the help. They
  are in the repository because the site is built from it. A new photo needs a known license and
  the consent of the owner. Name it in `README.txt` of that folder and in the places that
  [AGENTS.md](../AGENTS.md) lists.
- **The captions of the photos are pictures**, because only Windows has their fonts
  ([decision 0074](decisions/0074-the-captions-of-the-site-are-pictures.md)). The words of a
  caption are in the table `[captions]` of the texts, in every language. The macro `pin` takes the
  name of the caption and the font, `serif`, `hand` or `script`, and shows the file of that name
  in the folder of the language, such as `de/summer-hand.svg`. If there is none, the site is not
  built. For a new caption, add its words to the texts of every language and a line to the table
  in `tools/make_site_captions.ps1`, with the color of the letters and the room that its photo
  has, run the script on Windows, and commit the files that it writes. Run it after a change of
  the words as well: `tools/check_repo.py` compares them with the title of each picture. A
  picture is 1.5 times as high as its letters, in the script and in the style sheet: the two
  numbers have to stay the same.
- **The wallpaper** is `site/pictures/wallpaper.svg`. The script also makes two copies of it that
  leave a group out. `sky.svg` has no `ground`, for the places that are too low for the
  mountains. `peaks.svg` has no `foothills`, the two small peaks at the left: the first screen
  shows it where the words stand beside the photos, because those peaks were behind the last
  lines of the words, white under light letters. In windows wider than about 136rem the
  wallpaper of the first screen also sinks behind the taskbar, so that the slope of the next
  peak stays to the right of the lines. [Decision 0016](decisions/0016-no-small-peaks-behind-the-words-of-the-first-screen.md)
  says why, and what the numbers of that rule follow. Anything light in the left half of the
  wallpaper would be behind the words again. `foothills` is a group in `ground`, at the place
  where the small peaks have always been painted: over the far range and under the snow. As
  a group before the ground they would be under that range. The help of the program shows the
  same drawing ([decision 0018](decisions/0018-the-help-stands-on-the-desktop.md)), as a picture
  that `tools/make_help_ground.py` makes of it: run that script after a change of the drawing.
  The mountains have to stay below 600 of its 1000 units, where the sky ends that the help has
  behind the name of the program (`kNightSky` in `src/render/help_page_view.cpp`).
- **The photos of the first screen change places as paper does**
  ([decision 0073](decisions/0073-the-photos-of-the-first-screen-change-places-as-paper-does.md)).
  Where two of them overlap, they are a pair in `$pairs` of the style sheet, and the numbers of
  `--dx` and `--dy` say how far they slide apart. After a change of the place, the size or the
  angle of a photo, look at every pair half way: in the developer tools of the browser, stop the
  transitions of `.desk` at 300 ms. There the two must not touch, not even with their shadows.
  Look at the dog between the Mona Lisa and the houses as well: point at the Mona Lisa, at the
  houses, and then at the dog.
- **The drawing of the three layers** takes its size from the box that it is in, `.scene3d`: its
  sizes are in units of `--s`, which get smaller with the box. Its margins keep the room that the
  turned layers and their names take. [The lessons](lessons.md#the-site) say why, and
  `tools/site_widths.py` [measures](#measuring-it) whether the names still fit.
- **The names of the layers get their room in `ch`**, `--names` of `.iso`, not in `rem`. The site
  loads no fonts, so on a computer without Segoe UI the names are set in another font, and are
  wider in most. A `ch` is the width of a "0" in the font of the names, so the room grows with
  them. The longest name is 11.3 `ch` wide in Segoe UI and up to 12.1 in eight other fonts of
  Windows, and the room is 12.5: a new or longer name has to fit into that, or the number has to
  grow. In the narrow windows the layer gets narrower if the names need more.
- **A picture that is shown whole needs a box that follows it.** The Photo Manager is shown from
  its title bar to its lower edge, and it is as wide as its stage lets it be. Where one tile is
  under another, the stage is therefore as high as its width asks for: an empty box in it,
  `.manager .stage::before`, has a padding of three quarters of that width, which is the height
  of the picture and some air, and no more than the picture needs as it was taken. A stage
  with a height of its own was too low in windows 527 to 576 px wide.
  `tools/site_widths.py` [reports](#measuring-it) a picture that its box cuts off, if the
  picture is named in its `WHOLE`.
- **A reader can have larger letters.** A browser lets its reader choose their size, and that is
  what a `rem` is: 16 px as browsers come, 20 and 24 px with "Large" and "Very large" in the
  settings of Chrome and Edge. The pages are counted in `rem`: the text, the width of the page,
  which is 70rem at most, and the `@media` rules, so with letters of 24 px the rule for windows
  up to 36rem holds up to 864 px. A page with larger letters is then the page of a narrower
  window, made larger, and its text goes to the next line where it has to. Three things do not
  follow larger letters:
  - **What cannot go to the next line** is in `--r`, written `r(3)` in the style sheet: a `rem`
    that stops growing where the window is less than 20 of them wide, so that such a thing is
    never larger than a window of 320 px shows it with the usual letters. In `--r` are the bar
    at the top and the taskbar, the least size of a heading, the pictures that the style sheet
    puts together (a stage and its photos, the drawing of the three layers), the numbers of
    the first steps, and the paddings of the page, the cards and the buttons. A new size of
    that kind belongs there, too.
  - **The photos of the first screen** take their size from the window, in `--u`. The words
    beside them are 30rem wide, but with larger letters only as far as the photos leave them
    room. With any letters they end 13 units before the corner of the first photo: in windows
    993 to 1094 px wide that is less than 30rem with the usual letters, too, and up to about
    1077 px their paragraph has four lines, not three.
  - **The pictures of the windows of the program** are never larger than they were taken.

  [The lessons](lessons.md#the-site) say what went wrong before, and `tools/site_widths.py`
  measures the pages with such letters as well.
- **A reader can have smaller letters, too:** 12 and 9 px with "Small" and "Very small" in the
  same settings. The rules in `rem` then hold in narrower windows: with letters of 9 px the
  columns stand side by side from 559 px on, and the first screen is at most 486 px high. Such a
  page is the page of a wider window, made smaller: with 9 px, a window of 559 px shows what one
  of 994 px shows with the usual letters, at nine sixteenths of its size. For that, everything
  has to get smaller with the letters, also what has its size in pixels. Such a size is in
  `--px`, written `px(540)` in the style sheet: a pixel with letters of 16 px or more, and a
  sixteenth of `--r` with smaller ones. In `--px` are
  - **the limits of `--u`**, between which the photos of the first screen follow the window.
    The first screen is lower with smaller letters, so its largest desktop has to be lower, too;
  - **the pictures of the windows of the program.** Two have a width in the style sheet, and
    three are as large as they were taken, which the style sheet has to know as a number: the
    photo with its grip is 235 px wide, the Photo Manager 533 px, and the menu of the icon 233
    px high. These numbers are the most that each picture is shown at, and they are the same
    in every language: only the menu has another width in each, from 213 px in Chinese to
    312 px in Russian, and it is as wide as its height makes it. If one of the pictures is
    taken anew at another size, change its number: a larger one would be shown a little
    smaller than it was taken;
  - **the icons**: in the bar at the top, in the taskbar, on the night sky and in the last
    card of the home page.

  A new size in pixels belongs there as well. Beside a box whose size is in `--r` or `rem`, a
  picture in `px` is too large for a reader with small letters, and no check says so: look at
  the page with `--blink-settings=defaultFontSize=9`.
- **The note under the buttons has lines of about the same length** where it needs two, with
  `text-wrap: balance`. Left to itself, it had "11" alone in its second line on a phone 412 px
  wide. Its lines would be most alike with a break at the hyphen of "64-bit", so the English
  text has a word joiner after that hyphen, `&#8288;`: it has no width, and no line ends
  beside it. A browser that does not know `text-wrap` shows the note as before.
- **The site has two states**, before the first release and after it, and it is in the second since
  0.6.0. To see the first, empty `release` for a moment. Before a release, the home page says
  "Coming soon" where its buttons are now, and the two cards of the page for downloading have no
  buttons.
- Templates of other versions of Zola can differ: 0.23 changed the language they are written in. To
  update it, change the version and the SHA-256 in `site.yml`, this page,
  [developing.md](developing.md#installing-it) and your own copy together.
- What the site says about the program has to be true of the released version. The privacy page
  also has to match the code. The style sheet draws a photo as the program does: if the frames of
  the program change, `.pin` has to follow.
- **The privacy page is the privacy policy that the Microsoft Store asks for.** Its
  [policies](https://learn.microsoft.com/en-us/windows/apps/publish/store-policies), in 10.5.1 of
  version 7.20, want one from every desktop program, with its address entered in Partner Center.
  It has to say which personal information the product reaches, collects or sends, how that is
  used, stored and kept safe, to whom it is given, and what the user can do about it. What the
  page says Microsoft shows the author is what the documentation of Microsoft said on 2026-12-22,
  as Partner Center had no reports of Polar Pins to look at:
  - the numbers are those of the reports
    [Acquisitions](https://learn.microsoft.com/en-us/partner-center/insights/acquisitions-report)
    and [Usage](https://learn.microsoft.com/en-us/partner-center/insights/usage-report);
  - the failures are those of the report
    [Health](https://learn.microsoft.com/en-us/partner-center/insights/msix-health-report), with
    what the API of the Store gives for
    [one failure](https://learn.microsoft.com/en-us/windows/uwp/monetize/get-details-for-an-error-in-your-app)
    and [its CAB file](https://learn.microsoft.com/en-us/windows/uwp/monetize/download-the-cab-file-for-an-error-in-your-app),
    which is there for 30 days. What such a file can hold, and that Windows sends it only with
    optional diagnostic data, is from
    [Diagnostics, feedback, and privacy in Windows](https://support.microsoft.com/en-us/windows/diagnostics-feedback-and-privacy-in-windows-28808a2b-a31b-dd73-dcd3-4559a5199319);
  - the purchases are those of the report
    [Store](https://learn.microsoft.com/en-us/partner-center/earnings/earnings-store) of the
    earnings, whose columns have nothing that names the buyer;
  - the reviews are those of the report
    [Ratings and reviews](https://learn.microsoft.com/en-us/windows/apps/publish/analyze-msi-exe/ratings-reviews-performance),
    with what the API gives for
    [one review](https://learn.microsoft.com/en-us/windows/uwp/monetize/get-app-reviews).

  The page promises that the author gives none of this to anybody. If Partner Center shows more one
  day, the page has to follow.

## Languages

The site is in every language of the program
([decision 0118](decisions/0118-the-site-is-in-every-language-of-the-program.md),
[decision 0119](decisions/0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md)).
English is at
the addresses that the site always had, and every other language has a part that is named after
it: `polarpins.com/de/`, `polarpins.com/pt-br/download/`. `site/zola.toml` names the languages,
each as Windows names it, in small letters.

| A language has | English | German |
| --- | --- | --- |
| the texts of the templates | `site/texts/en.toml` | `site/texts/de.toml` |
| the pages | `site/content/privacy.md` | `site/content/privacy.de.md` |
| the captions of the photos | `site/static/captions/en` | `site/static/captions/de` |

`python tools/check_repo.py` compares every language with English, in its check "translations":
the site has the languages of `resources/languages` and no other, each has every text and every
page, and a text or a page has kept what the next items say. A text that is missing stops Zola.
A link that a translation has lost stops nothing, and only this check finds it.

- **A text of `site/texts` is a piece of HTML, in one line.** A template writes it into its page
  as it is, also into an attribute. So a text has a straight double quote only in a tag, and an
  ampersand only where a character is written by its name or number, as `&nbsp;`. It has the
  tags of the English text, as `<kbd>`, `<code>` and `<a href="{privacy}">`, and its
  placeholders in braces, for which the template writes an address, a folder or a number. The
  words around them are in the order of the language.
- **A page has the links of the English page and what that has in backquotes**, such as
  `%APPDATA%\PolarPins`, and as many headings. A link to a page of the site names that page in
  the same language: `@/download.de.md#license`. The heading of the license ends with
  `{#license}` in every other language, so that this link finds it under any words.
- **In Japanese and Chinese a paragraph of a page is one line.** A browser shows the end of a
  line in a paragraph as a blank, and these languages have none between their characters.
- **A privacy page in another language begins by saying that it is a translation**, with a link
  to the English page, which counts where the two differ. The Microsoft Store has the address of
  the English one. The page says what the English one says, sentence by sentence, and promises
  nothing more: no "only", "isolated" or "aggregate" that the English sentence does not have
  ([decision 0121](decisions/0121-a-translated-privacy-page-promises-what-the-english-one-promises.md)).
- **The words of the program are those of its language file**: the names of the windows, of the
  items of the menus and of the options, as `resources/languages` has them. The help page of the
  language says how it writes keys and quotes, and how it speaks to its reader, except in
  Italian, where the site addresses the reader directly as its buttons and the menus of the
  program do. Beyond those names, a sentence is written as the language itself puts the thought,
  not word for word after the English one.
- **The words of Windows are quoted only where they are known.** The page for downloading says
  what Windows shows when the installer starts, and the privacy page names a page of its
  settings. A reader has to find those words on the screen. Where the words of Windows in a
  language could not be confirmed, the text describes the thing, and a comment in the file of
  texts says so.
- **Some texts have little room**, and in most languages they are longer than in English.
  - `bar.download` is the button of the bar at the top: one short word. Where the bar still
    has no room for it, the name beside the icon gives way: it goes to a second line, which its
    box does not show.
  - The names of the three layers have 12.5 `ch`, see above: about 13 letters, or six
    characters of Japanese, Chinese or Korean.
  - A caption has one line under its photo. `tools/make_site_captions.ps1` refuses one that is
    wider than the picture of its photo, and says how wide it may be.
  - A title is not broken, and "Download" is one word of fourteen letters in French. The macro
    `fit` counts the letters of the longest word of a title, and from ten on it gives the title
    a class with that number, as `w14`. The style sheet then makes the title no larger than
    that word has room for in the window, with letters as wide as those of DejaVu Serif, the
    widest font that was tried. So a long word makes a title smaller in a narrow window: with
    18 letters, the Russian word for privacy that Windows uses was half as large as the other
    titles, and the page has a shorter one. `unspaced` under `[extra]` of `site/zola.toml`
    names the languages that are written without blanks: a line of them ends anywhere, and
    their titles get no such class.
- **A word that is longer than its line is broken**, rather than left to leave the window
  (`overflow-wrap` of `body`). With large letters in a narrow window even a paragraph has such
  words: "Administratorrechten". What is as wide as its words, as an item of a flex box can be,
  needs a width that it cannot outgrow, or the long word makes it wider instead: see `.choice`.
- **A line of Japanese ends between phrases in a heading**, where a browser knows how
  (`word-break: auto-phrase`), and a line of Korean only at a blank (`keep-all`). Left alone, a
  browser ends a line of either after any character, in the middle of a word.
- **The menu of the languages** is in the bar at the top, in `base.html`. It is a `<details>`
  element, so it opens without a script. It names each language in its own words, the `name` of
  its file of texts, in the order of `languages` under `[extra]` of `site/zola.toml`, and leads
  to the page that is open in that language. In a narrow window its button shows only a globe.
  The style sheet takes the list away while the menu is closed: a browser only stops painting
  it, and the check of the widths would find its names over the page.
  - **It closes with a click or a tap anywhere beside its list**, also without a script. While
    it is open, `summary::before` lies over the whole window, under the list and the button, and
    nobody sees it. It is a part of the `<summary>`, so a click on it closes the menu. That
    click does nothing else: a link under it does not open. The page can still be scrolled.
  - **What looks like the button is the box `.face` in the `<summary>`.** The tooltip, the hand
    of the pointer and the lighter color belong there: on the `<summary>` itself they would
    appear all over the page while the menu is open.
- **What every language shares is under `[extra]` of `site/zola.toml`**, as the name of the site
  and the version. Zola has a `title` and a `description` for each language, and `config.title`
  is that of the language of the page: with a title for English alone, the pages of the other
  languages had "Download - " in their tabs for some hours. So the file has neither.
- **Nobody is sent on by the language of their browser.** Every page names its address in every
  language for search engines (`hreflang`), and the English one for everyone else
  (`x-default`).
- **The page that is not there is in English**, with its texts in `404.html`: CloudFront sends
  the same file for every address without a page.
- **The pictures of the windows of the program are in the language of the page**, see above.
  The Crop Board and the properties are wider in some languages, and are shown at the same
  width in all of them, so their letters are a little smaller there. The menu of the icon is
  shown as large as it was taken where its stage has the room, and smaller in a narrow window.

To add a language, when the program has its language file:

1. Add a table `[languages.<code>]` to `site/zola.toml`, and the code to `languages` under
   `[extra]`, where its own name belongs in the menu.
2. Write `site/texts/<code>.toml` and a `<page>.<code>.md` for every page of `site/content`.
3. Run `tools\make_site_captions.ps1` on Windows. A language whose letters the three fonts of
   the captions do not have needs fonts of its own in the table `$standIns` of the script, which
   every Windows has to have.
4. Run `tools\make_screenshots.ps1 -Scale 200`, which needs Windows Sandbox: it packs the
   pictures of the windows in the new language as well.
5. Name the language in `facts.languages_text` of every file of texts.
6. Run `python tools/check_repo.py` and `python tools/site_widths.py`, and look at the pages.

## Measuring it

A page can be right at the widths at which someone looked at it, and wrong between them.
`tools/site_widths.py` builds the site into a temporary folder, in both of its states, and opens
every page in Chrome or Edge without a window, at 27 widths from 320 to 1920 px. It does so
twice: with letters of 16 px, as browsers come, and with letters of 24 px, the largest that the
settings of Chrome and Edge offer a reader. It fails if

- two texts lie over each other, by more than 2 px in each direction;
- a text ends outside the window: to the right of it, to the left or above;
- a picture that has to be seen whole is cut off by its box, by more than 1 px;
- a sentence stands in a column so narrow that a line holds a word or two: a text of eight words
  or more, with fewer than two words to a line, in a column that has less than half of the
  window. Chinese and Japanese have no blanks between their words, so there two characters
  count as a word;
- a page is wider than its window, or shows no text at all;
- a page asks for a file that is not there.

```powershell
python tools/site_widths.py                 # needs Zola, and Chrome or Edge: a minute and a half
python tools/site_widths.py --self-test     # checks the check, with made-up pages
python tools/site_widths.py --letters 20    # only with letters of this size, 1 px or more
```

Its report has a part for each size of the letters. A line names the page, the widths and the
texts:
`/ at 993, 1024 and 1093 px: "..." and "The wallpaper" lie over each other, by up to 38 x 19 px`.

- **A text** is what stands between two tags, as far as a reader sees it, so a link in a sentence
  is a text of its own. The lines of one paragraph or heading are not compared with each other.
  A text that is hidden does not count, and neither does the link for the keyboard at the top,
  which waits outside the window on purpose (`PARKED` in the script). The caption of a photo is a
  picture of its words and counts as a text (`LETTERED`), named by its `alt` text.
- **A picture box** may hide a part of a text: a photo at the edge of the desktop loses a piece of
  its caption, and that is meant. The boxes are named in `BOXES`: `.desk`, `.stage`, `.scene3d`
  and `.taskbar`, and `.brand`, which hides the name beside the icon where the bar at the top
  has no room for it. A text in one of them is first cut to the box, if the box hides what
  leaves it. Any other box that cuts a text off is a fault, so the text is measured where it is. A new
  picture box has to be named there.
- **A picture that has to be seen whole** is named in `WHOLE`: the Photo Manager, the photo with
  its grip, and the menu of the icon on the page for downloading. Such a picture is cut off if
  a box that hides what leaves it hides more than 1 px of it at one side, or if it ends outside
  the window. Any box that the picture is in counts, not only the picture boxes. A line names
  the picture by its `alt` text:
  `/ at 540 and 576 px: the picture "The Photo Manager window ..." is cut off by up to 17 px`.
  The other pictures are cut off on purpose: a photo at the edge of a piece of the desktop,
  and the Crop Board and the properties, of which a page shows the upper parts. A new picture
  that has to be whole has to be named there.
- **The widths** are those of `WIDTHS`, and both sides of every `@media` rule about the width in
  the built style sheet, so 576, 577, 992 and 993 px come by themselves. A rule in a form that
  the script cannot read stops it. Every window is 800 px high and has a scroll bar where the
  page is longer, which leaves the page 15 px less.
- **The letters** are set as a reader sets them under "Font size", with
  `--blink-settings=defaultFontSize` on the command line of the browser. The measuring page
  reads their size back, and the check fails if the browser did not follow: Edge shows no
  letters smaller than 6 px. A rule in `rem` or `em` then changes at another width: with letters
  of 24 px, those for 36rem and 62rem change at 864 and 1488 px, and the windows at both sides of
  these are opened in place of 576 and 992. `--letters` takes a whole number of pixels from 1
  on, and anything else is refused: the self-test reads made-up command lines as well.
- **The pages** are all that Zola has built, so a new page is measured without being named. The
  state after a release is built with a made-up version, from a copy of `zola.toml`.
- **The page that measures** belongs to the tool, not to the site: it puts every page into an
  `<iframe>`, which the policy of the real site forbids, so the pages are served here without the
  policy. `site_widths.js` is its script, a module. It opens the pages one after another: all at
  once took half as long again. The browser gets a temporary profile, and can reach nothing but
  this computer.
- **What it does not see.** A text that the style sheet writes (`content`), such as the numbers of
  the first steps. The list of the menu of the languages: the pages are measured with the menu
  closed. A picture over a text, or a text over a bright part of the wallpaper. A
  picture that loses a part that it should show, unless it is named in `WHOLE`: of the Crop
  Board, the check does not know how much is enough. The clock of the taskbar in another
  language than that of the browser, or over the plain icons beside it, which are no texts. A
  text that is too small to read. A last line that holds one short word. Windows
  of another height, another zoom, or letters of another size than the two: `--letters` tries
  one, such as 9 px, the smallest that those settings offer. Letters that are too large for
  the window itself, so that a column as wide as the window holds a word or two in a line. A
  phone that makes the letters larger in its own way. A browser that is not Chromium. The
  widths between those that it opens.
- **Try a wide font before the runner does.** In the fonts of Windows every page of every
  language passed, and with Georgia in place of Sitka eight titles left the narrowest windows.
  To see that on Windows, name Verdana for `--text`, `--ui` and `--display` in the style sheet,
  run the check, and put the three lines back: Verdana is about as wide as the fonts of the
  runner.
- **The fonts are those of the computer.** The pages ask for Segoe UI and Sitka, which only
  Windows has. Elsewhere other fonts stand in, with letters of other widths, and the script says
  so in its first lines. A page can then fail in one place and pass in another, and it has to
  pass in both: on the runner of GitHub, DejaVu Sans stands in for Segoe UI, and the same words
  are about a seventh wider in it.

`site.yml` runs both commands for a pull request, see below.

## Publishing it

`.github/workflows/site.yml` builds the site for a pull request, checks that every built page
names the program in its title, and measures the pages there, on Ubuntu with the Chrome of the
runner. A push to `main` that changes the site, or starting the
workflow by hand, also publishes it: it uploads the files to S3 and clears the cache of
CloudFront. Then it looks at the site from outside and says whether it is open or closed, or fails
if neither is true. It takes a role in AWS with a token of the workflow, so no keys are stored.
The role trusts only the `main` branch of this repository.

Publishing does not wait for the measuring, and does not repeat it:
[decision 0015](decisions/0015-the-widths-of-the-site-are-measured-for-pull-requests.md) says why.
So look at the checks of a pull request that changes the site before merging it.

The copies that Zola makes of the pictures are uploaded first, and browsers may keep them for a
year: their links change with the pictures. Browsers keep everything else for five minutes, and
CloudFront for a day, or until the workflow clears its cache.

## Hosting

`infra/website.cfn.yaml` is a CloudFormation stack: a private S3 bucket, CloudFront, a certificate,
the DNS records and the role. It has to be in `us-east-1`. The hosted zone of the domain and the
provider of GitHub tokens in IAM are not a part of it, so the stack only uses them. An account can
have only one such provider, and it may be a part of another stack: deleting that one stops the
publishing of this site.

The domain is registered at GoDaddy, and its name servers are those of a hosted zone in Route 53.
That is how the zone was made and given to the domain. Until the domain points to the zone, the
certificate cannot be issued, and the first deployment waits.

```powershell
$zone = aws route53 create-hosted-zone --name polarpins.com --caller-reference "polarpins-$(Get-Date -Format yyyyMMddHHmmss)" |
    ConvertFrom-Json
$servers = $zone.DelegationSet.NameServers | ForEach-Object { '--nameserver'; $_ }
gddy auth login --scope domains.nameserver:update   # the default does not include it
gddy domain nameserver set polarpins.com @servers
```

Then the stack:

```powershell
$subject = (gh api repos/vshylov/polarpins/actions/oidc/customization/sub --jq .sub_claim_prefix) + ':ref:refs/heads/main'
$zone = aws route53 list-hosted-zones-by-name --dns-name polarpins.com --max-items 1 --query 'HostedZones[0].Id' --output text
aws cloudformation deploy --region us-east-1 --stack-name polarpins-website `
  --template-file infra/website.cfn.yaml --capabilities CAPABILITY_IAM `
  --parameter-overrides "HostedZoneId=$($zone -replace '.*/')" "GitHubSubject=$subject"
```

- **The subject is read from GitHub**, not put together from the names. Repositories made since the
  summer of 2026 have numbers in it, which stay the same when names change. With a wrong subject the
  stack is made without an error, and only publishing fails. A new repository under the old name
  has another number, so the stack has to be deployed again with its subject, as for the public
  repository ([decision 0081](decisions/0081-the-public-repository-begins-with-one-commit.md)).
- After the first deployment, the outputs of the stack go into the repository: the bucket and the
  distribution as variables, and the role as the secret `SITE_DEPLOY_ROLE`. Without the bucket the
  site is built but not published, and without the role publishing fails. The role is a secret
  because its ARN has the number of the AWS account in it: GitHub prints variables in the logs,
  which anyone can read once the repository is public. Set them from PowerShell. In Git Bash on
  Windows, each value that the AWS CLI prints ends with an invisible carriage return, which then
  becomes a part of the value.

  ```powershell
  $outputs = @{}
  aws cloudformation describe-stacks --region us-east-1 --stack-name polarpins-website --query 'Stacks[0].Outputs' |
      ConvertFrom-Json | ForEach-Object { $outputs[$_.OutputKey] = $_.OutputValue }
  gh variable set SITE_BUCKET --repo vshylov/polarpins --body $outputs.BucketName
  gh variable set SITE_DISTRIBUTION --repo vshylov/polarpins --body $outputs.DistributionId
  gh secret set SITE_DEPLOY_ROLE --repo vshylov/polarpins --body $outputs.DeployRoleArn
  ```
- A parameter that is left out keeps its value. The bucket stays if the stack is deleted.
- **The content security policy is a part of the stack.** After a change of it, deploy the stack
  again, with no parameters:

  ```powershell
  aws cloudformation deploy --region us-east-1 --stack-name polarpins-website `
    --template-file infra/website.cfn.yaml --capabilities CAPABILITY_IAM
  ```

  CloudFront adds the header to every answer, also to the pages in its cache, so nothing has to
  be cleared. Then read the header of the real site, and open its pages with the console of the
  browser in view: a refusal names the policy.

  ```powershell
  curl.exe -sI https://polarpins.com/ | Select-String content-security-policy
  ```

### A domain that the site had before

`OldDomainName` and `OldHostedZoneId` name a domain that the site used to have, with a hosted zone
in the same account. The stack adds it and its www to the certificate, to the distribution and to
its zone, and every page there redirects to the same page on the domain itself, with 301. While the
site is closed, the old domain is closed as well. The stack keeps them only as parameters, so the
repository does not name the old domain.

A name can belong to only one distribution. Take the old domain off the distribution that has it,
for example by deleting the stack that made it, before you give it here:

```powershell
aws cloudformation deploy --region us-east-1 --stack-name polarpins-website `
  --template-file infra/website.cfn.yaml --capabilities CAPABILITY_IAM `
  --parameter-overrides "OldDomainName=example.com" "OldHostedZoneId=Z0123456789ABCDEFGHIJ"
```

Both empty take the old domain away again. Its own zone and registration are not a part of the
stack.

### Closing and opening the site

`AllowedIps` is a list of IPv4 addresses. While it is not empty, everyone else gets a page that says
that the site is not open yet. The check runs before the cache, so a change takes effect without
clearing it, once CloudFront has deployed it. IPv6 is turned off meanwhile.

```powershell
# Open the site to everyone. To close it, give the addresses: "AllowedIps=203.0.113.7,203.0.113.8"
aws cloudformation deploy --region us-east-1 --stack-name polarpins-website `
  --template-file infra/website.cfn.yaml --capabilities CAPABILITY_IAM `
  --parameter-overrides "AllowedIps="
```

Never put real addresses into the repository. If the address of your internet connection changes,
give the new one in the same way.

## Mail

`infra/mail.cfn.yaml` is the stack `polarpins-mail`, also in `us-east-1`: SES receives the mail
for the addresses in `Recipients`, `conduct@polarpins.com` and `support@polarpins.com` by default,
keeps every message in a private bucket for 30 days, and a function forwards it to the address in
`ForwardTo`
([decision 0042](decisions/0042-reports-of-conduct-go-to-an-address-of-the-domain.md)). The stack
writes the records MX, DKIM and DMARC into the hosted zone of the site, and MX and SPF for
`mail.polarpins.com`, where SES takes the bounces of what it forwards. Never put the address
that the mail goes to into the repository.

```powershell
$zone = aws route53 list-hosted-zones-by-name --dns-name polarpins.com --max-items 1 --query 'HostedZones[0].Id' --output text
aws cloudformation deploy --region us-east-1 --stack-name polarpins-mail `
  --template-file infra/mail.cfn.yaml --capabilities CAPABILITY_IAM `
  --parameter-overrides "HostedZoneId=$($zone -replace '.*/')" "ForwardTo=someone@example.com"
aws ses set-active-receipt-rule-set --region us-east-1 --rule-set-name polarpins-mail-rules
```

- **CloudFormation cannot make the set of rules active,** so the last command does it, once. An
  account has only one active set in a region, and this one takes the place of any other.
- **SES writes to the address in `ForwardTo`** when the stack is made, and nothing is forwarded
  there until the link in that mail has been opened. While the account is in the sandbox of SES,
  it can send only to verified addresses, which is enough here.
- **To try it,** send a message through SES, which may write to an address of a verified domain:

  ```powershell
  aws sesv2 send-email --region us-east-1 --from-email-address conduct@polarpins.com `
    --destination 'ToAddresses=conduct@polarpins.com' `
    --content 'Simple={Subject={Data="A test"},Body={Text={Data="A test of the forwarding."}}}'
  ```

  The log of the function, `/aws/lambda/polarpins-mail-forwarder`, says "Forwarded" with the id of
  the message, or why it was not. It names no one.
- **A new address** of the domain goes into `Recipients`, separated by a comma. The first one is
  the sender of what is forwarded. A stack that is there keeps the addresses that it has, whatever
  the template says by default, so name them all. It keeps the other parameters as well:

  ```powershell
  aws cloudformation deploy --region us-east-1 --stack-name polarpins-mail `
    --template-file infra/mail.cfn.yaml --capabilities CAPABILITY_IAM `
    --parameter-overrides "Recipients=conduct@polarpins.com,support@polarpins.com"
  ```

  Do this before the site names the new address, or the mail to it is lost.
- **`support@polarpins.com` has to go on receiving mail.** The home page names it under "Good to
  know", and so does the topic "Feedback" of the help, in every copy of the program that has been
  given out since. A reader of the help types it by hand: the help opens only links that begin
  with `https://`.
- **An answer shows the address that it is sent from.** The mail is only forwarded, so whoever
  answers from the mailbox behind `ForwardTo` tells the other its address. Answer from an address
  that may be known, such as an alias of that mailbox made for Polar Pins.
- **Junk mail.** A new domain has no name with mailboxes yet. The forwarded tests went to the junk
  mail of the owner's mailbox, also after SPF and DKIM both spoke for the domain. A rule of the mailbox
  that receives the mail has to let the domain in, or its first address of `Recipients`.
