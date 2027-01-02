# Working on Polar Pins on a new computer

What to install on a clean Windows, how to set it up, and the commands for everyday work. The other
documents have the details, and each part here names the one that it is about. What of this has been
tried is in [tried.md](tried.md#a-new-computer): nobody has followed it on a clean Windows yet.

## What is needed

| What | Which | What for |
| --- | --- | --- |
| Windows 11 | 64-bit, 24H2 or later, Pro, Enterprise or Education | Windows Sandbox is not in the Home edition, and older versions have no `wsb`, with which the scripts start it. To build the program, any 64-bit Windows that Visual Studio 2026 runs on will do |
| PowerShell | 7 | The scripts in `tools`. CI runs them with it, and it runs them without a change of its settings |
| Git | any | |
| Visual Studio 2026 or its Build Tools | with the components [below](#visual-studio-or-the-build-tools) | The compiler, the Windows SDK, `clang-format`, and the tools for coverage and fuzzing |
| CMake | 4.2 or later, the first that knows Visual Studio 2026 | The build |
| Python | 3.11 or later | The checks, and the scripts for the site and the pictures |
| Pillow | any, the only package of Python that is needed | The scripts that make pictures and icons |
| Zola | **0.22.1**, no other | The site |
| Inno Setup | **7.1.0**, no other | The installer |
| Windows Sandbox | a part of Windows | The tests, the pictures of the site and the Store, and trying a release |
| GitHub CLI (`gh`) | any | Pull requests, and the files of a draft release |
| Microsoft Edge | the one in Windows | Drawing the icons, and measuring the site |

The program itself needs no libraries, and the build downloads nothing. Node.js, Rust and vcpkg are
not needed either: `tools/site_widths.js` runs in the browser.

## Installing it

Start with PowerShell 7, in the Windows PowerShell that is there:

```powershell
winget install --exact --id Microsoft.PowerShell
```

Open **PowerShell 7** (`pwsh`) and stay in it. winget asks once whether you accept its terms, and
some of the installers ask for an administrator.

```powershell
winget install --exact --id Git.Git
winget install --exact --id GitHub.cli
winget install --exact --id Kitware.CMake
winget install --exact --id Python.Python.3.15
winget install --exact --id getzola.zola --version 0.22.1
winget pin add --exact --id getzola.zola
```

- **Zola needs its version named.** Without it winget installs the newest, and from 0.23 on the
  templates are written in another language. The pin keeps `winget upgrade --all` from changing it.
- **Inno Setup does not come from winget,** which has version 6. A script of the repository
  installs the right one, [see below](#the-repository).

### Visual Studio, or the Build Tools

The Build Tools are enough. They have the compiler without the editor and the debugger:

```powershell
$parts = '--passive --wait --norestart --includeRecommended ' +
    '--add Microsoft.VisualStudio.Workload.VCTools ' +
    '--add Microsoft.VisualStudio.Component.VC.Llvm.Clang'
winget install --exact --id Microsoft.VisualStudio.BuildTools --override $parts
```

For Visual Studio itself, with both, change two names: the package is
`Microsoft.VisualStudio.Community`, and the workload is
`Microsoft.VisualStudio.Workload.NativeDesktop`. In the window of the Visual Studio Installer the
workload is "Desktop development with C++" in both.

| Part of it | What for |
| --- | --- |
| MSVC Build Tools for x64/x86 | The compiler |
| Windows 11 SDK | The headers. Also `makeappx` and `makepri` for the package for the Store, and the Windows App Certification Kit |
| MSVC AddressSanitizer | The fuzz targets |
| Testing tools core features | Measuring the coverage. In Visual Studio they are a part of the workload |
| C++ CMake tools for Windows | Only for its Ninja, with which CI writes down the commands of the compiler |
| C++ Clang Compiler for Windows | `clang-format`. **The workload leaves it out**, so it is named by itself above |

If something is missing later, "Modify" in the Visual Studio Installer adds it.

**Visual Studio 2022 is too old** for the presets: its compiler has a warning for one of the unit
tests that the newer one does not have, and a warning stops the build. The program itself builds
with it.

### Windows Sandbox

Virtualization has to be on in the firmware of the computer: the Task Manager says so under
"Performance", "CPU". Then, in a PowerShell that runs as an administrator:

```powershell
Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All
```

Restart Windows, and open Windows Sandbox once from the Start menu. The scripts need the command
line of its app, so this has to print `True`:

```powershell
Test-Path "$env:LOCALAPPDATA\Microsoft\WindowsApps\wsb.exe"
```

### The repository

Open a new terminal first: one that was open during the installation does not find the new programs.

```powershell
gh auth login
gh repo clone vshylov/polarpins
cd polarpins
git config user.name "Your Name"
git config user.email "ID+NAME@users.noreply.github.com"
python -m pip install pillow
.\tools\install_inno.ps1
```

- **The address of the commits** is the one that GitHub shows under "Settings", "Emails" for keeping
  the real one private. Set it before the first commit: what is in the history once stays there.
- **`install_inno.ps1`** downloads Inno Setup 7.1.0, checks its SHA-256 and installs it. If that
  version is there, it does nothing.

### Is everything there?

```powershell
cmake --version                     # 4.2 or later
python --version                    # 3.11 or later
zola --version                      # 0.22.1
python tools/check_repo.py          # needs only Python
python tools/format.py --check      # names the clang-format that it has found
```

## Building and running the program

```powershell
cmake --preset default              # once, and after a change of the presets
cmake --build --preset release      # build\Release\PolarPins.exe
cmake --build --preset debug        # build\Debug\PolarPins.exe
```

A warning stops the build, as in CI. Visual Studio and CLion open the folder of the repository and
find the presets. `build\PolarPins.slnx` is the solution that CMake makes for Visual Studio.

Try the program with a profile of its own, not with your photos:

```powershell
build\Release\PolarPins.exe "--profile=$env:TEMP\polarpins-try"
build\Release\PolarPins.exe --quit
```

- **It runs once per session.** If an installed Polar Pins runs, a second start only opens the Photo
  Manager of that one. Quit it first.
- **Quit it before the next build**, too. Windows does not let a running program be replaced.

The other options are in the [README](../README.md#running-it), and the layers of the code in
[architecture.md](architecture.md).

## Tests and checks

| Command | What it does | How long |
| --- | --- | --- |
| `.\tools\tests_in_sandbox.ps1` | Builds, and runs all the tests in Windows Sandbox, out of sight | 3 minutes |
| `.\tools\tests_in_sandbox.ps1 -Filter CropBoard` | Only the tests with that in their names | 1 minute |
| `build\Release\polarpins_tests.exe` | The tests of the core, which open no window | seconds |
| `ctest --preset release` | All the tests on this desktop. Other programs stop answering for seconds at a time meanwhile, and the smoke tests are skipped while Polar Pins runs | 2 minutes |
| `.\tools\coverage.ps1` | Measures what the tests run, on this desktop as well | 2 minutes |
| `.\tools\fuzz.ps1` | Feeds made-up files to the code that reads them | 5 minutes |
| `.\tools\desk_in_sandbox.ps1` | Does with the photos what a person does, on a desktop with Explorer in Windows Sandbox, and brings back notes of how the windows lay. It compares nothing | 6 minutes |
| `.\tools\probe_in_sandbox.ps1 -Probe touch` | Builds a probe of `tools\probes` and runs it in Windows Sandbox with the program: here touches of one and two fingers. The others measure the help, keep the pictures of the screen while a window opens, and watch the icon on the button of a window on the taskbar. It compares nothing | 4 minutes, and 1 to 14 for the other probes |

What shows on the desktop of a person only can be written down there. `tools\watch_windows.ps1`
notes how the windows of the program lie while it runs, without a click or a key.
`tools\video_frames.ps1` takes the pictures out of a recording of the screen, and
`tools\frame_sheets.py` puts those that differ on a sheet. The help of each says how.

Before a commit:

```powershell
python tools/format.py              # formats the C++ sources
python tools/check_repo.py          # links, layers, the build list, translations and more
```

Claude Code runs both by itself when it ends a turn, and is kept from three mistakes that cost the
person at the computer: `.claude/settings.json` has it ask `tools/claude_hooks.py`
([decision 0124](decisions/0124-hooks-of-claude-code-keep-three-rules.md)). The script needs
`python` in the path.

[tests/README.md](../tests/README.md) describes the tests, and [ci.md](ci.md) what GitHub checks.

## The installer and the other files of a release

All of them take the program from `build\Release` and put their file into `dist`. The version is
that of `CMakeLists.txt`.

```powershell
cmake --build --preset release --target PolarPins
.\tools\make_installer.ps1          # polarpins-X.Y.Z-x64-setup.exe
.\tools\make_portable_copy.ps1      # polarpins-X.Y.Z-x64.zip
.\tools\make_package.ps1            # polarpins-X.Y.Z-x64.msix, one to try
.\tools\release_in_sandbox.ps1      # tries the first two in Windows Sandbox
.\tools\release_in_sandbox.ps1 -From 1.0.0  # the same, as an update of a published version
.\tools\package_in_sandbox.ps1      # tries the package there, as a user would have it
.\tools\package_in_sandbox.ps1 -Kit # has the Windows App Certification Kit look it over
.\tools\setup_in_sandbox.ps1        # a picture of every page of Setup, in every language
```

The files that people download are not made on a computer of ours: a tag has GitHub build them.
[releasing.md](releasing.md) has the steps, and how the package for the Store is made. It also
says when `tools/virustotal.py` asks what antivirus programs make of the files, and
[submission.md](../packaging/store/submission.md#importing-the-listings) when the scripts of
`tools/store_listings` fill the texts and the pictures of the page in the Store.

## The site

```powershell
python tools/site_assets.py         # copies the pictures, the icons and the wallpaper
zola --root site serve              # http://127.0.0.1:1111, until Ctrl+C
```

The pages follow a change of their files by themselves. Run the first command again when a picture
or an icon has changed. If a change does not show, or after a change of `site/zola.toml`, start
`zola` again.

```powershell
zola --root site build              # writes the pages into site\public
python tools/site_widths.py         # measures them in Edge at many widths: a minute and a half
```

A merge into `main` publishes the site by itself. [website.md](website.md) has the rest: the texts,
the languages, and the hosting on AWS.

## Pictures and icons

They are in the repository. Make them again only after a change of what they show:

| After a change of | Run | It needs |
| --- | --- | --- |
| a window or a menu that the help or the site shows | `.\tools\make_screenshots.ps1 -Scale 200` | Windows Sandbox, Pillow |
| the same, for the page in the Microsoft Store | `.\tools\make_store_screenshots.ps1` | Windows Sandbox, Pillow |
| a caption of a photo on the site | `.\tools\make_site_captions.ps1` | the fonts of Windows |
| the drawings of the icon of the program, the tray or the tests | `.\tools\make_icon.ps1` | Edge |
| an icon of the toolbars | `python tools/draw_toolbar_icons.py` | a build folder; Pillow for the preview |
| the wallpaper, or the logo of the help | `python tools/make_help_ground.py` | Edge, Pillow |
| the photos in `tools/help_shots/photos` | `python tools/make_help_photos.py` | Pillow |

Each script says at its top what it writes. Look at the result before you commit it.

## Only for the owner

- **The hosting of the site and the mail:** the AWS CLI (`winget install --exact --id
  Amazon.AWSCLI`), signed in to the account that has the stacks. The commands are in
  [website.md](website.md#hosting). Publishing the site needs none of this.
- **The token of SonarQube Cloud, and the role in AWS,** are secrets of the repository on GitHub. No
  computer needs them. When the token has ended, [ci.md](ci.md#sonarqube-cloud) says how to make a
  new one.

## When something does not work

| What happens | Why |
| --- | --- |
| "running scripts is disabled on this system" | This is Windows PowerShell, which refuses scripts until its settings are changed. Use PowerShell 7 |
| CMake does not find Visual Studio | CMake is older than 4.2, or the C++ workload is missing |
| `python` opens the Microsoft Store | Open a new terminal. If that does not help, turn `python.exe` off under "App execution aliases" in the settings of Windows |
| "clang-format was not found" | The component "C++ Clang Compiler for Windows" is missing |
| The linker cannot open `PolarPins.exe` | It runs from this folder: `build\Release\PolarPins.exe --quit` |
| MSBuild takes `/m` for a file | The build was started from Git Bash, which makes a path of it. Use PowerShell |
| "Inno Setup 7 is not installed" | winget has installed version 6. Run `.\tools\install_inno.ps1` |
| Zola fails in a template that nobody has changed | It is another version than 0.22.1 |
| "Windows Sandbox is off" | It has not been turned on, Windows has not been restarted since, or the edition is Home |

[lessons.md](lessons.md#build-and-tools) has more of them.
