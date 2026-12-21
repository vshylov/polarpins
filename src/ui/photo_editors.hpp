// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/photo.hpp"
#include "core/photo_list.hpp"
#include "core/pixel_buffer.hpp"
#include "ui/confirm_delete_window.hpp"
#include "ui/crop_board.hpp"
#include "ui/photo_desk.hpp"
#include "ui/properties_window.hpp"

namespace polarpins::ui {

class PhotoEditorsListener {
public:
    // An editor gained or lost the foreground, so the shading may need to change.
    virtual void OnEditorsActivationChanged() = 0;
    // A window has closed. Call PurgeClosed from a fresh message.
    virtual void OnEditorsNeedPurge() = 0;
    virtual void OnStylesCommitted() = 0;
    // The look of new photos, which the Defaults button gives a photo as well.
    virtual core::PhotoStyle DefaultStyle() const = 0;
    // The window of the default style was closed with OK.
    virtual void OnDefaultStyleChosen(const core::PhotoStyle& style) = 0;
    // That window would show a picture of the user's in its sample. The side
    // is the longer one that it needs, in pixels. See DeliverStyleSample.
    virtual void OnStyleSampleNeeded(int side) = 0;
    // The colors chosen lately in a color chooser, the latest first, and
    // one more of them.
    virtual std::vector<core::Color> RecentColors() const = 0;
    virtual void OnColorChosen(core::Color color) = 0;
    virtual void OnPhotosDeleteConfirmed(std::vector<core::PhotoId> ids) = 0;
    virtual void OnConfirmDeleteOptionChanged(bool confirm) = 0;
    virtual void OnThumbnailNeeded(core::PhotoId id) = 0;
    virtual void OnCropPictureNeeded(core::PhotoId id, const std::filesystem::path& path,
                                     int token) = 0;
    virtual bool OnCropApplied(core::PhotoId id, PictureEdit edit) = 0;
    virtual void OnCropOptionsChanged(const CropBoardOptions& options) = 0;
    virtual void OnCropLoadFailed(const std::wstring& fileName) = 0;
    virtual void OnCropTooNarrow() = 0;
    virtual void OnCropHelp(const wchar_t* topic) = 0;

protected:
    ~PhotoEditorsListener() = default;
};

// The open property and delete-confirmation windows. Several can be open at
// once, one per distinct set of photos. The window of the default style is
// one of them, and there is one at most: it edits a copy of that style, which
// no photo follows, so no photo is attended by it.
class PhotoEditors final : public PropertiesDelegate,
                           public ConfirmDeleteDelegate,
                           public CropBoardDelegate {
public:
    // The list has the photos, and the desk shows them.
    PhotoEditors(const core::PhotoList& photos, PhotoDesk& desk, PhotoEditorsListener& listener);
    ~PhotoEditors();

    // With a centerIn rectangle the window opens in its middle, not beside the photos.
    void ShowProperties(std::vector<core::PhotoId> ids, core::PhotoId lead,
                        const core::ScreenRect* centerIn = nullptr);
    // Centered on the monitor under the cursor when centered is set.
    void ShowConfirmDelete(std::vector<core::PhotoId> ids, bool confirmEnabled,
                           bool centered = false);
    void ShowCropBoard(core::PhotoId id, const CropBoardOptions& options, bool centered = false);
    // Shows the given default style for editing. With a centerIn rectangle the
    // window opens in its middle, otherwise on the monitor of the pointer.
    void ShowDefaultStyle(const core::PhotoStyle& style,
                          const core::ScreenRect* centerIn = nullptr);
    void DeliverStyleSample(core::PixelBuffer pixels);
    void SetCropOptions(const CropBoardOptions& options);

    void DeliverThumbnail(core::PhotoId id, core::PixelBuffer pixels);
    void DeliverCropPicture(core::PhotoId id, int token, core::PixelBuffer pixels, int fullWidth,
                            int fullHeight);
    void OnPhotoRemoved(core::PhotoId id);

    // The photos that the given window is working on, if it is one of the editors and the
    // active one. Asked with the window that Windows names as the one in the foreground,
    // which may be an editor that it has already told otherwise: that one attends no photo.
    std::optional<std::vector<core::PhotoId>> AttendedBy(HWND window) const;

    void PurgeClosed();
    // Closes everything without keeping uncommitted changes.
    void CancelAll();

    // PropertiesDelegate
    std::optional<core::PhotoStyle> StyleOf(core::PhotoId id) const override;
    void ApplyStyle(core::PhotoId id, const core::PhotoStyle& style) override;
    core::PhotoStyle DefaultStyle() const override;
    void OnStylesChanged(const PropertiesWindow& source) override;
    void OnStylesCommitted() override;
    void OnEditorActivationChanged() override;
    void OnEditorClosed() override;
    std::vector<core::Color> RecentColors() const override;
    void OnColorChosen(core::Color color) override;

    // ConfirmDeleteDelegate
    void OnDeleteConfirmed(std::vector<core::PhotoId> ids) override;
    void OnConfirmDeleteOptionChanged(bool confirm) override;
    void OnThumbnailNeeded(core::PhotoId id) override;

    // CropBoardDelegate
    void OnCropPictureNeeded(CropBoardWindow& board, const std::filesystem::path& path,
                             int token) override;
    bool OnCropApplied(core::PhotoId id, PictureEdit edit) override;
    void OnCropOptionsChanged(const CropBoardOptions& options) override;
    void OnCropLoadFailed(const std::wstring& fileName) override;
    void OnCropTooNarrow() override;
    void OnCropHelp(const wchar_t* topic) override;

private:
    class DefaultStyleEditor;

    const core::PhotoList& photos_;
    PhotoDesk& desk_;
    PhotoEditorsListener& listener_;
    std::vector<std::unique_ptr<PropertiesWindow>> properties_;
    std::unique_ptr<DefaultStyleEditor> defaultStyle_;
    std::vector<std::unique_ptr<ConfirmDeleteWindow>> confirmations_;
    std::vector<std::unique_ptr<CropBoardWindow>> cropBoards_;
};

}  // namespace polarpins::ui
