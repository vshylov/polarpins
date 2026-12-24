// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <optional>
#include <vector>

#include "core/geometry.hpp"

namespace polarpins::win {

// Whether the message is one of the mouse that is the trace of a finger on a touch screen: made
// by Windows from a touch, or sent for the pointer where a finger left it. core::FingerTrace
// says why a window must not take those for a pointer over it. False for any other message, and
// for the wheel.
//
// Every thread has one trace, and it follows the messages that it is asked about. So ask about
// every message of the mouse that a window gets, also about those that it does nothing else
// with. Window does that for the windows of the program, and a procedure that is put before
// one of a control has to do it itself.
bool MouseIsAFinger(HWND window, UINT message, LPARAM lParam);

// Has Windows tell the window in WM_GESTURE of two fingers that move together, or that spread
// and pinch, and leave one finger to the messages of the mouse. By itself, Windows scrolls a
// window that has scroll bars with one finger, and turns the wheel with Ctrl held for two that
// spread. Call it when WM_GESTURENOTIFY comes.
void TakeTwoFingers(HWND window);

// Two fingers on a touch screen, as one WM_GESTURE tells of them.
struct TwoFingers {
    POINT middle{};      // between them, on the screen
    double apart = 0;    // how far from each other, or 0 if they move together
    bool first = false;  // what they do begins with this message
};

// What lParam of WM_GESTURE names, if it is of two fingers as TakeTwoFingers asks for them. It is
// freed then. Anything else is left to DefWindowProc, which frees it too.
std::optional<TwoFingers> TwoFingersOf(LPARAM lParam);

// Has Windows make nothing of several fingers by itself for the window: no WM_GESTURE, and so
// no wheel with Ctrl held for two that spread. Every finger still comes with WM_POINTERDOWN,
// WM_POINTERUPDATE and WM_POINTERUP, and the first of them as the mouse as well. Call it when
// WM_GESTURENOTIFY comes.
void TakeNoGestures(HWND window);

// The finger that a message WM_POINTERDOWN or WM_POINTERUPDATE tells of: the number that
// Windows gives it while it is on the screen, and where it is there, in pixels. Nothing for a
// pen or a mouse.
struct Finger {
    UINT32 id = 0;
    core::PointF at{};
};
std::optional<Finger> FingerOf(WPARAM wParam, LPARAM lParam);

// The fingers that touch the window of a message WM_POINTERDOWN or WM_POINTERUPDATE at the
// moment that it tells of: the finger of the message first, then the others. Windows sends a
// message for each finger, also when they moved at the same moment, and a window that is slow
// gets only the last place of each. So one finger alone would be where it is while the other is
// still where it was, and what follows two of them would jump with every message. Empty for a
// pen or a mouse.
//
// The places are as exact as the touch screen tells them, with parts of a pixel: see
// core::ExactPlace. A screen that tells of one finger only gives the pixel of that one.
std::vector<Finger> FingersOf(WPARAM wParam, LPARAM lParam);

// What GetMessageExtraInfo has for a message of the mouse that Windows made from a finger. The
// tests mark their messages with it.
inline constexpr ULONG_PTR kFingerMark = 0xFF515780;

}  // namespace polarpins::win
