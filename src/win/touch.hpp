// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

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

// What GetMessageExtraInfo has for a message of the mouse that Windows made from a finger. The
// tests mark their messages with it.
inline constexpr ULONG_PTR kFingerMark = 0xFF515780;

}  // namespace polarpins::win
