# Architecture

Polar Pins is one Windows program in C++20: a single process and a single `PolarPins.exe`, with no
service and no driver. It shows every photo in a window of its own over the wallpaper, and has a few
ordinary windows to manage them. This is the map of its code.

- Why the main choices were made: [decisions](decisions/README.md).
- Traps, and ways to check things that are hard to check: [lessons](lessons.md).
- The tests: [tests/README.md](../tests/README.md). Plans: [roadmap](roadmap.md).
  Releases: [releasing](releasing.md).

Paths are relative to the root of the repository. The headers describe their classes in more
detail. Where this file and the code disagree, the code is right and this file needs a fix.

## Contents

- [1. Layers](#1-layers): what each layer may include, and the other targets of the build.
- [2. `core`: the model](#2-core-the-model): the files of the model, the geometry and the file
  formats.
- [3. `win`: the layer over WinAPI](#3-win-the-layer-over-winapi): windows, the desktop, files,
  threads, the log, and what the program asks Windows about.
- [4. `render`: drawing and pictures](#4-render-drawing-and-pictures): decoding pictures, and
  drawing a photo and the page of the help.
- [5. `ui`: windows and controls](#5-ui-windows-and-controls): what belongs in the toolkit, and what
  beside it.
  - [5.1 The windows, and what they share with `app`](#51-the-windows-and-what-they-share-with-app):
    the windows of the photos, the Photo Manager, the Crop Board, the dialogs, the help, the menus
    and the texts.
  - [5.2 `toolkit`: what the windows are made of](#52-toolkit-what-the-windows-are-made-of): the
    bases of the windows, the palette and the controls.
- [6. `app`: the program](#6-app-the-program): the main window, the profile, the loader, backups and
  the command line.
- [7. Threads](#7-threads): which threads there are, and why the UI thread must not wait.
  - [7.1 How threads talk](#71-how-threads-talk): queues and posted messages, work that is done a
    part at a time, the help and the log.
  - [7.2 What the loader promises](#72-what-the-loader-promises): the order of its work, and how far
    ahead it works.
  - [7.3 Exceptions](#73-exceptions): which end an action, and which end the program.
  - [7.4 The file writer](#74-the-file-writer): the order of its operations, and what it does when
    one fails.
- [8. Photo windows on the desktop](#8-photo-windows-on-the-desktop): their owner, drawing, order,
  dimming, Explorer and the monitors.
  - [8.1 The icon in the notification area](#81-the-icon-in-the-notification-area): its glyph, and
    how it comes back.
  - [8.2 The icons of the windows](#82-the-icons-of-the-windows): their sizes, and when they are
    loaded anew.
- [9. Main flows](#9-main-flows): what happens, step by step.
  - [9.1 Start](#91-start): one copy for a session, opening the profile, and a profile that cannot
    be opened.
  - [9.2 Loading photos](#92-loading-photos): from `photos.ini` to the windows.
  - [9.3 Adding photos](#93-adding-photos): files and pasted pictures, and where a new photo goes.
  - [9.4 Editing](#94-editing): the properties, the default style, the Crop Board, and a picture
    that is saved again.
  - [9.5 Saving and deleting](#95-saving-and-deleting): when the two files are written, and why the
    list goes first.
  - [9.6 Saving a backup](#96-saving-a-backup): the files that stay in place meanwhile.
  - [9.7 Restoring a backup](#97-restoring-a-backup): the order that protects the profile.
  - [9.8 Closing](#98-closing): what is finished, what is saved, and in which order.
  - [9.9 The first photos of a new profile](#99-the-first-photos-of-a-new-profile): when a profile
    is new, and how its five photos are made.
  - [9.10 The thumbnails of the Photo Manager](#910-the-thumbnails-of-the-photo-manager): tiles
    first, thumbnails as they come.
- [10. The profile](#10-the-profile): where it is, its files, and the format of the INI files.
- [11. Pixels and scales](#11-pixels-and-scales): physical and logical pixels, and the size of a
  photo.
- [12. Files built into the program](#12-files-built-into-the-program): how the program finds them.
  - [12.1 The help](#121-the-help): the help in one place, in the order in which a page becomes a
    picture on the screen: [the pages](#the-pages), [reading a page](#reading-a-page),
    [layout and drawing](#layout-and-drawing), [the pane and the window](#the-pane-and-the-window),
    [the pictures that the program draws](#the-pictures-that-the-program-draws) and
    [screen readers](#screen-readers).
  - [12.2 Languages](#122-languages): the texts, the language files, the built-in languages, and the
    language of a new profile.
  - [12.3 Icons](#123-icons): the drawings, and the frames of the toolbar icons.
  - [12.4 The widths of windows, and access letters](#124-the-widths-of-windows-and-access-letters):
    what every language needs of the windows and the menus.
- [13. Windows: classes and lifetime](#13-windows-classes-and-lifetime): the window classes, and why
  closing, menus and dialogs wait for a posted message.
- [14. Where to change what](#14-where-to-change-what): what to change to add a text, a language, a
  setting, a command and more.

In sections 1 to 6, a table says in a sentence or two what each file is for, and the list under the
table says more about some of the files.

## 1. Layers

```
core  <-  win  <-  render  <-  ui  <-  app
```

| Layer | Library | What is in it | May include |
| --- | --- | --- | --- |
| `src/core` | `polarpins_core` | The model, the geometry and the file formats | The C++ standard library only |
| `src/win` | `polarpins_win` | A thin layer over WinAPI: windows, the desktop, files, threads | `core` |
| `src/render` | `polarpins_render` | Drawing with GDI+, pictures with WIC, the page of the help with Direct2D and DirectWrite | `core`, `win` |
| `src/ui` | `polarpins_ui` | Windows, menus, controls, the help | `core`, `win`, `render` |
| `src/app` | `polarpins_app`, `PolarPins` | The profile, the loader, backups and the main window | All of them |

- Nothing includes a later layer. All the libraries share the include path `src`, so the compiler
  does not stop a wrong `#include`, but `tools/check_repo.py` does, and CI runs it.
- `core` has no WinAPI, not even its types. `polarpins_tests` links `polarpins_core` alone. Put
  decisions and arithmetic there, so that they can be tested without a window.
- `render` takes little from `win`: `win::LayerBitmap`, `win::StartThread` for the thread that
  draws the pictures of the help ahead, and `win::MoveFileOnceOnDisk` for a picture that it saves.
- In `ui`, the folder `toolkit` has what the windows are made of, and includes none of them
  ([section 5](#5-ui-windows-and-controls)). It is a folder of the layer, not a layer:
  `tools/check_repo.py` checks it as well.
- Only `src/render/help_page_view.cpp` and `src/render/title_bar.cpp` draw with Direct2D, and only
  `src/ui/help_pane.cpp`, `help_pane_access.cpp` and `help_pane_text.cpp` use UI Automation.
- `polarpins_app` holds the parts of the program below its main window, which the integration tests
  link. `application.*` and `main.cpp` are compiled only into `PolarPins`, so only the smoke tests
  run them.
- Lower layers call upwards through small interfaces: `PhotoWindowDelegate` is implemented by
  `PhotoDesk`, `CropCanvasHost` by `CropBoardWindow`, and `PhotoDeskListener`,
  `PhotoEditorsListener`, `PhotoManagerDelegate` and `BackupCoordinatorHost` by `Application`.
  A class implements them by public inheritance, with its overrides public
  ([decision 0047](decisions/0047-interfaces-are-implemented-in-public.md)).

Other targets in `CMakeLists.txt`:

| Target | What it is |
| --- | --- |
| `polarpins_code` | What all the code shares: the folder of its headers, its definitions and its warnings, and `/MP`, with which the compiler takes several files at a time |
| `polarpins_build` | `polarpins_code` and the protections of the program file that all the other targets get: Control Flow Guard, shadow stacks and libraries from System32 only ([decision 0040](decisions/0040-the-program-file-asks-windows-for-its-protections.md)) |
| `polarpins_fuzzed`, `polarpins_fuzz_*` | `core` and the decoding of text compiled again with libFuzzer and AddressSanitizer, and the fuzz targets of `tests/fuzz` that `tools/fuzz.ps1` runs ([decision 0041](decisions/0041-the-readers-of-files-from-elsewhere-are-fuzzed.md)). Not a part of the usual build |
| `polarpins_tests`, `polarpins_integration_tests`, `polarpins_smoke_tests` | The tests |
| `polarpins_test_code` | What keeps the compiler from optimizing the code of these three, also in Release ([decision 0075](decisions/0075-the-tests-are-built-for-speed-of-building-and-run-side-by-side.md)) |
| `polarpins_help_shots` | Has the program draw the pictures of its help into files (`ui::DrawHelpScene`), in every language, for the site and for the sizes that the pages say: `tools/make_screenshots.ps1` runs it. Not a part of the usual build |
| `polarpins_icon_frames` | Draws the frames of the toolbar icons from their drawings, with Direct2D, when `tools/draw_toolbar_icons.py` runs it ([decision 0115](decisions/0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)). A part of the usual build, so that a change that breaks it is noticed |
| `polarpins_sandbox_session` | Holds a Remote Desktop session at a display scale of its own, out of sight, so that `tools/make_screenshots.ps1 -Scale` can make the pictures in Windows Sandbox. Not a part of the usual build |
| `polarpins_probe_*`, `polarpins_probes` | The probes of `tools/probes`, each a program that tries one thing which no test can, and the target that builds them all: `polarpins_probe_touch` injects touches, `polarpins_probe_help_speed`, `polarpins_probe_help_scroll` and `polarpins_probe_help_leak` open the help of the real program and measure it, `polarpins_probe_opening_frame` and `polarpins_probe_opening_paint` keep the pictures of the screen while a window opens, with what they share in `tools/probes/opening.hpp`, and `polarpins_probe_taskbar_icon` watches which icon the button of a window has on the taskbar. That one has a DLL, `polarpins_probe_taskbar_icon_hook`, which it has Windows put into the program that it has started, to note the messages of a window and to hold its thread up: it is built with the probe, lies beside it, and is no part of the program, which still needs no DLL. `tools/probe_in_sandbox.ps1` runs one in Windows Sandbox. Not a part of the usual build, and not analyzed by SonarQube Cloud ([decision 0126](decisions/0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md)) |

More about some of these targets:

- **`polarpins_build`.** `POLARPINS_LIBRARIES_FROM_SYSTEM32=OFF` leaves out the last of the
  protections, the libraries from System32 only, for `tools/coverage.ps1` only.
- **`polarpins_fuzzed`, `polarpins_fuzz_*`.** They are without the protections of `polarpins_build`,
  and left out of the compiler commands for SonarQube Cloud.
- **`polarpins_test_code`.** `POLARPINS_PRECOMPILED_HEADERS=ON`, for `tools/coverage.ps1` only,
  gives the three test programs and the layers precompiled headers.
- **`polarpins_sandbox_session`.** When asked with files, it closes the connection and opens it
  again, so that `tools/tests_in_sandbox.ps1` can run the tests there, also while nobody is
  connected. `tools/release_in_sandbox.ps1` tries the files of a release there,
  `tools/package_in_sandbox.ps1` the package for the Store, `tools/setup_in_sandbox.ps1` goes
  through Setup in every language, `tools/desk_in_sandbox.ps1` does with the photos what a person
  does, `tools/probe_in_sandbox.ps1` runs a probe, and `tools/make_store_screenshots.ps1` makes
  the pictures for the Store.

## 2. `core`: the model

| Files | What they do |
| --- | --- |
| `photo.hpp` | `PhotoId`, `PhotoStyle`, `PhotoPlacement`, `CropRatio` and the limits of a photo's size and shape |
| `photo_layout` | `ComputePhotoSize`: a photo without its shadow, from its side length. `ComputePhotoLayout`: every rectangle of a photo and of its window, in physical pixels. `HitPhoto`, `HitGrip`, and `GripIsUnderFinger` for the larger target that the grip has for a finger |
| `photo_gestures` | Turning and resizing by the grip and with the mouse wheel, and what two fingers of a touch screen do with a photo (`ContinueTwoFingerDrag`, `SteadyPlacement`) |
| `photo_stack` | `PhotoStack`: the order on the desktop and "natural shuffling". The list of the photos has one |
| `photo_list` | `PhotoList`: the photos of the profile. The record of every photo, with a window or without one, the order and the tiles of the Photo Manager (`Tiles`), the order on the desktop, and the list for `photos.ini`. Besides: photos lost off the screen, "make same size" |
| `photo_style` | Limits of the style, its defaults, a summary of the styles of several photos, and the look without a caption that the default style and a new photo take |
| `placement` | `MonitorBounds`: which monitor a photo belongs to, by its name or its origin, how it follows a changed one or another one, where a new or dropped photo goes, and how "Randomize" changes a photo |
| `shading` | Which photos stay bright while some are being edited |
| `window_order` | Which windows of a row can stay where they are while it gets into another order, so that as few as it takes are moved |
| `geometry`, `window_placement`, `scaling.hpp` | Points, polygons, rectangles, rounding like `MulDiv` |
| `pixel_buffer` | `PixelBuffer` (premultiplied BGRA, top-down), EXIF orientation, cropping, the one table of picture formats |
| `crop_model`, `crop_view` | The Crop Board: the selection and the transforms; zoom, scrolling, handles, the larger targets that the handles have for a finger (`CropHandleUnderFinger`), and `CropGrid` |
| `profile_format` | `PhotoRecord`, and `AppOptions`: the `Settings` that the Settings window shows, and what the program remembers by itself. `AutoStartMode`. How they are read and written (`DescribeOptions`, `DescribeStyle`). The names inside a profile, and the numbers that new photos can have |
| `profile_backup` | What a backup has in it, finding the profile in an archive, `PlanRestore` |
| `ini_document` | `IniDocument`: an INI file in memory that keeps the order of sections and keys, and finds a section by its name, and a key of a section with more than 32 of them, without a search |
| `zip_format`, `inflate`, `crc32` | Zip archives, read and written through `ByteSource` and `ByteSink`, so they touch no file |
| `language_file`, `ui_text` | Translations and their placeholders, the name and the font of a language, `LanguageForLocales`: the language for the languages that Windows is in, error lists, and captions cut to a width |
| `status_columns` | `LayoutStatusColumns`: the columns of a status bar, which give way to a text that is wider than its column |
| `help_contents` | The topics of the help, read from the contents of a page, the name under which the program has a file of a page, and what a link of the help may open: a site on the web, over HTTPS. See [12.1](#121-the-help) |
| `help_page` | `ReadHelpPage`: a page of the help as blocks of text and pictures (`HelpPage`). See [12.1](#reading-a-page) |
| `help_look`, `help_text` | How the help page looks, in numbers (`HelpLookFor`), and the text of a block as DirectWrite gets it (`HelpTextForLayout`). See [12.1](#layout-and-drawing) |
| `help_reading` | `HelpReading`: the text of a page of the help as a screen reader reads it. See [12.1](#screen-readers) |
| `help_access` | `HelpAccessTree`: what the parts of a page of the help are to a screen reader. See [12.1](#screen-readers) |
| `help_search`, `help_travel` | Finding words in the texts of a page (`FindHelpWords`), and moving about a page (`HelpPlace`, `HelpHistory`, `NextHelpLink`). See [12.1](#the-pane-and-the-window) |
| `font_families` | `FontCatalog`: the faces of the installed fonts as families with weights. `MatchAskWeights`: the weight to ask the system for under the name of a face |
| `color`, `color_field`, `recent_colors` | Colors, their contrast, and the model of the color chooser |
| `manager_tiles`, `status_slider`, `value_slider` | The geometry of drawn controls |
| `icon_scaling` | What a toolbar icon needs besides its frames: `IconFrameFor`, the frame that an icon of a size is made from, `ResampleIcon` for a size that has no frame, the silhouette and the shade of the icon of a disabled button, and pixels with straight colors, as an image list wants them |
| `welcome` | The five photos of a new profile: their shapes, the order they lie in, and `MakeWelcomeLayout`, which puts them above the Photo Manager in the middle of a work area |
| `touch` | `FingerTrace`: which messages of the mouse are of a finger on a touch screen, or of the pointer that Windows leaves where the finger was. `ExactPlace`: where a finger is between two pixels, from the finer units of its screen |
| `vector_path`, `blur` | What their pictures are drawn with: `ParsePath` reads the path data of an SVG drawing, and `BlurPixels` blurs a `PixelBuffer` |
| `window_look` | A window and a menu of Windows 11 in numbers, measured at eight display scales, for the pictures of the help (`TitleBarLookFor`, `MenuLookFor`). See [12.1](#the-pictures-that-the-program-draws) |
| `screen_picture` | What a picture of a part of the screen is put together with: cutting and laying pictures over each other, the round corners, the line and the shadow of a window of Windows 11, and the frame of a selection. See [12.1](#the-pictures-that-the-program-draws) |

More about some of these files:

- **`photo_gestures`.** `ContinueTwoFingerDrag` resizes, turns and moves a photo at once
  ([decision 0111](decisions/0111-a-photo-follows-two-fingers-itself.md)), and `SteadyPlacement`
  keeps it as it is for what would change it by less than half a pixel.
- **`photo_list`.** Every photo has its record in the list, and its window writes to it:
  [decision 0064](decisions/0064-every-photo-has-its-record-in-the-list-and-its-window-writes-to-it.md).
- **`placement`.** A photo keeps its own monitor while the session is disconnected, and
  `MonitorForNewPhoto` says which one a new photo takes then. `CouldBeAScreen` says which numbers a
  screen could have. "Randomize" changes a photo with `RandomlyTurned`, `RandomlyResized` and
  `RandomShift`
  ([decision 0095](decisions/0095-randomize-changes-each-photo-visibly-and-a-little.md)).
- **`profile_format`.** What the program remembers by itself is `PhotoManagerState`, `HelpGeometry`,
  `OptionsCollapsed`, the recent colors and the default style. `DescribeOptions` and `DescribeStyle`
  name each key once, for both directions
  ([decision 0061](decisions/0061-the-keys-of-the-options-are-named-once-and-the-settings-are-one-part.md)).
- **`ui_text`.** Besides, the baseline that keeps the letters of a line whole, and which text stands
  letter by letter, so that a font can write it without Windows shaping it.

## 3. `win`: the layer over WinAPI

| Files | What they do |
| --- | --- |
| `com_object` | `ComObject`: the counting of references and `QueryInterface` of a COM object of the program with the interfaces given, which the parts of the help for screen readers are. It takes the place of WRL's `RuntimeClass`, whose depth analyzers count against a class |
| `window` | `Window` owns an `HWND` and routes its messages to `OnMessage`. `Destroy` first cuts the object off from its messages. Besides: `ShowFramed`, `ChangeOwner`, `EndStartFeedback` and `PaintWindowsOfThread` |
| `failure` | `FailWithException`: for an exception that has come to the end of a window procedure or of a thread. It writes what was thrown to the log and ends the program, see [section 7.3](#73-exceptions). `StartThread` starts every thread of the program |
| `desktop` | `FindDesktopRoot`: the window that owns the photos. `DesktopWatch`: tells when the icons have gone into another one ([decision 0108](decisions/0108-the-photos-follow-the-icons-into-another-window-of-the-desktop.md)). Monitors, the primary one, and work areas |
| `first_picture` | `FirstPicture`: a window draws itself and its controls into it while it still is hidden, and the picture goes into the window as soon as that is visible, over the places of the controls as well ([decision 0122](decisions/0122-a-window-opens-with-a-picture-of-itself.md)) |
| `layer_bitmap` | `LayerBitmap`: the 32-bit bitmap for `UpdateLayeredWindow` |
| `wheel_grab` | `WheelGrab`: keeps the wheel with a photo, see [decision 0006](decisions/0006-wheel-grab-window.md) |
| `touch` | `MouseIsAFinger`: asks `core::FingerTrace` about a message of the mouse, by the mark that Windows gives those that it makes from a touch. What several fingers do on a window: `TakeTwoFingers`, `TwoFingersOf`, `TakeNoGestures` and `FingersOf` |
| `async_file_writer` | `AsyncFileWriter`: writes and removes the files of the profile on a thread of its own |
| `background_task` | `BackgroundTask`: one long job on a thread, with progress and canceling. It keeps what the job threw (`failure`) |
| `file_io` | Reading text, `WriteTextFileAtomic`, `MoveFileOnceOnDisk` for a file that someone else has written, `ExecutablePath`, the standard folders |
| `random_access_file` | `RandomAccessFile`: the file side of the zip code |
| `content` | `FindContent`: files built into the program |
| `accent_color`, `taskbar_theme` | The accent color of Windows; whether the applications of Windows are dark (`AppsAreDark`), whether the taskbar is light, its scale, whether it answers at once, and the message `TaskbarCreated` |
| `dark_mode` | What Windows draws of a window of the program, in its dark colors: the title bar (`UseDarkTitleBar`), the menus of the whole program (`UseDarkMenus`), and the scroll bars and what Windows draws whole with a theme (`UseDarkTheme`) |
| `ui_languages` | `PreferredUiLanguages`: the languages that Windows shows its own texts in, in the user's order |
| `font_faces` | `ListFontFaces`: the names, and the weights to ask for under them, from GDI, the families and weights from the set of fonts of DirectWrite, which opens no font for it. `FontNameIn`: one name of a font as DirectWrite keeps it, or nothing if DirectWrite does not give it |
| `tray_icon`, `window_icons` | The notification area icon and its glyph; the icons of a window, in the sizes for its scale |
| `logger` | `Logger`: the log, with a thread of its own for its file, so that a line never keeps the thread that asks for it |
| `package`, `startup_task` | Whether the program runs from an MSIX package, the folder for its data, and the startup task that takes the place of the entry in the registry there |
| `auto_start`, `handles` | The startup entry, RAII owners of Win32/GDI/COM handles (`UniqueHandle`, `UniqueMenu`, `UniqueIcon`, `UniqueFont`, `UniqueBrush`, `UniqueBitmap`, `UniqueDc`, `UniqueAccel`, `UniqueImageList`, `UniqueCoTaskMem`, `ScopedSelectObject`) |

More about some of these files:

- **`window`.** `ShowFramed` shows a window that has a frame, so that Windows 11 does not draw the
  frame in the corner of the screen first
  ([decision 0077](decisions/0077-a-window-has-no-frame-while-it-is-shown.md)), and so that the
  window is seen with all its controls from the first moment on (`FirstPicture`). `ChangeOwner`
  gives it another owner and leaves it as it is. `EndStartFeedback`: the pointer does not get the
  ring of a starting program with every window that is shown. `PaintWindowsOfThread` paints the
  windows of the thread that wait for it, without waiting for Windows to ask them.
- **`first_picture`.** Without the picture, the places of the controls are white until each control
  has painted itself.
- **`touch`.** `Window` asks `MouseIsAFinger` about every message of its windows, so that the trace
  of the thread is whole. `TakeTwoFingers` has Windows tell a window of two fingers in `WM_GESTURE`
  and leave one finger to the mouse, and `TwoFingersOf` reads such a message. `TakeNoGestures` has
  Windows make nothing of several fingers, and `FingersOf` reads from a `WM_POINTERDOWN` or
  `WM_POINTERUPDATE` where all the fingers on the window are at that moment, each as exactly as its
  screen tells: a photo that follows two fingers needs both from one message.
- **`dark_mode`.** What the program draws itself is dark by `chrome::Palette`, see
  [section 5.2](#52-toolkit-what-the-windows-are-made-of) and
  [decision 0112](decisions/0112-a-dark-palette-in-the-tones-of-windows-11.md).

## 4. `render`: drawing and pictures

| Files | What they do |
| --- | --- |
| `image_codec` | `ImageCodec`: decodes at the size that is needed, turns by EXIF, crops, saves JPEG and PNG. One per thread, after COM has been initialized there |
| `picture` | `Picture`: the pixels that a photo is drawn from now. They may be dropped and asked for again |
| `photo_renderer` | `RenderPhoto` draws a whole photo into a `LayerBitmap`. `PaintedOutset` is how far it paints outside its rectangle |
| `caption_outline` | `CaptionOutlines`: a caption laid out by DirectWrite, as GDI+ paths, with an emoji as layers of their own colors. See [decision 0037](decisions/0037-captions-are-laid-out-by-directwrite.md) |
| `help_page_view` | `HelpPageView`: a page of the help laid out for a pane by DirectWrite and drawn into a bitmap of the pane by Direct2D, in logical pixels of the page. See [12.1](#layout-and-drawing) |
| `help_pictures_ahead` | `HelpPicturesAhead`: pictures by their names, made on a thread of its own in the order that they are wanted in, and kept until they are taken or no longer wanted. See [12.1](#the-pictures-that-the-program-draws) |
| `title_bar` | `DrawTitleBar`: the title bar of a window of Windows 11 as a picture, for the pictures of the help. See [12.1](#the-pictures-that-the-program-draws) |
| `handle` | `DrawHandle`: the one look of everything that is dragged on a picture |
| `welcome_pictures` | `DrawWelcomePicture` and `DrawSamplePicture`: the first photos and the default-style sample, drawn with GDI+ at any size. See [decision 0027](decisions/0027-the-first-photos-are-drawn-by-the-program.md) |
| `gdiplus.hpp`, `gdiplus_session` | Including GDI+ under `NOMINMAX`; its start and end |

More about some of these files:

- **`image_codec`.** `ImageCodec` also decodes a picture that is built into the program, at its own
  size or at the size that it is shown in, and tells its size without decoding it. It throws
  nothing: a picture too large for the memory of the computer, or for the 32 bits that WIC counts
  its bytes in, cannot be read or saved, and the error says that it is too large
  (`ImageError::TooLarge`, `SaveResult::tooLarge`), since nothing is wrong with its file. A saved
  file is on disk before it gets its name, unless the caller can make it again (`WaitForDisk`).

## 5. `ui`: windows and controls

The windows of the program are in `src/ui`, and what they are made of is in `src/ui/toolkit`.
The toolkit includes none of the windows: of the files beside them it may include `strings` and
`clipboard`, and `tools/check_repo.py` refuses any other
([decision 0065](decisions/0065-what-the-windows-are-made-of-has-a-folder-in-ui-not-a-layer.md)).
A new file goes into the toolkit if several windows are made of it and it knows none of them.

### 5.1 The windows, and what they share with `app`

| Files | What they do |
| --- | --- |
| `photo_window` | `PhotoWindow`: the window of one photo. It has the record of its photo from the list, and writes to it. The mouse, files dropped on it, drawing, monitors, dropping unused memory |
| `photo_desk` | `PhotoDesk`: the windows of the photos of the list. Giving a photo its window and taking it away, putting the windows in the order of the list, locking, dimming, coming back after Explorer restarts, and what the Photo Manager does to several photos at once ("Make same", "Randomize") |
| `shade_wall` | `ShadeWall`: the translucent layer that dims photos |
| `photo_editors` | `PhotoEditors`: the open properties, Crop Board and delete windows, one for each set of photos, and the one window of the default style |
| `photo_manager`, `photo_drag_window` | `PhotoManagerWindow`: the list with thumbnails (`ComposeThumbnailCell`, and `ComposePlaceholderCell` until one is there, [9.10](#910-the-thumbnails-of-the-photo-manager)), dragging (`PhotoDragWindow`), operations on several photos |
| `crop_board`, `crop_canvas` | `CropBoardWindow`, and `CropCanvas` (talking back through `CropCanvasHost`) for the picture inside it. The canvas also tells what two fingers do on a touch screen: they zoom and move the picture |
| `properties_window`, `color_chooser` | The look of a photo or of the default style, which has a sample photo beside its rows, the list of fonts and that of font weights, each line in its own font, the color chooser |
| `options_window` | The Settings window, `OptionsWindow`: the settings (`core::Settings`), in sections that can be collapsed. OK gives them back as a whole |
| `message_window`, `confirm_delete_window`, `progress_window` | Messages, the question before deleting, progress. A message can wait for its answer, with the other windows of the thread disabled (`OpenAndWait`). The bar of the progress window is a control of Windows, which the window draws itself in the dark palette |
| `help_host`, `help_window` | `HelpHost` and `HelpWindow`: the help on its own thread; its contents, its search box and its page. See [12.1](#the-pane-and-the-window) |
| `help_scenes` | `DrawHelpScene`: a picture of the help by its name, drawn now, for the thread of the help and the one that makes its pictures ahead. `HelpScenes` lists the thirteen. See [12.1](#the-pictures-that-the-program-draws) |
| `window_picture`, `menu_picture` | What the pictures of the help are taken with: `PictureOfWindow`, `PictureOfPart`, `DrawPointer` and `DrawMenu`. See [12.1](#the-pictures-that-the-program-draws) |
| `help_pane` | `HelpPane`: the page in the help window, a child window with a `render::HelpPageView`. See [12.1](#the-pane-and-the-window) |
| `help_pane_access` | `HelpPaneAccess`: the page of a `HelpPane` for screen readers, as a document of UI Automation that its window gives (`WM_GETOBJECT`), with a tree of parts and its text (`ui/help_pane_text`). See [12.1](#screen-readers) |
| `help_pane_text` | The parts of the text of a page for screen readers (`MakeHelpTextRange`). See [12.1](#screen-readers) |
| `commands.hpp` | `Command`: what the menu of a photo, the menu of the tray icon and the Photo Manager ask the program to do, each thing under one name. `CommandId` is its number for a menu item, a button or a key |
| `menus`, `dialogs`, `clipboard` | Menus of the photos and the tray icon, file dialogs, the clipboard and dropped files |
| `sounds` | Whether the messages make the sounds of Windows: not with `--no-sounds`, as the smoke tests start the program |
| `strings`, `strings.inc` | Every text of the interface, `strings::Format`, and the current language with its font |

More about some of these files:

- **`photo_manager`.** `LeadId` is the photo that the others follow, and its tile is marked while
  two or more are selected.
- **`crop_canvas`.** The canvas also tells the board whether a finger or the mouse has come down,
  for the handle that is meant.
- **`options_window`.** In English the window and its item in the menu of the notification icon are
  called "Settings", and the names in the code keep the older word
  ([decision 0062](decisions/0062-the-window-of-the-settings-is-called-settings-in-english.md)).
- **`commands.hpp`.** The items that are the business of a window alone have numbers from
  `kFirstOwnCommand` on.

### 5.2 `toolkit`: what the windows are made of

| Files | What they do |
| --- | --- |
| `top_level_window` | `TopLevelWindow`: shared base of `SdiWindow` and `DialogWindow` for DPI scaling, window icons, focus restoration, activation and close lifecycle |
| `keyboard` | `HasKeyboard`: whether a control is to be drawn as the one that has the keyboard, which it is with the focus, and in a window that is kept hidden or is just being shown if the window noted it (`NoteKeyboard`) |
| `sdi_window` | `SdiWindow`: the base of the Photo Manager, the Crop Board and the help, with a menu, toolbars and a status bar. When a menu opens, an item of it that opens a submenu is gray if nothing in the submenu can be chosen |
| `dialog_window` | `DialogWindow`: the base of the dialogs. Controls are placed in logical pixels, and `TextWidth` and `ButtonWidth` measure the room for their texts |
| `chrome` | `Palette`, the colors that windows and controls share, in a light set and a dark one (`UseDarkPalette`), shared drawing (`FillSolidRect`, `PaintOffScreen`), and `InterfaceFont`: the font of Windows, or the one that the language asks for |
| `menu_bar`, `status_strip` | The menu bar and the status bar of `SdiWindow` |
| `push_button`, `check_box`, `combo_box`, `edit_box`, `label`, `slider`, `tool_button`, `hover` | The look of standard controls, see [decision 0007](decisions/0007-own-chrome-and-controls.md) |
| `toolbar_icons` | Image lists with the toolbar icons, read from their frames in `resources/icons/toolbar`, and with what a disabled button shows in a contrast theme and on the dark bars ([decision 0115](decisions/0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)) |

More about some of these files:

- **`top_level_window`.** A new window waits hidden in the corner of the work area that it opens in
  (`WorkAreaAt`), so that it has the scale of that monitor from the start. `ShowOpened` shows a
  window for the first time, when everything in it has been laid out and has its texts: what changes
  after that is seen to change. `KeepHidden` makes a window for a picture of it: it is laid out as
  ever, and never shown, activated or given the keyboard.
- **`chrome`.** `UseDarkPalette` also asks Windows for its dark menus: `Application` turns it on
  while the applications of Windows are dark, or as `--theme=` says.
- **`label`.** `StyleLabel` writes the text of a disabled label, which the system embosses.
- **`combo_box`.** Lists take the wheel only with the focus. `StyleComboBoxWithField` draws a list
  with a field to type in as a text field with an arrow. `DrawComboBoxItem` draws the lines of an
  owner-drawn list, and writes those that are each in a font of their own letter after letter
  (`ItemText::Plain`,
  [decision 0053](decisions/0053-the-names-in-the-lists-of-fonts-are-written-letter-after-letter.md)).
- **`hover`.** `TrackHover` marks a control as under the pointer, or a list only while the pointer
  is over its arrow (`HoverPart::Arrow`), and `KeepFingersFromHover` stands before a control of
  Windows that marks itself: neither takes a finger on a touch screen for a pointer.

## 6. `app`: the program

| Files | What they do |
| --- | --- |
| `main.cpp` | Starting, `--quit`, the single instance, COM and GDI+ |
| `application` | `Application`: the hidden main window. It owns everything else and holds the flows of [section 9](#9-main-flows) |
| `main_window_messages.hpp` | The messages that the program sends to that window, in a header for the smoke tests, which post some of them |
| `alerts` | `Alerts`: the message windows in which the program says why the profile cannot be opened or made, what has failed, what cannot be saved, and what a backup or a Crop Board has to tell. Each kind has one window |
| `program_tray_icon` | `ProgramTrayIcon`: the icon beside the clock with the glyph for the taskbar as it is now, or with the icon of the program if the glyph cannot be loaded. It offers the icon again to a notification area that has refused it, and writes to the log what the notification area did |
| `backup_coordinator` | `BackupCoordinator` and `BackupCoordinatorHost`: orchestrates saving and restoring backups, progress, confirmation and handoff of restored profiles |
| `photo_intake` | `PhotoIntake`: tracks abandoned photos, batch progress windows and aggregated batch error messages |
| `photo_loader` | `PhotoLoader`: a pool of threads that copy, decode, change and draw pictures, returning a `PhotoResult` variant (`PhotoLoaded`, `PictureDecoded`, `PictureChanged`) |
| `loader_results` | `LoaderResults`: the results that the main window has taken from the loader and not handled yet, those for photos that are there first, and the slice of time after which input and other messages get their turn |
| `paint_pace` | `PaintPace`: has the windows of the thread painted before each part of work that comes message after message, and not again for 30 ms once some were ([decision 0113](decisions/0113-the-windows-are-painted-between-the-parts-of-long-work.md)) |
| `photo_tasks` | What the loader is asked for, one function for each task, with the places of the picture and of the thumbnail in the profile: `ListedPhotoTask`, `AddedPhotoTask`, `WelcomePhotoTask`, `DisplayTask`, `ThumbnailTask`, `CropBoardTask` and `ChangedPictureTask` |
| `profile` | `Profile`: the folder of the profile and its `AsyncFileWriter`. It changes nothing until `Open` has read the profile |
| `backup_archive` | `SaveBackup`, `UnpackBackup`, `InstallBackup`, `DiscardBackup`. None of them changes the profile's lists |
| `language_catalog` | `LanguageCatalog`: the built-in languages and those in the profile, and which of them is for the languages of Windows |
| `command_line` | The options of the command line, listed in `command_line.hpp` |
| `profile_place` | `FindProfile`: which folder the profile of this run is in, and whether the run may start with Windows (`ProfilePlace`) |
| `startup` | `Startup`: what the option "Start with Windows" does with the entry of this copy, and what the settings show of it |

More about some of these files:

- **`alerts`.** `AskToSaveAgain` is the question at exit, which waits for its answer.
  `FileErrorReason` words the errors of Windows for the message windows.
- **`paint_pace`.** The work that comes message after message is the results of the loader and the
  photos that are drawn anew together.

`version.hpp` is made by CMake from `src/ui/version.hpp.in`, and the manifest of the program
from `src/app/app.manifest.in`, both in `generated` of the build folder. The version is set
once, in the `project` command of `CMakeLists.txt`. The template is in `ui`, as the help window
shows the version, and `app.rc` takes it from there for the file of the program.

## 7. Threads

| Thread | How many | COM | What runs there |
| --- | --- | --- | --- |
| UI | 1 | STA | All windows except the help, and all drawing of photos |
| Loader | 1 to 4 | MTA | `PhotoLoader`, each thread with an `ImageCodec` of its own |
| File writer | 1 | None | `AsyncFileWriter`, owned by `Profile` |
| Backup | 0 or 1 | None | `BackgroundTask`, for saving, unpacking or putting a backup in place |
| Help | 0 or 1 | STA | `HelpHost` and `HelpWindow`: the page is read, laid out and drawn there, and so are the pictures that it shows before they were made ahead (`ui::DrawHelpScene`). UI Automation asks the parts of the page there, for screen readers |
| Pictures of the help | 0 or 1 | STA | `render::HelpPicturesAhead`, owned by the view of the page: draws the pictures that the page is near, and decodes the wallpaper at the sizes that lie under them. It has no messages to take: a window lives there only while its picture is drawn |
| Startup task | 0 or 1 | MTA | `win::StartupTask`, in a package only: asks Windows about the startup task and changes it |
| Log | 1 | None | `Logger`: opens `PolarPins.log` and writes its lines |

Each of the two threads of the help draws the pictures from windows of the program that are made on
that thread and never shown. [Section 12.1](#121-the-help) describes the help.

**The UI thread must not wait for the disk or for another process.** Photo windows share an input
queue with Explorer, so a busy UI thread freezes the mouse and the keyboard of the desktop. See
[decision 0002](decisions/0002-nothing-slow-on-the-ui-thread.md). The exceptions are short reads
(the profile's lists and the names of its pictures at start, language files), shutting down, and
the last line of the log after an exception. The properties of a photo list the fonts there
whenever they open (`win::ListFontFaces`), from what GDI and DirectWrite keep about them and
without opening a font: a millisecond or two, and 25 to 60 ms with 5000 fonts installed.

### 7.1 How threads talk

- A worker puts its result into a queue and posts one message. The window takes everything that is
  there: `PhotoLoader::TakeResults`, `BackgroundTask::TakeProgress`. A quick worker cannot flood
  the window with messages.
- `Application::OnLoaderResults` puts the results into `LoaderResults`, which hands them back for
  30 ms at a time. While input waits, the rest waits for a timer, because a timer comes after
  input and a posted message does not. Otherwise it waits for a posted message
  (`kRestOfLoaderResults`), behind those that are there already, such as the one that tells the
  Photo Manager of new photos.
- Photos that "Make same", "Randomize" and the properties change together are drawn the same way:
  the desk tells `OnPhotosWaitToBeDrawn`, and `Application::DrawWaitingPhotos` has
  `PhotoDesk::DrawWaiting` draw them, the top one first, for 30 ms at a time, after
  `kDrawingMessage` or `kDrawingTimer`
  ([decision 0096](decisions/0096-photos-that-change-together-are-drawn-a-part-at-a-time.md),
  [decision 0098](decisions/0098-the-properties-draw-their-photos-a-part-at-a-time-too.md)).
- Each part of those two kinds of work begins with `PaintPace::Paint`, which paints the windows
  of the thread that wait for it (`win::PaintWindowsOfThread`). Windows asks a window to paint
  only when no message waits for its thread, and while that work goes on, one nearly always
  does: a menu that was opened meanwhile was shown and stayed empty until the last photo
  ([decision 0113](decisions/0113-the-windows-are-painted-between-the-parts-of-long-work.md)).
- Two things are read on every thread that has windows: the texts (`ui::strings`, an atomic
  pointer to a table that is never freed), and the accent color and whether the palette is the
  dark one (`ui::chrome`, under a mutex).
  The thread that draws the pictures of the help ahead has everything else that it needs as
  copies of its own, such as the setting of the pictures: the thread of the help gives it
  another function with another copy when that changes.
- The thread of the help never waits for a picture that is made ahead, but for the one that
  it has to show now and that is being made at that moment. What is made and wanted no longer,
  or was made before the program changed its look or its language, is thrown away.
- Changes of the language and the palette reach all windows, on any thread, as posted messages.
- The UI thread asks for a topic of the help at any time (`HelpHost::Show`) and never waits for
  the help. The topic waits in a place that both threads use under a lock, and each request
  replaces the one before. If no window is open, a thread starts and opens one with the topic.
  An open window gets a posted message and goes to the topic. A window that is opening takes
  the topic as soon as it is open, so that nothing is left to open the help again once it has
  closed. Only what is asked for while a window closes opens the next one.
- Any thread asks for a line of the log (`Logger::Write`) and never waits for the file. The line
  gets its time there and waits for the thread of the log, which writes all that wait at once.
  Only the end waits for that thread: the destructor, for as long as the disk takes, and
  `Logger::Flush` for at most two seconds, where the program ends without its destructors, which
  is after an exception and when Windows shuts down
  ([decision 0052](decisions/0052-the-log-is-written-on-a-thread-of-its-own.md)).

### 7.2 What the loader promises

What `PhotoLoader` promises, and its tests check:

- Photos come back in the order they were queued, however long each one takes.
- Picture changes go before everything else, and each runs alone, because it replaces files that
  other tasks read. Decoding for something that already exists goes before photos being added or
  loaded.
- A picture change goes on from the picture that the one before it has left, even if the window
  has not heard of its new name yet. While the program runs, no picture gets a name again that it
  has had, because the old file may be removed at any time. Nor does it get the name of another
  file that is there.
- Two sizes of one photo for one purpose never overtake each other. A size that has not been
  started gives way to a newer one.
- It works on at most 16 pictures for the photo windows (`kPhotosAhead`) that have not been
  handled yet: photos, and the pictures that their windows ask for. The main window gives every
  result back once it has handled it (`Handled`). The loader decodes much faster than the photos
  are drawn, and their pixels would wait meanwhile
  ([decision 0092](decisions/0092-the-loader-works-only-a-little-ahead-of-the-photos.md)). The
  pictures for other windows and the picture changes do not wait for that.
- A new thumbnail replaces the old one even if another program has that open for a moment, such as
  a virus scanner, or one that only asks for its time. Replacing it is tried for about a second. A
  thumbnail that cannot be made is removed, so it never shows another picture or another crop.
- `Stop` finishes the work under way and all the picture changes that were asked for.

### 7.3 Exceptions

The program throws none, but the standard library does when memory is refused,
as it is for a picture too large for the computer. See
[decision 0049](decisions/0049-an-exception-that-cannot-go-on-ends-the-program-with-a-line-in-the-log.md).

- Where the memory of a whole picture is asked for, being refused is an error of that action:
  in `ImageCodec`, and in `ui::BitmapPixels` for a bitmap of the clipboard. For a picture that
  is read, turned or saved, the error is one of its own, `ImageError::TooLarge`, and the user
  reads that there is not enough memory for a picture this large. WIC asks for little memory
  of its own, except for an interlaced PNG, which it holds whole: its `E_OUTOFMEMORY` is the
  same error.
- What a task of the loader throws ends that task (`PhotoLoader::Run`): its result is the one of
  a picture that cannot be read, or of one that is too large if memory was refused
  (`std::bad_alloc`), with what was thrown for the log. `SaveBackup` and
  `UnpackBackup` make an error of what their work throws, and clear away as after any other.
- Anything else ends the program: `win::FailWithException` writes one line to the log, waits
  up to two seconds for it to reach the file, and calls `TerminateProcess` with the exit
  code 70. Every procedure that Windows calls for a window ends
  in a `catch (...)` with it (`Window::WindowProc`, and the procedures hung on controls with
  `SetWindowSubclass`), and so does `Application::Run`. Every thread starts with
  `win::StartThread`, which does the same for what comes to the end of the thread. Nothing is
  saved then: what was being done is half done.

### 7.4 The file writer

`AsyncFileWriter` does its operations in order. A new text replaces a queued one only if that is the
last operation queued for the file, so a write never moves ahead of a later removal. A text that
cannot be written keeps its place and is tried again every second. Only what depends on it waits:
later operations on the same file, and removals that have to come after it. `Profile` makes every
removal wait for the `photos.ini` saved before it. A failure that lasts for 5 seconds is reported
with a message, and so is its end. After that, the text is tried every 5 seconds. `Flush` waits for
work that goes well, but gives up after 2 seconds if something keeps failing. The result of a
removal is not checked.

## 8. Photo windows on the desktop

- A photo is a layered top-level window without a frame and without a taskbar button. It is
  **owned** by the top-level window that holds `SHELLDLL_DefView`. That is `Progman`, or a
  `WorkerW`: on Windows 10 while Win+D shows the desktop. `win::FindDesktopRoot` finds it.
- An owned window stays above its owner, so `HWND_BOTTOM` puts a photo right above the desktop.
  All photos together lie there, under the windows of other programs. They do not take the focus.
- The photo is drawn into a `LayerBitmap` and given to the system with `UpdateLayeredWindow`. The
  system keeps that picture. After 10 seconds without drawing, `ReleaseIdleMemory` therefore drops
  the pixels and the bitmap, and the next drawing asks the loader for the pixels again. A photo of
  a profile that is opened, at the start or from a backup, drops them as soon as it has been drawn
  as sharp as it needs to be (`PixelsAfterDrawing::Dropped`, `KeepNoPixelsOnceDrawn`): nobody
  works with those photos yet, and there can be hundreds of them. So does every photo that is
  drawn again because Explorer has started again (`EnsureAttached`).
- A moving photo is only moved, also when "Randomize" moves it. It is drawn again when its angle,
  size, look or monitor changes, and not when it is given the angle, the size or the look that it
  has, as "Make same" does to photos that are alike already, and Cancel in the properties to most
  of them. Drawing takes about 10 ms a photo, on the thread that the desktop shares its input with,
  so photos that change together wait to be drawn (`Drawing::Later`): their windows show them as
  they were until then, while their records and layouts are new. The properties change one photo
  after another (`PhotoDesk::SetStyle`), so each of their photos waits, even when there is one.
- **Showing.** `AttachTo` creates the window hidden, under the current top photo. The desk puts it
  in its place, and `Reveal` shows it once it has been drawn, with `SW_SHOWNOACTIVATE`.
- **Order.** The `PhotoStack` of `core::PhotoList` is the truth, and `PhotoDesk::ApplyOrder`
  brings the windows in line: the photos, and the dimming layer among them while some are dimmed.
  It moves only the windows that are out of place (`core::WindowsThatStay`), each right under the
  one before it, so a photo that comes forward or goes back takes a move or two, however many
  photos there are. The one that belongs on top goes under the highest one, which then goes under
  it. While one window moves, no pair of windows is in an order that is neither the old nor the
  new one.
- **Windows moves them too.** When the desktop becomes the active window, as after a click on it
  or when the last window of the program closes, and when Win+D raises it or it goes down again,
  Windows moves every window that the desktop owns: the top one under a window of another kind
  and each of the others under the one before it, in the order that they had when it began,
  whatever the desk has done since. A photo window and the layer ask the desk before somebody
  else moves them in the Z-order (`WM_WINDOWPOSCHANGING` without `SWP_NOOWNERZORDER`, which
  every move of the program has), and the desk keeps them where they are unless the move lifts
  them over a visible window of another program, as Win+D does (`PhotoDesk::HoldPlace`). A
  window that has another place after all tells the desk (`WM_WINDOWPOSCHANGED`), and the desk
  the application (`PhotoDeskListener::OnDeskDisturbed`). 30 ms after the last such news,
  however many windows have told, the desk applies its order (`PhotoDesk::KeepOrder`), and comes
  up from its top window down if the desktop lies over it. After 150 ms it looks whether it still
  lies right over the desktop, and goes down to it from its lowest window up if not
  (`PhotoDesk::Settle`).
  [Decision 0067](decisions/0067-photos-stay-where-they-are-when-windows-moves-them-without-lifting-them.md)
  says why.
- **Natural shuffling.** A photo that is pulled out from under another and pushed back ends up on
  top of it. Photos lying on the moved one go up with it (`PhotoStack::SlideOver`).
- **Dimming.** While a window that edits photos is in the foreground, its photos come forward and
  a `ShadeWall` lies between them and the others. The wall has the same owner as the photos and
  lets the mouse through. A wall that was hidden is drawn and put between the photos first, and
  shown then (`Prepare`, `Reveal`): shown where it happened to lie, it would dim the wrong photos
  for a moment. `Application::UpdateShading` decides, from the foreground window and
  from what that window has heard itself: one that Windows has told that it is no longer the
  active one does not count, though `GetForegroundWindow` can still name it for a moment
  (`TopLevelWindow::active`,
  [decision 0066](decisions/0066-a-window-told-that-it-is-not-active-is-not-the-foreground-window.md)).
  A window asks for that decision when it is activated or deactivated, and when it is minimized
  or back from it: the taskbar activates a minimized window first and restores it afterwards.
  It also asks 60 ms after Windows has told it only to draw its title as active
  (`WM_NCACTIVATE`): that is all it hears when it opened in the background and is brought forward
  ([decision 0106](decisions/0106-a-window-tells-that-its-title-is-drawn-as-active.md)).
- **When Explorer restarts,** the old owner is gone. Photos get no `WM_DESTROY`, and
  `TaskbarCreated` may come many seconds late. So a timer calls `PhotoDesk::EnsureAttached` every
  2 seconds, which compares the owner of every window with the current desktop window and makes
  the lost windows again.
- **When the icons go into another window** while Explorer runs on, as on Windows 10 with every
  Win+D and back, the old owner is still there. Windows tells `win::DesktopWatch`, which posts
  `kDesktopMovedMessage`, and `PhotoDesk::EnsureAttached` puts the photos over the new desktop
  window (`PhotoDesk::LieOnDesktop`) and gives it to them and to the layer for their owner
  (`win::Window::ChangeOwner`). They keep their windows, and nothing is drawn
  ([decision 0108](decisions/0108-the-photos-follow-the-icons-into-another-window-of-the-desktop.md)).
- **Monitors.** `WM_DISPLAYCHANGE` and `WM_DPICHANGED` lead to `PhotoDesk::OnDisplayChanged`. A
  photo belongs to the monitor of its center. When the monitors change, it finds its own by the
  name that Windows gives it, then by its origin (`core::ChooseMonitor`,
  [decision 0022](decisions/0022-a-photo-knows-its-monitor-by-its-name.md)). A dragged photo
  follows it by itself (`PhotoWindow::FollowMonitor`), and one dropped from the Photo Manager is
  placed by `core::PlaceTopCenterAt`, which keeps its center on the monitor that it takes the size
  for. Near the edge of the screen it then moves into the work areas (`core::ShiftOntoScreen`,
  [decision 0023](decisions/0023-a-dropped-photo-moves-onto-the-screen.md)). While nobody is
  connected to the session, as after a Remote Desktop connection was closed, Windows lists one
  monitor named `WinDisc` in place of the real ones, and every photo keeps the one it has
  (`core::IsDisconnected`,
  [decision 0030](decisions/0030-photos-keep-their-monitors-while-nobody-is-connected.md)). A new
  photo of a batch that is still loading takes the monitor of the photos that are there
  (`core::MonitorForNewPhoto`,
  [decision 0080](decisions/0080-a-photo-added-while-nobody-is-connected-takes-the-monitor-of-the-others.md)).
- **Files** can be dropped on a photo, on the Photo Manager or on the Crop Board. A drop on the
  desktop itself belongs to Explorer.

### 8.1 The icon in the notification area

The tray icon has the glyph for the color and the scale of the taskbar (`TrayGlyph`, with
`TaskbarIsLight` and `TaskbarDpi`). When its scale changes, the taskbar only stretches the picture
it has, and `LoadIconMetric` would keep the scale at which the program started. So
`ProgramTrayIcon::Refresh` runs on `WM_SETTINGCHANGE`, `WM_SYSCOLORCHANGE`, `WM_DISPLAYCHANGE`,
`WM_DPICHANGED` and `TaskbarCreated`, and hands over a new picture only if the color or the size has
changed. On `TaskbarCreated`, `TrayIcon::Restore` gives the icon its picture again with
`NIM_MODIFY`, and adds it only if the notification area has lost it: Explorer of Windows 10 sends
that message also after a change of the scale, with the icon still there. The log says which it was.
Explorer can also refuse the icon while its taskbar is there, as when it is busy right after a
sign-in, and then announces nothing later. So the timer of the owner calls
`ProgramTrayIcon::OfferAgain` every 2 s: while the icon is awaited and the taskbar answers `WM_NULL`
within 50 ms (`win::TaskbarAnswers`), `Restore` runs again. A taskbar that does not answer is asked
nothing, since `Shell_NotifyIcon` would wait for it for seconds, on the thread of the photos. An
icon that was added by an answer that came too late is found by `NIM_MODIFY` and told the version of
its messages then.

### 8.2 The icons of the windows

The icons of the windows on their title bars and taskbar buttons are those of `win::WindowIcons`, in
the sizes for the scale of each window. `TopLevelWindow` (shared by `SdiWindow` and `DialogWindow`)
loads them anew when a window is made, on `WM_DPICHANGED` and on `TaskbarCreated`: the taskbar
fetches the icon of a button only when the window gets another picture. `WindowIcons` copies what it
loads, because at a system scale of 100% Windows hands out the same 32-pixel icon each time.

The first window of a class gives the class an icon as well (`GCLP_HICON`, `GCLP_HICONSM`), which
stays until the program ends. The taskbar takes it when the thread of a window has not answered for
half a second, and without it the button would have the icon of a program that has none.

## 9. Main flows

### 9.1 Start

1. `--quit` posts `WM_CLOSE` to the window of class `PolarPins.Main` and returns 0, or 3 if there is
   none. Otherwise the mutex `Local\PolarPins.Instance` lets one copy run per session. A second one
   posts `app::SecondStartMessage` to the main window of the first, if that is on its desktop, and
   ends. The first then shows its Photo Manager, as for a click on its icon
   ([decision 0101](decisions/0101-a-second-start-shows-the-photo-manager-of-the-copy-that-runs.md)).
2. `win::EndStartFeedback` has Windows end the feedback of a starting program. COM (STA) and
   GDI+ start. `Application::Run` makes the hidden main window and calls `OpenProfile`.
   `Profile::Open` reads both files and lists `images`, and moves the counter of photo numbers on
   if it has to ([section 10](#10-the-profile)). Only if all that works, it makes the folders,
   removes what an interrupted restore has left, and copies the list to `photos.ini.bak`.
3. `Start`: the tray icon appears and the loader starts. A new profile gets its language from
   Windows, or from `--language` (`Application::FirstLanguage`, see
   [section 12.2](#122-languages)). The language, the accent, the startup entry and the modes of
   the desk follow the options, then the photos are queued.
4. `--restore` or `--backup` starts, if one was given. Neither asks any questions. Without them, a
   new profile gets its first photos ([section 9.9](#99-the-first-photos-of-a-new-profile)).
5. Two timers start: the check of the owner (2 s) and the release of memory (2.5 s). In the message
   loop, progress windows, `SdiWindow` and `DialogWindow` get each message first.

If the profile cannot be opened, step 3 waits. See
[decision 0010](decisions/0010-a-profile-that-cannot-be-read-or-saved.md).

- **A file that cannot be read, a damaged list, or an `images` folder that cannot be listed,** is
  tried again every 500 ms. After 10 seconds a question appears. It closes by itself when the file
  can be read, and "No" ends the program.
- **A profile of a newer version** gives a message, and then the program ends.
- **Folders that cannot be made** give a message, in English, since no language is known, and
  then the program ends with exit code 1.

Until `started_` is set, there are no photo windows, so these reads do not hold up the desktop.

`app::FindProfile` decides before all this which profile the run has: the folder of `--profile`, or
else, in a package, the folder that Windows keeps for its data, or else the folder `Data` beside
the program if there is one that is free for a profile, or else that of the account
([section 10](#10-the-profile)). With `--profile` and with `Data` the program leaves the startup
entry alone, and the check box for it in the Settings window is off and cannot be used.
If Windows names no folder for the profile, the program ends with 1, without a window and without
a log. That holds for a package whose folder Windows does not name, too: the folder of the account
does not stand in for it.

### 9.2 Loading photos

1. The records of `photos.ini` are sorted from the bottom photo to the top one. The order of their
   sections becomes the order of the Photo Manager. Each record waits in `core::PhotoList`, and
   has its tile in the Photo Manager from now on (`PhotoList::Tiles`).
2. A `PhotoTask` for each goes to the loader. With a thumbnail in place the picture is decoded for
   its size on the screen alone, otherwise large enough for the thumbnail too. That size is
   `core::DisplaySideFor`: the side of the photo on the monitor that the desk will give it among
   those that there are, at the size that this monitor allows, and not the side or the monitor of
   the list, which may be those of another screen or of none
   ([section 10](#10-the-profile)). A window that needs more pixels than it got asks for them
   (`OnPhotoPixelsNeeded`). The loader keeps at most 16 photos ahead of those that have been
   handled (`PhotoLoader::Handled`).
3. Each result adds a window on top of the others. `PhotoDesk::AddPhoto` tells the list that the
   photo has a window now (`PhotoList::Show`), and the window gets the record that the list
   keeps.
4. A photo whose picture cannot be read stays in `PhotoList`, and so in `photos.ini`. A failure
   never drops a photo from the profile. Only its tile goes (`PhotoList::GiveUpLoading`).

### 9.3 Adding photos

1. `AddFiles` gives every file the next number and makes a task for each. Several files form a
   `LoadBatch` with a progress window.
2. The loader first decodes the **source**, to make sure that it is a picture that a photo may have
   (`core::IsAcceptableShape`, at most 4:1, see
   [decision 0017](decisions/0017-photos-at-most-four-times-as-long-as-wide.md)). Then it copies the
   file to `images` and makes the thumbnail, also if there is one of the number already. A pasted
   bitmap is checked before it gets a number, and saved as PNG. That file is on disk before it
   gets its name ([9.4](#94-editing)), since the program has the only copy. A file that is
   copied is not waited for: whoever added it still has it.
3. `PlaceNewPhoto` puts the photo near the others and gives it the default style
   (`AppOptions::defaultStyle`). A photo added on top of another one continues the place and the
   look of that photo instead, without the caption, and is turned by 3 degrees from it. The first
   four that are added together are fanned out, each by 3 degrees more, and the others are a heap
   around them (`core::MakeInheritedPlacement`,
   [decision 0070](decisions/0070-many-photos-added-on-another-one-are-a-heap.md)).
4. The errors of a batch are shown together when it ends.
5. A photo is in the list once its result has been handled. If the program closes before that,
   closing handles it ([9.8](#98-closing)).

### 9.4 Editing

- **Properties** change photos at once, through `PropertiesDelegate::ApplyStyle`, and the usual
  saving follows. Cancel brings the old styles back. OK saves without a delay. Defaults give a
  photo what `PropertiesDelegate::DefaultStyle` names, which is the default style of the options,
  and leave it its caption.
- **The default style** is edited in the same window (`PropertiesSubject::DefaultStyle`), which
  then has no caption to type and shows a sample. Its delegate is `DefaultStyleEditor` inside
  `PhotoEditors`. It keeps a copy of the style under the number of no photo (`kNoPhoto`), so no
  photo changes and none is dimmed. OK hands the copy to `OnDefaultStyleChosen`, and the options
  are saved at once. Defaults there give the built-in look, `PhotoStyle{}`. See
  [decision 0021](decisions/0021-new-photos-take-a-default-style.md).
- **The sample** is a photo drawn by `RenderPhoto` into a `LayerBitmap`, again only when the
  style, the picture or the scale has changed, and blended into the dialog. It starts with a
  drawing. The loader then decodes the thumbnail of the top photo for it
  (`DecodePurpose::StyleSample`), and with no photos the drawing stays.
- **The Crop Board** works on a preview of at most 3000 pixels, while the selection counts in pixels
  of the whole picture. Turns and flips are kept as a list, and the loader applies them to the file
  at full size. A change of the crop alone does not rewrite the picture. At full size the pixels
  are held twice or three times, four bytes each. A picture that is refused the memory for that
  is not changed, and the user is told that the picture cannot be changed, because there is
  not enough memory for a picture this large.
- A JPEG that was turned or flipped is saved as JPEG at quality 0.95, other formats as PNG. So the
  extension, and with it the name of the file, may change. The order is then: the new file, the list
  that names it, the removal of the old file. A name that the picture has had, or that another file
  in `images` has, gets a number instead, as in `00001-2.jpg`. Such a file may be a picture that no
  record names ([section 10](#10-the-profile)). Windows takes `00001.JPG` and `00001.jpg` for
  one file, so the loader asks the disk instead of comparing names.
- **A new picture is on disk before it gets its name.** Written or copied, it goes to a `.tmp`
  file, which is flushed and then takes the name in one step, as the lists do
  (`win::MoveFileOnceOnDisk`). Where the name stays, that step replaces the old picture, and
  where it changes, the old file is removed soon after: either way the only copy goes. Windows
  keeps what a program writes in memory for some seconds and can write a new name down before
  that, so without the flush a power failure could leave a photo with a name and nothing behind
  it. Waiting takes about 3 ms for a small file and 5 to 13 ms for a JPEG of 24 megapixels,
  measured on an SSD in 2026-12. The thumbnail is not waited for (`render::WaitForDisk::No`):
  there is one for every photo, and where one cannot be read, the Photo Manager shows the
  picture.
- While a backup is being saved, the Crop Board cannot apply its edit. It says so and keeps it.
- Nor does it apply a selection, or a whole picture without one, that is longer than 4:1. It tells
  `OnCropTooNarrow`, and the application shows the message.

### 9.5 Saving and deleting

- `OnDeskChanged` starts a timer of 400 ms, and `SaveNow` gives both INI files to the writer. Each
  text goes to a `.tmp` file, is flushed, and replaces the old file in one step. The texts are made
  on the UI thread: about 8 ms for 1000 photos, measured in Release in 2026-12.
- The list is put together for every save by `core::PhotoList::All`: the photos with a window,
  each with its place in the order on the desktop, and the photos without one, in the order of
  the Photo Manager. It asks no window: a window writes what the user does to the record of
  its photo in the list, so the list has it already.
- **The list always goes first:** a photo leaves `photos.ini` before its files are removed.
  Otherwise a crash could leave a record without a picture. If the list cannot be saved, the files
  stay until it can.
- When saving has failed for 5 seconds, `OnSaveTroubleChanged` shows one window with the reason. It
  closes by itself once everything has been saved.

### 9.6 Saving a backup

1. A backup waits in `BackupCoordinator` until the picture changes under way are done.
2. `SaveNow`, then `Profile::KeepFiles`: from now on removals are put off, so every file the
   snapshot names stays in place.
3. A background task copies the pictures and the added languages into `<name>.tmp`. The list in the
   archive names only pictures that are in it. The finished file replaces the old one.
4. `ReleaseFiles` does the removals that were put off.

### 9.7 Restoring a backup

The order protects the profile. Do not change it without reading
[decision 0004](decisions/0004-ini-profile-and-zip-backups.md).

1. A background task unpacks **everything** to the folder `restore` of the profile, checks the
   checksums and flushes the pictures to the disk. The profile is not touched.
2. Only then the program asks. With `--restore` it does not ask. "No" throws the folder away.
3. `PlanRestore` gives the photos new numbers, so their pictures fit beside the current ones. A
   picture keeps its extension only if it is one of a picture format that the program knows
   (`core::IsSupportedPictureName`), and gets none otherwise, as in `00012`: a backup can name
   any file as a picture, and none is to come into `images` as `00012.exe`. The photo is restored
   either way, since the decoder goes by what is in a file
   ([decision 0050](decisions/0050-a-restored-picture-keeps-only-the-extension-of-a-picture.md)).
   A background task moves the pictures to `images`. If one cannot be moved, all of them are
   taken back.
4. `ReplaceProfile` switches over on the UI thread: it closes the editors, removes the photo
   windows, takes the options (the counter of numbers stays), queues the new photos, which get new
   thumbnails, and saves the list. Then it removes the old files, by the explicit list of replaced
   records.
5. Replaced records stay in `PhotoIntake` as abandoned. The loader may still be reading one of
   their pictures or making a thumbnail, so their files are removed again after its results and at
   exit.

The switch waits while a menu of the program is open. It may be the menu of a photo, and what is
chosen there is done to that photo.

### 9.8 Closing

`WM_CLOSE` and `WM_ENDSESSION` both lead to `Application::Shutdown`, which runs once. `WM_DESTROY`
does too, in case the window goes in another way. If the profile has not been opened, there is
nothing to save, and the startup entry stays as it is. Otherwise:

1. The timers stop. A backup under way is canceled and waited for. A restored profile whose
   pictures are in place still takes over.
2. The loader stops: it finishes what it is at work on, and every picture change that was asked
   for. Finished picture changes are taken into the list. So are the new photos that it has
   finished and that have no window yet (`KeepPhotosAddedWhileClosing`): their pictures and
   thumbnails are in the profile, so each gets its place and its look, lies on top of the others,
   and is saved with the list like a photo that is still loading. The next start shows it. The
   files that the loader has not come to are not added
   ([decision 0051](decisions/0051-photos-that-are-being-added-when-the-program-closes-are-kept.md)).
3. The editors cancel, so a preview that was not confirmed never reaches the profile. The help gets
   3 seconds to close.
4. The sizes of the windows are stored, and both files go to the writer.
5. The tray icon and the photo windows go. From then on the desktop does not wait for the program.
6. The writer is flushed. If something cannot be saved, a message of the program asks whether
   to try again, and waits for the answer (`Alerts::AskToSaveAgain`). When Windows is shutting
   down, the program does not ask and ends.
7. When Windows is shutting down, the lines of the log so far get up to two seconds to reach
   the file (`Logger::Flush`), because Windows may end the program without another word.
   Otherwise the log writes what is left when the program ends, with "Exit" as its last line.

`WM_CLOSE` does all this before it destroys the main window. The question of step 6 runs the
messages of the thread itself until it is answered (`MessageWindow::OpenAndWait`), so the main
window and the others still get theirs. `shutDown_` keeps them from starting anything, and the
windows that are still open are disabled meanwhile: the photos are off the desk by then. If
Windows needs the files of the program while it asks, the main window is destroyed inside that
wait, which ends with the `WM_QUIT` and hands it on to the loop of the program
([decision 0114](decisions/0114-a-message-of-the-program-can-wait-for-its-answer.md)).

Closing can come while a menu of the program is open, and then it runs inside the menu, whose loop
hands on every message: `--quit` posts `WM_CLOSE`, and Windows sends `WM_ENDSESSION` when it shuts
down. `Shutdown` closes the menu (`EndMenu`), and the code that showed it does nothing with its
command. That is why the menu of a photo is not shown from the message handler of the photo's
window, which step 5 destroys ([section 13](#13-windows-classes-and-lifetime)).

After step 4 nothing is saved again (`lastSaveDone_` in `SaveNow`). From step 5 on the desk has no
photos, and a list made of it would have none. When Windows shuts down, the program runs on after
`Shutdown` until Windows ends it, and its windows that save at once are still there, such as the
options.

With smart autostart, `WM_CLOSE` removes the startup entry. Windows does not send `WM_CLOSE` when it
shuts down, so the program then comes back at the next logon.

### 9.9 The first photos of a new profile

A profile is new while it has neither `options.ini` nor `photos.ini`, and no picture in `images`
that is named after a photo (`ProfileContents::isNew`). `Application::ShowWelcome` then adds five
photos and opens the Photo Manager, unless `--no-welcome`, `--restore` or `--backup` was given. See
[decision 0027](decisions/0027-the-first-photos-are-drawn-by-the-program.md).

1. `core::MakeWelcomeLayout` places the photos and the window in the work area of the primary
   monitor (`win::PrimaryMonitor`), in whole logical pixels: the photos in a fan, the window below
   them, both in the middle. The photos have the default style and a side of 250, and the window
   the size of the options. On a screen that is too low for that, the photos first shrink to 180,
   then the window to a height of 360, then the photos to 72, and at last the window to 240.
2. Every photo gets the next number and a `PhotoTask` (`WelcomePhotoTask`) whose `source` holds a
   callable that calls `render::DrawWelcomePicture`. The loader runs it on one of its threads and
   goes on as with a pasted bitmap: a PNG file of 1280 pixels in `images`, and a thumbnail.
3. The tasks are queued from the bottom photo to the top one (`core::kWelcomeStack`), since each
   result adds a window on top. The order of the Photo Manager is set before that, from left to
   right. The five tasks form a `LoadBatch` without a progress window, so each photo is saved as
   soon as it is there.
4. The Photo Manager opens at the place that the layout gives it, not in the middle of the screen,
   where it would cover the photos.

From then on these are photos like any other, and nothing tells them from the photos that the user
adds. The profile is no longer new once a photo or the options are saved, so they never come again.
If the program closes while it makes them, those whose pictures are stored are kept as any photo
that is being added is ([9.8](#98-closing)), and the others do not come either.

### 9.10 The thumbnails of the Photo Manager

1. `PhotoManagerWindow::Open` fills the list first and shows the window then. Before it returns,
   the whole window has been painted, each photo with its caption and with the sign of a picture
   in place of the thumbnail. All the photos without a thumbnail share that one picture of the
   image list (`kNoThumbnail`).
2. A photo that is still loading ([9.2](#92-loading-photos), [9.7](#97-restoring-a-backup)) has
   a tile with the sign, too. It cannot be selected, so that no command, no drag and no window
   gets a photo that is not on the desk
   ([decision 0069](decisions/0069-photos-have-their-tiles-while-they-are-loading.md)).
3. For each photo on the desk it asks for a thumbnail (`OnManagerThumbnailNeeded`), and after a
   change of their size for those in view first. The loader reads them from `thumbs`, or the
   picture itself where there is none (`ThumbnailTask`), before it goes on with photos.
4. Each thumbnail that comes gets a picture of its own in the image list. While they come without
   a pause, the window paints what it owes every 15 ms by itself, see
   [decision 0068](decisions/0068-the-photo-manager-is-filled-before-it-shows.md).

## 10. The profile

The default folder is `%APPDATA%\PolarPins`, named as the program file, without a space
([0056](decisions/0056-the-folders-of-the-profile-are-named-as-the-program-file.md)). The log
`PolarPins.log` is in the folder of the profile, wherever that is
([0100](decisions/0100-the-log-is-in-the-folder-of-the-profile.md)). A portable copy has its
profile in the folder `Data` beside the program instead. That folder is
taken only if it has a `photos.ini`, or nothing that the program does not make itself in a profile
(`core::IsNameInProfile`): a new name there belongs in that function as well
([0071](decisions/0071-a-folder-data-beside-the-program-is-its-profile.md)). A copy that runs from
an MSIX package, as from the Microsoft Store, has its profile in `LocalState\PolarPins`, in the
folder that Windows keeps for the package (`win::PackageDataDirectory`)
([0099](decisions/0099-the-package-for-the-store-has-a-profile-of-its-own.md)). It never has the
one in `%APPDATA%`, not even when Windows does not name that folder: it then has none.

Otherwise the program keeps nothing in `%LOCALAPPDATA%`. Builds of 2026-12 had the help in
WebView2, which left a folder `WebView2` there or in the profile. No version with it was
released, and nothing reads or removes that folder now
([0090](decisions/0090-nothing-removes-what-webview2-left.md)).

| Name | What it is | In a backup |
| --- | --- | --- |
| `PolarPins.log` | What the program has done since its last start | No |
| `options.ini` | The settings, the counter of photo numbers (the number of the next photo), the recent colors | Yes |
| `photos.ini` | The photos | Yes |
| `photos.ini.bak` | `photos.ini` as it was when the program last started and found photos in it | No |
| `images\00001.jpg` | The program's own copies of the pictures, named after the photos, at times with a number added (`00001-2.jpg`) | Yes |
| `thumbs\00001.jpg` | Cropped thumbnails of up to 512 pixels. They are made for each new or restored photo and after a change in the Crop Board, and again if they are missing | No |
| `languages\*.ini` | Translations that the user has added | Yes |
| `restore\` | Files being restored. Removed at start | No |

The format:

- The INI files are written as UTF-16 LE with a signature and CRLF. UTF-8 with a signature and the
  ANSI code page can be read too.
- Both files start with `[Format]`, `Version=2` (`kProfileFormatVersion`). If either file has a
  later version, the profile is not opened. A `photos.ini` with neither a version nor a photo is
  damaged, and one with photos but no version is an old one. A restore refuses a `photos.ini`
  without a version or with a later one.
- Every photo has a section named by its number of five to nine digits: `[00001]`. A section with a
  longer number is not read, nor one whose number an earlier section has given, as `[00000001]`
  after `[00001]`. **The order of the sections is the order of the Photo Manager.**
  `OrderNum` is the place on the desktop, 0 at the bottom.
- `Position.X` and `Position.Y` are the center in physical screen pixels. `SideLength` is in logical
  pixels, and it is the side of the photo **with its shadow**: `Properties.Shadow.Width` more than
  the side length that the program counts with, as every version has written it
  ([decision 0026](decisions/0026-the-side-of-a-photo-does-not-count-its-shadow.md)).
  `ScreenBounds.*` is the monitor that they were measured on, and `ScreenBounds.Device` its
  name, such as `\\.\DISPLAY1`, when it is known. An older program leaves the name out when it
  saves, so the version of the format has not changed. The place and the size of a photo are
  reckoned from that monitor to the one that shows it, so a monitor that no screen could be,
  as a list that someone else has made can have it, counts as none when it is read
  (`core::CouldBeAScreen`): the photo stays where the list has it and takes the monitor there
  ([decision 0054](decisions/0054-a-monitor-of-the-list-that-no-screen-could-be-counts-as-none.md)).
  `CropRatio` has four fractions of the picture, and zeros mean all of it. `Properties.*` is
  the look.
- `Picture` is the name of the photo's file in `images`, and nothing but a name. The program joins
  it to that folder, so a name with a path, a drive or a stream of a file in it would be a file
  anywhere: one that is shown, replaced when the picture is turned, packed into a backup and
  removed with the photo. A list that someone else has made can have such a name. It counts as
  missing (`core::IsPlainFileName`), as does an empty one or one with a character that no file
  name has. So does a name that Windows keeps for a device: `NUL`, `CON`, `PRN`, `AUX`, `COM1`,
  `LPT1` and the like, in any case, with spaces after it and with whatever follows its first
  point, as `com1 .jpg`. In any folder, such a name is the device to a Windows 10, and `NUL` is
  to every Windows. A Windows 11 takes most of them for files, but a profile is read the same by
  both. The photo stays and gets the name of its number, `00001.bmp`, as without the key. The
  extension of the name can be any, or missing: a picture that is added keeps the one that its
  file had, and the decoder goes by what is in a file. Only a restored picture loses an
  extension that is not of a picture ([9.7](#97-restoring-a-backup)).
  `ReadPhotoRecords` sees to that, for a profile and for a backup, so no record in the program has
  a path or a device for its picture.
- A single number is read with a point or a comma, and written with a point. Values of the look that
  are out of range are clamped. A missing key gives the default, and so does a number that is not
  finite or is larger than 1,000,000,000, as in a damaged file; in a list of numbers, such as a
  color or `CropRatio`, one of them makes the whole value missing.
- The place, the side and the monitor of a photo are read as the file has them, within those
  1,000,000,000: a side below zero, or a monitor with a scale of a billion, is still a number.
  Nothing uses them as they are. The desk gives the photo one of the monitors that there are and a
  side that this monitor allows (`ChooseMonitor`, `AdaptPlacement`), and the loader decodes the
  picture for that side before (`DisplaySideFor`), never for more than `kLargestDisplaySide`
  pixels. The decoder gives a pixel for a side below one. Only while nobody is connected to the
  session does a photo keep the monitor of the file
  ([decision 0030](decisions/0030-photos-keep-their-monitors-while-nobody-is-connected.md)), also
  one that no screen is: its window then has the size for that monitor, which may be none that
  can be shown, until the session has a monitor again.
- `[DefaultStyle]` in `options.ini` is the look of a photo that is added by itself. It has the
  `Properties.*` keys of a photo except `Properties.Text`, and a text that someone writes there is
  not read. A photo whose section lacks a key still gets the built-in value, not that of this
  section: the style is taken once, when the photo is added. An older program reads such a file as
  before and leaves the section out when it saves, so the version of the format has not changed.
- `IniDocument` trims values and turns line breaks in them into spaces. Both files are written anew
  each time, so keys that the program does not know are lost. That is why a profile of a newer
  version is not opened.

**New photos do not replace files that no record names.** New and restored photos get their numbers
from one counter, and their pictures are named after those. `Profile::Open` first moves the counter
past the photos in the list. Then it lists `images`. `PhotoIdOfPicture` gives the number that a name
begins with, as in `00001-2.jpg`, and `IdCounterClearOf` moves the counter on until that number and
the million after it are free. A file with a number far above the counter does not move it.
Otherwise one such file could take the counter past nine digits. If `images` cannot be listed,
the profile is not opened, as when a file cannot be read. See
[decision 0010](decisions/0010-a-profile-that-cannot-be-read-or-saved.md#consequences).

**Changed pictures do not replace them either.** When a change gives a picture another name,
`PhotoLoader` adds a number to it while a file of that name is there
([section 9.4](#94-editing)). The counter does not look at `thumbs`, so a thumbnail of a new
number may be left from another picture. The loader therefore makes the thumbnail of every new
or restored photo (`PhotoTask::isNewPicture`). Only the photos of the list keep the one that is
there.

## 11. Pixels and scales

- The program is Per-Monitor V2 aware. **Positions are physical screen pixels, sizes are logical
  pixels** (96 DPI) times the scale of the monitor. Names such as `Px`, `ToLogical` and
  `ScaleForDpi` show the conversions.
- The side length of a photo is the width of a photo whose picture is wider than high, and the
  height of any other, without the shadow. The shadow lies around the photo, half of its width on
  every side, so another shadow changes only the window
  ([decision 0026](decisions/0026-the-side-of-a-photo-does-not-count-its-shadow.md)).
- A photo may be as large as a third of the shorter side of its monitor, in logical pixels
  (`MaxSideLengthFor`). The smallest side length is 72.
- With "adapt to resolution" a photo keeps its relative place and size on a changed monitor.
  Without it, it keeps its offset and size in logical pixels (`AdaptPlacement`).
- The fraction of a photo's position stays inside its bitmap. Otherwise the photo would wobble by a
  pixel while it is being turned.
- A photo that is upright, or turned by a right angle, is the exception: it is moved and resized by
  half a pixel at most, so that the line between the dark and the light half of its frame's edge
  lies on whole pixels of the screen. Its edge then looks the same on every side. Its picture fills
  the room that the frame leaves, stretched by a pixel at most.
- Dialogs convert the two edges of a control, not its position and width, so that neighbors never
  overlap after rounding (`DialogWindow::PxWidth`).

## 12. Files built into the program

`resources/content.rc` lists them under the resource type `POLARPINS`, and `win::FindContent` finds
them by name. The integration tests contain them too. They compare the list with the code, so an
unused or a missing file fails a test.

### 12.1 The help

The files of the help are `help.htm` in English and a page for each language file, such as
`help_ru.htm`, then the wallpaper and the logo that a page stands on, and the photos that its
pictures show.

The program reads a page itself (`core::ReadHelpPage`) and draws it (`render::HelpPageView`, in
`ui::HelpPane`): a page is in a small part of HTML, and has nothing that the reader does not know
([0083](decisions/0083-the-program-reads-the-pages-of-its-help-itself.md),
[0084](decisions/0084-direct2d-and-directwrite-draw-the-page-of-the-help.md),
[0085](decisions/0085-the-help-shows-its-page-without-a-browser.md)).

The parts below follow a page on its way to the screen. Which threads the help has, and how they
talk with the others, is in [section 7](#7-threads).

#### The pages

- The language key `HelpBrowser.Page` names the page of a language.
- A page of another language has the lines of the English one, with the same tags, ids, classes and
  links, and says its language in `<html lang>`, which is one of the `Locale=` names of its language
  file. It names menus, items, buttons and options as that file does. The tests compare the pages
  with each other and with the language files. See
  [decision 0032](decisions/0032-the-help-in-every-language-of-the-interface.md).
- The contents are the first comment of a page, one `Title=anchor` per line, with leading spaces for
  nesting. An anchor is the `id` of its heading. `%APPNAME%` is replaced by the name of the program.
- A topic is its heading, then its picture in a `figure` if it has one, then the text.
- The class of a `figure` says what is under the picture: `photo` for photos on the desktop,
  `taskbar` for the picture that ends with a piece of the taskbar, and `piece` for a part of a
  window, which lies on the color of the taskbar. `core::ReadHelpPage` names any other class as a
  problem, and the tests allow a page of the program none.
- `wallpaper.jxr` and `logo.png` are pictures of `site/pictures/wallpaper.svg` and of
  `resources/icons/app/app-48.svg`, which `tools/make_help_ground.py` makes.
- A file that the view asks for, as `logo.png`, the program has under its name alone
  (`core::HelpFileName`).

#### Reading a page

- **`core/help_page`.** `ReadHelpPage`: a page of the help as blocks of text and pictures
  (`HelpPage`), with the bold words, keys and links of each text, the version in the title, and
  what the page has that the reader does not know. The help window reads its page with it, and the
  tests every page
  ([decision 0083](decisions/0083-the-program-reads-the-pages-of-its-help-itself.md)).
- **`core/help_contents`.** The topics of the help, read from the contents of a page, the name under
  which the program has a file of a page, and what a link of the help may open: a site on the web,
  over HTTPS.

#### Layout and drawing

- **`core/help_look`, `core/help_text`.** How the help page looks, in numbers, which are those of
  the style sheet that the pages had while a browser showed them: `HelpLookFor` gives the sizes that
  change with the width of the pane, `HelpFrameOf` the room of a block and of its text,
  `HelpFigureOf` and `HelpFigureOfSize` the box of a picture, `HelpLettersOf` the font of a text.
  `HelpTextForLayout` gives the text of a block as DirectWrite gets it, with marks without a width
  where it would break a line at another place than the browser did, and says where the parts of the
  text are in it.
- **`render/help_page_view`.** `HelpPageView`: a page of the help laid out for a pane by DirectWrite
  and drawn into a bitmap of the pane by Direct2D, in logical pixels of the page. It gets its
  pictures by name from a function, and tells where a topic opens, which link is at a point, where a
  part of a text lies, where the lines of a block begin and which place of its text is under a
  point. It draws the link under the pointer, the one that the keyboard is on and what a search has
  found, and has the colors of a contrast theme, or a dark sheet in a dark window when it is told of
  one (`SetDark`: `render` cannot ask the palette). One thread makes and uses it, with COM started:
  `ui::HelpPane` has one. See
  [decision 0084](decisions/0084-direct2d-and-directwrite-draw-the-page-of-the-help.md).
- In a pane of 760 px and wider the page is a sheet of 800 px in the middle of the wallpaper, and
  the pictures stay in the text. See
  [decision 0018](decisions/0018-the-help-stands-on-the-desktop.md) and
  [decision 0025](decisions/0025-the-text-of-the-help-stays-in-the-middle.md).

#### The pane and the window

- **`ui/help_pane`.** `HelpPane`: the page in the help window, a child window with a
  `render::HelpPageView`. It scrolls with the wheel, the keys and its bar, follows the links with
  the mouse and the keyboard, marks what a search has found, keeps the way back and forward, and
  stays at its place when the window gets another width or the page another language. Its window
  tells it of a contrast theme and of the dark palette, for the page and for its scroll bar.
  `DrawAhead` draws the page for a size that the pane is going to have, before its window is shown
  ([decision 0085](decisions/0085-the-help-shows-its-page-without-a-browser.md)). It has its view
  make the pictures near the page ahead, and stops that when its window goes.
- **`core/help_search`, `core/help_travel`.** Finding words in the texts of a page
  (`FindHelpWords`), and moving about a page: the place of the reader as a block and a part of it
  (`HelpPlace`), which holds in another layout and in the page of another language, the way back and
  forward as a browser has it (`HelpHistory`), and the links in the order that the keyboard takes
  them (`NextHelpLink`).
- **`ui/help_host`, `ui/help_window`.** The help on its own thread; its contents, its search box and
  its page, which get the colors of the palette from it: the tree is a control of Windows in a theme
  of its own, and the search box one that the program draws (`StyleComboBoxWithField`). The window
  puts the name and the version of the program where the page has `%APPNAME%` and `%VERSION%`. The
  program tells the host what the pictures of the page need to know of it (`HelpSceneSetting`: the
  languages, and the icons of the notification area), again when the language changes.
- How the UI thread asks for a topic (`HelpHost::Show`), and what the threads of the help wait for,
  is in [7.1](#71-how-threads-talk).

#### The pictures that the program draws

- **The program draws the pictures of a page itself,** when the page shows them, in the language,
  the palette and the display scale that it has then
  ([0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md)). A page names one as
  `<img src="scene:photo_wnds" width="669" height="315">`, with the size that it has room for until
  it is drawn, in logical pixels. `ui::DrawHelpScene` draws it on the thread of the help: a window
  of the program that is made for the picture and never shown (`ui/window_picture`), a menu that the
  program draws as Windows 11 does (`ui/menu_picture`), or photos as the desktop shows them.
  `render::HelpPageView` asks for a picture when it shows it, and the pane lays the page out again
  where one came out in another size than the page said. The eight photos in the pictures are files
  of the program, in `resources/help/photos`: smaller copies, by `tools/make_help_photos.py`, of
  those in `tools/help_shots/photos`.
- **`ui/help_scenes`.** `DrawHelpScene`: a picture of the help by its name, drawn now, for the
  thread of the help and the one that makes its pictures ahead. `HelpScenes` lists the thirteen.
  Each makes what it shows, such as the Photo Manager with eight photos of `resources/help/photos`,
  and takes its picture.
- **`ui/window_picture`, `ui/menu_picture`.** What the pictures of the help are taken with.
  `PictureOfWindow`: a window of the program that was told to stay hidden
  (`TopLevelWindow::KeepHidden`) draws itself into a picture (`WM_PRINT`), and gets the title bar,
  the corners, the line and the shadow of Windows 11 around it. `PictureOfPart` gives a part of a
  control, `DrawPointer` the arrow of the mouse. `DrawMenu`: a menu of the program drawn as
  Windows 11 draws it, in the light, the dark and the contrast colors, with the item under the
  pointer marked.
- **`core/window_look`.** A window and a menu of Windows 11 in numbers, measured at eight display
  scales, for the pictures of the help
  ([decision 0116](decisions/0116-the-program-draws-the-pictures-of-its-help.md)): `TitleBarLookFor`
  and `LayOutTitleBar` say where the icon, the title and the three symbols of a title bar are, also
  in a contrast theme, `TitleSymbolMask` draws a symbol, and `MenuLookFor` and `LayOutMenu` give the
  rows of a menu.
- **`core/screen_picture`.** What a picture of a part of the screen is put together with: cutting
  and laying pictures over each other, the round corners, the line and the shadow of a window of
  Windows 11 (`ReplaceEdges`, `WithShadow`), the frame of a selection (`DrawMarquee`), and
  `TrimmedToLogicalPixels`, which gives a picture a size in whole logical pixels.
- **`render/title_bar`.** `DrawTitleBar`: the title bar of a window of Windows 11 as a picture, for
  the pictures of the help: the icon, the title written by DirectWrite where `core::LayOutTitleBar`
  puts it, and the symbols of the buttons, or their boxes in a contrast theme.
- **`render/help_page_view`.** A picture that the program draws comes to `HelpPageView` from a
  second function, by the name of its scene (`HelpScenePictures`): `DrawScenesFor` has those drawn
  that a part of the page shows, and `NeedsLayout` says that one came out in another size than the
  page gave it room for. `SetDark`, `SetContrast` and `ForgetScenes` drop the pictures, which are
  drawn again as the program looks then, and `SetScenes` gives it other ones, as for another
  language. A page that scrolls must not wait for a picture: with `MakeAhead`, the pictures that
  take long are made on a thread of their own (`help_pictures_ahead`), those that the program draws
  and the wallpaper at the sizes in which it lies under a picture. `LookAhead` says which the pane
  is near, up to two of its heights away, and `ReadyAPicture` takes one that is made: `HelpPane`
  calls the first whenever it has drawn the page, and the second by a timer while the page rests,
  since a picture of another size than the page gave it has the page laid out again.
- **`render/help_pictures_ahead`.** `HelpPicturesAhead`: pictures by their names, made on a thread
  of its own in the order that they are wanted in, and kept until they are taken or no longer
  wanted. Its window is told of each. Whoever asks for one that is not made makes it, and waits only
  for the one that is being made. The thread has COM, and is on the desktop of the thread that it
  was started from.
- `tools/make_screenshots.ps1` has the program draw all the pictures into files. It writes their
  sizes into the pages, and keeps copies as WebP files in `site/pictures/screenshots` of those that
  the README and the site show (`tools/pack_site_pictures.py`).

#### Screen readers

- **`core/help_access`.** What the parts of a page of the help are to a screen reader
  (`HelpAccessTree`): the page, its headings with their levels, texts, lists around their items,
  pictures named by what they show, and the links of each block. See
  [decision 0087](decisions/0087-screen-readers-get-the-help-page-as-a-tree-of-ui-automation.md).
- **`core/help_reading`.** The text of a page of the help as a screen reader reads it
  (`HelpReading`): every block a paragraph, a picture as what it shows, and where each letter, run
  of one look, word, line and paragraph begins, with the lines of the layout. See
  [decision 0088](decisions/0088-screen-readers-read-the-help-page-as-text.md).
- **`ui/help_pane_access`.** `HelpPaneAccess`: the page of a `HelpPane` for screen readers, as a
  document of UI Automation that its window gives (`WM_GETOBJECT`), with a tree of parts and its
  text (`ui/help_pane_text`). The parts are those of `core::HelpAccessTree`, each where the pane
  shows it; a link can be clicked and takes the keyboard, and any part can be brought into the pane.
  It keeps the place where a screen reader has put the reader, until the reader moves about the page
  by hand (`ReaderMoved`,
  [decision 0109](decisions/0109-a-screen-reader-puts-the-reader-at-a-place-of-the-help.md)). A new
  page or a pane that is gone leaves the old parts answering nothing
  ([decision 0087](decisions/0087-screen-readers-get-the-help-page-as-a-tree-of-ui-automation.md)).
- **`ui/help_pane_text`.** The parts of the text of a page for screen readers (`MakeHelpTextRange`):
  a range of `core::HelpReading` that a screen reader moves by letters, words, lines and paragraphs,
  reads, compares, asks where it is on the screen and puts the reader at
  ([decision 0088](decisions/0088-screen-readers-read-the-help-page-as-text.md)).
- The parts are COM objects of the program (`win::ComObject`), and UI Automation asks them on the
  thread of the help ([section 7](#7-threads)).

### 12.2 Languages

`ui/strings.inc` lists every text: an identifier, a key, the English text with `{}`
placeholders, and a shortcut. A language file has `[Main] Name=` and `[Strings]`, where `%s`, `%d`
and `%i` are the placeholders and `\n` is a line break. A translation with another number of
placeholders gives way to the English text. A file in the profile replaces a built-in language of
the same name. The name of a language is joined to the folder `languages`, so its file has to
have the name of a file by the rule for a picture (`core::IsPlainFileName`): a language named
with a path or after a device, such as `nul`, is none, whether the options, the command line or
the folder names it, and a backup does not unpack a language file with such a name.

Thirteen files are built in: `chinese_simplified`, `czech`, `french`, `german`, `italian`,
`japanese`, `korean`, `polish`, `portuguese_brazil`, `portuguese_portugal`, `russian`, `spanish`
and `ukrainian`. The name of a file is what the options save and what `--language=` takes, so it
does not change. Each has a help page of its own, in the same order `help_zh_cn.htm`,
`help_cs.htm`, `help_fr.htm`, `help_de.htm`, `help_it.htm`, `help_ja.htm`, `help_ko.htm`,
`help_pl.htm`, `help_pt_br.htm`, `help_pt_pt.htm`, `help_ru.htm`, `help_es.htm` and
`help_uk.htm`. A language file in the profile that names none shows the English help. See
[decision 0031](decisions/0031-ten-more-languages-of-the-interface.md),
[decision 0032](decisions/0032-the-help-in-every-language-of-the-interface.md), for Polish
[decision 0035](decisions/0035-polish-is-built-in.md) and for Czech
[decision 0036](decisions/0036-czech-is-built-in.md).

`[Main] Locale=` lists the languages of Windows that the file is for, by their names or the
beginning of one: `pt-BR`, or `pt-PT, pt`. A new profile, which has no settings yet, starts in the
language for the first of the languages that Windows shows its own texts in
(`win::PreferredUiLanguages`) that the program has one for (`core::LanguageForLocales`,
`LanguageCatalog::ForLocales`). English has no file and is for `en`, after all the files.
`--language=NAME` names the language instead. The choice is saved as `Language=` of the options
like one made in the Settings window, and Windows is not asked again. See
[decision 0029](decisions/0029-a-new-profile-starts-in-the-language-of-windows.md).

`[Main] Font=` names the font of the interface for a language that the font of Windows does not
suit. `chrome::InterfaceFont` takes it if it is installed, and the dialogs, the windows with bars
and the progress window make their fonts again when the language changes. Menus, tooltips and
title bars are drawn by Windows in its own font. Of the built-in languages, Japanese names
`Yu Gothic UI`, Chinese `Microsoft YaHei UI` and Korean `Malgun Gothic`. The installer names the
same fonts for Japanese and Chinese, in `[LangOptions]` of `packaging/windows/polarpins.iss`, and
none for Korean: see [decision 0034](decisions/0034-setup-names-fonts-and-a-dark-picture.md).

### 12.3 Icons

`resources/icons` has the drawings, with a README for each set. A toolbar icon is drawn
three times, for a grid of 16, 20 and 24 pixels, and the program reads frames of the drawings: a
PNG file of each icon at each of the ten sizes that an icon of 16 logical pixels has at the display
scales of Windows from 100% to 400% (`core::kIconFrames`). `tools/draw_toolbar_icons.py` writes the
drawings and has `polarpins_icon_frames` draw the frames. At a size that has no frame, as at a
custom scale, the program makes the icon from the next larger one
([decision 0115](decisions/0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)). The
icon of the program and those of the notification area are `.ico` files made by
`tools/make_icon.ps1`. So are the notes in `resources/notes`, the icons of the test programs and
the tools ([decision 0078](decisions/0078-the-tests-and-the-tools-have-notes-for-icons.md)).
`PolarPins.exe` has none of them.

### 12.4 The widths of windows, and access letters

No window has a width that fits one language. A dialog measures its labels and buttons
(`DialogWindow::TextWidth`, `ButtonWidth`) and lays itself out again in `OnLanguageChanged`, with
the widths that it had in English as the least ones. Which list of the options has the longest
line depends on the language, so the lists of words there, of the language, the mouse wheel and
the grid, all take the width of the widest of them (`OptionsWindow::MakeAsWideAsEachOther`). The
list of the thumbnail sizes holds numbers and stays narrow. The integration tests open the
windows in a made-up language with every text made longer, and in every built-in one
(`tests/integration/text_room.hpp`). See
[decision 0028](decisions/0028-windows-take-their-widths-from-their-texts.md).

A menu text marks its access letter with `&`, and a translation has as many marks as the English
text. No two items of one level of a menu may have the same letter: pressing it would only move
the selection between them. The tests walk the real menu bars of the Photo Manager, the Crop Board
and the help window in every language (`tests/integration/menu_letters.hpp`). The menus of a photo
and of the notification icon have no access letters.

## 13. Windows: classes and lifetime

| Class | Window |
| --- | --- |
| `PolarPins.Main` | The hidden main window |
| `PolarPins.Photo`, `PolarPins.ShadeWall`, `PolarPins.WheelGrab` | A photo, the dimming layer, the wheel grab |
| `PolarPins.Sdi` | The Photo Manager, the Crop Boards and the help |
| `PolarPins.Dialog` | Properties, color choosers, options and messages |
| `PolarPins.Progress`, `PolarPins.PhotoDrag` | Progress, and the cards that follow the pointer |
| `PolarPins.StatusStrip`, `PolarPins.CropCanvas`, `PolarPins.OptionsPanel`, `PolarPins.HelpPane` | Child windows |

- **Closing is not destroying.** `Close` hides a window and reports it. The object goes later, from
  a fresh message (`kPurgeMessage`, `Application::PurgeClosedWindows`), never from its own handler.
- A menu runs inside the message handler that shows it, and hands on every message meanwhile, also
  one that closes the program. So the menu of a photo is not shown from the handler of the
  photo's window, which may be destroyed under it: the request is posted (`kPhotoMenuMessage`), and
  the main window shows the menu once that handler has returned, if the photo is still there.
  `menuOpen_` marks an open menu.
- Menu commands that show a dialog or destroy a photo are posted in turn
  (`kDeferredCommandMessage`), so that the handler of the menu returns first. `dialogOpen_` keeps
  a second such command out.
- The program's own dialogs are modeless, but for one: the question about unsaved changes at
  exit waits for its answer, with every other window of the thread disabled
  (`MessageWindow::OpenAndWait`). The file dialogs of Windows are modal.

## 14. Where to change what

| To add | Change |
| --- | --- |
| A text | `ui/strings.inc` and every file in `resources/languages` |
| A label, a button or a check box in a dialog | Measure its text with `TextWidth` or `ButtonWidth`, place it in `OnLanguageChanged` too, and try the window with `test::CheckTextRoomAsLanguagesChange` |
| A built-in language | A file in `resources/languages`, a help page of its own, and every place that lists the languages: the steps are under the table |
| A setting | A member of `core::Settings` and its row in `OptionsWindow`: the steps are under the table |
| A property of a photo | `PhotoStyle`, its line in `DescribeStyle` of `core/profile_format.cpp`, the renderer, `StyleSummary` and `PropertiesWindow`. The default style gets it with them |
| A command of a menu | `Command` in `ui/commands.hpp`, its item, and what is done in `Application`: the steps are under the table |
| A toolbar icon | `ToolbarIcon` and `ResourceStem`, its drawing in `tools/draw_toolbar_icons.py`, which writes the drawings and the frames, and a line for each frame in `content.rc` |
| A test program or a tool | `polarpins_note` in `CMakeLists.txt` gives it an icon. For a new one, a drawing in `resources/icons/notes` and its line in `tools/make_icon.ps1`. `tools/check_repo.py` refuses a program that has no note |
| A probe | A folder of its own in `tools/probes` with its `main.cpp`, which asks `probe_session.hpp` first whether it may do anything. Its line in the list of the probes in `CMakeLists.txt`, which gives it a target with the name of the folder, the note `probes` and a place among those that `polarpins_probes` builds. In `tools/probe_in_sandbox.ps1`, its name among those that `-Probe` takes, its line in the list there, which says how its command line begins, what the session has to be like for it and which other files of the build it needs beside it, and its lines in the help. [Decision 0126](decisions/0126-the-probes-in-c-are-outside-the-usual-build-and-the-analysis.md) says what a probe is |
| A help topic | The comment, and a heading that has its `id`, in the page of every language |
| A help picture | A scene in `ui/help_scenes.cpp`, in `HelpScenes` and `DrawHelpScene`, and an `<img src="scene:...">` on the page of every language. `tools/make_screenshots.ps1` sets its size on the pages. A new photo in it goes through `tools/make_help_photos.py` into `content.rc` |
| A picture for the page in the Store | Its photos and its part of the screen in `tools/store_shots/scenes.py`, what is done for it in `tools/store_shots/session.ps1`, and a caption in every file of `packaging/store/listing` |
| A picture format | `kPictureFormats` in `core/pixel_buffer.cpp`. Windows needs a WIC codec for it |
| Something dragged on a picture | Draw it with `render::DrawHandle` and `chrome::HandleColorsOf` |
| A window | A file beside the others in `src/ui`, on `DialogWindow` or `SdiWindow` of `ui/toolkit` |
| A control | A file in `ui/toolkit`, with its colors from `chrome::Palette`: the steps are under the table |
| Slow work | `PhotoLoader` for pictures, `BackgroundTask` for anything else |
| A picture for the first start | A scene in `render/welcome_pictures.cpp`, its shape and place in `kPhotos` of `core/welcome.cpp`, `WelcomePicture` and `kWelcomeStack`, and a caption in `WelcomePhotoTask` of `app/photo_tasks.cpp` if it has one |

**A built-in language:**

1. A file in `resources/languages` that names its languages of Windows with `Locale=`, and a help
   page of its own, both in `content.rc`. `tools/make_screenshots.ps1` writes into the page how
   large its pictures are in that language.
2. `kBuiltIn` in `language_catalog.cpp`.
3. Its lines in the tests `BuiltInLanguagesFollowEnglish` and
   `EveryLanguageOfWindowsGetsItsBuiltInLanguage`.
4. The installer, `packaging/windows/polarpins.iss`, with a font in `[LangOptions]` if its pages
   need one.
5. The manifest of the package for the Store, `packaging/windows/AppxManifest.xml`, which
   `tools/check_repo.py` compares with the files.
6. The text for the Store in `packaging/store/listing` and the words in its pictures,
   `tools/store_shots/captions.toml`.
7. The lists of languages in the README, the changelog, the site and every help page.
8. The site in that language: its texts, its pages, its captions and its pictures of the windows,
   as [website.md](website.md#languages) says. `tools/check_repo.py` compares them with the files.
9. Look at pictures of its windows, see [lessons.md](lessons.md).

**A setting:**

1. A member of `core::Settings`.
2. Its line in `DescribeOptions` of `core/profile_format.cpp`.
3. Its key in the test `OptionsAreWrittenToTheKeysThatProfilesHave`.
4. Its row in `OptionsWindow`: the control, what it shows and what `Apply` reads from it.
5. `Application::ApplySettings` only if something has to happen at once when it changes
   ([decision 0061](decisions/0061-the-keys-of-the-options-are-named-once-and-the-settings-are-one-part.md)).

What the program remembers by itself is a member of `AppOptions` and a line in `DescribeOptions`.

**A command of a menu:**

1. `Command` in `ui/commands.hpp`, for the menus of the photos and of the tray icon and for the
   Photo Manager alike
   ([decision 0060](decisions/0060-the-commands-have-one-list-and-each-place-does-them-its-own-way.md)).
2. The item in `ui/menus.cpp`, or the item, the key and the case in `PhotoManagerWindow`, with the
   number that `CommandId` gives.
3. What is done, in `ShowMenuOfPhoto`, `OnTrayEvent`, `RunDeferredCommand` or `OnManagerCommand`
   of `Application`.

The smoke tests post the commands by their names, so the place in the list is free.

**A control:**

1. A file in `ui/toolkit`, which includes none of the windows.
2. Take its colors from `chrome::Palette`, black and white too, which are its `ink` and its `paper`,
   and no system color that Windows keeps light in its dark mode.
3. Look at all of its states, in the light palette, in the dark one and in a contrast theme.
