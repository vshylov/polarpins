# 0117. Two more models read the Chinese, Japanese and Korean texts

Accepted, 2026-12. On 2026-12-27 the owner asked for the three language files and the three help
pages to be checked by Qwen4 Max and DeepSeek V4 Pro, two models of Chinese makers, through
OpenRouter. What went in and what was refused is the choice of the model of the session, Claude
Fable 5.2. The owner can change any of it.

It follows up on
[decision 0103](0103-a-model-read-the-texts-of-every-language-again.md) and
[decision 0104](0104-a-second-model-read-the-texts-of-every-language.md).

## Context

- Models of two makers had written and read the translations, and no native speaker has. A model
  of a Chinese maker has read far more Chinese than they have, and may read Japanese and Korean
  with other habits.
- Each of the two models got two requests for each language: the texts of the interface beside
  the English ones, with the English help page to say what everything does, and the help page
  line by line beside the English page, with the language file. Both requests listed what the
  earlier records decided, so that it would not be proposed again. A model answered with a list
  of edits, each with its reason, and with what it could not decide.
- The twelve answers had 90 edits: 63 of Qwen and 27 of DeepSeek. The requests, the answers and
  the scripts are in `out/translations-review/cjk-models`, which is not in the repository.

## Decision

- **44 edits went in, in 47 lines of the six files:** 15 in Chinese, 12 in Japanese and 17 in
  Korean. The model of the session read every proposal against the files, the code and the earlier
  records, and looked up at Microsoft what a proposal said about the words of Windows.
- **Both models found four of them:** the Chinese message about a file that is in use, whose second
  half said that the file refuses access; the Chinese gray text in the caption field of the default
  style, which said that the photos differ and now says that every photo has its own caption; the
  Chinese help, where pictures were "uninstalled" from memory; and the Korean message about the
  proportions of a photo, which named the limit three times.
- **The Korean help no longer moves a photo with a word that also means "turn it off".** The polite
  form of the verb for dragging is that of the verb for switching off. DeepSeek found it.
- **Japanese names the long and the short side of a picture** where it had "one side" and "the
  other side", in the two messages about the proportions and in the two places of the help. The
  Chinese text for the Store has the same two words.
- **The Chinese message about a profile of a newer version says "the current version"** for the
  one that runs. "This version" stood right after the newer one and could be taken for it.
- **The rest is wording:** sentences of the help that followed the English one word for word, a
  thing with two names in one sentence, and a clause that could be read in two ways. Most of
  these are from Qwen.
- **Refused, because Microsoft says otherwise.** Chinese keeps the name of the contrast themes
  with the word for the degree of contrast: the page "Change color contrast in Windows" of
  Microsoft in Chinese has it 13 times and the shorter name that Qwen asked for not once. Korean
  keeps the two nouns for a mirror image in the items that flip a picture: Qwen named Paint and
  Office for a verb, and the page of Office in Korean about rotating and flipping has the nouns
  of the file.
- **Refused, because it is decided.** The three pages go on saying that the two license files are
  in English ([0032](0032-the-help-in-every-language-of-the-interface.md)): both models took it
  for an addition, in all three languages. An option keeps the shorter of its two names in the
  window of the settings, as "Allow reordering" beside "Allow reordering photos" in English.
  Japanese keeps the name that 0104 gave "Natural shuffling".
- **Refused, because it says something else.** The Chinese message that the picture cannot be
  changed keeps the verb for changing: it follows any change in the Crop Board, cropping too, and
  the verb for replacing would name one of them. The Chinese help keeps "shut Windows down": the
  word for switching the computer off leaves out a restart. In the Korean help, starting the
  program again "also" opens the Photo Manager, and not "the Photo Manager also".
- **Refused as a matter of taste:** another order of the words in the title of the Chinese default
  style window, another verb for "Start with Windows" and longer names of two options in
  Japanese, "the higher version" for "the latest version" at the end of a Korean message, and a
  heavier sentence about the license in Japanese.

## Why not the alternatives

- **Every edit as the models gave it.** Two of Qwen's claims about the words of Microsoft were
  wrong when they were looked up, and they came with the same certainty as the right ones. Others
  undid what a record had decided, although the request listed it.
- **Only what both models found.** They agreed in eight places, and four of those were refused.
  Most of the stiff sentences were found by one model alone.
- **Whole files written anew by a model.** A list of edits can be read, refused in part and
  applied by a script that keeps the signature and the line ends of the files.
- **The keyboard letters of the English items for "Return to screen" and "Randomize".** Both
  models asked for `E` and `N` in Korean, where the three files have `N` and `M`. No letter is
  twice in the menu, a letter in brackets says nothing in these languages, and the three files
  would have to change together. It is left to the owner.
- **"ZIP" in capitals in Chinese,** as File Explorer has it. The Chinese file, page and text for
  the Store say "Zip" throughout, as the English ones do.

## Consequences

- **Still no native speaker has read the texts.** Three makers' models have now, and each found
  what the others had passed over.
- **No window, menu or picture of the help changed its size.** The texts of the interface that
  changed are messages, a line of the status bar and gray texts in the field of the caption. That
  field is 248 pixels wide at 100%, and the longest of the texts, the Korean one for several
  photos, is 224 wide in the font of its language, as the text before it was.
- **What Windows 11 in Korean calls the page of its startup apps is still not known.** Qwen named
  a third word for it. [roadmap.md](../roadmap.md#languages) has it.
- **Whoever asks a model for such a review** gives it the decisions first, asks for edits with
  reasons, and checks every claim about the words of Windows at Microsoft.
