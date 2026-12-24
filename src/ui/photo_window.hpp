// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/photo.hpp"
#include "core/photo_gestures.hpp"
#include "core/photo_layout.hpp"
#include "core/pixel_buffer.hpp"
#include "core/placement.hpp"
#include "core/profile_format.hpp"
#include "core/window_placement.hpp"
#include "render/photo_renderer.hpp"
#include "render/picture.hpp"
#include "win/layer_bitmap.hpp"
#include "win/touch.hpp"
#include "win/wheel_grab.hpp"
#include "win/window.hpp"

namespace polarpins::ui {

class PhotoWindow;

// When a photo is drawn after a change: at once, or when the desk comes to it, as it does for
// many photos that change together (PhotoDesk::DrawWaiting). Each takes about 10 ms, and the
// desktop shares its input with the thread that draws them.
enum class Drawing { Now, Later };

class PhotoWindowDelegate {
public:
    // The user has grabbed the photo to move, turn or resize it.
    virtual void OnPhotoTouched(PhotoWindow& photo) = 0;
    virtual void OnPhotoDragBegan(PhotoWindow& photo) = 0;
    virtual void OnPhotoGeometryChanged(PhotoWindow& photo) = 0;
    virtual void OnPhotoDragEnded(PhotoWindow& photo) = 0;
    // The user finished changing the photo, so it is time to save.
    virtual void OnPhotoCommitted(PhotoWindow& photo) = 0;
    virtual void OnPhotoGripToggleRequested(PhotoWindow& photo) = 0;
    virtual void OnPhotoMenuRequested(PhotoWindow& photo, POINT screenPoint) = 0;
    virtual void OnPhotoFilesDropped(PhotoWindow& photo, std::vector<std::wstring> files) = 0;
    virtual void OnPhotoPixelsNeeded(PhotoWindow& photo, int side) = 0;
    virtual void OnPhotoDpiChanged(PhotoWindow& photo) = 0;
    // Somebody else is about to give the window another place in the Z-order. Windows does
    // that: when the desktop becomes the active window, or is shown with Win+D and left
    // again, it puts every window that the desktop owns under the one before it, in the order
    // that they had when it began. Setting SWP_NOZORDER in the position keeps the window
    // where it is.
    virtual void OnPhotoOrderChanging(PhotoWindow& photo, WINDOWPOS& position) = 0;
    // The window has another place in the Z-order, whoever has put it there.
    virtual void OnPhotoOrderChanged(PhotoWindow& photo) = 0;

protected:
    ~PhotoWindowDelegate() = default;
};

// One photo on the desktop: a layered window owned by the desktop's root
// window, which keeps it visible on Win+D without being a child of Explorer.
class PhotoWindow final : public win::Window {
public:
    // The record is that of the list of the photos (core::PhotoList), which outlives the
    // window. The window changes it as the user moves, turns and resizes the photo.
    PhotoWindow(core::PhotoRecord& record, std::unique_ptr<render::Picture> picture,
                PhotoWindowDelegate& delegate);

    core::PhotoId id() const { return record_.id; }
    const core::PhotoRecord& record() const { return record_; }
    const core::PhotoLayout& layout() const { return layout_; }
    bool resizeAndRotate() const { return resizeAndRotate_; }
    // How the grip is shown now, if it is: under the pointer, held, or neither.
    std::optional<render::Grip> grip() const;

    // Creates the window under the given owner, replacing any previous one.
    // It starts directly below the window `above`, or at the bottom when that
    // is null, and stays hidden until Reveal: the desk puts it in its place
    // among the other photos first, so it never shows up in a wrong one.
    bool AttachTo(HWND owner, HWND above = nullptr);
    bool IsAttachedTo(HWND owner) const;
    // Shows the window as soon as it has been drawn, keeping its Z-order.
    void Reveal();

    void SetResizeAndRotate(bool enabled);
    void SetDraggingEnabled(bool enabled);
    void SetAdaptToResolution(bool enabled);
    void SetStyle(const core::PhotoStyle& style, Drawing drawing = Drawing::Now);
    void SetAngle(float angle, Drawing drawing = Drawing::Now);
    void SetSideLength(float sideLength, Drawing drawing = Drawing::Now);
    // Until a change with Drawing::Later is drawn, the window shows the photo as it was, while
    // its layout is that of the change. Drawing the photo otherwise, as when its pixels come,
    // draws the change too.
    bool drawingWaits() const { return drawingWaits_; }
    // Draws the change that waits, if one does.
    void DrawIfWaiting();
    // Puts the middle of the photo's top edge at the point, or as near as it takes to keep the
    // photo inside the work areas.
    void MoveTopCenterTo(POINT point, std::span<const core::ScreenRect> workAreas);
    void CenterIn(const core::ScreenRect& area);
    // By so many physical pixels. On its own monitor the window only moves, and the photo is not
    // drawn again. A photo whose center comes onto another monitor takes it.
    void MoveBy(core::ScreenPoint shift);
    void ChangePicture(std::wstring pictureFile, const core::CropRatio& crop,
                       core::PixelBuffer pixels, int fullWidth, int fullHeight);
    float pictureAspect() const { return picture_->aspect(); }

    // Draws the current state. Returns false if the pixels are not in memory
    // yet: they are requested then, and SetPixels redraws the photo.
    bool Refresh();
    void SetPixels(core::PixelBuffer pixels);
    // Drops the pixels and the bitmap after 10 seconds without drawing: a photo that has just
    // been drawn is likely to be drawn again soon, while the user turns or resizes it.
    void ReleaseIdleMemory();
    // Drops them as soon as the photo has been drawn as sharp as it needs to be, the next time
    // only: for a photo that nobody works with yet.
    void KeepNoPixelsOnceDrawn();

    // Follows a changed display configuration. Returns true if the photo moved.
    bool AdaptToMonitors(std::span<const core::MonitorBounds> monitors);

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    enum class DragMode { None, Move, RotateResize };

    void UpdateLayout();
    bool RenderAndPresent();
    void ReleasePixels();
    void ShowIfReady();
    void MoveToLayout();
    void FollowMonitor();
    void RedrawOrMove(Drawing drawing = Drawing::Now);
    void OnLeftButtonDown(int x, int y, WPARAM keys, bool finger);
    void OnLeftButtonUp(WPARAM keys, bool finger);
    void OnRightButtonDown();
    void OnRightButtonUp(int x, int y);
    void OnMouseMove(int x, int y, WPARAM keys, bool finger);
    void OnMouseWheel(int delta, WPARAM keys, POINT cursor);
    void ContinueMove();
    void ContinueRotateResize();
    void OnFinger(UINT message, WPARAM wParam, LPARAM lParam);
    void BeginTwoFingers();
    void ContinueTwoFingers();
    void EndTwoFingers();
    // byFinger: a finger on a touch screen lets go, and leaves no pointer over the grip.
    void EndDrag(bool byFinger = false);
    bool IsOverGrip(core::PointF point) const;
    void SetGripHot(bool hot);
    void WatchForLeave();

    core::PhotoRecord& record_;
    std::unique_ptr<render::Picture> picture_;
    PhotoWindowDelegate& delegate_;
    core::PhotoLayout layout_;
    win::LayerBitmap layer_;
    bool resizeAndRotate_ = false;
    bool draggingEnabled_ = true;
    bool adaptToResolution_ = true;
    bool refreshing_ = false;
    bool revealed_ = false;       // the desk allows the window to be shown
    bool presented_ = false;      // the window has received its picture
    bool drawingWaits_ = false;   // a change with Drawing::Later has not been drawn yet
    bool placing_ = false;        // the window itself is choosing its place in the Z-order
    bool gripHot_ = false;        // the pointer is over the grip
    bool watchingLeave_ = false;  // the system will tell when the pointer goes
    bool keepsNoPixels_ = false;  // drops them once drawn as sharp as needed
    ULONGLONG lastRender_ = 0;

    // The fingers of a touch screen that are on the photo, two at most, and what two of them
    // do with it: they make it larger or smaller, turn it and take it along.
    std::vector<win::Finger> fingers_;
    std::optional<core::TwoFingerDrag> twoFingers_;
    // Two fingers have held the photo since a finger last came down on it. Windows makes a
    // mouse of the first of them, also after both have gone: its buttons neither move the photo
    // from where the fingers left it, nor open its menu.
    bool fingersHeld_ = false;

    DragMode dragMode_ = DragMode::None;
    POINT dragCursor_{};
    double dragCenterX_ = 0;
    double dragCenterY_ = 0;
    core::GripDrag grip_;
    win::WheelGrab wheelGrab_;
};

}  // namespace polarpins::ui
