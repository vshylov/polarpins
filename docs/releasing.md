# Releases and the installer

## Versions

The version is set once, in the `project` command of `CMakeLists.txt`. The program takes it from
there, for its file and for the top of its help (`src/ui/version.hpp.in`) and for its manifest
(`src/app/app.manifest.in`), and so does the installer. The versions follow
[Semantic Versioning](https://semver.org/). New features raise the middle number, and fixes raise
the last one.

The version of the profile format is another number, in `src/core/profile_format.hpp`.

## Making a release

1. On a branch:
   - set the version in `CMakeLists.txt`;
   - in `CHANGELOG.md`, rename `[Unreleased]` to `[X.Y.Z] - YYYY-MM-DD` and add a new, empty
     `[Unreleased]` above it.

   `python tools/release_guard.py --tag vX.Y.Z` says whether the release can be made. Open a pull
   request, and wait until CI passes and the owner merges it.
2. The owner puts a tag on the merge commit and pushes it: `git tag vX.Y.Z`,
   `git push origin vX.Y.Z`. Nobody else pushes tags.
3. `release.yml` checks the tag again, builds and tests the program, makes the files and puts them
   into a **draft** release that only the owner can see:

   | File | What it is |
   | --- | --- |
   | `polarpins-X.Y.Z-x64-setup.exe` | The installer |
   | `polarpins-X.Y.Z-x64.zip` | The portable copy, with an empty folder `Data` that makes it one, the changelog, `LICENSE.txt` and `NOTICE.txt`. `tools/make_portable_copy.ps1` makes it |
   | `sha256sums.txt` | The SHA-256 of both |

   In a public repository, the files are also attested:
   `gh attestation verify FILE --repo vshylov/polarpins`. When a file passes, it prints nothing but
   its exit code 0, and `--format json` shows what was attested: the workflow, the tag and the
   commit. The attestation is in the public log of Sigstore for good, also when the release is
   deleted.
4. Try the files of the draft. `.\tools\release_in_sandbox.ps1 -Tag vX.Y.Z` downloads them with
   `gh`, checks them against `sha256sums.txt`, and tries them in Windows Sandbox, out of sight, in
   less than two minutes:
   - the portable copy: its profile is in `Data` beside it and nothing is in `%APPDATA%`, its
     photos are the same after its folder has moved, and Setup refuses while it runs;
   - Setup, silent and for the current user: the files, the shortcut, the entry among the installed
     apps, a new start with the same photos, and the startup entry;
   - Setup again while the program runs: it closes the program and starts it again, the photos
     and the startup entry stay, and `photos.ini` and `options.ini` are the same to the letter;
   - uninstalling while the program runs: the profile stays, and the program, the shortcut and the
     startup entry do not.

   It prints every check, and fails if one did not pass. Without `-Tag` it tries the files that
   `tools/make_installer.ps1` and `tools/make_portable_copy.ps1` have made in `dist`, so a release
   can be tried before it is tagged.

   Then try the update from each version that was published, as a user gets it. With `-From` the
   Setup of that version installs first, and its program makes the profile. `gh` downloads that
   Setup into `out\published-X.Y.Z` if it is not there, and the script checks it against the
   `sha256sums.txt` of its release. One sandbox runs at a time:

   ```powershell
   foreach ($before in '0.6.0', '0.8.1', '1.0.0') {
       .\tools\release_in_sandbox.ps1 -Tag vX.Y.Z -From $before -Work out\release-update-$before
   }
   ```

   Then a person tries what the script cannot, best on a computer or a virtual machine without
   Polar Pins:
   - Download the files in browsers, such as Edge and Firefox: Windows warns only about files that
     are marked as coming from the internet, and those that `gh` downloads are not. The README and
     the download page say what Edge and SmartScreen show for the files, which are not signed, and
     should still be right.
   - Go through the pages of Setup as a user would, and start the program from the last one.
   - Add a photo by hand, quit and start the program again. The photo is still there.
   - Open the help in English and in another language, in the installed program and in the
     portable copy.
   - Install it over the version before on a computer that has photos of its own. The script
     updates only a profile with the five photos of a first start.
5. The owner publishes the draft.
6. Set `release` in `site/zola.toml` to the version. This shows the download buttons on the site, so
   it comes **after** publishing. The links work only if the repository is public, too. See that
   what "Good to know" of the home page says about the program is true of this version, such as
   the size of its file.

To rehearse all this, tag a branch with a suffix, such as `v0.6.0-rc1`. The notes may then come from
`[Unreleased]`, and the draft is marked as a pre-release. Delete the draft and the tag afterwards:
`gh release delete v0.6.0-rc1 --cleanup-tag`. The ruleset of the release tags leaves out tags with
a hyphen, so that this can be done ([ci.md](ci.md#protecting-main)), but a tag without one cannot
be deleted or moved once it is pushed. The rehearsals are in
[tried.md](tried.md#the-files-of-a-release-which-are-not-signed).

## The installer

`packaging/windows/polarpins.iss` is compiled with Inno Setup 7.1.0. `tools/install_inno.ps1`
installs exactly this version and checks its SHA-256, and CI uses the same script.

```powershell
cmake --build --preset release --target PolarPins
.\tools\make_installer.ps1      # the result is in dist
```

- **For the current user only**, into `%LOCALAPPDATA%\Programs\Polar Pins`, without administrator
  rights. The program writes nothing into its own folder, and its startup entry is of the user.
- **Closing the program.** Before an update or uninstalling, the installer runs the installed
  program with `--quit`, as its own menu does, and waits until its mutex is gone. If it is still
  there after 15 seconds, or a portable copy runs and nothing is installed, it asks the user to
  close it and changes nothing. The Restart Manager of Windows is turned off for this.
- **Starting it again.** After an update that has closed the program, the installer always starts
  it. With "smart autorun", closing the program deletes its startup entry, and only its next start
  brings the entry back.
- **The startup entry** is made only by the program, because it follows its own options at every
  start. The uninstaller deletes it only if it starts the installed copy.
- **Uninstalling** never deletes the profile, which has the photos and the log. An update deletes
  the log that version 0.6.0 had beside the program.
- **`AppId` never changes.** It is how an update finds the installed version.
- **The languages of the installer are those of the program.** Inno Setup has its own pages in
  each of them, and `polarpins.iss` has the four texts of Polar Pins. Setup offers the language
  of Windows, or the first of its list that is the same language of another country, so the
  order of `[Languages]` matters: English first, and Portuguese as in Portugal before that of
  Brazil. The choice is not handed over to the program, which asks Windows itself at its first
  start. Japanese and Chinese name the fonts that the program names for them, in `[LangOptions]`
  ([decision 0034](decisions/0034-setup-names-fonts-and-a-dark-picture.md)). Every page of
  Setup and of the uninstaller was looked at in all fourteen on 2026-12-07, on a Windows in
  English, Polish and Czech at 100% in the light theme only; which language Setup offers by
  itself on another Windows has not been tried, see [the roadmap](roadmap.md). In the light
  theme the message boxes, such as the question before leaving Setup, are those of Windows,
  and their Yes and No are in the language of Windows. In the dark theme Inno Setup draws them
  in the language of Setup. For a new language, or a change of a page, look at them again:
  `.\tools\setup_in_sandbox.ps1` goes through Setup and the uninstaller in every language in
  Windows Sandbox, in 40 seconds a language, and brings back a picture of every page and
  message. `-Scale` and `-Dark` give another display scale and the dark theme, and
  `python tools\setup_shots\sheets.py` puts each page in every language on one sheet.
- **Light and dark.** `WizardStyle=modern dynamic` follows the theme of Windows. `wizard.png`, the
  picture at the top right of the pages, is named for both themes, or the dark one would show
  that of Inno Setup.
- **The license.** The installer shows `NOTICE.txt` without asking anyone to accept it, and puts it
  and `LICENSE.txt` beside the program. `NOTICE.txt` is in ASCII only, so it needs no byte order
  mark.

To try it without touching the desktop, run it silently on a hidden desktop:
`/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /CURRENTUSER /DIR=... /LOG=...`. `--quit` finds only the
programs on its own desktop, so Polar Pins has to be started on the same one, with `--profile=` and
a temporary folder, and with `--no-welcome` if the photos of a first start would be in the way.
That is how these were tried on 2026-12-01: installing, updating and uninstalling while the program
runs, with "smart autorun" as well, and a startup entry of this copy and of another one. After an
update the program starts with the real profile, so try that only where there is none.

## The package for the Microsoft Store

`tools/make_package.ps1` packs the program with `packaging/windows/AppxManifest.xml` as an MSIX
package, with `makeappx` and `makepri` of the Windows SDK
([decision 0099](decisions/0099-the-package-for-the-store-has-a-profile-of-its-own.md)). It is not a
part of a release yet. The package of 1.0.1 went to the Store for certification on 2026-12-29, and
the program is not in the Store yet.

```powershell
cmake --build --preset release --target PolarPins
.\tools\make_package.ps1        # one to try. The result is in dist
```

The one for the Store is made at the tag of a published release, of the program in its files:

```powershell
git switch --detach vX.Y.Z
gh release download vX.Y.Z --pattern '*-x64.zip' --dir out\store
gh attestation verify out\store\polarpins-X.Y.Z-x64.zip --repo vshylov/polarpins
Expand-Archive out\store\polarpins-X.Y.Z-x64.zip out\store\files
.\tools\make_package.ps1 -Program out\store\files\PolarPins.exe -Name VladimirShylov.PolarPins `
    -Publisher 'CN=00C4B4DD-5F13-4400-9D65-9F8CCD02EE33' -PublisherDisplayName 'Vladimir Shylov'
```

- **The program is the one of the release.** So the Store sells the very file that everyone can
  have for free and check, and its source code stays under a tag that nobody can move.
- **The package is of the tag, too,** manifest and all. When the manifest had to change after
  1.0.0, the owner had the next release bring it, and did not send a package of 1.0.0 with a
  manifest that its tag does not have.
- **The oldest Windows of the package is version 1809,** build 17763 in the manifest, though the
  program runs from version 1703 on. Partner Center refuses an `.msix` file for an older one, and
  nothing says so before the file is uploaded there
  ([decision 0123](decisions/0123-the-copy-in-the-store-needs-windows-10-version-1809.md)).

- **The identity.** Partner Center gives the product a name, a publisher and the name shown for it,
  under "Product identity". They are in every package that the Store gives out, so they are no
  secret. The Store refuses a package where one of them differs, as in the one to try.
- **What goes into Partner Center** is in [submission.md](../packaging/store/submission.md), field
  by field, and the texts of the page in the Store are beside it in `listing`.
- **The pictures of the page** are made by `tools/make_store_screenshots.ps1`, in every language, in
  about seven minutes
  ([decision 0105](decisions/0105-the-pictures-for-the-store-are-made-in-windows-sandbox.md)).
  Make them again when a window, a menu or a text that they show has changed, with
  `-Program out\store\files\PolarPins.exe` at the tag of the release, and look at each of them.
- **It is not signed.** The Store signs what it accepts, and Windows installs no unsigned package.
  `.\tools\package_in_sandbox.ps1` signs a copy in Windows Sandbox, with a certificate that is made
  there and gone with it, and tries the package as a user who is no administrator, in two minutes:
  installed, started from the list of apps, started again, "Start with Windows" turned on, the
  start by Windows at the next sign-in, and removed while it runs. Never trust such a certificate
  on a real computer.
- **The Windows App Certification Kit** makes tests that the Store may make, too. Run it on the
  package before sending it: `.\tools\package_in_sandbox.ps1 -Kit` does that in Windows Sandbox,
  since the kit wants an administrator
  ([lessons.md](lessons.md#windows-sandbox-and-remote-desktop)). What it says of the program is in
  [tried.md](tried.md#a-package-for-the-microsoft-store).
- **The last number of the version is 0**, as the Store wants it for itself.
- **The languages.** The manifest names `en-US`, and one language of Windows for each file of
  `resources/languages`, as the file names it with `Locale=`. The Store shows them as the languages
  of the program, and takes only the names of its own
  [list](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/app-package-requirements).
  `tools/check_repo.py` compares the manifest with the files. The package has no texts of its own in
  these languages: the name and the description in the manifest are English. The language that a
  new profile starts in does not depend on the manifest, see
  [tried.md](tried.md#a-package-for-the-microsoft-store).
- **`PolarPinsStartup` never changes.** Windows keeps under this id whether the user has turned the
  start with Windows off.

## Signing

The files are not signed, so Windows SmartScreen warns about them. They will be signed by
SignPath Foundation as soon as it accepts Polar Pins
([decision 0093](decisions/0093-the-files-are-signed-by-signpath-foundation-once-it-accepts-polar-pins.md)).
Copies in the Microsoft Store are signed by Microsoft.

Some antivirus programs take a file that is not signed and that few people have for a threat.
VirusTotal can be asked what they say: `python tools/virustotal.py lookup out\virustotal
out\published-X.Y.Z\polarpins-X.Y.Z-x64-setup.exe` sends the SHA-256 of the file and prints the
engines that found something. Ask about a file as it was downloaded from the release: one that
`tools/make_installer.ps1` made here, in `dist`, has another hash, and VirusTotal does not know
it. The script needs a key for the API of VirusTotal in `VIRUSTOTAL_API_KEY`, and it uploads
nothing. VirusTotal knows a file only once someone has uploaded it there, which makes a public
record of it and gives the file to the vendors: the owner decides that. What was said of the
files in 2026-12 is in [tried.md](tried.md#the-files-of-a-release-which-are-not-signed).

[SignPath Foundation](https://signpath.org/terms) signs open source programs for free. In 2026-12 its
terms asked for:

- An OSI-approved license for all components, and no proprietary ones, except System Libraries as
  the GPL defines them. The GPL is such a license. The loader of WebView2, for which no public
  source code was found, the photos from Pexels and the icons under Creative Commons Attribution
  3.0 are gone since 2026-12
  ([decision 0085](decisions/0085-the-help-shows-its-page-without-a-browser.md),
  [decision 0072](decisions/0072-the-photos-of-the-help-are-made-with-image-models.md),
  [decision 0115](decisions/0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)).
  What is left of others in the program are the runtime libraries of Visual C++ and the photograph
  of the Mona Lisa, which is in the public domain: `NOTICE.txt` lists both.
- A project that has been released in the form that is to be signed, and that has "a certain
  verifiable reputation" if it is a program.
- Files built from the source code in a verifiable way, two-factor authentication for everyone in
  the project, a code signing policy on its home page, and the words "Free code signing provided by
  SignPath.io, certificate by SignPath Foundation".

The certificate is issued to SignPath Foundation, which Windows then shows as the publisher, and
each signing is approved by hand. The steps are on the
[roadmap](roadmap.md#signing-the-files).
