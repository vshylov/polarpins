// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <chrono>
#include <deque>
#include <functional>
#include <vector>

#include "app/photo_loader.hpp"

namespace polarpins::app {

// How long the loader's results are handled before something else gets its turn.
inline constexpr std::chrono::milliseconds kLoaderResultsSlice{30};

// Whether the mouse or the keyboard wait for the thread that asks.
bool InputWaits();

// The results that the main window has taken from the loader and not handled yet, the oldest
// first. The loader reads several pictures at a time, and each one is a photo to draw on the
// thread of the windows. So only a part of them is handled at once: that thread shares its input
// with the desktop, which would stand still for as long as all the photos of a profile take, and
// the Photo Manager is told of the photos by a message that would wait as long.
class LoaderResults {
public:
    // When the caller is to come back for the results that a slice has left.
    enum class Rest {
        None,           // none is left
        AfterMessages,  // with a message that it posts to itself, behind those that wait already
        AfterInput,     // with a timer: it comes after the input that waits, a message would not
    };

    using Handler = std::function<void(PhotoResult&)>;
    using InputProbe = std::function<bool()>;
    using Clock = std::function<std::chrono::steady_clock::time_point()>;

    // The input and the time are those of Windows, or the ones that a test has in their place.
    explicit LoaderResults(InputProbe inputWaits = &InputWaits,
                           Clock now = &std::chrono::steady_clock::now);

    // Behind those that wait already. Only what was asked for a photo that is there, as its
    // thumbnail is, goes before the photos that are to come, as it does in the loader.
    void Add(std::vector<PhotoResult> results);

    // Gives the results to the handler one after another, until none is left or the slice of time
    // is over, and says when to go on.
    Rest HandleSlice(const Handler& handle);

    // The last slice has left results to the input, so the caller is waiting for its timer.
    bool deferred() const { return deferred_; }

    // Those that wait, for a program that closes: it does not handle them as usual anymore.
    std::deque<PhotoResult>& waiting() { return waiting_; }

private:
    InputProbe inputWaits_;
    Clock now_;
    std::deque<PhotoResult> waiting_;
    bool deferred_ = false;
};

}  // namespace polarpins::app
