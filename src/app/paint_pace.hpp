// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <chrono>
#include <functional>
#include <optional>

#include "win/window.hpp"

namespace polarpins::app {

// How long the windows are not painted again once they have been, while the work goes on. A
// thumbnail of the Photo Manager is handled in less time than the window takes to be painted.
inline constexpr std::chrono::milliseconds kPaintingPause{30};

// Has the windows of the thread painted while work goes on that comes message after message: the
// photos of a profile, and the photos that are drawn anew together. Windows asks a window to
// paint only when no message waits for its thread, and during that work one nearly always does.
// A menu that was opened meanwhile was shown and stayed an empty rectangle until the last photo
// was there. So each part of the work begins with Paint: a window is painted by the first
// message of the work that comes after it was shown.
class PaintPace {
public:
    // Paints what waits to be painted, and says whether anything did.
    using Painter = std::function<bool()>;
    using Clock = std::function<std::chrono::steady_clock::time_point()>;

    // The windows and the time are those of Windows, or the ones that a test has in their place.
    explicit PaintPace(Painter paint = &win::PaintWindowsOfThread,
                       Clock now = &std::chrono::steady_clock::now);

    // Paints the windows that wait for it, unless some were painted a moment ago. As long as
    // none waits, the next call asks again at once.
    void Paint();

private:
    Painter paint_;
    Clock now_;
    std::optional<std::chrono::steady_clock::time_point> paintedAt_;
};

}  // namespace polarpins::app
