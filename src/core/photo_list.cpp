// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/photo_list.hpp"

#include <algorithm>
#include <limits>
#include <map>
#include <ranges>
#include <utility>

#include "core/photo_layout.hpp"

namespace polarpins::core {
namespace {

constexpr int kMinVisibleSide = 32;

int IndexOf(std::span<const PhotoId> list, PhotoId id) {
    const auto found = std::ranges::find(list, id);
    return found == list.end() ? -1 : static_cast<int>(found - list.begin());
}

// The photo itself, without its shadow: two photos of one size look alike whatever
// shadows they have.
PhotoSize SizeOf(const SizedPhoto& photo) {
    return ComputePhotoSize(photo.placement.sideLength, photo.style, photo.pictureAspect);
}

void SetSide(SizedPhoto& photo, float side) {
    photo.placement.sideLength = ClampSideLength(side, photo.placement.maxSideLength);
}

// The side length is the width of landscape photos and the height of the others.
// A photo keeps its proportions at every size, so the other side follows from them.
void MatchWidth(SizedPhoto& photo, float width) {
    const PhotoSize size = SizeOf(photo);
    SetSide(photo, photo.pictureAspect > 1 ? width : width / (size.width / size.height));
}

void MatchHeight(SizedPhoto& photo, float height) {
    const PhotoSize size = SizeOf(photo);
    SetSide(photo, photo.pictureAspect > 1 ? height * (size.width / size.height) : height);
}

}  // namespace

std::vector<PhotoId> MoveInList(std::span<const PhotoId> list, std::span<const PhotoId> moved,
                                int position, bool after) {
    std::vector<PhotoId> result(list.begin(), list.end());
    int target = position + (after ? 1 : 0);
    std::vector<PhotoId> taken;
    for (const PhotoId id : moved) {
        const int index = IndexOf(result, id);
        if (index < 0) {
            continue;
        }
        result.erase(result.begin() + index);
        taken.push_back(id);
        if (index < target) {
            --target;
        }
    }
    target = std::clamp(target, 0, static_cast<int>(result.size()));
    result.insert(result.begin() + target, taken.begin(), taken.end());
    return result;
}

std::optional<std::vector<PhotoId>> MoveNextToTile(std::span<const PhotoId> list,
                                                   std::span<const PhotoId> moved, int position,
                                                   bool after,
                                                   const std::function<bool(PhotoId)>& hasTile) {
    if (position < 0) {
        return std::nullopt;
    }
    int tile = 0;
    for (size_t i = 0; i < list.size(); ++i) {
        if (!hasTile(list[i])) {
            continue;
        }
        if (tile == position) {
            return MoveInList(list, moved, static_cast<int>(i), after);
        }
        ++tile;
    }
    return std::nullopt;
}

bool CanDropInList(std::span<const PhotoId> list, std::span<const PhotoId> moved, int position,
                   bool after) {
    if (moved.empty()) {
        return false;
    }
    for (size_t i = 0; i + 1 < moved.size(); ++i) {
        if (IndexOf(list, moved[i]) + 1 != IndexOf(list, moved[i + 1])) {
            return true;  // a scattered selection always changes when gathered
        }
    }
    const int first = IndexOf(list, moved.front());
    const int last = IndexOf(list, moved.back());
    if ((first - 1 == position && after) || (last + 1 == position && !after)) {
        return false;
    }
    return position < first || position > last;
}

std::vector<PhotoRecord> OrderByList(std::vector<PhotoRecord> records,
                                     std::span<const PhotoId> list) {
    std::map<PhotoId, int> positions;
    for (size_t i = 0; i < list.size(); ++i) {
        positions[list[i]] = static_cast<int>(i);
    }
    const auto positionOf = [&positions](const PhotoRecord& record) {
        const auto found = positions.find(record.id);
        return found == positions.end() ? std::numeric_limits<int>::max() : found->second;
    };
    std::ranges::stable_sort(records, [&positionOf](const PhotoRecord& a, const PhotoRecord& b) {
        return positionOf(a) < positionOf(b);
    });
    return records;
}

std::vector<PhotoId> ListOrderOf(std::span<const PhotoRecord> records) {
    std::vector<const PhotoRecord*> sorted;
    sorted.reserve(records.size());
    for (const PhotoRecord& record : records) {
        sorted.push_back(&record);
    }
    std::ranges::stable_sort(sorted, [](const PhotoRecord* a, const PhotoRecord* b) {
        return a->listIndex < b->listIndex;
    });
    std::vector<PhotoId> ids;
    ids.reserve(sorted.size());
    for (const PhotoRecord* record : sorted) {
        ids.push_back(record->id);
    }
    return ids;
}

int OrderOnTopOf(std::span<const PhotoRecord> records) {
    int top = -1;
    for (const PhotoRecord& record : records) {
        top = std::max(top, record.order);
    }
    // A list that someone else has made can have the largest number there is.
    return top == std::numeric_limits<int>::max() ? top : top + 1;
}

bool IsLostOffScreen(const ScreenRect& photo, std::span<const ScreenRect> workAreas) {
    return std::ranges::none_of(workAreas, [&photo](const ScreenRect& area) {
        return area.right - photo.left >= kMinVisibleSide &&
               photo.right - area.left >= kMinVisibleSide &&
               area.bottom - photo.top >= kMinVisibleSide &&
               photo.bottom - area.top >= kMinVisibleSide;
    });
}

void MakeSameWidth(std::span<SizedPhoto> photos, size_t lead) {
    if (lead >= photos.size()) {
        return;
    }
    const float leadWidth = SizeOf(photos[lead]).width;
    float smallest = std::numeric_limits<float>::max();
    for (SizedPhoto& photo : photos) {
        MatchWidth(photo, leadWidth);
        smallest = std::min(smallest, SizeOf(photo).width);
    }
    for (SizedPhoto& photo : photos) {
        MatchWidth(photo, smallest);
    }
}

void MakeSameHeight(std::span<SizedPhoto> photos, size_t lead) {
    if (lead >= photos.size()) {
        return;
    }
    const float leadHeight = SizeOf(photos[lead]).height;
    float smallest = std::numeric_limits<float>::max();
    for (SizedPhoto& photo : photos) {
        MatchHeight(photo, leadHeight);
        smallest = std::min(smallest, SizeOf(photo).height);
    }
    for (SizedPhoto& photo : photos) {
        MatchHeight(photo, smallest);
    }
}

PhotoStyle StyleWithOwnCaption(const PhotoStyle& lead, const PhotoStyle& own) {
    PhotoStyle result = lead;
    result.text = own.text;
    return result;
}

void PhotoList::Reset(std::span<const PhotoRecord> waiting, std::vector<PhotoId> order) {
    order_ = std::move(order);
    photos_.clear();
    shown_.clear();
    stack_ = {};
    for (const PhotoRecord& record : waiting) {
        photos_[record.id].record = record;
    }
}

void PhotoList::SetOrder(std::vector<PhotoId> order) {
    order_ = std::move(order);
}

PhotoRecord& PhotoList::Show(PhotoRecord record) {
    const PhotoId id = record.id;
    Photo& photo = photos_[id];
    photo.record = std::move(record);
    photo.loading = false;
    if (!photo.shown) {
        photo.shown = true;
        shown_.push_back(id);
        // Whoever shows the photo tells its outline, once it is known.
        stack_.Add(id, {});
    }
    if (std::ranges::find(order_, id) == order_.end()) {
        order_.push_back(id);
    }
    return photo.record;
}

std::optional<PhotoRecord> PhotoList::Remove(PhotoId id) {
    std::optional<PhotoRecord> record = ShownRecord(id);
    const auto found = photos_.find(id);
    if (found == photos_.end()) {
        return std::nullopt;
    }
    if (!record) {
        record = found->second.record;
    }
    stack_.Remove(id);
    std::erase(shown_, id);
    std::erase(order_, id);
    photos_.erase(found);
    return record;
}

void PhotoList::KeepWaiting(const PhotoRecord& record) {
    Photo& photo = photos_[record.id];
    photo.loading = false;
    if (!photo.shown) {
        photo.record = record;
    }
}

void PhotoList::GiveUpLoading(PhotoId id) {
    if (const auto found = photos_.find(id); found != photos_.end()) {
        found->second.loading = false;
    }
}

bool PhotoList::HasTile(PhotoId id) const {
    const auto found = photos_.find(id);
    return found != photos_.end() && (found->second.shown || found->second.loading);
}

std::vector<PhotoTile> PhotoList::Tiles() const {
    std::vector<PhotoTile> tiles;
    tiles.reserve(order_.size());
    for (const PhotoId id : order_) {
        if (HasTile(id)) {
            const Photo& photo = photos_.at(id);
            tiles.emplace_back(id, photo.record.style.text, photo.loading);
        }
    }
    return tiles;
}

bool PhotoList::IsShown(PhotoId id) const {
    const auto found = photos_.find(id);
    return found != photos_.end() && found->second.shown;
}

std::vector<PhotoRecord> PhotoList::ShownRecords() const {
    std::vector<PhotoRecord> records;
    records.reserve(shown_.size());
    for (const PhotoId id : shown_) {
        PhotoRecord record = photos_.at(id).record;
        record.order = stack_.OrderOf(id);
        records.push_back(std::move(record));
    }
    return records;
}

std::optional<PhotoRecord> PhotoList::ShownRecord(PhotoId id) const {
    const auto found = photos_.find(id);
    if (found == photos_.end() || !found->second.shown) {
        return std::nullopt;
    }
    PhotoRecord record = found->second.record;
    record.order = stack_.OrderOf(id);
    return record;
}

std::optional<PhotoStyle> PhotoList::StyleOf(PhotoId id) const {
    const auto found = photos_.find(id);
    if (found == photos_.end() || !found->second.shown) {
        return std::nullopt;
    }
    return found->second.record.style;
}

std::vector<PhotoPlacement> PhotoList::ShownPlacements() const {
    std::vector<PhotoPlacement> placements;
    placements.reserve(shown_.size());
    for (const PhotoId id : shown_) {
        placements.push_back(photos_.at(id).record.placement);
    }
    return placements;
}

std::vector<MonitorBounds> PhotoList::ShownMonitors() const {
    std::vector<MonitorBounds> monitors;
    monitors.reserve(shown_.size());
    for (const PhotoId id : shown_) {
        monitors.push_back(photos_.at(id).record.monitor);
    }
    return monitors;
}

bool PhotoList::MoveNextToTile(std::span<const PhotoId> moved, int position, bool after) {
    std::optional<std::vector<PhotoId>> order = core::MoveNextToTile(
        order_, moved, position, after, [this](PhotoId id) { return HasTile(id); });
    if (!order) {
        return false;
    }
    order_ = std::move(*order);
    return true;
}

std::vector<PhotoRecord> PhotoList::All() const {
    std::vector<PhotoRecord> all = ShownRecords();
    for (const Photo& photo : photos_ | std::views::values) {
        if (!photo.shown) {
            all.push_back(photo.record);
        }
    }
    return OrderByList(std::move(all), order_);
}

}  // namespace polarpins::core
