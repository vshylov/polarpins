// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <optional>
#include <vector>

#include "core/geometry.hpp"
#include "core/photo.hpp"

namespace polarpins::core {

// The order of photos on the desktop, from 0 (bottom) to size() - 1 (top),
// together with "natural shuffling": a photo that is pulled out from under
// another one and pushed back ends up on top of it, like real paper.
class PhotoStack {
public:
    void Add(PhotoId id, const PhotoPolygon& polygon);
    void Remove(PhotoId id);
    void SetPolygon(PhotoId id, const PhotoPolygon& polygon);

    size_t size() const { return entries_.size(); }
    int OrderOf(PhotoId id) const;

    // Moves the photo to the given position, shifting the ones in between.
    void SetOrder(PhotoId id, int order);
    void BringToFront(PhotoId id);
    void SendToBack(PhotoId id);

    std::vector<PhotoId> TopToBottom() const;

    // Photos above the given one that overlap it, lowest first. When recursive,
    // also the photos overlapping those, and so on.
    std::vector<PhotoId> IntersectingAbove(PhotoId id, bool recursive = false) const;

    void BeginShuffle(PhotoId id);
    // Call after the dragged photo's polygon changes. Returns true if the order changed.
    bool UpdateShuffle();
    void EndShuffle();

private:
    struct Entry {
        PhotoId id = 0;
        int order = 0;
        PhotoPolygon polygon;
    };
    struct ShuffleItem {
        PhotoId id = 0;
        bool intersects = false;
    };
    struct Shuffle {
        PhotoId id = 0;
        std::vector<ShuffleItem> items;
    };

    Entry* Find(PhotoId id);
    const Entry* Find(PhotoId id) const;
    void CollectAbove(PhotoId id, bool recursive, std::vector<PhotoId>& result) const;
    void SlideOver(PhotoId id, PhotoId target);

    std::vector<Entry> entries_;
    std::optional<Shuffle> shuffle_;
};

}  // namespace polarpins::core
