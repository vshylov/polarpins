# Decisions

Each record has the context, the decision, why the alternatives lost, and the consequences. To
change a decision, write a new record that replaces the old one, and say so in both: at the top of
each, before its context, with a link to the other.

A row of this table has the title of its record, and the later records that the top of the record
names: those that replace it, change a part of it, add to it or follow it up. Read them with it.
`python tools/check_repo.py` compares the rows with the records. It also looks at the top of a
record that says that it replaces, changes or adds to an earlier one: the earlier one has to name
it.

| Record | Decision | Changed by |
| --- | --- | --- |
| [0001](0001-photo-windows-owned-by-the-desktop.md) | Photo windows are owned by the desktop's top-level window | 0108 |
| [0002](0002-nothing-slow-on-the-ui-thread.md) | Nothing slow runs on the UI thread |  |
| [0003](0003-gdiplus-for-drawing-wic-for-pictures.md) | GDI+ draws the photos, WIC reads and writes the pictures |  |
| [0004](0004-ini-profile-and-zip-backups.md) | An INI profile with a version, Zip backups, and strict orders |  |
| [0005](0005-help-in-webview2-on-its-own-thread.md) | The help is built in and shown in WebView2, on its own thread | 0085, all but the thread of the help |
| [0006](0006-wheel-grab-window.md) | An invisible window holds the mouse wheel, not a hook |  |
| [0007](0007-own-chrome-and-controls.md) | The program draws its window chrome and dialog controls itself | 0085, 0112, 0115 |
| [0008](0008-one-statically-linked-program-file.md) | The program is one statically linked file | 0085, 0100 |
| [0009](0009-gpl-version-3-only.md) | Polar Pins is under the GNU GPL, version 3 only | 0072, 0085, 0115 |
| [0010](0010-a-profile-that-cannot-be-read-or-saved.md) | A profile that cannot be read or saved is kept as it is | 0114 |
| [0011](0011-ci-does-not-wait-for-the-sonar-quality-gate.md) | CI does not wait for the quality gate of SonarQube Cloud | 0076 |
| [0012](0012-sonar-rules-that-do-not-fit.md) | Four rules of SonarQube Cloud are switched off where they do not fit | 0013 |
| [0013](0013-sonar-rules-about-style.md) | Seven rules of SonarQube Cloud that ask for another style are switched off |  |
| [0014](0014-the-site-shows-a-desktop.md) | The site shows a desktop, which its style sheet draws | 0107 |
| [0015](0015-the-widths-of-the-site-are-measured-for-pull-requests.md) | The widths of the site are measured for pull requests, by a tool of its own |  |
| [0016](0016-no-small-peaks-behind-the-words-of-the-first-screen.md) | The first screen has no small peaks behind its words |  |
| [0017](0017-photos-at-most-four-times-as-long-as-wide.md) | One side of a new photo is at most four times as long as the other |  |
| [0018](0018-the-help-stands-on-the-desktop.md) | The help stands on the desktop, and a wide pane shows the pictures beside the text | 0025, 0084, 0085 |
| [0019](0019-the-lead-of-a-selection-has-a-denser-tile.md) | The photo that leads a selection has a denser tile in the Photo Manager |  |
| [0020](0020-the-pictures-of-the-help-are-webp-files.md) | The pictures of the help are WebP files, and every language stays in the program | 0086, 0116 |
| [0021](0021-new-photos-take-a-default-style.md) | New photos take a default style, which the user sets in a window with a sample | 0026, 0062 |
| [0022](0022-a-photo-knows-its-monitor-by-its-name.md) | A photo knows its monitor by the name that Windows gives it |  |
| [0023](0023-a-dropped-photo-moves-onto-the-screen.md) | A photo dropped from the Photo Manager moves onto the screen |  |
| [0024](0024-the-pictures-of-the-help-are-made-in-windows-sandbox.md) | The pictures of the help are made in Windows Sandbox, over Remote Desktop of our own | 0116 |
| [0025](0025-the-text-of-the-help-stays-in-the-middle.md) | The text of the help stays in the middle of a wide pane, with its pictures in it | 0084, 0085 |
| [0026](0026-the-side-of-a-photo-does-not-count-its-shadow.md) | The side of a photo does not count its shadow, and an upright photo lies on whole pixels |  |
| [0027](0027-the-first-photos-are-drawn-by-the-program.md) | A new profile starts with five photos, which the program draws itself | 0029, 0085 |
| [0028](0028-windows-take-their-widths-from-their-texts.md) | Windows take their widths from their texts, and a language file can name its font |  |
| [0029](0029-a-new-profile-starts-in-the-language-of-windows.md) | A new profile starts in the language of Windows |  |
| [0030](0030-photos-keep-their-monitors-while-nobody-is-connected.md) | Photos keep their monitors while nobody is connected to the session | 0080 |
| [0031](0031-ten-more-languages-of-the-interface.md) | Ten more language files of the interface, and which of them name a font | 0032, 0103, 0104, 0117, 0120 |
| [0032](0032-the-help-in-every-language-of-the-interface.md) | The help is in every language of the interface, with its own pictures | 0085, 0116 |
| [0033](0033-the-sonar-rule-about-words-in-picture-descriptions.md) | The SonarQube Cloud rule about "photo" in the description of a picture is off for the help |  |
| [0034](0034-setup-names-fonts-and-a-dark-picture.md) | Setup names the fonts of Japanese and Chinese, and shows its picture in the dark theme |  |
| [0035](0035-polish-is-built-in.md) | Polish is built in, on the lines of the other translations | 0103, 0116 |
| [0036](0036-czech-is-built-in.md) | Czech is built in, on the lines of the other translations | 0103, 0116 |
| [0037](0037-captions-are-laid-out-by-directwrite.md) | Captions are laid out by DirectWrite and filled by GDI+, with emoji in their own colors | 0039 |
| [0038](0038-windows-10-from-version-1703.md) | Polar Pins is for Windows 10 from version 1703, though only 22H2 has been tried | 0085 |
| [0039](0039-the-letters-of-a-caption-stand-where-its-font-puts-them.md) | The letters of a caption stand where its font puts them |  |
| [0040](0040-the-program-file-asks-windows-for-its-protections.md) | The program file asks Windows for Control Flow Guard, shadow stacks and libraries from System32 only |  |
| [0041](0041-the-readers-of-files-from-elsewhere-are-fuzzed.md) | The code that reads files from elsewhere is fuzzed with the libFuzzer of MSVC |  |
| [0042](0042-reports-of-conduct-go-to-an-address-of-the-domain.md) | Reports of conduct go to an address of the domain, which SES forwards to the owner |  |
| [0043](0043-two-sonar-rules-about-buckets-are-switched-off-for-the-stacks.md) | Two rules of SonarQube Cloud about buckets are switched off for the stacks |  |
| [0044](0044-english-is-spelled-the-american-way.md) | English is spelled the American way |  |
| [0045](0045-three-checks-of-clang-tidy-are-switched-off-in-the-editors.md) | Three checks of clang-tidy are switched off in the editors |  |
| [0046](0046-headers-end-in-hpp.md) | Headers end in .hpp |  |
| [0047](0047-interfaces-are-implemented-in-public.md) | Interfaces are implemented in public |  |
| [0048](0048-the-sonar-rules-left-after-the-review-are-switched-off.md) | The rules of SonarQube Cloud that were left after the review of 2026-12-11 are switched off | 0116 |
| [0049](0049-an-exception-that-cannot-go-on-ends-the-program-with-a-line-in-the-log.md) | An exception that cannot go on ends the program with a line in the log, and one that a task throws only fails the task | 0085, 0100 |
| [0050](0050-a-restored-picture-keeps-only-the-extension-of-a-picture.md) | A restored picture keeps only the extension of a picture, and its photo stays |  |
| [0051](0051-photos-that-are-being-added-when-the-program-closes-are-kept.md) | Photos that are being added when the program closes are kept, and closing does not wait for the rest | 0063 |
| [0052](0052-the-log-is-written-on-a-thread-of-its-own.md) | The log is written on a thread of its own | 0100 |
| [0053](0053-the-names-in-the-lists-of-fonts-are-written-letter-after-letter.md) | The names in the lists of fonts are written letter after letter |  |
| [0054](0054-a-monitor-of-the-list-that-no-screen-could-be-counts-as-none.md) | A monitor of the list that no screen could be counts as none |  |
| [0055](0055-nothing-of-the-program-is-named-after-polaroid.md) | Nothing of the program is named after Polaroid |  |
| [0056](0056-the-folders-of-the-profile-are-named-as-the-program-file.md) | The folders of the profile are named as the program file, without a space | 0085, 0090 |
| [0057](0057-a-help-browser-that-does-not-take-a-handler-is-closed.md) | A browser of the help that does not take a handler is closed | replaced by 0085 |
| [0058](0058-an-algorithm-over-a-whole-container-is-called-through-ranges.md) | An algorithm over a whole container is called through `std::ranges` |  |
| [0059](0059-the-sources-are-formatted-by-clang-format.md) | The C++ sources are formatted by clang-format, and CI checks it | 0115 |
| [0060](0060-the-commands-have-one-list-and-each-place-does-them-its-own-way.md) | The commands have one list, and each place does them its own way |  |
| [0061](0061-the-keys-of-the-options-are-named-once-and-the-settings-are-one-part.md) | The keys of the options are named once, and the settings are one part of the options |  |
| [0062](0062-the-window-of-the-settings-is-called-settings-in-english.md) | The window of the settings is called "Settings" in English | 0103 |
| [0063](0063-what-the-list-of-the-photos-has-besides-the-windows-is-in-core.md) | What the list of the photos has besides the windows is in one class of core | 0064 |
| [0064](0064-every-photo-has-its-record-in-the-list-and-its-window-writes-to-it.md) | Every photo has its record in the list, and its window writes to it |  |
| [0065](0065-what-the-windows-are-made-of-has-a-folder-in-ui-not-a-layer.md) | What the windows are made of has a folder in `ui`, not a layer of its own | 0115 |
| [0066](0066-a-window-told-that-it-is-not-active-is-not-the-foreground-window.md) | A window that was told that it is no longer active does not count as the foreground window | 0106 |
| [0067](0067-photos-stay-where-they-are-when-windows-moves-them-without-lifting-them.md) | The photos stay where they are when Windows moves them without lifting them | 0108 |
| [0068](0068-the-photo-manager-is-filled-before-it-shows.md) | The Photo Manager is filled before it shows, and paints while its thumbnails come | 0113, 0122 |
| [0069](0069-photos-have-their-tiles-while-they-are-loading.md) | Photos have their tiles in the Photo Manager while they are still loading |  |
| [0070](0070-many-photos-added-on-another-one-are-a-heap.md) | Many photos added on top of another one are a heap |  |
| [0071](0071-a-folder-data-beside-the-program-is-its-profile.md) | A folder Data beside the program is its profile | 0085, 0099, 0101 |
| [0072](0072-the-photos-of-the-help-are-made-with-image-models.md) | The photos of the help are made with image models, and lie in the repository | 0089, 0116 |
| [0073](0073-the-photos-of-the-first-screen-change-places-as-paper-does.md) | The photos of the first screen change places as paper does, without a script | 0107 |
| [0074](0074-the-captions-of-the-site-are-pictures.md) | The captions of the photos on the site are pictures of their words | 0118 |
| [0075](0075-the-tests-are-built-for-speed-of-building-and-run-side-by-side.md) | The tests are built without optimization, and two of their programs run side by side |  |
| [0076](0076-ci-result-does-not-wait-for-the-analysis.md) | "CI result" does not wait for the analysis by SonarQube Cloud |  |
| [0077](0077-a-window-has-no-frame-while-it-is-shown.md) | A window has no frame for the moment in which it is shown | 0122 |
| [0078](0078-the-tests-and-the-tools-have-notes-for-icons.md) | The tests and the tools have notes for icons |  |
| [0079](0079-agents-run-the-tests-in-windows-sandbox.md) | Agents run the tests in Windows Sandbox |  |
| [0080](0080-a-photo-added-while-nobody-is-connected-takes-the-monitor-of-the-others.md) | A photo added while nobody is connected takes the monitor of the others |  |
| [0081](0081-the-public-repository-begins-with-one-commit.md) | The public repository begins with one commit |  |
| [0082](0082-contributions-come-under-version-3-and-later-and-are-signed-off.md) | Contributions come under version 3 of the GPL and any later one, and are signed off | replaced by 0094 |
| [0083](0083-the-program-reads-the-pages-of-its-help-itself.md) | The program reads the pages of its help itself, the first step to a help without a browser | 0084, 0085, 0116 |
| [0084](0084-direct2d-and-directwrite-draw-the-page-of-the-help.md) | Direct2D and DirectWrite lay out and draw the page of the help | 0085, 0116 |
| [0085](0085-the-help-shows-its-page-without-a-browser.md) | The help shows its page without a browser, and WebView2 is out of the program | 0090 |
| [0086](0086-the-pictures-of-the-help-are-png-and-jpeg-xr-files.md) | The pictures of the help are PNG and JPEG XR files | 0116 |
| [0087](0087-screen-readers-get-the-help-page-as-a-tree-of-ui-automation.md) | Screen readers get the page of the help as a tree of UI Automation | 0088 |
| [0088](0088-screen-readers-read-the-help-page-as-text.md) | Screen readers read the page of the help as text | 0109 |
| [0089](0089-the-dog-and-the-houses-are-made-again-near-to-the-first-photos.md) | The dog and the houses are made again, near to the photos that the help had first |  |
| [0090](0090-nothing-removes-what-webview2-left.md) | Nothing removes what WebView2 left, because no version with it was released |  |
| [0091](0091-the-photos-of-an-opened-profile-keep-no-pixels-once-drawn.md) | The photos of a profile that is opened keep no pixels once they have been drawn |  |
| [0092](0092-the-loader-works-only-a-little-ahead-of-the-photos.md) | The loader works only a little ahead of the photos that have been handled |  |
| [0093](0093-the-files-are-signed-by-signpath-foundation-once-it-accepts-polar-pins.md) | The files are signed by SignPath Foundation, once it accepts Polar Pins | 0094, 0102, 0115 |
| [0094](0094-only-the-owner-changes-polar-pins.md) | Only the owner changes Polar Pins, and others help through issues | 0115 |
| [0095](0095-randomize-changes-each-photo-visibly-and-a-little.md) | Randomize changes each photo visibly, and a little |  |
| [0096](0096-photos-that-change-together-are-drawn-a-part-at-a-time.md) | Photos that change together are drawn a part at a time | 0098, 0113 |
| [0097](0097-the-sonar-rule-about-pseudorandom-numbers-is-switched-off.md) | The rule of SonarQube Cloud about pseudorandom numbers is switched off |  |
| [0098](0098-the-properties-draw-their-photos-a-part-at-a-time-too.md) | The properties draw their photos a part at a time too |  |
| [0099](0099-the-package-for-the-store-has-a-profile-of-its-own.md) | The package for the Microsoft Store has a profile of its own |  |
| [0100](0100-the-log-is-in-the-folder-of-the-profile.md) | The log is in the folder of the profile |  |
| [0101](0101-a-second-start-shows-the-photo-manager-of-the-copy-that-runs.md) | A second start shows the Photo Manager of the copy that runs |  |
| [0102](0102-the-copy-in-the-store-has-a-small-price-and-is-under-the-gpl.md) | The copy in the Microsoft Store has a small price, and is under the GPL there, too |  |
| [0103](0103-a-model-read-the-texts-of-every-language-again.md) | A model read the texts of every language again | 0104 |
| [0104](0104-a-second-model-read-the-texts-of-every-language.md) | A second model read the texts of every language | 0117 |
| [0105](0105-the-pictures-for-the-store-are-made-in-windows-sandbox.md) | The pictures for the Store show the real program, in every language, and are made by a script |  |
| [0106](0106-a-window-tells-that-its-title-is-drawn-as-active.md) | A window tells the program to look at the foreground also when only its title becomes active |  |
| [0107](0107-the-site-has-one-script-for-the-clock-of-its-taskbar.md) | The site has one script, which shows the visitor's time in the clock of its taskbar |  |
| [0108](0108-the-photos-follow-the-icons-into-another-window-of-the-desktop.md) | The photos follow the icons into another window of the desktop, as they are and at once |  |
| [0109](0109-a-screen-reader-puts-the-reader-at-a-place-of-the-help.md) | A screen reader puts the reader at a place of the help page |  |
| [0110](0110-the-wheel-of-the-crop-board-always-zooms.md) | The wheel of the Crop Board always zooms |  |
| [0111](0111-a-photo-follows-two-fingers-itself.md) | A photo follows two fingers itself, and the Crop Board takes the gestures of Windows |  |
| [0112](0112-a-dark-palette-in-the-tones-of-windows-11.md) | A dark palette in the tones of Windows 11, with the dark title bars, menus and scroll bars of Windows | 0114, 0116 |
| [0113](0113-the-windows-are-painted-between-the-parts-of-long-work.md) | The windows are painted between the parts of long work |  |
| [0114](0114-a-message-of-the-program-can-wait-for-its-answer.md) | A message of the program can wait for its answer |  |
| [0115](0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md) | The toolbar icons are frames of drawings of the program's own |  |
| [0116](0116-the-program-draws-the-pictures-of-its-help.md) | The program draws the pictures of its help, on windows that are never shown |  |
| [0117](0117-two-more-models-read-the-chinese-japanese-and-korean-texts.md) | Two more models read the Chinese, Japanese and Korean texts |  |
| [0118](0118-the-site-is-in-every-language-of-the-program.md) | The site is in every language of the program | 0119, 0120, 0121 |
| [0119](0119-the-texts-of-the-site-are-reworded-in-thirteen-languages.md) | The texts of the site are reworded in thirteen languages | 0120, 0121 |
| [0120](0120-a-ukrainian-model-read-the-ukrainian-texts.md) | A Ukrainian model read the Ukrainian texts |  |
| [0121](0121-a-translated-privacy-page-promises-what-the-english-one-promises.md) | A translated privacy page promises what the English one promises |  |
| [0122](0122-a-window-opens-with-a-picture-of-itself.md) | A window opens with a picture of itself |  |
| [0123](0123-the-copy-in-the-store-needs-windows-10-version-1809.md) | The copy in the Microsoft Store needs Windows 10 version 1809 |  |
| [0124](0124-hooks-of-claude-code-keep-three-rules.md) | Hooks of Claude Code keep three rules and check the repository when a turn ends |  |
| [0125](0125-a-change-of-code-is-reviewed-before-its-pull-request.md) | A change of code is reviewed before its pull request, by a reviewer that did not write it |  |
| [0126](0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md) | The probes in C++ are outside the usual build and the analysis by SonarQube Cloud |  |
