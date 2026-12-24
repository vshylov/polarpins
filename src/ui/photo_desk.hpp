// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <vector>

#include "core/photo.hpp"
#include "core/photo_list.hpp"
#include "core/pixel_buffer.hpp"
#include "core/profile_format.hpp"
#include "core/window_placement.hpp"
#include "ui/photo_window.hpp"
#include "ui/shade_wall.hpp"
#include "win/logger.hpp"

namespace polarpins::ui {

class PhotoDeskListener {
public:
    virtual void OnPhotoMenuRequested(core::PhotoId id, POINT screenPoint) = 0;
    virtual void OnPhotoFilesDropped(core::PhotoId id, std::vector<std::wstring> files) = 0;
    virtual void OnPhotoPixelsNeeded(const core::PhotoRecord& record, int side) = 0;
    // Something that belongs in the profile has changed.
    virtual void OnDeskChanged() = 0;
    // Photos that have changed together wait to be drawn: PhotoDesk::DrawWaiting is to be
    // called soon, and again while it says that some are left.
    virtual void OnPhotosWaitToBeDrawn() = 0;
    // Windows has moved a window of the desk in the Z-order, or was kept from it. Once for
    // every window, so nothing is to be done at once: the order of the windows is to be looked
    // at soon after the last of them (PhotoDesk::KeepOrder), and where they lie when Windows
    // has had the time to finish what it was doing (PhotoDesk::Settle).
    virtual void OnDeskDisturbed() = 0;

protected:
    ~PhotoDeskListener() = default;
};

struct DeskSettings {
    bool naturalShuffling = true;
    bool adaptToResolution = true;
    bool texturedBackground = true;
};

// What a new photo keeps of its picture once it has been drawn. A photo that the user has just
// added is often turned or resized next, and keeps it for a while, as every photo does after it
// has been drawn. The photos of a profile that is opened come all at once, hundreds of them,
// and nobody works with them yet: together, their pixels would be hundreds of megabytes. So it is
// when Explorer has started again (EnsureAttached).
enum class PixelsAfterDrawing { KeptForAWhile, Dropped };

// The windows of the photos on the desktop and the modes that apply to them. The photos
// themselves, with their order on the desktop, are in the list (core::PhotoList): the desk
// gives a photo of the list its window, and puts the windows into the order that the list has.
class PhotoDesk final : public PhotoWindowDelegate {
public:
    PhotoDesk(win::Logger& log, PhotoDeskListener& listener, core::PhotoList& photos);
    ~PhotoDesk();
    PhotoDesk(const PhotoDesk&) = delete;
    PhotoDesk& operator=(const PhotoDesk&) = delete;

    void SetSettings(const DeskSettings& settings);

    // The photo gets its window, on top of the others, and is one of the list with a window
    // from then on. fullWidth and fullHeight describe the whole picture.
    void AddPhoto(core::PhotoRecord record, core::PixelBuffer pixels, int fullWidth, int fullHeight,
                  PixelsAfterDrawing after = PixelsAfterDrawing::KeptForAWhile);
    // Takes the photo off the desktop and out of the list. Its record as it was, or nothing if
    // it had no window.
    std::optional<core::PhotoRecord> RemovePhoto(core::PhotoId id);
    void RemoveAll();

    // Pixels from the loader. An empty buffer means the request failed.
    void DeliverPixels(core::PhotoId id, core::PixelBuffer pixels);

    // As the properties change it, for one photo after another: drawn later, as "Make same" is.
    void SetStyle(core::PhotoId id, const core::PhotoStyle& style);
    // The screen area taken by these photos.
    std::optional<core::ScreenRect> BoundsOf(const std::vector<core::PhotoId>& ids) const;

    // These photos stay bright and all the others are dimmed. Empty means no dimming.
    void SetAttended(std::vector<core::PhotoId> ids);

    bool IsPhotoWindow(HWND window) const;
    bool IsLost(core::PhotoId id, std::span<const core::ScreenRect> workAreas) const;
    void MoveTopCenterTo(const std::vector<core::PhotoId>& ids, POINT point,
                         std::span<const core::ScreenRect> workAreas);
    void CenterIn(const std::vector<core::PhotoId>& ids, const core::ScreenRect& area);
    // "Make same" and "Randomize" change all the photos at once, but draw none of them: about
    // 10 ms each, many photos would keep the desktop waiting for seconds. DrawWaiting draws them.
    void MakeSameAngle(const std::vector<core::PhotoId>& ids, core::PhotoId lead);
    void MakeSameWidth(const std::vector<core::PhotoId>& ids, core::PhotoId lead);
    void MakeSameHeight(const std::vector<core::PhotoId>& ids, core::PhotoId lead);
    void MakeSameStyle(const std::vector<core::PhotoId>& ids, core::PhotoId lead);
    // Each photo a little, by chance, as core::RandomlyTurned and the others say. A photo on the
    // screen stays in the work area of its monitor.
    void RandomizeAngle(const std::vector<core::PhotoId>& ids, std::mt19937& random);
    void RandomizeSize(const std::vector<core::PhotoId>& ids, std::mt19937& random);
    void RandomizePosition(const std::vector<core::PhotoId>& ids,
                           std::span<const core::ScreenRect> workAreas, std::mt19937& random);
    // Draws the photos whose changes wait, from the top one down: one, and more until the slice
    // of time is over. Whether some are left.
    bool DrawWaiting(std::chrono::milliseconds slice);
    void ChangePicture(core::PhotoId id, std::wstring pictureFile, const core::CropRatio& crop,
                       core::PixelBuffer pixels, int fullWidth, int fullHeight);

    void BringToFront(core::PhotoId id);
    void SendToBack(core::PhotoId id);

    bool IsResizeAndRotateEnabled() const;
    bool IsResizeAndRotateEnabled(core::PhotoId id) const;
    void SetResizeAndRotateEnabled(bool enabled);
    void SetResizeAndRotateEnabled(core::PhotoId id, bool enabled);

    bool locked() const { return locked_; }
    void SetLocked(bool locked);

    // Gives the windows the owner that the desktop has now: new windows after Explorer has
    // restarted, and the same ones, as they are, if only the icons have gone into another window.
    void EnsureAttached();
    // Puts the windows back into their order, if somebody else has changed it, and over a desktop
    // that has been raised past them.
    void KeepOrder();
    // And right over the desktop as well, if Windows has left them over the window of another
    // program, or behind the desktop. Not while Windows is still moving them: the desktop that
    // Win+D raises comes after its windows.
    void Settle();
    void OnDisplayChanged();
    void ReleaseIdleMemory();

    // PhotoWindowDelegate
    void OnPhotoTouched(PhotoWindow& photo) override;
    void OnPhotoDragBegan(PhotoWindow& photo) override;
    void OnPhotoGeometryChanged(PhotoWindow& photo) override;
    void OnPhotoDragEnded(PhotoWindow& photo) override;
    void OnPhotoCommitted(PhotoWindow& photo) override;
    void OnPhotoGripToggleRequested(PhotoWindow& photo) override;
    void OnPhotoMenuRequested(PhotoWindow& photo, POINT screenPoint) override;
    void OnPhotoFilesDropped(PhotoWindow& photo, std::vector<std::wstring> files) override;
    void OnPhotoPixelsNeeded(PhotoWindow& photo, int side) override;
    void OnPhotoDpiChanged(PhotoWindow& photo) override;
    void OnPhotoOrderChanging(PhotoWindow& photo, WINDOWPOS& position) override;
    void OnPhotoOrderChanged(PhotoWindow& photo) override;

private:
    PhotoWindow* Find(core::PhotoId id) const;
    // The window of the top photo, if it is on the desktop of this owner.
    HWND TopWindowOf(HWND owner) const;
    // The windows of the desk in the order that they should have, the top one first: the
    // photos, with the dimming layer between those that are worked on and the others.
    std::vector<win::Window*> WindowsInOrder();
    void ApplyOrder();
    // A photo window or the dimming layer.
    bool IsOfTheDesk(HWND window) const;
    // Whether the window, put under that one, would lie over a visible window of another kind
    // that it lies under now.
    bool WouldRise(HWND window, HWND above) const;
    // Keeps a window where it is when Windows is about to move it without lifting it.
    void HoldPlace(HWND window, WINDOWPOS& position);
    // Somebody else has given a window another place in the Z-order.
    void OrderDisturbed();
    // The desktop window that the lowest window of the desk has for its owner, if it is there.
    HWND CurrentOwner();
    // Puts the windows right over this desktop window if it lies over one of the photos, where
    // nobody sees it, and unless they are only to go up, also if a window of another kind lies
    // between.
    enum class Way { Up, UpOrDown };
    void LieOnDesktop(HWND owner, Way way);
    std::vector<core::PhotoId> BrightPhotos() const;
    bool IsDimmed(core::PhotoId id) const;
    void RefreshShading();
    void AfterGeometryChange(const std::vector<core::PhotoId>& ids);
    void ApplySameSize(const std::vector<core::PhotoId>& ids, core::PhotoId lead, bool width);
    // Changes each of the photos that has a window, and says so if there was one.
    void ChangeEach(const std::vector<core::PhotoId>& ids,
                    const std::function<void(PhotoWindow&)>& change);

    win::Logger& log_;
    PhotoDeskListener& listener_;
    core::PhotoList& photos_;
    // Above zero while the desk itself makes, moves or takes away its windows: what they
    // tell about their order then is its own doing. Before the windows, which it outlives.
    int arranging_ = 0;
    std::vector<std::unique_ptr<PhotoWindow>> windows_;
    std::map<core::PhotoId, int> pendingPixels_;  // requested side per photo
    ShadeWall wall_;
    std::vector<core::PhotoId> attended_;
    // A dimmed photo in the user's hand is bright until it is released.
    std::optional<core::PhotoId> touched_;
    DeskSettings settings_;
    bool locked_ = false;
    // What the desk has answered when Windows was about to move one of its windows, and when:
    // a window that is to go under another one of the desk goes or stays with that one.
    struct Answer {
        bool keep = false;
        ULONGLONG when = 0;
    };
    std::map<HWND, Answer> answers_;
    bool desktopMissing_ = false;
    bool adapting_ = false;
};

}  // namespace polarpins::ui
