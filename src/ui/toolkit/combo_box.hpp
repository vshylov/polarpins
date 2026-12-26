// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::ui {

// Makes a drop-down list one of the program's own controls: when closed it has
// the body of a push button, with the same tones under the pointer and, for as
// long as its list is open, of a pressed one, a chevron drawn as a shape, and
// the ring of the keyboard focus around the whole control in place of the
// dotted rectangle inside its field. The owner of an owner-drawn list draws
// its items through DrawComboBoxItem. With a high contrast theme the control
// stays the way the system draws it.
void StyleComboBox(HWND comboBox);

// Makes a list with a field to type in one of the program's own controls: the frame of a text
// field (see StyleEditBox) around the field and the arrow, a chevron. While the pointer is over
// the arrow, where a press opens the list, and for as long as the list is open, the end of the
// box has the tones of a button. The box that Windows draws looks like none of the program's
// fields, and the theme that Windows has for it in the dark, that of its dialog for files, gives
// it a frame far brighter than anything of the program, around a lighter band. What shows behind
// the rounded corners comes from the parent's answer to WM_CTLCOLORSTATIC, and the color of the
// field from its answer to WM_CTLCOLOREDIT. With a high contrast theme the control stays the way
// the system draws it.
void StyleComboBoxWithField(HWND comboBox);

// Lets the wheel change the choice of a list only while the focus is on it or
// in its field. Under the pointer alone, the list hands the wheel on to its
// parent, so that a page scrolls past it. StyleComboBox does this too.
void TakeWheelOnlyWithFocus(HWND comboBox);

// Whether the item is the field of a closed list that StyleComboBox draws, as
// opposed to a line of the open list.
bool HasPlainComboBoxField(const DRAWITEMSTRUCT& item);

// How the text of an item is written.
enum class ItemText {
    // By DrawTextW, as the other texts of a window: Windows kerns the letters
    // and joins them where the font says so, takes a letter that the font
    // lacks from another font, and ends a text that is too long with an
    // ellipsis.
    Shaped,
    // Letter after letter as the font has them, without kerning and ligatures,
    // where Windows would add no more than those to the text, and as Shaped
    // elsewhere. This is for lines that are each in a font of their own:
    // shaping takes milliseconds for every font that the program has not
    // written in before, while the thread of the windows waits.
    Plain,
};

// Draws an item of such a list for WM_DRAWITEM: its text in the given font,
// set in from the left by textInset pixels. The lines of the open list show
// the selection; the field shows none and takes the color of the control.
void DrawComboBoxItem(const DRAWITEMSTRUCT& item, HFONT font, int textInset,
                      ItemText writing = ItemText::Shaped);

}  // namespace polarpins::ui
