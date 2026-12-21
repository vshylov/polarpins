// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <map>
#include <memory>
#include <vector>

#include "core/photo.hpp"
#include "core/pixel_buffer.hpp"
#include "render/picture.hpp"
#include "ui/message_window.hpp"

namespace polarpins::ui {

class ConfirmDeleteDelegate {
public:
    // The list must be a copy. The window is still open at this point, and takes
    // each photo out of its own list as the photo is deleted.
    virtual void OnDeleteConfirmed(std::vector<core::PhotoId> ids) = 0;
    virtual void OnConfirmDeleteOptionChanged(bool confirm) = 0;
    virtual void OnThumbnailNeeded(core::PhotoId id) = 0;
    virtual void OnEditorActivationChanged() = 0;

protected:
    ~ConfirmDeleteDelegate() = default;
};

// Asks before deleting photos. Beside the question lies a miniature of the
// photo in its white frame, on a second one when there are several, and it
// goes through the photos in question.
class ConfirmDeleteWindow final : public MessageWindow {
public:
    ConfirmDeleteWindow(std::vector<core::PhotoId> ids, bool confirmEnabled,
                        ConfirmDeleteDelegate& delegate);
    ~ConfirmDeleteWindow() override;

    // Opens beside the photos, or without a subject centered on the monitor
    // under the cursor.
    bool Ask(const core::ScreenRect* subject);

    const std::vector<core::PhotoId>& ids() const { return ids_; }
    bool HasSamePhotos(std::vector<core::PhotoId> ids) const;
    void SetThumbnail(core::PhotoId id, core::PixelBuffer pixels);
    // Returns false when no photos are left.
    bool RemovePhoto(core::PhotoId id);

protected:
    void OnCommand(int id, int code, HWND control) override;
    void OnCreateControls() override;
    int HeightBelowText() const override;
    void OnLayoutBelowText(const LogicalRect& area) override;
    void OnLanguageChanged() override;
    void PaintIcon(HDC dc, const RECT& rect) override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    std::wstring MessageText() const;
    int DontAskWidth() const;

    std::vector<core::PhotoId> ids_;
    bool confirmEnabled_;
    ConfirmDeleteDelegate& delegate_;
    std::map<core::PhotoId, std::unique_ptr<render::Picture>> thumbnails_;
    size_t iconIndex_ = 0;
    HWND dontAsk_ = nullptr;
};

}  // namespace polarpins::ui
