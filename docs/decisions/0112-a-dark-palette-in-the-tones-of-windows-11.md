# 0112. A dark palette in the tones of Windows 11, with the dark title bars, menus and scroll bars of Windows

Accepted, 2026-12. On 2026-12-25 the owner chose the palette, from pictures of two, and that the
program follows the mode of Windows.

## Context

[Decision 0007](0007-own-chrome-and-controls.md) left a dark theme out on purpose. On 2026-12-24
the owner missed it on a computer that was set to the dark mode of Windows. The program paints
nearly everything in its windows itself, with the colors of `chrome::Palette`, so a dark look is
a second set of colors there. What Windows paints is another matter: a probe on 2026-12-25 showed
what it darkens by itself, and what only with calls that it does not document
([tried.md](../tried.md#the-dark-palette)).

The owner saw pictures of the windows in two palettes, made from a copy of the sources: one in
the neutral grays of Windows 11, and a bluish one, after the night sky of the help.

## Decision

- **The dark palette has the tones of a dark window of Windows 11.** The bars are 32, 32, 32:
  what Windows gives a dark title bar that has no accent color, as measured on build 26300. A
  sheet is 43, the gray of a dark menu of Windows, and the control color is 96, 205, 255, the
  blue of its checked boxes there. Where its content is, a window is darker than its bars, at 25,
  as a dark window of Explorer is.
- **`ink` and `paper` change places:** the ink is white and the paper black. The edges, the tones
  of the states and the gray of a disabled text are the ink laid thin over the bars, as in the
  light palette, so most of the drawing is the same code.
- **A plain button is lighter than what lies behind it,** by the ink at 15 of 255, and lighter
  again under the pointer, at 38, and when pressed, at 58. The tones lie over what is behind the
  button, not over the bars: on a sheet, the tone that the bars have under the pointer is nearly
  the sheet itself. The main button and a checked box darken under the pointer, and more when
  pressed, as those of Windows 11 do there.
- **What Windows keeps light in its dark mode comes from the palette there:** `field` and
  `fieldText` where the light palette has `COLOR_WINDOW` and `COLOR_WINDOWTEXT`, `GrayText` for
  `COLOR_GRAYTEXT`, and the text of the buttons of a toolbar. A dialog answers
  `WM_CTLCOLOREDIT` and `WM_CTLCOLORLISTBOX` itself, and the Photo Manager gives its list the
  colors.
- **A handle on a picture keeps its white disc and its dark blue dot** (`handle`). It lies on a
  picture, not on the bars.
- **With the accent color of Windows,** the controls take its second lighter shade, as Windows 11
  does on a dark background, where they take the darker one in the light palette.
- **A contrast theme wins.** With one, the palette is never the dark one.
- **What Windows draws is dark with the palette,** in three ways (`win/dark_mode`):
  - The title bar by `DWMWA_USE_IMMERSIVE_DARK_MODE`, which is documented. It is 32, 32, 32
    there, the tone of the bars.
  - The scroll bars and the hints by `SetWindowTheme` with the class `DarkMode_Explorer`. The
    function is documented, the name is not: it is the theme of a dark window of Explorer.
  - The menus by two functions that `uxtheme.dll` exports by number alone, 135
    (`SetPreferredAppMode`) and 136 (`FlushMenuThemes`). Windows documents no way to ask for
    dark menus, and its own programs and many others call these. They are called only from
    Windows 10 version 1903, where the numbers are what they are today.

  Where one of the three does not work, on an older or a later Windows, that part stays light
  and nothing else changes. The menu bar was drawn the same way from the start, on two messages
  that are not documented (decision 0007).
- **The line that Windows draws under a menu bar gets the color of the bars.** It has the color
  of a light menu, and was a bright stripe between the dark menu bar and the dark toolbar.
- **The program follows the mode of Windows.** Its windows are dark while Windows has its
  applications dark, under Personalization > Colors, "Choose your mode", and change with that
  choice while the program runs: Windows tells of it with `WM_SETTINGCHANGE` and
  `ImmersiveColorSet`, as of its accent color. `--theme=dark` and `--theme=light` on the
  command line name a palette that holds whatever Windows has. The Settings offer nothing: the
  owner chose that the program does as Windows does.
- **Still light:** the page of the help with its contents and its search, the progress bar, and
  the message boxes of Windows. The dialog for files follows the mode of Windows by itself, so
  it agrees with the program unless the command line names the other palette.

## Why not the alternatives

- **A bluish palette.** Windows draws the title bar and the menus in its neutral grays, which do
  not match bluish bars. Coloring the title bar is what decision 0007 turned down.
- **The faces of the light palette with ink and paper changed.** A light button is the paper at
  179 of 255 over the dialog. Black at that share over dark bars is a hole, and a button of
  Windows 11 is lighter than a dark dialog.
- **The tone of the bars under the pointer for a button on a sheet.** It is 49 on 43, and steps
  of a few levels went unnoticed on a real screen (decision 0007).
- **Drawing the menus oneself,** as owner-drawn items. The frame and the shadow of a menu stay
  those of Windows, a screen reader gets less of an item that the program draws, and every menu
  of the program would need it, also that of a photo and of the icon in the notification area.
- **Light menus in dark windows.** The owner tried the build on 2026-12-25, before the menus
  were dark, and found the menu too harsh: a white menu opened from a dark menu bar, which lay
  below a light title bar.
- **Softer text in the menu bar,** as Total Commander has it, at 220 of 255. With the title
  bar dark and the line gone, the bar is as quiet as the toolbar under it, which has the same
  white text. Left as it is until someone has looked at it again.

## Consequences

- A control has its states in two palettes now, besides a contrast theme. Look at the dark ones
  on the bars and on a sheet.
- A system color in a control is a light color in the dark palette too: `COLOR_WINDOW` and the
  others do not change with the dark mode of Windows.
- The two numbers of `uxtheme.dll` are the only calls of the program that Windows does not
  document at all. If a later Windows gives them another meaning, `win::UseDarkMenus` is the
  place to stop calling them.
- Whatever starts the program to look at its windows names a palette: the smoke tests and the
  pictures for the Store start it with `--theme=light`. The test programs and
  `polarpins_help_shots` do not ask Windows, and are light unless they turn the palette on.
- What is left is in the [roadmap](../roadmap.md): the page of the help, the progress bar and
  the message boxes of Windows.
