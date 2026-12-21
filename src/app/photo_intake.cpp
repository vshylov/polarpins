// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/photo_intake.hpp"

#include <algorithm>
#include <format>
#include <utility>

#include "core/ui_text.hpp"
#include "ui/strings.hpp"

namespace polarpins::app {

std::wstring ImageErrorReason(render::ImageError error) {
    switch (error) {
        case render::ImageError::NotFound:
            return ui::strings::kErrorNotFound;
        case render::ImageError::Unreadable:
            return ui::strings::kErrorUnreadable;
        case render::ImageError::TooNarrow:
            return ui::strings::Format(ui::strings::kErrorTooNarrow, core::kMaxSideRatio);
        case render::ImageError::TooLarge:
            return ui::strings::kErrorTooLarge;
        default:
            return ui::strings::kErrorUnsupported;
    }
}

void PhotoIntake::Abandon(const core::PhotoRecord& record) {
    abandoned_[record.id] = record;
}

std::optional<core::PhotoRecord> PhotoIntake::FindAbandoned(core::PhotoId id) const {
    const auto found = abandoned_.find(id);
    if (found == abandoned_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::shared_ptr<LoadBatch> PhotoIntake::StartBatch(int total,
                                                   std::optional<core::PhotoRecord> inherited) {
    auto batch = std::make_shared<LoadBatch>();
    batch->total = total;
    batch->inherited = std::move(inherited);
    if (total > 1) {
        auto progress = std::make_unique<ui::ProgressWindow>(ui::strings::kProgressCaption, total,
                                                             [batch] { batch->canceled = true; });
        if (progress->Open()) {
            batch->progress = progress.get();
            progressWindows_.push_back(std::move(progress));
        }
    }
    return batch;
}

void PhotoIntake::RecordBatchFailure(const PhotoLoaded& result) {
    if (!result.batch) {
        return;
    }
    // A picture too long and narrow has been read: it is its shape that does not fit.
    const ui::strings::Text failure = result.error == render::ImageError::TooNarrow
                                          ? ui::strings::kErrorAddPhoto
                                          : ui::strings::kErrorOpenPhoto;
    result.batch->errors.push_back(ui::strings::Format(failure, result.sourceName) + L" " +
                                   ImageErrorReason(result.error));
}

void PhotoIntake::AdvanceBatch(const PhotoLoaded& result, win::Logger& log) {
    if (!result.batch) {
        return;
    }
    LoadBatch& batch = *result.batch;
    ++batch.finished;
    if (batch.progress) {
        batch.progress->SetProgress(batch.finished, result.sourceName);
    }
    if (batch.finished >= batch.total) {
        if (batch.progress) {
            batch.progress->Finish();
            batch.progress = nullptr;
        }
        pendingErrors_.insert(pendingErrors_.end(), batch.errors.begin(), batch.errors.end());
        log.Write(std::format("Batch finished: {} of {} failed", batch.errors.size(), batch.total));
    }
}

std::optional<std::wstring> PhotoIntake::TakePendingErrorText(size_t maxShown) {
    if (pendingErrors_.empty()) {
        return std::nullopt;
    }
    std::wstring text = core::ErrorListText(pendingErrors_, maxShown, ui::strings::kErrorMoreFiles);
    pendingErrors_.clear();
    return text;
}

void PhotoIntake::AddProgressWindow(std::unique_ptr<ui::ProgressWindow> window) {
    if (window) {
        progressWindows_.push_back(std::move(window));
    }
}

bool PhotoIntake::HandleProgressDialogMessage(MSG& message) {
    return std::ranges::any_of(progressWindows_, [&message](const auto& window) {
        return window->HandleDialogMessage(message);
    });
}

void PhotoIntake::PurgeClosedProgressWindows() {
    std::erase_if(progressWindows_, [](const auto& window) { return window->closed(); });
}

}  // namespace polarpins::app
