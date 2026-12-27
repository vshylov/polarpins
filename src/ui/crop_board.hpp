// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "core/crop_model.hpp"
#include "core/crop_view.hpp"
#include "core/photo.hpp"
#include "core/pixel_buffer.hpp"
#include "core/profile_format.hpp"
#include "core/window_placement.hpp"
#include "render/gdiplus.hpp"
#include "ui/crop_canvas.hpp"
#include "ui/toolkit/sdi_window.hpp"

namespace polarpins::ui {

// Where a picture edit takes its image from: monostate keeps the stored picture,
// a path replaces it with another file, and pixels replace it with a pasted image.
using EditSource = std::variant<std::monostate, std::filesystem::path, core::PixelBuffer>;

// What the Crop Board changes in a photo.
struct PictureEdit {
    EditSource source;
    std::vector<core::PictureTransform> transforms;  // applied to the file at full size
    core::CropRatio crop;
};

using CropBoardOptions = core::CropBoardOptions;

class CropBoardWindow;

class CropBoardDelegate {
public:
    // An empty path means the photo's stored picture. The result goes to DeliverPicture.
    virtual void OnCropPictureNeeded(CropBoardWindow& board, const std::filesystem::path& path,
                                     int token) = 0;
    // False if the picture cannot be changed now. The board then keeps the edit.
    virtual bool OnCropApplied(core::PhotoId id, PictureEdit edit) = 0;
    virtual void OnCropOptionsChanged(const CropBoardOptions& options) = 0;
    virtual void OnCropLoadFailed(const std::wstring& fileName) = 0;
    // Apply has been refused: the photo would be too long and narrow
    // (core::IsAcceptableShape). The board stays open with the edit.
    virtual void OnCropTooNarrow() = 0;
    virtual void OnCropHelp(const wchar_t* topic) = 0;
    virtual void OnEditorActivationChanged() = 0;
    virtual void OnEditorClosed() = 0;

protected:
    ~CropBoardDelegate() = default;
};

// Shows the photo's whole picture: choose the visible part, rotate or flip it,
// or replace it with another picture.
class CropBoardWindow final : public SdiWindow, public CropCanvasHost {
public:
    // What the menu, the toolbar and the keys of the board send it with WM_COMMAND: commands of
    // the board itself, none of them one of ui::Command. The list is here, and not in the source
    // file, for the smoke tests: they send some of the commands to the board of a program that
    // they have started, and take the numbers from it.
    enum OwnCommand : int {
        kCmdOpen = 300,
        kCmdApply,
        kCmdClose,
        kCmdCopy,
        kCmdCopyAll,
        kCmdPaste,
        kCmdDeselect,
        kCmdRotateLeft,
        kCmdRotateRight,
        kCmdFlipH,
        kCmdFlipV,
        kCmdZoomIn,
        kCmdZoomOut,
        kCmdZoomReset,
        kCmdZoomFit,
        kCmdAutoClose,
        kCmdGridBase,  // one for each core::CropGrid, in its order
        kCmdHelpUsing = kCmdGridBase + 3,
        kCmdHelpContents,
        kCmdHelpAbout,
    };

    CropBoardWindow(core::PhotoId id, const core::CropRatio& crop, const CropBoardOptions& options,
                    CropBoardDelegate& delegate);
    ~CropBoardWindow() override;

    // The window appears when the picture has been read.
    bool Open(const core::ScreenRect& subject, const core::ScreenRect& workArea,
              bool centered = false);

    core::PhotoId id() const { return id_; }
    void DeliverPicture(int token, core::PixelBuffer pixels, int fullWidth, int fullHeight);
    // Makes the picture as the board shows it once it rests, which it otherwise does a moment
    // after the picture or its zoom has changed: for a picture of the board, which cannot
    // wait.
    void FinishDrawing() { BuildScaledCache(); }
    void SetOptions(const CropBoardOptions& options);
    void Dismiss();

    // CropCanvasHost
    void OnCanvasPaint(HDC dc, const RECT& client) override;
    void OnCanvasResized() override;
    void OnCanvasMouseDown(POINT point, bool finger) override;
    void OnCanvasMouseMove(POINT point) override;
    void OnCanvasMouseLeave() override;
    void OnCanvasMouseUp() override;
    bool OnCanvasSetCursor() override;
    void OnCanvasScroll(int bar, int code) override;
    void OnCanvasWheel(int delta) override;
    void OnCanvasTwoFingers(POINT from, POINT to, double spread) override;

protected:
    void OnCommand(int id, int code, HWND control) override;
    void OnContentResized(const RECT& content) override;
    void OnDpiApplied() override;
    void OnMenuOpening() override;
    void OnActivated(bool active) override;
    void OnFilesDropped(const std::vector<std::wstring>& files, POINT clientPoint) override;
    void OnLanguageChanged() override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;
    void OnPaletteChanged() override;

private:
    enum class Source { Stored, File, Pasted };

    void BuildMenu();
    void RequestPicture(const std::filesystem::path& path, Source source);
    void AdoptPicture(core::PixelBuffer pixels, int fullWidth, int fullHeight);
    void SizeForPicture();
    void UpdateCommands();
    void UpdateStatus();
    void ChangeOptions(const CropBoardOptions& options);

    void OpenPictureFile();
    void PastePicture();
    void CopyPicture(bool selectionOnly);
    void Deselect();
    void Apply();
    void TransformPicture(core::PictureTransform transform);

    bool hasPicture() const { return bitmap_ != nullptr; }
    core::CropView View() const;
    int ZoomedWidth() const;
    int ZoomedHeight() const;
    RECT ImageRect() const;
    RECT CropClientRect() const;
    RECT HandleRect(core::CropHandle handle) const;
    core::CropHandle HandleAt(POINT point) const;
    core::CropHandle HandleUnderFinger(POINT point) const;
    core::CropHandle HoverHandle() const;
    bool IsOverSelection() const;
    core::PointF ToImage(POINT point) const;
    void SetZoom(double zoom);
    void ShowView(const core::CropView& view);
    void ApplyFitZoom();
    void UpdateScrollBars();
    void ScrollBy(int dx, int dy);
    void ScrollToShow(POINT point);
    void BuildScaledCache();

    void PaintGrid(Gdiplus::Graphics& graphics, const RECT& area) const;
    void OnWheel(int delta);

    core::PhotoId id_;
    core::CropRatio initialCrop_;
    CropBoardDelegate& delegate_;
    std::unique_ptr<CropCanvas> canvas_;
    core::ScreenRect subject_;
    core::ScreenRect workArea_;
    bool centered_ = false;

    core::PixelBuffer pixels_;
    std::unique_ptr<Gdiplus::Bitmap> bitmap_;  // wraps pixels_
    std::unique_ptr<Gdiplus::Bitmap> scaled_;  // the picture at the current zoom
    core::CropSelection selection_;
    Source source_ = Source::Stored;
    Source pendingSource_ = Source::Stored;
    std::filesystem::path sourcePath_;
    std::filesystem::path pendingPath_;
    std::vector<core::PictureTransform> transforms_;
    int token_ = 0;
    bool shown_ = false;

    double zoom_ = 1;
    bool fit_ = true;
    CropBoardOptions options_;
    int scrollX_ = 0;
    int scrollY_ = 0;
    bool updatingScroll_ = false;

    bool changing_ = false;
    bool movingSelection_ = false;
    core::CropHandle activeHandle_ = core::CropHandle::None;
    // From the place of the handle that a finger drags to the finger. A finger takes a handle
    // from farther away than a pointer does, and the edge stays that far from it.
    POINT handleHold_{};
    POINT dragPoint_{};
    // Where the pointer was last seen over the canvas. What lies under it is
    // worked out when asked for, because the picture moves under a pointer
    // that stays, as when the wheel scrolls it.
    std::optional<POINT> pointer_;
};

}  // namespace polarpins::ui
