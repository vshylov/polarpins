# 0062. The window of the settings is called "Settings" in English

Accepted, 2026-12. The owner chose it on 2026-12-14.
[Decision 0103](0103-a-model-read-the-texts-of-every-language-again.md) replaces one point of it:
since 2026-12-23 every language file has the word that Windows has for its settings as the name of
this window, and the help pages name it so too. The rest of this record holds.

## Context

- The item in the menu of the notification icon was "Options...", and the window that it opens
  had the title "Options". The Photo Manager and the Crop Board each have a menu "Options", with
  the check marks and choices of that window.
- Windows 11 and most programs of today call such a window "Settings", and the windows of the
  program have the look of Windows 11.
- The language files have their own words. The Russian and the Ukrainian one have a word for
  settings already. The other eleven have the word of their language for options. A model made
  them, and no native speaker has read them.

## Decision

- **In English, the item is "Settings..." and the window is "Settings".**
- **The menus of the Photo Manager and of the Crop Board stay "Options".**
- **The language files keep their words.**
- **The names in the code keep the older word:** `OptionsWindow`, `Command::Options`,
  `kTrayOptions` and `kOptionsTitle`, the keys `TrayMenu.MnOptions.Caption` and
  `OptionsWnd.Form.Caption` of the language files, and `options.ini` in the profile.

## Why not the alternatives

- **Leaving "Options".** Nothing was wrong with it: the program used the word everywhere. The
  owner preferred the word that Windows 11 has.
- **"Settings" for the two menus as well.** A menu of check marks that is called "Options" is
  usual, and it is another thing than the window. Four more pictures of the help would have to
  be made again in every language.
- **The word that Windows has for its settings in every language file.** Nobody who speaks these
  languages has read the files, and each word there is a choice of its own. It can be changed
  language by language, when someone who speaks one says so.
- **Other names in the code.** The keys of the language files are what a translation that a user
  has added names its texts by, and `options.ini` is a part of every profile: both would stop
  working. Giving the class and its files another name moves code, which is a branch of its own,
  and SonarQube Cloud forgets what was decided about an issue in a file that gets another name.

## Consequences

- **The item is named as its window is titled.** The test
  `ItemThatOpensTheSettingsIsNamedAsTheirWindow` holds the item to the title with three dots
  after it, in English and in every language file, and the two English texts to "Settings".
- **The English help speaks of the "program settings window",** and says that "the same settings"
  are in the "Options" menus of the two windows. The pages of the other languages stay as they
  are.
- **Three English pictures of the help were made again:** `tray_icon_menu`, `addphotos_menu` and
  `options_wnd`.
- **The smoke tests find the window by the title "Settings".**
- **In the documents and the comments it is the Settings window.** Where one of them names
  `OptionsWindow` or another name of the code, it is the same window.
