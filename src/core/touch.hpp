// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>

#include "core/geometry.hpp"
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

// Where a finger is on the screen, in pixels and parts of a pixel. Windows names the pixel, and
// the same place in the finer units of the touch screen: `device` is the range of those, and
// `display` the pixels that it lies over. Whole pixels are too coarse for two fingers that
// turn or resize a photo: a pixel more or less between fingers that are close makes the photo
// several pixels larger or smaller, back and forth with every move.
//
// The answer is the pixel itself if the finer place is not within a pixel of it: then the
// screen does not lie over the display as the ranges say.
PointF ExactPlace(ScreenPoint pixel, ScreenPoint fine, const ScreenRect& device,
                  const ScreenRect& display);

}  // namespace polarpins::core
