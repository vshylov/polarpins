// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>

#include "core/window_placement.hpp"

namespace polarpins::core {

// Which messages of the mouse are the trace of a finger on a touch screen.
//
// Windows moves its pointer to where a finger touches the screen, makes messages of the mouse
// from the touch, and marks them. The pointer then rests where the finger left the screen, and
// Windows goes on sending moves for it there, as it does for any pointer when a window under it
// has changed. Those are not marked. A control that took them for a pointer would show it over
// itself until a mouse moves, and a tablet may have none.
class FingerTrace {
public:
    // Whether a message of the mouse at this place of the screen is of a finger, or of the
    // pointer that rests where a finger left it. `marked`: Windows made the message from a
    // touch. A message from anywhere else is of a mouse, and ends the trace.
    bool Has(bool marked, ScreenPoint at);

private:
    std::optional<ScreenPoint> left_;
};

}  // namespace polarpins::core
