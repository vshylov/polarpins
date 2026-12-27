// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/help_pictures_ahead.hpp"

#include <objbase.h>

#include <algorithm>
#include <memory>
#include <utility>

#include "win/failure.hpp"

namespace polarpins::render {

HelpPicturesAhead::HelpPicturesAhead(Maker maker, HWND window, UINT message)
    : window_(window), message_(message), maker_(std::make_shared<const Maker>(std::move(maker))) {}

HelpPicturesAhead::~HelpPicturesAhead() {
    {
        const std::scoped_lock lock(lock_);
        stopping_ = true;
    }
    changed_.notify_all();
    if (thread_.joinable()) {
        thread_.join();
    }
}

bool HelpPicturesAhead::IsWanted(std::wstring_view name) const {
    return std::ranges::find(wanted_, name) != wanted_.end();
}

// The first of the wanted pictures that is not made yet. Null if all are.
const std::wstring* HelpPicturesAhead::Next() const {
    const auto next = std::ranges::find_if(
        wanted_, [this](const std::wstring& name) { return !made_.contains(name); });
    return next == wanted_.end() ? nullptr : std::to_address(next);
}

void HelpPicturesAhead::Want(std::vector<std::wstring> names) {
    bool start = false;
    {
        const std::scoped_lock lock(lock_);
        if (names == wanted_) {
            return;  // as after most drawings of a page that scrolls
        }
        wanted_ = std::move(names);
        std::erase_if(made_, [this](const auto& made) { return !IsWanted(made.first); });
        start = !wanted_.empty() && !thread_.joinable();
    }
    if (start) {
        // A thread begins on the desktop of the program, which need not be the one of the
        // page: a test has its windows on a desktop of its own.
        thread_ = win::StartThread(
            [this, desktop = GetThreadDesktop(GetCurrentThreadId())] { Run(desktop); });
    }
    changed_.notify_all();
}

bool HelpPicturesAhead::Has(std::wstring_view name) const {
    const std::scoped_lock lock(lock_);
    return made_.contains(name);
}

std::optional<core::PixelBuffer> HelpPicturesAhead::Take(std::wstring_view name) {
    std::unique_lock lock(lock_);
    changed_.wait(lock, [this, name] { return makingForgotten_ || making_ != name; });
    std::erase(wanted_, name);
    const auto found = made_.find(name);
    if (found == made_.end()) {
        return std::nullopt;
    }
    std::optional<core::PixelBuffer> picture(std::move(found->second));
    made_.erase(found);
    return picture;
}

void HelpPicturesAhead::Forget() {
    {
        const std::scoped_lock lock(lock_);
        made_.clear();
        makingForgotten_ = making_.has_value();
    }
    changed_.notify_all();
}

void HelpPicturesAhead::Forget(Maker maker) {
    {
        const std::scoped_lock lock(lock_);
        maker_ = std::make_shared<const Maker>(std::move(maker));
    }
    Forget();
}

// Waits for a picture that is wanted and not made, and notes that it is being made. Nothing
// once the object goes.
std::optional<HelpPicturesAhead::Job> HelpPicturesAhead::WaitForJob() {
    std::unique_lock lock(lock_);
    changed_.wait(lock, [this] { return stopping_ || Next() != nullptr; });
    if (stopping_) {
        return std::nullopt;
    }
    making_ = *Next();
    makingForgotten_ = false;
    // With the maker of now: it may be another one before this picture is made.
    return Job{*making_, maker_};
}

// The picture is made. It is kept if it is still wanted and was not forgotten meanwhile.
void HelpPicturesAhead::Keep(std::wstring name, core::PixelBuffer picture) {
    {
        const std::scoped_lock lock(lock_);
        making_.reset();
        if (!std::exchange(makingForgotten_, false) && IsWanted(name)) {
            made_.insert_or_assign(std::move(name), std::move(picture));
            PostMessageW(window_, message_, 0, 0);
        }
    }
    changed_.notify_all();
}

void HelpPicturesAhead::Run(HDESK desktop) {
    // Before the thread has a window: it cannot change its desktop after that.
    SetThreadDesktop(desktop);
    // The pictures are decoded with WIC, as on the thread of the page.
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    // The lock is not held while a picture is made: the thread of the page goes on.
    for (std::optional<Job> job = WaitForJob(); job.has_value(); job = WaitForJob()) {
        core::PixelBuffer picture = (*job->maker)(job->name);
        Keep(std::move(job->name), std::move(picture));
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
}

}  // namespace polarpins::render
