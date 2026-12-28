# 0007. The program draws its window chrome and dialog controls itself

Accepted, 2026-11.
[Decision 0112](0112-a-dark-palette-in-the-tones-of-windows-11.md) replaces one point of it: since
2026-12-25 the program has a dark palette, and follows the mode of Windows unless `--theme=dark`
or `--theme=light` names one.
[Decision 0115](0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md) replaces what it
says of the toolbar icons: they are frames of drawings of the program's own, one for each size,
and a disabled button on the dark bars shows a shade of its icon. Since
[decision 0085](0085-the-help-shows-its-page-without-a-browser.md) the help has no browser: the
program draws its page itself, in the colors of a contrast theme too. The rest of this record
holds.

## Context

Plain Win32 windows look bare and uneven on Windows 11: a gray menu bar, another gray for the
toolbars, dark lines, controls of different ages. The focus mark is a ring on one control and dotted
on the next. Some pictures of the theme are stretched when a window's scale is not that of the
system. The keyboard, screen readers and contrast themes must keep working.

## Decision

- **The standard controls stay** and keep their messages, keyboard and accessibility. Only their
  painting is replaced, by custom draw, owner draw or a subclass. For the slider, so is the handling
  of the mouse.
- **Windows and controls share the colors of `chrome::Palette`.** The bars have the tone of a
  Windows 11 title bar without an accent: 243, 243, 243, measured on build 26300. The title bar
  itself is left to Windows.
- **The menu bar** is painted in answer to the undocumented messages 0x0091 and 0x0092, with which
  the theme engine asks a window to draw it (`ui/toolkit/menu_bar`). If a later Windows stops
  sending them, the menu bar just gets its standard look back.
- **`SdiWindow`** paints the toolbars' background, highlights and separators, and has its own status
  bar. The Photo Manager draws the items of its list.
- **`DialogWindow`** lays controls on cards and gives all of them one focus ring.
- **Shapes are vectors**, so they are sharp at any scale. Toolbar icons are made from pictures of 32
  pixels, except those of 16.
- **The accent color of Windows** is used if the user turns it on. It is off by default. Text on it
  is white unless the contrast falls below 3:1 (`core::InkOn`).

**In a contrast theme** `CurrentPalette` takes everything from the system colors, and then:

| Windows draws | The program draws, in system colors |
| --- | --- |
| The menu bar, toolbar buttons and separators, push buttons, closed lists, borders of edit fields, items of the Photo Manager | Backgrounds and cards, check boxes, sliders, segmented buttons, color swatches, handles, the text and the icons of disabled toolbar buttons, the text of disabled labels |

The accent color setting has no effect there. The help page lets the browser apply the theme, and
gives its search marks system colors.

## Why not the alternatives

- **`MENUINFO.hbrBack`** is ignored by a themed menu bar. This was tried.
- **Coloring the title bar** would override the setting that shows the accent color there.
- **The theme's check boxes and chevrons:** the check box was stretched and blurred at 200%. A
  themed button fades between states, and halfway a chevron that changes direction becomes a cross.
- **The steps of WinUI between states,** about 5 levels of 255, went unnoticed on a real screen.
  States here are at least about 12 to 16 levels apart.
- **Single-color Fluent glyphs on the toolbars** were used at first. The colored Fugue icons
  replaced them, for tidy windows that are not all of one color.
- **Segoe UI Variable for headings** would put two typefaces into one window, and Windows 10 does
  not have it. Headings use the semibold family of the text font.
- **A dark theme** was left out on purpose. The program and its help are light unless a contrast
  theme is on.

## Consequences

- Take colors from the palette. One written as a number does not follow the accent setting or a
  contrast theme. Derive shades with `core::ShadeApart`, since plain darkening does nothing on a
  black contrast theme.
- A new control needs all its states: rest, hover, pressed, keyboard focus, disabled, dragged, its
  look in a contrast theme, and several scales.
- Drawing over a system control means knowing how it paints itself. The surprises found so far are
  in [lessons](../lessons.md), and most have a test.
- When the palette changes, every top-level window gets `WM_SYSCOLORCHANGE`
  (`chrome::NotifyPaletteChanged`) and has to pass it to its controls.
