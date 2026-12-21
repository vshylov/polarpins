// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/photo_editors.hpp"

#include <algorithm>

#include "core/photo_style.hpp"
#include "ui/toolkit/top_level_window.hpp"

namespace polarpins::ui {

// The window of the default style and the copy of that style which it edits.
// The copy becomes the default style when the window is closed with OK, and
// is dropped with the window otherwise.
class PhotoEditors::DefaultStyleEditor final : public PropertiesDelegate {
public:
    DefaultStyleEditor(PhotoEditorsListener& listener, core::PhotoStyle style)
        : listener_(listener),
          style_(std::move(style)),
          window_({kNoPhoto}, kNoPhoto, *this, PropertiesSubject::DefaultStyle) {}

    PropertiesWindow& window() { return window_; }

    // PropertiesDelegate
    std::optional<core::PhotoStyle> StyleOf(core::PhotoId) const override { return style_; }
    void ApplyStyle(core::PhotoId, const core::PhotoStyle& style) override { style_ = style; }
    // What the program itself gives a photo.
    core::PhotoStyle DefaultStyle() const override { return {}; }
    void OnStylesChanged(const PropertiesWindow&) override {}
    void OnStylesCommitted() override {
        listener_.OnDefaultStyleChosen(core::WithoutCaption(style_));
    }
    void OnEditorActivationChanged() override { listener_.OnEditorsActivationChanged(); }
    void OnEditorClosed() override { listener_.OnEditorsNeedPurge(); }
    std::vector<core::Color> RecentColors() const override { return listener_.RecentColors(); }
    void OnColorChosen(core::Color color) override { listener_.OnColorChosen(color); }

private:
    PhotoEditorsListener& listener_;
    core::PhotoStyle style_;  // before the window, which asks for it as it is made
    PropertiesWindow window_;
};

PhotoEditors::PhotoEditors(const core::PhotoList& photos, PhotoDesk& desk,
                           PhotoEditorsListener& listener)
    : photos_(photos), desk_(desk), listener_(listener) {}

PhotoEditors::~PhotoEditors() = default;

void PhotoEditors::ShowProperties(std::vector<core::PhotoId> ids, core::PhotoId lead,
                                  const core::ScreenRect* centerIn) {
    for (const auto& window : properties_) {
        if (!window->closed() && window->HasSamePhotos(ids)) {
            window->BringToForeground();
            return;
        }
    }
    const std::optional<core::ScreenRect> subject = desk_.BoundsOf(ids);
    if (!subject) {
        return;
    }
    auto window = std::make_unique<PropertiesWindow>(std::move(ids), lead,
                                                     static_cast<PropertiesDelegate&>(*this));
    window->SetClosedHandler([this] { listener_.OnEditorsNeedPurge(); });
    const POINT center{(subject->left + subject->right) / 2, (subject->top + subject->bottom) / 2};
    PropertiesWindow& added = *window;
    properties_.push_back(std::move(window));
    const bool opened = centerIn ? added.Open(*centerIn, *centerIn, true)
                                 : added.Open(*subject, WorkAreaAt(center));
    if (!opened) {
        properties_.pop_back();
    }
    listener_.OnEditorsActivationChanged();
}

void PhotoEditors::ShowDefaultStyle(const core::PhotoStyle& style,
                                    const core::ScreenRect* centerIn) {
    if (defaultStyle_ && !defaultStyle_->window().closed()) {
        defaultStyle_->window().BringToForeground();
        return;
    }
    defaultStyle_ = std::make_unique<DefaultStyleEditor>(listener_, style);
    PropertiesWindow& window = defaultStyle_->window();
    window.SetClosedHandler([this] { listener_.OnEditorsNeedPurge(); });
    POINT cursor{};
    GetCursorPos(&cursor);
    const core::ScreenRect area = centerIn ? *centerIn : WorkAreaAt(cursor);
    if (!window.Open(area, area, true)) {
        defaultStyle_.reset();
        return;
    }
    listener_.OnStyleSampleNeeded(window.SamplePictureSide());
    listener_.OnEditorsActivationChanged();
}

void PhotoEditors::DeliverStyleSample(core::PixelBuffer pixels) {
    if (defaultStyle_ && !defaultStyle_->window().closed()) {
        defaultStyle_->window().SetSamplePicture(std::move(pixels));
    }
}

void PhotoEditors::ShowCropBoard(core::PhotoId id, const CropBoardOptions& options, bool centered) {
    for (const auto& window : cropBoards_) {
        if (!window->closed() && window->id() == id) {
            window->BringToForeground();
            return;
        }
    }
    const std::optional<core::PhotoRecord> record = photos_.ShownRecord(id);
    const std::optional<core::ScreenRect> subject = desk_.BoundsOf({id});
    if (!record || !subject) {
        return;
    }
    auto window = std::make_unique<CropBoardWindow>(id, record->crop, options,
                                                    static_cast<CropBoardDelegate&>(*this));
    window->SetClosedHandler([this] { listener_.OnEditorsNeedPurge(); });
    window->SetActivationHandler([this] { listener_.OnEditorsActivationChanged(); });
    CropBoardWindow& added = *window;
    cropBoards_.push_back(std::move(window));
    POINT anchor{(subject->left + subject->right) / 2, (subject->top + subject->bottom) / 2};
    if (centered) {
        GetCursorPos(&anchor);
    }
    const core::ScreenRect area = WorkAreaAt(anchor);
    if (!added.Open(*subject, area, centered)) {
        cropBoards_.pop_back();
    }
}

void PhotoEditors::SetCropOptions(const CropBoardOptions& options) {
    for (const auto& window : cropBoards_) {
        if (!window->closed()) {
            window->SetOptions(options);
        }
    }
}

void PhotoEditors::DeliverCropPicture(core::PhotoId id, int token, core::PixelBuffer pixels,
                                      int fullWidth, int fullHeight) {
    for (const auto& window : cropBoards_) {
        if (!window->closed() && window->id() == id) {
            window->DeliverPicture(token, std::move(pixels), fullWidth, fullHeight);
            return;
        }
    }
}

void PhotoEditors::OnCropPictureNeeded(CropBoardWindow& board, const std::filesystem::path& path,
                                       int token) {
    listener_.OnCropPictureNeeded(board.id(), path, token);
}

bool PhotoEditors::OnCropApplied(core::PhotoId id, PictureEdit edit) {
    return listener_.OnCropApplied(id, std::move(edit));
}

void PhotoEditors::OnCropOptionsChanged(const CropBoardOptions& options) {
    SetCropOptions(options);
    listener_.OnCropOptionsChanged(options);
}

void PhotoEditors::OnCropLoadFailed(const std::wstring& fileName) {
    listener_.OnCropLoadFailed(fileName);
}

void PhotoEditors::OnCropTooNarrow() {
    listener_.OnCropTooNarrow();
}

void PhotoEditors::OnCropHelp(const wchar_t* topic) {
    listener_.OnCropHelp(topic);
}

void PhotoEditors::ShowConfirmDelete(std::vector<core::PhotoId> ids, bool confirmEnabled,
                                     bool centered) {
    for (const auto& window : confirmations_) {
        if (!window->closed() && window->HasSamePhotos(ids)) {
            window->BringToForeground();
            return;
        }
    }
    const std::optional<core::ScreenRect> subject = desk_.BoundsOf(ids);
    if (!subject) {
        return;
    }
    auto window = std::make_unique<ConfirmDeleteWindow>(std::move(ids), confirmEnabled,
                                                        static_cast<ConfirmDeleteDelegate&>(*this));
    window->SetClosedHandler([this] { listener_.OnEditorsNeedPurge(); });
    ConfirmDeleteWindow& added = *window;
    confirmations_.push_back(std::move(window));
    if (!added.Ask(centered ? nullptr : &*subject)) {
        confirmations_.pop_back();
    }
    listener_.OnEditorsActivationChanged();
}

void PhotoEditors::DeliverThumbnail(core::PhotoId id, core::PixelBuffer pixels) {
    // Only one window can use the buffer, and the same photo in two
    // confirmations is rare enough for the second to stay without a picture.
    for (const auto& window : confirmations_) {
        const auto& ids = window->ids();
        if (!window->closed() && std::ranges::find(ids, id) != ids.end()) {
            window->SetThumbnail(id, std::move(pixels));
            return;
        }
    }
}

void PhotoEditors::OnPhotoRemoved(core::PhotoId id) {
    for (const auto& window : properties_) {
        if (!window->closed() && window->Contains(id) && !window->RemovePhoto(id)) {
            window->Cancel();
        }
    }
    for (const auto& window : confirmations_) {
        if (!window->closed() && !window->RemovePhoto(id)) {
            window->Dismiss();
        }
    }
    for (const auto& window : cropBoards_) {
        if (!window->closed() && window->id() == id) {
            window->Dismiss();
        }
    }
}

std::optional<std::vector<core::PhotoId>> PhotoEditors::AttendedBy(HWND window) const {
    if (!window) {
        return std::nullopt;
    }
    for (const auto& editor : properties_) {
        if (!editor->closed() && editor->IsActiveIn(window) && !IsIconic(editor->hwnd())) {
            return editor->ids();
        }
    }
    // The window may have been told that it is no longer the active one, and still be named
    // as the one in the foreground: see TopLevelWindow::active.
    const auto attends = [window](const TopLevelWindow& editor) {
        return !editor.closed() && editor.hwnd() == window && editor.active() && !IsIconic(window);
    };
    for (const auto& editor : confirmations_) {
        if (attends(*editor)) {
            return editor->ids();
        }
    }
    for (const auto& editor : cropBoards_) {
        if (attends(*editor)) {
            return std::vector<core::PhotoId>{editor->id()};
        }
    }
    return std::nullopt;
}

void PhotoEditors::PurgeClosed() {
    std::erase_if(properties_, [](const auto& window) { return window->closed(); });
    std::erase_if(confirmations_, [](const auto& window) { return window->closed(); });
    // A board that shows its open dialog is disabled, and is still at work on
    // it however it was closed. It goes later.
    std::erase_if(cropBoards_, [](const auto& window) {
        return window->closed() && IsWindowEnabled(window->hwnd());
    });
    for (const auto& window : properties_) {
        window->DestroyClosedChoosers();
    }
    if (defaultStyle_ && defaultStyle_->window().closed()) {
        defaultStyle_.reset();
    } else if (defaultStyle_) {
        defaultStyle_->window().DestroyClosedChoosers();
    }
}

void PhotoEditors::CancelAll() {
    for (const auto& window : properties_) {
        window->Cancel();
    }
    if (defaultStyle_) {
        defaultStyle_->window().Cancel();
    }
    for (const auto& window : confirmations_) {
        window->Dismiss();
    }
    for (const auto& window : cropBoards_) {
        window->Dismiss();
    }
}

std::optional<core::PhotoStyle> PhotoEditors::StyleOf(core::PhotoId id) const {
    return photos_.StyleOf(id);
}

void PhotoEditors::ApplyStyle(core::PhotoId id, const core::PhotoStyle& style) {
    desk_.SetStyle(id, style);
}

core::PhotoStyle PhotoEditors::DefaultStyle() const {
    return listener_.DefaultStyle();
}

void PhotoEditors::OnStylesChanged(const PropertiesWindow& source) {
    for (const auto& window : properties_) {
        if (window.get() == &source || window->closed()) {
            continue;
        }
        const auto& ids = window->ids();
        const bool shared =
            std::ranges::any_of(ids, [&source](core::PhotoId id) { return source.Contains(id); });
        if (shared) {
            window->RefreshControls();
        }
    }
}

void PhotoEditors::OnStylesCommitted() {
    listener_.OnStylesCommitted();
}

void PhotoEditors::OnEditorActivationChanged() {
    listener_.OnEditorsActivationChanged();
}

void PhotoEditors::OnEditorClosed() {
    listener_.OnEditorsNeedPurge();
}

std::vector<core::Color> PhotoEditors::RecentColors() const {
    return listener_.RecentColors();
}

void PhotoEditors::OnColorChosen(core::Color color) {
    listener_.OnColorChosen(color);
}

void PhotoEditors::OnDeleteConfirmed(std::vector<core::PhotoId> ids) {
    listener_.OnPhotosDeleteConfirmed(std::move(ids));
}

void PhotoEditors::OnConfirmDeleteOptionChanged(bool confirm) {
    listener_.OnConfirmDeleteOptionChanged(confirm);
}

void PhotoEditors::OnThumbnailNeeded(core::PhotoId id) {
    listener_.OnThumbnailNeeded(id);
}

}  // namespace polarpins::ui
