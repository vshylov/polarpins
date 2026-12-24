// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/touch.hpp"

#include <windowsx.h>

#include <algorithm>
#include <iterator>

#include "core/touch.hpp"

namespace polarpins::win {

namespace {

// The mark is the signature that Windows gives what it makes from a pen or a touch, with the
// bit that tells a finger from a pen. The low bits number the contacts. A pen is left alone: it
// has a pointer while it is near the screen, and takes it along when it goes.
constexpr ULONG_PTR kMarkMask = 0xFFFFFF80;

// More fingers than a window is told of at a time: no screen feels as many.
constexpr UINT32 kMostFingers = 32;

enum class Place { None, InWindow, OnScreen };

Place PlaceIn(UINT message) {
    if (message == WM_MOUSEWHEEL || message == WM_MOUSEHWHEEL) {
        return Place::None;
    }
    if (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) {
        return Place::InWindow;
    }
    return message >= WM_NCMOUSEMOVE && message <= WM_NCXBUTTONDBLCLK ? Place::OnScreen
                                                                      : Place::None;
}

core::PointF ExactPlaceOf(const POINTER_INFO& finger) {
    const core::ScreenPoint pixel{finger.ptPixelLocation.x, finger.ptPixelLocation.y};
    RECT device{};
    RECT display{};
    if (!finger.sourceDevice || !GetPointerDeviceRects(finger.sourceDevice, &device, &display)) {
        return {static_cast<float>(pixel.x), static_cast<float>(pixel.y)};
    }
    return core::ExactPlace(pixel, {finger.ptHimetricLocation.x, finger.ptHimetricLocation.y},
                            {device.left, device.top, device.right, device.bottom},
                            {display.left, display.top, display.right, display.bottom});
}

}  // namespace

bool MouseIsAFinger(HWND window, UINT message, LPARAM lParam) {
    const Place place = PlaceIn(message);
    if (place == Place::None) {
        return false;
    }
    thread_local core::FingerTrace trace;
    POINT at{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    if (place == Place::InWindow) {
        ClientToScreen(window, &at);
    }
    const bool marked = (static_cast<ULONG_PTR>(GetMessageExtraInfo()) & kMarkMask) == kFingerMark;
    return trace.Has(marked, {at.x, at.y});
}

void TakeTwoFingers(HWND window) {
    GESTURECONFIG wanted[] = {
        {GID_ZOOM, GC_ZOOM, 0},
        {GID_PAN, GC_PAN | GC_PAN_WITH_INERTIA,
         GC_PAN_WITH_SINGLE_FINGER_VERTICALLY | GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY |
             GC_PAN_WITH_GUTTER},
        {GID_ROTATE, 0, GC_ROTATE},
        {GID_TWOFINGERTAP, 0, GC_TWOFINGERTAP},
        {GID_PRESSANDTAP, 0, GC_PRESSANDTAP},
    };
    SetGestureConfig(window, 0, static_cast<UINT>(std::size(wanted)), wanted,
                     sizeof(GESTURECONFIG));
}

void TakeNoGestures(HWND window) {
    GESTURECONFIG none{0, 0, GC_ALLGESTURES};
    SetGestureConfig(window, 0, 1, &none, sizeof(GESTURECONFIG));
}

std::optional<Finger> FingerOf(WPARAM wParam, LPARAM lParam) {
    const UINT32 id = GET_POINTERID_WPARAM(wParam);
    POINTER_INPUT_TYPE type = PT_POINTER;
    if (!GetPointerType(id, &type) || type != PT_TOUCH) {
        return std::nullopt;
    }
    return Finger{
        id, {static_cast<float>(GET_X_LPARAM(lParam)), static_cast<float>(GET_Y_LPARAM(lParam))}};
}

std::vector<Finger> FingersOf(WPARAM wParam, LPARAM lParam) {
    const std::optional<Finger> own = FingerOf(wParam, lParam);
    if (!own) {
        return {};
    }
    std::vector<Finger> fingers{*own};
    POINTER_INFO frame[kMostFingers]{};
    UINT32 count = kMostFingers;
    if (!GetPointerFrameInfo(own->id, &count, frame)) {
        return fingers;
    }
    for (UINT32 i = 0; i < std::min(count, kMostFingers); ++i) {
        const POINTER_INFO& finger = frame[i];
        if (finger.pointerId == own->id) {
            fingers.front().at = ExactPlaceOf(finger);
        } else if (finger.pointerType == PT_TOUCH &&
                   (finger.pointerFlags & POINTER_FLAG_INCONTACT)) {
            // One that is lifted with this message stays where it was last.
            fingers.push_back({finger.pointerId, ExactPlaceOf(finger)});
        }
    }
    return fingers;
}

std::optional<TwoFingers> TwoFingersOf(LPARAM lParam) {
    const auto handle = reinterpret_cast<HGESTUREINFO>(lParam);
    GESTUREINFO info{};
    info.cbSize = sizeof(info);
    if (!GetGestureInfo(handle, &info) || (info.dwID != GID_ZOOM && info.dwID != GID_PAN)) {
        return std::nullopt;
    }
    TwoFingers fingers;
    fingers.middle = {info.ptsLocation.x, info.ptsLocation.y};
    // The distance is in the lower half of the arguments.
    fingers.apart =
        info.dwID == GID_ZOOM ? static_cast<double>(info.ullArguments & 0xFFFFFFFF) : 0.0;
    fingers.first = (info.dwFlags & GF_BEGIN) != 0;
    CloseGestureInfoHandle(handle);
    return fingers;
}

}  // namespace polarpins::win
