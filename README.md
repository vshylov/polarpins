# Polar Pins

[![CI](https://github.com/vshylov/polarpins/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/vshylov/polarpins/actions/workflows/ci.yml?query=branch%3Amain)
[![Quality gate](https://sonarcloud.io/api/project_badges/measure?project=vshylov_polarpins&metric=alert_status)](https://sonarcloud.io/summary/new_code?id=vshylov_polarpins)
[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue)](#license)

Polar Pins puts your favorite photos on the Windows desktop, over the wallpaper. They look like
instant photos with a white frame, a shadow and a caption. Move them with the mouse, turn and
resize them by a grip, and let them overlap as they would on a table. They stay in place when the
desktop is shown with Win+D. On a touch screen, two fingers turn, resize and move a photo.

<img src="site/pictures/screenshots/photo_wnds.webp" width="668" alt="Four photos in white frames that overlap: the Mona Lisa, a dog on a beach, houses by a canal and a sloth">

<img src="site/pictures/screenshots/photomanager_wnd.webp" width="533" alt="The Photo Manager window with eight thumbnails">

The site of the program is [polarpins.com](https://polarpins.com).

## What it does

- Shows JPG, PNG, BMP, GIF and TIFF pictures, and WebP and HEIC if Windows has their codecs.
- Adds photos from files, from the clipboard or by dropping them on other photos.
- Changes the frame, the shadow and the caption of one photo or of several, and keeps a default
  style for the photos to come.
- Crops, turns and flips pictures in the Crop Board, with a grid to compose them by.
- Arranges all the photos in the Photo Manager and brings back those that are off the screen.
- Locks the photos, adapts them to the screen resolution and works with several monitors.
- Shows its windows light or dark, as Windows shows its applications.
- Backs up the profile to a Zip archive and restores it.
- Speaks English, Chinese (Simplified), Czech, French, German, Italian, Japanese, Korean, Polish,
  Portuguese as in Brazil and as in Portugal, Russian, Spanish and Ukrainian, starts in the one
  that Windows is in, and takes more translations as files. The help is in the same languages.

The help in the program describes all of this. Its text is in `resources/help`.

## Requirements

- 64-bit Windows 10 version 1703 or later, or Windows 11.

Nothing has to be installed beside it: the program draws its help itself.

So far the program has been tried on one computer with Windows 11, with one monitor and with two
at display scales of 125% and 100%, on one touch screen, and on a Windows 10 version 22H2 in a
virtual machine, with two monitors at display scales of up to 175%. Older versions of Windows 10,
more than two monitors and a pen have not been tried.

## Running it

The installer and a portable copy of each version are on the
[download page](https://polarpins.com/download/) of the site and among the
[releases](https://github.com/vshylov/polarpins/releases) of this repository. The installer puts
Polar Pins into your own account without administrator rights. Unpack the whole archive of the
portable copy into a folder that you can write to and run `PolarPins.exe` there. The icon of the
program appears in the notification area. The first time,
when there are neither photos nor settings yet, five photos that the program draws itself appear
in the middle of the main monitor, with the Photo Manager below them. They are photos like any
other, and those that you delete do not come back.

The files are not signed yet
([decision 0093](docs/decisions/0093-the-files-are-signed-by-signpath-foundation-once-it-accepts-polar-pins.md)),
so Windows warns about them. When you first start the installer, or `PolarPins.exe` of the portable
copy, it says "Windows protected your PC": click "More info", and then "Run anyway". Microsoft Edge
may also hold the installer back after downloading it, as a file that "isn't commonly downloaded":
keep it in the list of downloads.

| What | Where |
| --- | --- |
| Profile: photos, options and added translations | `%APPDATA%\PolarPins` |
| Log | `PolarPins.log` in the folder of the profile, up to version 0.6.0 beside the program |
| Starting with Windows, if turned on | `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` |

Uninstalling Polar Pins removes all of this except the profile, which has your photos and the log.

**A portable copy** keeps the profile in the folder `Data` beside
`PolarPins.exe`, and does not start with Windows. The folder makes it one: the archive has it, and
any other copy becomes a portable one if you make an empty `Data` beside it. A folder `Data` with
the files of something else in it is left alone, and the program then uses `%APPDATA%\PolarPins`,
as the log says. To update a portable copy, close it and unpack the new archive over it. It
has been tried on a USB stick, on two computers.

**A package for the Microsoft Store** can be made with `tools/make_package.ps1`. It is not in the
Store yet. It keeps its profile in a folder that Windows deletes with it, and starts
with Windows through a startup task
([decision 0099](docs/decisions/0099-the-package-for-the-store-has-a-profile-of-its-own.md)).

To add a translation or replace a built-in one, put a language file into the `languages` folder of
the profile. The files in `resources/languages` are examples. The windows are as wide as the texts
of the language need. If the language needs another font than the one Windows shows its messages
in, name it under `[Main]`, as in `Font=Yu Gothic UI`.

The translations other than the Russian one, of the interface and of the help, were written by an
AI model in 2026-12, in the words that Windows uses in each language. A native speaker has read the
Ukrainian ones, and nobody the others yet, and no Windows in those languages has been tried. The
site is in the same languages, and models wrote its pages in the same way. If a text reads wrong,
please fill in the form [Translation](https://github.com/vshylov/polarpins/issues/new?template=translation.yml).

At its first start Polar Pins takes the language that Windows shows its own texts in, if it has it,
and English otherwise. After that the language is a setting like any other. A language file says
under `[Main]` which languages of Windows it is for, as in `Locale=pt-BR` or `Locale=pt-PT, pt`,
where `pt` stands for the Portuguese of every other country.

```
PolarPins.exe [--profile=FOLDER] [--restore=FILE] [--backup=FILE] [--no-welcome]
              [--language=NAME] [--no-sounds] [--theme=dark|light]
PolarPins.exe --quit
```

`--profile` uses another profile folder, also in a portable copy, and leaves the startup entry
alone. `--restore` replaces the
profile with a backup, and `--backup` saves one. These are done as soon as the profile has been
read, **without asking anything**. `--no-welcome` leaves a new profile empty: no photos to start
with, and no Photo Manager. A new profile that gets a backup at once, or saves one, starts without
them too. `--language` names the language that a new profile starts in, by the name of its file,
such as `russian` or `portuguese_brazil`, or `english`, and not by what Windows is in. A profile
that is there keeps its own. `--no-sounds` keeps the messages of the program from making the sounds
that Windows has for them. The windows are dark while Windows has its applications dark, and
`--theme=dark` or `--theme=light` names the one or the other whatever Windows has. `--quit`
closes the running program.

## Building it

[docs/developing.md](docs/developing.md) says what to install on a new computer, and has the
commands for the program, its tests, the installer and the site in one place.

It is built with Visual Studio 2026 (C++ desktop development) and CMake. `CMakeLists.txt` asks for
CMake 3.25 and C++20, and the newest CMake knows the newest Visual Studio. The program needs
nothing but Windows and the C++ standard library, and the build downloads nothing.

```powershell
cmake --preset default
cmake --build --preset release
ctest --preset release
```

`cmake --workflow --preset release` does all three, and `debug` presets build and test the Debug
configuration in the same folder. The presets of `CMakePresets.json` build in
`build` and stop at any warning, as CI does. `cmake -S . -B build` makes the same build but lets
warnings pass. The result is a single file, `build\Release\PolarPins.exe`. Close a copy that runs from there before
building, because Windows does not let a running program be replaced.

[tests/README.md](tests/README.md) describes the tests. Those that start the program are skipped
while Polar Pins is running. The display scale of the screen affects the integration tests:
[docs/roadmap.md](docs/roadmap.md) says at which scales they have passed.

`tools/make_installer.ps1` makes the installer with Inno Setup 7.1.0, which
`tools/install_inno.ps1` can install, and `tools/make_portable_copy.ps1` makes the archive of the
portable copy. `tools/release_in_sandbox.ps1` tries both in Windows Sandbox.

## Source code

| Folder | What is in it |
| --- | --- |
| `src/core` | The model, the geometry and the file formats, without WinAPI |
| `src/win` | A thin layer over WinAPI |
| `src/render` | Drawing with GDI+, reading and writing pictures with WIC |
| `src/ui` | The windows and menus, and in `toolkit` the controls and the rest that they are made of |
| `src/app` | The program itself |
| `resources` | The help, translations and icons, which are built into the program, and the icons of the tests and the tools |
| `tests` | Unit, integration and smoke tests, and fuzz targets for what the program reads from elsewhere |
| `tools` | Scripts, and the programs that make the help pictures. Each describes itself at its top. |
| `packaging` | The installer, and the package and the texts for the Microsoft Store |
| `site`, `infra` | The site, and the template of its hosting on AWS |
| `docs` | [What is known about the project](docs/README.md): architecture, decisions, lessons |

Pull requests are not accepted, so that the license can still be changed, but bugs, ideas and
wrong translations are welcome as issues, see [CONTRIBUTING.md](CONTRIBUTING.md).
[AGENTS.md](AGENTS.md) has the rules of the code, for people and for AI agents.

The program draws the pictures of its help itself, when the help shows them: its own windows,
which are made for the picture and never shown, its menus, and the photos of
[tools/help_shots/photos](tools/help_shots/photos/README.txt), of which it has smaller copies.
`tools/make_screenshots.ps1` has it draw them into files. It keeps copies as WebP files of those
that this README and the site show, in every language of the site where a picture has words, and
writes into the help pages how large each picture is.
That needs Python with Pillow. With `-Scale 200` it makes them in Windows Sandbox, at the scale of
the pictures of the site, whatever the scale of the screen. `tools/make_store_screenshots.ps1` makes the pictures for the page in the Microsoft
Store, there as well.

## Privacy

Polar Pins sends nothing anywhere. [polarpins.com/privacy](https://polarpins.com/privacy/) says what
it stores.

## License

Copyright © 2026 Vladimir Shylov

Polar Pins is free software. You can use, change and share it under the
[GNU General Public License](LICENSE.txt), **version 3 only**. It comes **without any warranty**.

[NOTICE.txt](NOTICE.txt) adds this, as section 7 of the license allows:

- Polar Pins may be shared together with the [parts by others](#parts-by-others) that it contains,
  without their source code.
- The copyright notices and the name of the author have to stay.
- Nobody may misrepresent where the code comes from, and modified versions have to be marked as
  different.
- The license gives no rights to use the name Polar Pins or its icons as trademarks.

This is only a summary: the text in `NOTICE.txt` counts.

## Parts by others

The license of Polar Pins does not cover these parts. They have their own terms.

### Icons

None of the icons are by others. Those on the toolbars and in the contents of the help
([resources/icons/toolbar/README.txt](resources/icons/toolbar/README.txt)), the icon of the
program and the one in the notification area were drawn for Polar Pins and are a part of it.

### The C++ runtime

The program is linked statically with the runtime libraries of Microsoft Visual C++, under the
license terms of Microsoft Visual Studio.

### Photos in the help and on the site

The program draws the pictures of its help with these photos in them, so it contains them, as
smaller copies in `resources/help/photos`. The site shows some of the same pictures, and the
photos themselves: small copies of them are in `site/pictures`. The photos as they came are in
`tools/help_shots/photos`.

The Mona Lisa is
[a photograph by C2RMF, retouched by Dcoetzee](https://commons.wikimedia.org/wiki/File:Mona_Lisa,_by_Leonardo_da_Vinci,_from_C2RMF_retouched.jpg),
from Wikimedia Commons. It is marked as being in the public domain (Public Domain Mark 1.0), and the
retouching was released into the public domain. The page warns that some countries other than the
US may restrict the use of such photographs. All this was looked up on 2026-11-30.

The other photos were made for Polar Pins with image models of Google and OpenAI, and show no real
places, animals and people
([decision 0072](docs/decisions/0072-the-photos-of-the-help-are-made-with-image-models.md)).
