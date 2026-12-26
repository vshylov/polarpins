// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace polarpins::ui {

// What of a control answers the pointer.
enum class HoverPart {
    Whole,
    // The arrow of a drop-down list. In a list with a field to type in, only a press there opens
    // the list: one on the frame or in the gap before the arrow puts the caret into the field.
    Arrow,
};

// Lets a control that its owner draws show the pointer over it, which the
// system tells such a control nothing about: the control is redrawn when the
// pointer comes and when it goes, and IsHovered tells the painter which it is.
//
// A finger on a touch screen is no pointer, though Windows moves its pointer there and leaves
// it: see core::FingerTrace. A control is not marked for one.
void TrackHover(HWND control, HoverPart part = HoverPart::Whole);
bool IsHovered(HWND control);

// For a control of Windows that marks itself as under the pointer, as a button, a toolbar or
// a list does: keeps the trace of a finger from it. Without this, the control that a finger has
// touched stays marked until a mouse moves.
void KeepFingersFromHover(HWND control);

}  // namespace polarpins::ui
