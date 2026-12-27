// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <condition_variable>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "core/pixel_buffer.hpp"

namespace polarpins::render {

// The pictures of a page of the help that take long to make, made before the page shows them,
// on a thread of their own. A picture that the program draws takes tens of milliseconds, and
// the wallpaper at one more size a hundred, while a page that scrolls is drawn every ten: made
// on the thread of the page, each was a moment in which the page stood still.
//
// The page says which pictures it is near, the nearest first (Want). They are made in that
// order and kept until the page takes them (Take) or no longer wants them. All of this but the
// making is for one thread, the one of the page.
class HelpPicturesAhead {
public:
    // Makes a picture by its name. It is called on the thread of this object, which has COM
    // and makes its windows on the desktop of the thread that the object was made on. The
    // thread of the page goes on meanwhile, so it holds what it needs itself.
    using Maker = std::function<core::PixelBuffer(std::wstring_view name)>;

    // `window` gets `message` posted whenever a picture that is wanted has been made.
    HelpPicturesAhead(Maker maker, HWND window, UINT message);
    // Waits for the picture that is being made.
    ~HelpPicturesAhead();
    HelpPicturesAhead(const HelpPicturesAhead&) = delete;
    HelpPicturesAhead& operator=(const HelpPicturesAhead&) = delete;

    // The pictures to make, the first of them first. What was made and is not among them any
    // more is thrown away, and what was to be made and is not is left.
    void Want(std::vector<std::wstring> names);
    // Whether the picture is made, so that Take gives it at once.
    bool Has(std::wstring_view name) const;
    // The picture, which is given away with this. If it is being made, this waits for it:
    // that is sooner than making it once more. Nothing if it is not made: whoever asks makes
    // it then, and it is no longer wanted here.
    std::optional<core::PixelBuffer> Take(std::wstring_view name);
    // What the pictures show has changed: those that are made or being made are thrown away,
    // and what is wanted is made again, with another maker if one is given.
    void Forget();
    void Forget(Maker maker);

private:
    // A picture for the thread to make, and what makes it.
    struct Job {
        std::wstring name;
        std::shared_ptr<const Maker> maker;
    };

    void Run(HDESK desktop);
    std::optional<Job> WaitForJob();
    void Keep(std::wstring name, core::PixelBuffer picture);
    const std::wstring* Next() const;
    bool IsWanted(std::wstring_view name) const;

    const HWND window_;
    const UINT message_;
    mutable std::mutex lock_;  // for all that follows, but the thread itself
    std::condition_variable changed_;
    std::shared_ptr<const Maker> maker_;
    std::vector<std::wstring> wanted_;
    std::map<std::wstring, core::PixelBuffer, std::less<>> made_;
    // What the thread is making, and whether that has been forgotten meanwhile.
    std::optional<std::wstring> making_;
    bool makingForgotten_ = false;
    bool stopping_ = false;
    std::thread thread_;  // started by the first picture that is wanted
};

}  // namespace polarpins::render
