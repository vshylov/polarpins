# 0034. Setup names the fonts of Japanese and Chinese, and shows its picture in the dark theme

Accepted, 2026-12. The owner decided it on 2026-12-07, after the pictures of Setup in its twelve
languages.

## Context

On 2026-12-07 Setup and the uninstaller were pictured in each language in Windows Sandbox: a
Windows 11 in English (`en-US`) with the lists of fonts of the computer, which has no Meiryo UI.
[What was tried](../tried.md#setup-in-the-twelve-languages) says how and what was seen. Two things concern this record:

- **Inno Setup 7.1.0 draws its pages in the font of Windows** unless `[LangOptions]` names one.
  The Japanese text came from MS UI Gothic, which is not smoothed at 100%, and at 125% some
  Japanese words had gaps where their letters came from two fonts. In Chinese the characters of
  one word came from two fonts at every scale, with a gap in a heading. A build that named the
  fonts of the language files of the program
  ([decision 0031](0031-ten-more-languages-of-the-interface.md)), Yu Gothic UI and Microsoft
  YaHei UI, had neither. Korean looked the same with Malgun Gothic and without it.
- **`WizardStyle=modern dynamic` follows the light or dark theme of Windows**, and
  `WizardSmallImageFile` is the picture of the light theme only. In the dark theme the pages
  showed the picture of Inno Setup, a box with a disc, at the top right.

## Decision

- **`[LangOptions]` of `polarpins.iss` names Yu Gothic UI for Japanese and Microsoft YaHei UI
  for Simplified Chinese**, for the pages and for the headings of the first and last ones
  (`DialogFontName`, `WelcomeFontName`).
- **Korean names no font in Setup.**
- **`WizardSmallImageFileDynamicDark` names `wizard.png`,** the picture of the light theme. Its
  corners are clear, so it lies on either background.

## Why not the alternatives

- **No fonts, as before.** On a Windows in Japanese or Chinese, Windows draws these languages in
  a font of their own anyway. But whoever chooses Japanese or Chinese from the list of Setup on
  another Windows got the letters described above.
- **Malgun Gothic for Korean, as in the program.** The program names it because of Japanese
  captions of photos in a Korean window (decision 0031). Setup shows no such text, and its Korean
  pages looked the same.
- **A picture of its own for the dark theme.** The one of the light theme has clear corners and
  looks right on the dark pages too.

## Consequences

- Inno Setup makes its window as large as the font needs. In Chinese it was larger at 100%, 678
  by 522 pixels instead of 598 by 464, as large at 125%, and a little smaller at 200%. The
  Japanese window kept its size.
- In Japanese the backslashes of a path are yen signs, as Japanese fonts draw them and as a
  Windows in Japanese shows them.
- The message boxes of the light theme are drawn by Windows, in its own font.
- Both fonts were on the Windows in English where this was tried. Where one is missing, Windows
  takes another, as it did before.
- A font that a built-in language file names is a question for `polarpins.iss` too:
  [architecture.md](../architecture.md#14-where-to-change-what).
- The large picture of the last page is still that of Inno Setup, in both themes.
