// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo_stack.hpp"

#include <algorithm>
#include <memory>

namespace polarpins::core {
namespace {

bool Contains(const std::vector<PhotoId>& ids, PhotoId id) {
    return std::ranges::find(ids, id) != ids.end();
}

}  // namespace

PhotoStack::Entry* PhotoStack::Find(PhotoId id) {
    const auto it =
        std::ranges::find_if(entries_, [id](const Entry& entry) { return entry.id == id; });
    return it == entries_.end() ? nullptr : std::to_address(it);
}

const PhotoStack::Entry* PhotoStack::Find(PhotoId id) const {
    const auto it =
        std::ranges::find_if(entries_, [id](const Entry& entry) { return entry.id == id; });
    return it == entries_.end() ? nullptr : std::to_address(it);
}

void PhotoStack::Add(PhotoId id, const PhotoPolygon& polygon) {
    entries_.emplace_back(id, static_cast<int>(entries_.size()), polygon);
}

void PhotoStack::Remove(PhotoId id) {
    const Entry* entry = Find(id);
    if (!entry) {
        return;
    }
    const int removedOrder = entry->order;
    std::erase_if(entries_, [id](const Entry& other) { return other.id == id; });
    for (Entry& other : entries_) {
        if (other.order > removedOrder) {
            --other.order;
        }
    }
    if (shuffle_) {
        if (shuffle_->id == id) {
            shuffle_.reset();
        } else {
            std::erase_if(shuffle_->items, [id](const ShuffleItem& item) { return item.id == id; });
        }
    }
}

void PhotoStack::SetPolygon(PhotoId id, const PhotoPolygon& polygon) {
    if (Entry* entry = Find(id)) {
        entry->polygon = polygon;
    }
}

int PhotoStack::OrderOf(PhotoId id) const {
    const Entry* entry = Find(id);
    return entry ? entry->order : -1;
}

void PhotoStack::SetOrder(PhotoId id, int order) {
    Entry* entry = Find(id);
    if (!entry) {
        return;
    }
    order = std::clamp(order, 0, static_cast<int>(entries_.size()) - 1);
    const int previous = entry->order;
    if (order == previous) {
        return;
    }
    for (Entry& other : entries_) {
        if (other.id == id) {
            continue;
        }
        if (order > previous && other.order > previous && other.order <= order) {
            --other.order;
        } else if (order < previous && other.order >= order && other.order < previous) {
            ++other.order;
        }
    }
    entry->order = order;
}

void PhotoStack::BringToFront(PhotoId id) {
    SetOrder(id, static_cast<int>(entries_.size()) - 1);
}

void PhotoStack::SendToBack(PhotoId id) {
    SetOrder(id, 0);
}

std::vector<PhotoId> PhotoStack::TopToBottom() const {
    std::vector<const Entry*> sorted;
    sorted.reserve(entries_.size());
    for (const Entry& entry : entries_) {
        sorted.push_back(&entry);
    }
    std::ranges::sort(sorted, [](const Entry* a, const Entry* b) { return a->order > b->order; });

    std::vector<PhotoId> ids;
    ids.reserve(sorted.size());
    for (const Entry* entry : sorted) {
        ids.push_back(entry->id);
    }
    return ids;
}

void PhotoStack::CollectAbove(PhotoId id, bool recursive, std::vector<PhotoId>& result) const {
    const Entry* entry = Find(id);
    for (const Entry& other : entries_) {
        if (other.order <= entry->order || Contains(result, other.id) ||
            !PolygonsIntersect(other.polygon, entry->polygon)) {
            continue;
        }
        result.push_back(other.id);
        if (recursive) {
            CollectAbove(other.id, true, result);
        }
    }
}

std::vector<PhotoId> PhotoStack::IntersectingAbove(PhotoId id, bool recursive) const {
    std::vector<PhotoId> result;
    if (!Find(id)) {
        return result;
    }
    CollectAbove(id, recursive, result);
    std::ranges::sort(result, [this](PhotoId a, PhotoId b) { return OrderOf(a) < OrderOf(b); });
    return result;
}

void PhotoStack::BeginShuffle(PhotoId id) {
    Shuffle shuffle{id, {}};
    for (PhotoId above : IntersectingAbove(id)) {
        shuffle.items.push_back({above, true});
    }
    shuffle_ = std::move(shuffle);
}

void PhotoStack::EndShuffle() {
    shuffle_.reset();
}

// Puts the photo right over the target. The photos lying on it below the
// target, directly or through one another, go up with it and stay on top of
// it. Does nothing if one of them lies under the target as well, because the
// photo could not physically slide between them.
//
// Nothing above the target moves, and the photos that do move pass only ones
// they do not overlap, so no other two overlapping photos change places. The
// original gathered the whole pile above the photo instead, including what
// lay over the target, and pulled it down next to the photo: that put distant
// photos under ones they had been lying on.
void PhotoStack::SlideOver(PhotoId id, PhotoId target) {
    const Entry* targetEntry = Find(target);
    const int targetOrder = targetEntry->order;
    std::vector<PhotoId> carried;
    for (PhotoId other : IntersectingAbove(id, true)) {
        const Entry* entry = Find(other);
        if (entry->order >= targetOrder) {
            continue;
        }
        if (PolygonsIntersect(entry->polygon, targetEntry->polygon)) {
            return;
        }
        carried.push_back(other);
    }
    // Each one takes the place right under what was above the target and
    // pushes the earlier ones down, so the lowest first keeps them in order.
    SetOrder(id, targetOrder);
    for (PhotoId other : carried) {
        SetOrder(other, targetOrder);
    }
}

bool PhotoStack::UpdateShuffle() {
    if (!shuffle_) {
        return false;
    }
    std::vector<int> before;
    before.reserve(entries_.size());
    for (const Entry& entry : entries_) {
        before.push_back(entry.order);
    }

    const PhotoId id = shuffle_->id;
    const std::vector<PhotoId> current = IntersectingAbove(id);
    for (const ShuffleItem& item : shuffle_->items) {
        // Only a photo that was left and then touched again counts.
        if (!item.intersects && Contains(current, item.id) && OrderOf(id) < OrderOf(item.id)) {
            SlideOver(id, item.id);
        }
    }
    for (ShuffleItem& item : shuffle_->items) {
        item.intersects = Contains(current, item.id);
    }

    for (size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].order != before[i]) {
            return true;
        }
    }
    return false;
}

}  // namespace polarpins::core
