// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/photo_window.hpp"

#include <shellapi.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>

#include "core/geometry.hpp"
#include "render/photo_renderer.hpp"
#include "ui/clipboard.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/desktop.hpp"
#include "win/touch.hpp"

namespace polarpins::ui {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.Photo";
constexpr ULONGLONG kIdleBeforeReleaseMs = 10'000;
// How far the hand may move the mouse between two turns of the wheel and still
// change the same photo, in logical pixels.
constexpr float kWheelReach = 16;
// A change of the angle in degrees, or of the side in logical pixels, that cannot be seen.
constexpr float kUnseenChange = 1e-4f;

}  // namespace

PhotoWindow::PhotoWindow(core::PhotoRecord& record, std::unique_ptr<render::Picture> picture,
                         PhotoWindowDelegate& delegate)
    : record_(record), picture_(std::move(picture)), delegate_(delegate) {
    UpdateLayout();
    lastRender_ = GetTickCount64();
}

bool PhotoWindow::AttachTo(HWND owner, HWND above) {
    Destroy();
    wheelGrab_.Release();
    dragMode_ = DragMode::None;
    gripHot_ = false;
    watchingLeave_ = false;  // that was asked for the window before this one
    revealed_ = false;
    presented_ = false;

    if (!RegisterWindowClass(kClassName, CS_DBLCLKS, LoadCursorW(nullptr, IDC_ARROW)) ||
        !CreateNative(kClassName,
                      WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_ACCEPTFILES,
                      WS_POPUP, owner)) {
        return false;
    }
    // A new window starts above all others, so it must not stay where it was created.
    // An owned window stays above its owner, so "bottom" means right above the desktop.
    if (!above || !PlaceUnder(above)) {
        placing_ = true;
        SetWindowPos(hwnd(), HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        placing_ = false;
    }
    Refresh();  // without pixels the window is drawn once they arrive
    return true;
}

void PhotoWindow::Reveal() {
    revealed_ = true;
    ShowIfReady();
}

void PhotoWindow::ShowIfReady() {
    // SW_SHOWNOACTIVATE leaves the window where the desk has put it in the
    // Z-order, while SW_SHOWNA would raise it above all other windows.
    if (revealed_ && presented_ && hwnd() && !IsWindowVisible(hwnd())) {
        ShowWindow(hwnd(), SW_SHOWNOACTIVATE);
    }
}

bool PhotoWindow::IsAttachedTo(HWND owner) const {
    return hwnd() && IsWindow(hwnd()) && GetWindow(hwnd(), GW_OWNER) == owner;
}

void PhotoWindow::SetResizeAndRotate(bool enabled) {
    if (resizeAndRotate_ != enabled) {
        resizeAndRotate_ = enabled;
        gripHot_ = false;  // the next move of the pointer tells
        Refresh();
    }
}

void PhotoWindow::SetDraggingEnabled(bool enabled) {
    draggingEnabled_ = enabled;
}

void PhotoWindow::SetAdaptToResolution(bool enabled) {
    adaptToResolution_ = enabled;
}

// A photo that is given the look that it has is not drawn again, as when "Make same" finds photos
// alike already: see SetAngle.
void PhotoWindow::SetStyle(const core::PhotoStyle& style, Drawing drawing) {
    if (style == record_.style) {
        return;
    }
    record_.style = style;
    if (drawing == Drawing::Later) {
        UpdateLayout();
        drawingWaits_ = true;
    } else if (!Refresh()) {
        UpdateLayout();  // the pixels are on their way and will be drawn with this style
    }
}

void PhotoWindow::RedrawOrMove(Drawing drawing) {
    if (drawing == Drawing::Later) {
        UpdateLayout();  // the window stays as it is until then
        drawingWaits_ = true;
        return;
    }
    drawingWaits_ = false;  // on its way, if not drawn now
    if (!Refresh()) {
        UpdateLayout();  // the pixels are on their way
        if (hwnd()) {
            MoveToLayout();
        }
    }
}

void PhotoWindow::DrawIfWaiting() {
    if (drawingWaits_) {
        RedrawOrMove();
    }
}

// A photo that stays as it is is not drawn again, as one that "Make same" finds alike already:
// drawing takes about 10 ms, and many photos at once can keep the desktop waiting for seconds.
// Rounding leaves "Make same" a few millionths of a pixel from the size that such a photo has.
void PhotoWindow::SetAngle(float angle, Drawing drawing) {
    const float normalized = core::NormalizeAngle(angle);
    if (std::abs(normalized - record_.placement.angle) < kUnseenChange) {
        return;
    }
    record_.placement.angle = normalized;
    RedrawOrMove(drawing);
}

void PhotoWindow::SetSideLength(float sideLength, Drawing drawing) {
    const float clamped =
        core::ClampSideLength(sideLength, core::MaxSideLengthFor(record_.monitor));
    if (std::abs(clamped - record_.placement.sideLength) < kUnseenChange) {
        return;
    }
    record_.placement.sideLength = clamped;
    RedrawOrMove(drawing);
}

void PhotoWindow::FollowMonitor() {
    const core::MonitorBounds monitor =
        win::MonitorBoundsAt(record_.placement.centerX, record_.placement.centerY);
    record_.placement =
        core::ResizeForMonitor(record_.placement, record_.monitor, monitor, adaptToResolution_);
    record_.monitor = monitor;
}

void PhotoWindow::MoveTopCenterTo(POINT point, std::span<const core::ScreenRect> workAreas) {
    const auto outlineOf = [this](const core::PhotoPlacement& placement, float scale) {
        return core::ComputePhotoLayout(placement, record_.style, picture_->aspect(), scale)
            .outerPolygon;
    };
    const core::PlacementOnMonitor moved =
        core::PlaceTopCenterAt({record_.placement, record_.monitor},
                               {static_cast<float>(point.x), static_cast<float>(point.y)},
                               adaptToResolution_, workAreas, outlineOf, win::MonitorBoundsAt);
    record_.placement = moved.placement;
    record_.monitor = moved.monitor;
    RedrawOrMove();
}

void PhotoWindow::CenterIn(const core::ScreenRect& area) {
    record_.placement.centerX = area.left + area.width() / 2.0;
    record_.placement.centerY = area.top + area.height() / 2.0;
    FollowMonitor();
    RedrawOrMove();
}

void PhotoWindow::MoveBy(core::ScreenPoint shift) {
    const core::MonitorBounds monitor = record_.monitor;
    record_.placement.centerX += shift.x;
    record_.placement.centerY += shift.y;
    FollowMonitor();
    if (record_.monitor != monitor) {
        RedrawOrMove();  // another scale, and maybe another size
        return;
    }
    // Moved by whole pixels on its monitor, the photo looks the same to the last pixel: the
    // window only moves, and needs neither drawing nor the picture.
    UpdateLayout();
    if (hwnd()) {
        MoveToLayout();
    }
}

void PhotoWindow::ChangePicture(std::wstring pictureFile, const core::CropRatio& crop,
                                core::PixelBuffer pixels, int fullWidth, int fullHeight) {
    record_.pictureFile = std::move(pictureFile);
    record_.crop = crop;
    picture_ = std::make_unique<render::Picture>(std::move(pixels), fullWidth, fullHeight);
    RedrawOrMove();
}

void PhotoWindow::UpdateLayout() {
    layout_ = core::ComputePhotoLayout(record_.placement, record_.style, picture_->aspect(),
                                       record_.monitor.scale);
}

bool PhotoWindow::Refresh() {
    // Moving the window across monitors can deliver WM_DPICHANGED from inside the update.
    if (!hwnd() || refreshing_) {
        return false;
    }
    refreshing_ = true;
    const bool presented = RenderAndPresent();
    refreshing_ = false;
    return presented;
}

bool PhotoWindow::RenderAndPresent() {
    UpdateLayout();

    const int needed = static_cast<int>(
        std::ceil(std::max(layout_.pictureRect.width, layout_.pictureRect.height)));
    if (picture_->NeedsPixelsFor(needed)) {
        delegate_.OnPhotoPixelsNeeded(*this, needed);
    }
    // Slightly too small pixels are fine until the sharper ones arrive.
    if (!picture_->hasPixels() || !layer_.Resize(layout_.width, layout_.height)) {
        return false;
    }
    render::RenderPhoto(layer_, layout_, record_.style, *picture_->bitmap(),
                        record_.placement.angle, grip());

    POINT position{layout_.originX, layout_.originY};
    SIZE size{layout_.width, layout_.height};
    POINT source{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(hwnd(), nullptr, &position, &size, layer_.dc(), &source, 0, &blend,
                             ULW_ALPHA)) {
        return false;
    }
    presented_ = true;
    drawingWaits_ = false;
    ShowIfReady();
    lastRender_ = GetTickCount64();
    if (keepsNoPixels_ && !picture_->NeedsPixelsFor(needed)) {
        keepsNoPixels_ = false;
        ReleasePixels();
    }
    return true;
}

void PhotoWindow::MoveToLayout() {
    SetWindowPos(hwnd(), nullptr, layout_.originX, layout_.originY, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

void PhotoWindow::SetPixels(core::PixelBuffer pixels) {
    picture_->SetPixels(std::move(pixels));
    Refresh();
}

void PhotoWindow::ReleaseIdleMemory() {
    if (dragMode_ == DragMode::None && !twoFingers_ && picture_->hasPixels() &&
        GetTickCount64() - lastRender_ >= kIdleBeforeReleaseMs) {
        ReleasePixels();
    }
}

void PhotoWindow::KeepNoPixelsOnceDrawn() {
    keepsNoPixels_ = true;
}

// The system keeps what the window shows, so a photo that is not drawn needs neither.
void PhotoWindow::ReleasePixels() {
    picture_->ReleasePixels();
    layer_.Release();
}

bool PhotoWindow::AdaptToMonitors(std::span<const core::MonitorBounds> monitors) {
    if (dragMode_ != DragMode::None) {
        return false;
    }
    const core::MonitorBounds target = core::ChooseMonitor(
        record_.monitor, record_.placement.centerX, record_.placement.centerY, monitors);
    if (target == record_.monitor) {
        return false;
    }
    record_.placement =
        core::AdaptPlacement(record_.placement, record_.monitor, target, adaptToResolution_);
    record_.monitor = target;
    if (!Refresh() && hwnd()) {
        UpdateLayout();
        MoveToLayout();
    }
    return true;
}

LRESULT PhotoWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    // A finger is no pointer over the grip: see core::FingerTrace.
    const bool finger = win::MouseIsAFinger(hwnd(), message, lParam);
    switch (message) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_ERASEBKGND:
            return 1;
        case WM_LBUTTONDOWN:
            OnLeftButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), wParam, finger);
            return 0;
        case WM_GESTURENOTIFY:
            // By itself, Windows turns the wheel with Ctrl held for two fingers that spread,
            // and that turns the photo. The photo follows its fingers itself.
            win::TakeNoGestures(hwnd());
            return Window::OnMessage(message, wParam, lParam);
        case WM_POINTERDOWN:
        case WM_POINTERUPDATE:
        case WM_POINTERUP:
        case WM_POINTERCAPTURECHANGED:
            OnFinger(message, wParam, lParam);
            // Windows makes the mouse of the first finger from these.
            return Window::OnMessage(message, wParam, lParam);
        case WM_LBUTTONUP:
            OnLeftButtonUp(wParam, finger);
            return 0;
        case WM_LBUTTONDBLCLK:
            EndDrag();
            delegate_.OnPhotoGripToggleRequested(*this);
            return 0;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
            // Windows makes a right click of a finger that was on the screen for a second
            // without going far, when it leaves. One of two that held the photo asks for no
            // menu that way.
            if (finger && fingersHeld_) {
                return 0;
            }
            if (message == WM_RBUTTONDOWN) {
                OnRightButtonDown();
            } else {
                OnRightButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            }
            return 0;
        case WM_MOUSEMOVE:
            OnMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), wParam, finger);
            return 0;
        case WM_MOUSELEAVE:
            watchingLeave_ = false;
            if (dragMode_ == DragMode::None) {
                SetGripHot(false);
            }
            return 0;
        case WM_MOUSEWHEEL:
            OnMouseWheel(GET_WHEEL_DELTA_WPARAM(wParam), GET_KEYSTATE_WPARAM(wParam),
                         {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
            return 0;
        case WM_CAPTURECHANGED:
            EndDrag();
            return 0;
        case WM_DROPFILES: {
            const auto drop = reinterpret_cast<HDROP>(wParam);
            std::vector<std::wstring> files = ReadPictureFiles(drop);
            DragFinish(drop);
            if (!files.empty()) {
                delegate_.OnPhotoFilesDropped(*this, std::move(files));
            }
            return 0;
        }
        case WM_SYSCOLORCHANGE:
            // The grip has the colors of the palette, the photo only its own.
            if (resizeAndRotate_) {
                Refresh();
            }
            return 0;
        case WM_DPICHANGED:
            // While dragging, ContinueMove handles the change of monitor itself.
            if (dragMode_ == DragMode::None && !refreshing_) {
                delegate_.OnPhotoDpiChanged(*this);
            }
            return 0;
        case WM_WINDOWPOSCHANGING: {
            // The program moves its windows in the Z-order without their owner
            // (Window::PlaceUnder). Any other move is somebody else's, and the desk may
            // refuse it.
            auto* position = reinterpret_cast<WINDOWPOS*>(lParam);
            if (!placing_ && !(position->flags & (SWP_NOZORDER | SWP_NOOWNERZORDER))) {
                delegate_.OnPhotoOrderChanging(*this, *position);
            }
            return Window::OnMessage(message, wParam, lParam);
        }
        case WM_WINDOWPOSCHANGED:
            if (!(reinterpret_cast<const WINDOWPOS*>(lParam)->flags & SWP_NOZORDER)) {
                delegate_.OnPhotoOrderChanged(*this);
            }
            return Window::OnMessage(message, wParam, lParam);
        default:
            return Window::OnMessage(message, wParam, lParam);
    }
}

void PhotoWindow::OnLeftButtonDown(int x, int y, WPARAM keys, bool finger) {
    if (keys & MK_RBUTTON) {
        return;
    }
    // One of two fingers that held the photo: the one that is left, or the first of them, of
    // which Windows tells late.
    if (finger && fingersHeld_) {
        return;
    }
    POINT cursor{};
    GetCursorPos(&cursor);

    const core::PhotoPlacement& placement = record_.placement;
    const core::PointF point{static_cast<float>(x), static_cast<float>(y)};
    // A finger takes the grip from beside it as well.
    const bool onGrip = finger ? core::GripIsUnderFinger(layout_, placement.angle, point)
                               : core::HitGrip(layout_, placement.angle, point);
    if (resizeAndRotate_ && onGrip) {
        dragMode_ = DragMode::RotateResize;
        grip_ = core::BeginGripDrag(placement, layout_, cursor.x, cursor.y);
        SetCapture(hwnd());
        delegate_.OnPhotoTouched(*this);
        Refresh();  // the grip shows that it is held
    } else if (draggingEnabled_) {
        dragMode_ = DragMode::Move;
        dragCursor_ = cursor;
        dragCenterX_ = placement.centerX;
        dragCenterY_ = placement.centerY;
        SetCapture(hwnd());
        delegate_.OnPhotoTouched(*this);
        delegate_.OnPhotoDragBegan(*this);
    }
}

void PhotoWindow::OnLeftButtonUp(WPARAM keys, bool finger) {
    EndDrag(finger);
    if (!(keys & MK_RBUTTON) && GetCapture() == hwnd()) {
        ReleaseCapture();
    }
}

void PhotoWindow::OnRightButtonDown() {
    if (dragMode_ == DragMode::None) {
        SetCapture(hwnd());
    }
}

void PhotoWindow::OnRightButtonUp(int x, int y) {
    if (dragMode_ != DragMode::None) {
        return;
    }
    if (GetCapture() == hwnd()) {
        ReleaseCapture();
    }
    const core::PointF point{static_cast<float>(x), static_cast<float>(y)};
    if (core::HitPhoto(layout_, point)) {
        POINT screen{x, y};
        ClientToScreen(hwnd(), &screen);
        delegate_.OnPhotoMenuRequested(*this, screen);
    }
}

void PhotoWindow::OnMouseMove(int x, int y, WPARAM keys, bool finger) {
    if (!(keys & (MK_LBUTTON | MK_RBUTTON))) {
        // The button was released while the window did not see it.
        if (GetCapture() == hwnd()) {
            ReleaseCapture();
        }
        EndDrag(finger);
        SetGripHot(!finger && IsOverGrip({static_cast<float>(x), static_cast<float>(y)}));
        return;
    }
    if (dragMode_ == DragMode::Move) {
        ContinueMove();
    } else if (dragMode_ == DragMode::RotateResize) {
        ContinueRotateResize();
    }
}

void PhotoWindow::OnMouseWheel(int delta, WPARAM keys, POINT cursor) {
    // A locked photo cannot be changed with the wheel either. The wheel works
    // with a key and not with a button, because a button moves the photo.
    if (!draggingEnabled_ || delta == 0 || !(keys & (MK_CONTROL | MK_SHIFT))) {
        return;
    }
    const bool turn = (keys & MK_CONTROL) != 0;
    // Before the photo changes: that may move it away from under the pointer.
    wheelGrab_.Take(hwnd(), turn ? VK_CONTROL : VK_SHIFT, cursor,
                    static_cast<int>(std::lround(kWheelReach * record_.monitor.scale)));
    record_.placement = core::RollWheel(
        record_.placement, turn ? core::WheelGesture::Turn : core::WheelGesture::Resize, delta,
        core::MaxSideLengthFor(record_.monitor));
    Refresh();
    delegate_.OnPhotoGeometryChanged(*this);
    // No message tells that the key is released, so every turn is complete.
    delegate_.OnPhotoCommitted(*this);
}

void PhotoWindow::ContinueMove() {
    POINT cursor{};
    GetCursorPos(&cursor);
    core::PhotoPlacement& placement = record_.placement;
    placement.centerX = dragCenterX_ + (cursor.x - dragCursor_.x);
    placement.centerY = dragCenterY_ + (cursor.y - dragCursor_.y);

    const core::MonitorBounds previous = record_.monitor;
    FollowMonitor();
    if (record_.monitor != previous) {
        if (!Refresh()) {
            MoveToLayout();
        }
    } else {
        UpdateLayout();
        MoveToLayout();
    }
    delegate_.OnPhotoGeometryChanged(*this);
}

void PhotoWindow::ContinueRotateResize() {
    POINT cursor{};
    GetCursorPos(&cursor);
    const std::optional<core::PhotoPlacement> placement =
        core::ContinueGripDrag(grip_, record_.placement, layout_, cursor.x, cursor.y,
                               core::MaxSideLengthFor(record_.monitor));
    if (!placement) {
        return;
    }
    record_.placement = *placement;
    if (!Refresh()) {
        UpdateLayout();  // the pixels are on their way, keep the geometry current
    }
    delegate_.OnPhotoGeometryChanged(*this);
}

void PhotoWindow::OnFinger(UINT message, WPARAM wParam, LPARAM lParam) {
    const UINT32 id = GET_POINTERID_WPARAM(wParam);
    const auto known = std::ranges::find(fingers_, id, &win::Finger::id);
    if (message == WM_POINTERUP || message == WM_POINTERCAPTURECHANGED) {
        if (known != fingers_.end()) {
            fingers_.erase(known);
            EndTwoFingers();
        }
        return;
    }
    // Every message tells where both fingers are: see win::FingersOf. So the photo follows both
    // with the first message of a moment, and the message of the other finger has nothing new.
    const std::vector<win::Finger> now = win::FingersOf(wParam, lParam);
    if (now.empty()) {
        return;
    }
    bool moved = false;
    for (const win::Finger& finger : now) {
        const auto held = std::ranges::find(fingers_, finger.id, &win::Finger::id);
        if (held != fingers_.end() && (held->at.x != finger.at.x || held->at.y != finger.at.y)) {
            held->at = finger.at;
            moved = true;
        }
    }
    if (moved) {
        ContinueTwoFingers();
    }
    if (known == fingers_.end() && message == WM_POINTERDOWN && fingers_.size() < 2) {
        if (fingers_.empty()) {
            // A new touch. What Windows makes of the fingers that have gone has come by now:
            // it comes after the messages of the fingers themselves.
            fingersHeld_ = false;
        }
        fingers_.push_back(now.front());
        BeginTwoFingers();
    }
}

void PhotoWindow::BeginTwoFingers() {
    // A locked photo is not changed by fingers either.
    if (fingers_.size() < 2 || !draggingEnabled_) {
        return;
    }
    // The first finger may have begun to move the photo, as the mouse that Windows makes of it.
    EndDrag(true);
    if (GetCapture() == hwnd()) {
        ReleaseCapture();
    }
    fingersHeld_ = true;
    twoFingers_ = core::BeginTwoFingerDrag(record_.placement, fingers_[0].at, fingers_[1].at);
    delegate_.OnPhotoTouched(*this);
    delegate_.OnPhotoDragBegan(*this);
    // The photo is drawn anew with every move of the fingers, and one that has lain still keeps
    // no pixels: this asks for them before the fingers move.
    Refresh();
}

void PhotoWindow::ContinueTwoFingers() {
    if (!twoFingers_ || fingers_.size() < 2) {
        return;
    }
    const core::PointF first = fingers_[0].at;
    const core::PointF second = fingers_[1].at;
    const core::PhotoPlacement before = record_.placement;
    record_.placement =
        core::SteadyPlacement(before,
                              core::ContinueTwoFingerDrag(*twoFingers_, first, second,
                                                          core::MaxSideLengthFor(record_.monitor)),
                              record_.monitor.scale);
    if (record_.placement.sideLength == before.sideLength &&
        record_.placement.angle == before.angle && record_.placement.centerX == before.centerX &&
        record_.placement.centerY == before.centerY) {
        return;  // fingers that rest, and tremble
    }
    const core::MonitorBounds previous = record_.monitor;
    FollowMonitor();
    if (record_.monitor != previous) {
        // On another monitor the photo may have another size: the fingers go on from there.
        twoFingers_ = core::BeginTwoFingerDrag(record_.placement, first, second);
    }
    if (!Refresh()) {
        // The pixels are on their way. Until they come, the window shows the photo as it was,
        // in a box of the size that it had then: its middle goes where the middle of the new
        // box is, so that the photo goes with the fingers and does not jump when it is drawn.
        UpdateLayout();
        RECT shown{};
        if (GetWindowRect(hwnd(), &shown)) {
            SetWindowPos(hwnd(), nullptr,
                         layout_.originX + (layout_.width - (shown.right - shown.left)) / 2,
                         layout_.originY + (layout_.height - (shown.bottom - shown.top)) / 2, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        }
    }
    delegate_.OnPhotoGeometryChanged(*this);
}

void PhotoWindow::EndTwoFingers() {
    if (!twoFingers_) {
        return;
    }
    twoFingers_.reset();
    delegate_.OnPhotoDragEnded(*this);
    delegate_.OnPhotoCommitted(*this);
}

void PhotoWindow::EndDrag(bool byFinger) {
    if (dragMode_ == DragMode::None) {
        return;
    }
    const bool heldGrip = dragMode_ == DragMode::RotateResize;
    dragMode_ = DragMode::None;
    if (heldGrip) {
        // The grip is let go. It has followed the pointer, but not always all the way.
        POINT cursor{};
        GetCursorPos(&cursor);
        ScreenToClient(hwnd(), &cursor);
        gripHot_ =
            !byFinger && IsOverGrip({static_cast<float>(cursor.x), static_cast<float>(cursor.y)});
        if (gripHot_) {
            WatchForLeave();
        }
        Refresh();
    }
    delegate_.OnPhotoDragEnded(*this);
    delegate_.OnPhotoCommitted(*this);
}

bool PhotoWindow::IsOverGrip(core::PointF point) const {
    return resizeAndRotate_ && core::HitGrip(layout_, record_.placement.angle, point);
}

void PhotoWindow::SetGripHot(bool hot) {
    if (hot) {
        WatchForLeave();
    }
    if (gripHot_ != hot) {
        gripHot_ = hot;
        Refresh();
    }
}

// The pointer may go from the grip straight to another window, and then no
// message of the mouse comes here to say so.
void PhotoWindow::WatchForLeave() {
    if (watchingLeave_) {
        return;
    }
    TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd(), 0};
    watchingLeave_ = TrackMouseEvent(&track) != FALSE;
}

std::optional<render::Grip> PhotoWindow::grip() const {
    if (!resizeAndRotate_) {
        return std::nullopt;
    }
    render::Grip grip;
    grip.colors = chrome::HandleColorsOf(chrome::CurrentPalette());
    if (dragMode_ == DragMode::RotateResize) {
        grip.state = render::HandleState::Dragged;
    } else if (gripHot_) {
        grip.state = render::HandleState::Hot;
    }
    return grip;
}

}  // namespace polarpins::ui
