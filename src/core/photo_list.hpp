// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/geometry.hpp"
#include "core/photo.hpp"
#include "core/photo_stack.hpp"
#include "core/profile_format.hpp"
#include "core/window_placement.hpp"

namespace polarpins::core {

// The Photo Manager shows photos in its own order, which is independent of
// their order on the desktop. It is stored as the order of sections in photos.ini.

// Moves the given photos, keeping their relative order, next to the photo at
// the given position of the list.
std::vector<PhotoId> MoveInList(std::span<const PhotoId> list, std::span<const PhotoId> moved,
                                int position, bool after);

// The Photo Manager has a tile for each photo but those whose pictures could
// not be loaded, which the list keeps all the same. Here the position counts
// only the photos with a tile. Empty if there is no such photo at that position.
std::optional<std::vector<PhotoId>> MoveNextToTile(std::span<const PhotoId> list,
                                                   std::span<const PhotoId> moved, int position,
                                                   bool after,
                                                   const std::function<bool(PhotoId)>& hasTile);

// False if the drop would leave the list as it is. moved must follow the list order.
bool CanDropInList(std::span<const PhotoId> list, std::span<const PhotoId> moved, int position,
                   bool after);

// Sorts records by the list. Records that are not in the list keep their
// relative order at the end.
std::vector<PhotoRecord> OrderByList(std::vector<PhotoRecord> records,
                                     std::span<const PhotoId> list);

// The ids in the order of their sections in photos.ini.
std::vector<PhotoId> ListOrderOf(std::span<const PhotoRecord> records);

// The order on the desktop of a photo that lies on top of all these: one more than the
// highest of theirs, and 0 if there are none. If one of them has the largest number there
// is, that number.
int OrderOnTopOf(std::span<const PhotoRecord> records);

// A photo counts as lost when it shows less than 32 pixels on every work area.
bool IsLostOffScreen(const ScreenRect& photo, std::span<const ScreenRect> workAreas);

// A photo as "make same size" needs to see it.
struct SizedPhoto {
    PhotoPlacement placement;
    PhotoStyle style;
    float pictureAspect = 1;
};

// Both first match all photos to the lead one and then shrink them to the
// smallest result, because some photos may have reached their size limits.
void MakeSameWidth(std::span<SizedPhoto> photos, size_t lead);
void MakeSameHeight(std::span<SizedPhoto> photos, size_t lead);

// The look of the lead photo with this photo's own caption.
PhotoStyle StyleWithOwnCaption(const PhotoStyle& lead, const PhotoStyle& own);

// A photo as the Photo Manager lists it.
struct PhotoTile {
    PhotoId id = 0;
    std::wstring caption;
    bool loading = false;  // its picture is still being read, so it has no window yet
};

// The photos of the profile: what photos.ini has. Every photo has its record here, whether it
// has a window on the desktop or waits for one, because its picture is still being read or
// cannot be read. Those stay in the list, so that a failure never drops a photo from the
// profile. The list has both orders as well: the one in which the Photo Manager shows the
// photos, and the one in which those with a window lie on the desktop.
//
// A photo with a window is changed where it is shown: Show gives the record itself, and the
// window writes to it while the user moves, turns or resizes the photo. So a list that is
// asked always has what is on the screen.
class PhotoList {
public:
    // The photos of a profile that has been read or restored: each waits for its picture. What
    // was there before is forgotten. No window may still have a record of it.
    void Reset(std::span<const PhotoRecord> waiting, std::vector<PhotoId> order);
    // The order of the Photo Manager alone. It may name photos that are just being made and
    // are in no list yet.
    void SetOrder(std::vector<PhotoId> order);
    const std::vector<PhotoId>& order() const { return order_; }

    // The photo gets its window now. It lies on top of the others on the desktop, and one that
    // the order of the Photo Manager does not name goes to its end. The record that comes back
    // is the one of the list, which stays where it is until the photo is removed.
    PhotoRecord& Show(PhotoRecord record);
    // The photo is deleted. Its record as it was, or nothing if there is no such photo.
    std::optional<PhotoRecord> Remove(PhotoId id);
    // A photo that gets no window anymore, such as one that was added while the program was
    // closing. It is saved like a photo that waits for its picture. A photo that has a window
    // stays as its window has it.
    void KeepWaiting(const PhotoRecord& record);
    // The picture of a photo that waits for it cannot be read. The photo stays in the list as
    // it is and gets no window, and so the Photo Manager does not show it anymore.
    void GiveUpLoading(PhotoId id);

    size_t shownCount() const { return shown_.size(); }
    size_t waitingCount() const { return photos_.size() - shown_.size(); }
    bool IsShown(PhotoId id) const;
    // The records of the photos with a window, in the order in which they got it. Each has its
    // place in the order on the desktop, as it is saved.
    std::vector<PhotoRecord> ShownRecords() const;
    // The same for one photo. Nothing if it has no window.
    std::optional<PhotoRecord> ShownRecord(PhotoId id) const;
    std::optional<PhotoStyle> StyleOf(PhotoId id) const;
    // Where the photos with a window lie, for a new photo that is put among them, and the
    // monitors that they belong to, one for each photo.
    std::vector<PhotoPlacement> ShownPlacements() const;
    std::vector<MonitorBounds> ShownMonitors() const;

    // What the Photo Manager shows, in its order: the photos with a window, and those whose
    // pictures are still being read. They have their places before they are on the desktop.
    std::vector<PhotoTile> Tiles() const;
    // Moves the photos, keeping their relative order, next to the one at the position among
    // these tiles. False, and nothing has changed, if there is no tile at that position.
    bool MoveNextToTile(std::span<const PhotoId> moved, int position, bool after);

    // The order on the desktop of the photos with a window, as PhotoStack has it. The outline
    // of a photo is what its window shows of it.
    void SetOutline(PhotoId id, const PhotoPolygon& outline) { stack_.SetPolygon(id, outline); }
    void BringToFront(PhotoId id) { stack_.BringToFront(id); }
    void SendToBack(PhotoId id) { stack_.SendToBack(id); }
    std::vector<PhotoId> TopToBottom() const { return stack_.TopToBottom(); }
    void BeginShuffle(PhotoId id) { stack_.BeginShuffle(id); }
    bool UpdateShuffle() { return stack_.UpdateShuffle(); }
    void EndShuffle() { stack_.EndShuffle(); }

    // All the photos for photos.ini, in the order of the Photo Manager. Photos that the order
    // does not name follow, those with a window first.
    std::vector<PhotoRecord> All() const;

private:
    struct Photo {
        PhotoRecord record;
        bool shown = false;
        bool loading = true;  // until it is shown, or is known to get no window
    };
    bool HasTile(PhotoId id) const;

    // A node of a map stays where it is, so a window can keep the record of its photo.
    std::map<PhotoId, Photo> photos_;
    std::vector<PhotoId> order_;  // of the Photo Manager
    std::vector<PhotoId> shown_;  // the photos with a window, as they got it
    PhotoStack stack_;            // their order on the desktop
};

}  // namespace polarpins::core
