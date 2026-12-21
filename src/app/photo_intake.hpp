// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app/photo_loader.hpp"
#include "core/profile_format.hpp"
#include "render/image_codec.hpp"
#include "ui/progress_window.hpp"
#include "win/logger.hpp"

namespace polarpins::app {

std::wstring ImageErrorReason(render::ImageError error);

// Tracks photos abandoned by a profile restore, whose files must be cleaned up
// once the loader finishes with them, batch progress windows and aggregated
// batch error messages. The photos that wait for their pictures are in
// core::PhotoList.
class PhotoIntake {
public:
    void Abandon(const core::PhotoRecord& record);
    std::optional<core::PhotoRecord> FindAbandoned(core::PhotoId id) const;
    const std::map<core::PhotoId, core::PhotoRecord>& abandoned() const { return abandoned_; }

    std::shared_ptr<LoadBatch> StartBatch(int total, std::optional<core::PhotoRecord> inherited);
    static void RecordBatchFailure(const PhotoLoaded& result);
    void AdvanceBatch(const PhotoLoaded& result, win::Logger& log);
    std::optional<std::wstring> TakePendingErrorText(size_t maxShown);

    void AddProgressWindow(std::unique_ptr<ui::ProgressWindow> window);
    bool HandleProgressDialogMessage(MSG& message);
    void PurgeClosedProgressWindows();

private:
    // All photos of a profile that has been replaced. The loader may still be
    // reading one of their pictures, which then cannot be deleted, or make a
    // thumbnail. So their files are deleted again when it is done with them.
    std::map<core::PhotoId, core::PhotoRecord> abandoned_;
    std::vector<std::unique_ptr<ui::ProgressWindow>> progressWindows_;
    std::vector<std::wstring> pendingErrors_;
};

}  // namespace polarpins::app
