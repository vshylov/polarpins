// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/loader_results.hpp"

#include <windows.h>

#include <algorithm>
#include <utility>
#include <variant>

namespace polarpins::app {

bool InputWaits() {
    return HIWORD(GetQueueStatus(QS_INPUT)) != 0;
}

LoaderResults::LoaderResults(InputProbe inputWaits, Clock now)
    : inputWaits_(std::move(inputWaits)), now_(std::move(now)) {}

void LoaderResults::Add(std::vector<PhotoResult> results) {
    const auto isPhoto = [](const PhotoResult& result) {
        return std::holds_alternative<PhotoLoaded>(result);
    };
    for (PhotoResult& result : results) {
        const auto place =
            isPhoto(result) ? waiting_.end() : std::ranges::find_if(waiting_, isPhoto);
        waiting_.insert(place, std::move(result));
    }
}

LoaderResults::Rest LoaderResults::HandleSlice(const Handler& handle) {
    deferred_ = false;
    const auto started = now_();
    while (!waiting_.empty()) {
        PhotoResult result = std::move(waiting_.front());
        waiting_.pop_front();
        handle(result);
        if (!waiting_.empty() && now_() - started >= kLoaderResultsSlice) {
            deferred_ = inputWaits_();
            return deferred_ ? Rest::AfterInput : Rest::AfterMessages;
        }
    }
    return Rest::None;
}

}  // namespace polarpins::app
