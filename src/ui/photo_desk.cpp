// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/photo_desk.hpp"

#include <algorithm>
#include <cstdint>
#include <format>
#include <iterator>

#include "core/photo_layout.hpp"
#include "core/photo_list.hpp"
#include "core/placement.hpp"
#include "core/shading.hpp"
#include "core/window_order.hpp"
#include "win/desktop.hpp"

namespace polarpins::ui {
namespace {

// The desk is making, moving or taking away windows of its own.
class Arranging {
public:
    explicit Arranging(int& depth) : depth_(depth) { ++depth_; }
    ~Arranging() { --depth_; }
    Arranging(const Arranging&) = delete;
    Arranging& operator=(const Arranging&) = delete;

private:
    int& depth_;
};

// Where the windows are in the Z-order of Windows.
struct ZOrder {
    // The place that each of them should have, 0 for the first of the windows asked about,
    // from the highest one down.
    std::vector<size_t> places;
    // No visible window of another kind lies between them.
    bool together = true;
};

ZOrder ZOrderOf(std::span<win::Window* const> windows) {
    struct Search {
        std::span<win::Window* const> windows;
        ZOrder found;
        bool strangerBelow = false;
    };
    Search search{windows, {}, false};
    search.found.places.reserve(windows.size());
    EnumWindows(
        [](HWND candidate, LPARAM parameter) -> BOOL {
            Search& state = *reinterpret_cast<Search*>(parameter);
            const auto ours = std::ranges::find_if(
                state.windows,
                [candidate](const win::Window* window) { return window->hwnd() == candidate; });
            if (ours != state.windows.end()) {
                state.found.together = state.found.together && !state.strangerBelow;
                state.found.places.push_back(static_cast<size_t>(ours - state.windows.begin()));
            } else if (!state.found.places.empty() && IsWindowVisible(candidate)) {
                state.strangerBelow = true;
            }
            // Top-level windows come highest first.
            return state.found.places.size() < state.windows.size();
        },
        reinterpret_cast<LPARAM>(&search));
    return search.found;
}

// All the top-level windows from the highest one down, as they lie at one moment.
std::vector<HWND> TopLevelWindows() {
    std::vector<HWND> windows;
    EnumWindows(
        [](HWND window, LPARAM found) -> BOOL {
            reinterpret_cast<std::vector<HWND>*>(found)->push_back(window);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&windows));
    return windows;
}

constexpr UINT kOrderOnly = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER;

// What the windows of one request go under: each under the same window, so that the last one lies
// highest, or each under the one before it, and only the first under that window.
enum class Under { TheSame, TheOneBefore };

// All in one request, which Windows carries out in one go: 3 to 17 ms for the 153 photos of a
// heap, where one window after another took 50 to 65 ms.
void PlaceTogether(const std::vector<HWND>& windows, HWND over, Under under) {
    const auto place = [&windows, over, under](size_t at) {
        return under == Under::TheOneBefore && at > 0 ? windows[at - 1] : over;
    };
    HDWP together = BeginDeferWindowPos(static_cast<int>(windows.size()));
    for (size_t at = 0; together && at < windows.size(); ++at) {
        together = DeferWindowPos(together, windows[at], place(at), 0, 0, 0, 0, kOrderOnly);
    }
    if (together && EndDeferWindowPos(together)) {
        return;
    }
    // Windows has dropped the request: one window after another, then.
    for (size_t at = 0; at < windows.size(); ++at) {
        SetWindowPos(windows[at], place(at), 0, 0, 0, 0, kOrderOnly);
    }
}

// For how long an answer about one window holds for the window that Windows puts under it.
// Windows asks them one after another before it moves any, from another thread when Explorer
// moves the desktop: for 153 photos that took 20 ms, and 60 ms while the program was busy.
constexpr ULONGLONG kMovedTogetherMs = 2000;

}  // namespace

PhotoDesk::PhotoDesk(win::Logger& log, PhotoDeskListener& listener, core::PhotoList& photos)
    : log_(log), listener_(listener), photos_(photos) {
    wall_.SetOrderChangedHandler([this] { OrderDisturbed(); });
    wall_.SetOrderChangingHandler(
        [this](WINDOWPOS& position) { HoldPlace(wall_.hwnd(), position); });
}

PhotoDesk::~PhotoDesk() {
    // The windows go now, and what they tell meanwhile is nothing to act on.
    ++arranging_;
}

PhotoWindow* PhotoDesk::Find(core::PhotoId id) const {
    const auto it =
        std::ranges::find_if(windows_, [id](const auto& window) { return window->id() == id; });
    return it == windows_.end() ? nullptr : it->get();
}

void PhotoDesk::SetSettings(const DeskSettings& settings) {
    settings_ = settings;
    for (const auto& window : windows_) {
        window->SetAdaptToResolution(settings.adaptToResolution);
    }
}

void PhotoDesk::AddPhoto(core::PhotoRecord record, core::PixelBuffer pixels, int fullWidth,
                         int fullHeight, PixelsAfterDrawing after) {
    // The monitors may have changed since the record was saved.
    const std::vector<core::MonitorBounds> monitors = win::EnumerateMonitors();
    const core::MonitorBounds monitor = core::ChooseMonitor(
        record.monitor, record.placement.centerX, record.placement.centerY, monitors);
    record.placement = core::AdaptPlacement(record.placement, record.monitor, monitor,
                                            settings_.adaptToResolution);
    record.monitor = monitor;
    record.style.texturedBackground = settings_.texturedBackground;

    // A new photo goes on top. Its window starts right under the current top
    // one, so applying the order moves just that window instead of all the
    // others, and it is shown only once it is in place. Shown at the bottom
    // first, it made the photos of a loading profile flash out of order. That
    // window is asked for before the list has the new photo, which is the top
    // one from then on.
    const HWND owner = win::FindDesktopRoot();
    const HWND top = owner ? TopWindowOf(owner) : nullptr;

    const Arranging arranging(arranging_);
    const core::PhotoId id = record.id;
    core::PhotoRecord& listed = photos_.Show(std::move(record));
    auto picture = std::make_unique<render::Picture>(std::move(pixels), fullWidth, fullHeight);
    PhotoWindowDelegate& delegate = *this;
    auto window = std::make_unique<PhotoWindow>(listed, std::move(picture), delegate);
    window->SetDraggingEnabled(!locked_);
    window->SetAdaptToResolution(settings_.adaptToResolution);
    if (after == PixelsAfterDrawing::Dropped) {
        // Also if the desktop is not there yet, as at logon: then once it is.
        window->KeepNoPixelsOnceDrawn();
    }
    PhotoWindow& added = *window;
    photos_.SetOutline(id, added.layout().outerPolygon);
    windows_.push_back(std::move(window));

    if (owner && !added.AttachTo(owner, top)) {
        log_.Write(std::format("Photo {}: window creation failed, error {}", id, GetLastError()));
    }
    RefreshShading();
    added.Reveal();
}

HWND PhotoDesk::TopWindowOf(HWND owner) const {
    const std::vector<core::PhotoId> topToBottom = photos_.TopToBottom();
    if (topToBottom.empty()) {
        return nullptr;
    }
    const PhotoWindow* window = Find(topToBottom.front());
    return window && window->IsAttachedTo(owner) ? window->hwnd() : nullptr;
}

std::optional<core::PhotoRecord> PhotoDesk::RemovePhoto(core::PhotoId id) {
    if (!Find(id)) {
        return std::nullopt;
    }
    pendingPixels_.erase(id);
    const Arranging arranging(arranging_);
    // The window goes before the photo leaves the list, whose record it has.
    std::erase_if(windows_, [id](const auto& window) { return window->id() == id; });
    std::optional<core::PhotoRecord> record = photos_.Remove(id);
    std::erase(attended_, id);
    if (touched_ == id) {
        touched_.reset();
    }
    if (wall_.visible()) {
        RefreshShading();
    }
    return record;
}

void PhotoDesk::RemoveAll() {
    while (!windows_.empty()) {
        RemovePhoto(windows_.back()->id());
    }
}

void PhotoDesk::DeliverPixels(core::PhotoId id, core::PixelBuffer pixels) {
    pendingPixels_.erase(id);
    PhotoWindow* window = Find(id);
    if (!window) {
        return;
    }
    if (pixels.empty()) {
        log_.Write(std::format("Photo {}: cannot read the picture", id));
        return;
    }
    window->SetPixels(std::move(pixels));
    photos_.SetOutline(id, window->layout().outerPolygon);
}

void PhotoDesk::SetStyle(core::PhotoId id, const core::PhotoStyle& style) {
    PhotoWindow* window = Find(id);
    if (!window) {
        return;
    }
    if (window->record().style == style) {
        return;  // nothing to draw, and nothing to save
    }
    window->SetStyle(style, Drawing::Later);
    photos_.SetOutline(id, window->layout().outerPolygon);
    if (wall_.visible() && IsDimmed(id)) {
        RefreshShading();
    }
    listener_.OnDeskChanged();
    listener_.OnPhotosWaitToBeDrawn();
}

std::optional<core::ScreenRect> PhotoDesk::BoundsOf(const std::vector<core::PhotoId>& ids) const {
    std::vector<core::ScreenRect> rects;
    for (const core::PhotoId id : ids) {
        if (const PhotoWindow* window = Find(id)) {
            rects.push_back(core::WindowRectOf(window->layout()));
        }
    }
    return core::UnionOf(rects);
}

bool PhotoDesk::IsPhotoWindow(HWND window) const {
    return std::ranges::any_of(windows_,
                               [window](const auto& photo) { return photo->hwnd() == window; });
}

bool PhotoDesk::IsLost(core::PhotoId id, std::span<const core::ScreenRect> workAreas) const {
    const PhotoWindow* window = Find(id);
    if (!window) {
        return false;
    }
    return core::IsLostOffScreen(core::WindowRectOf(window->layout()), workAreas);
}

void PhotoDesk::AfterGeometryChange(const std::vector<core::PhotoId>& ids) {
    for (const core::PhotoId id : ids) {
        if (const PhotoWindow* window = Find(id)) {
            photos_.SetOutline(id, window->layout().outerPolygon);
        }
    }
    RefreshShading();
    listener_.OnDeskChanged();
    if (std::ranges::any_of(windows_, [](const auto& photo) { return photo->drawingWaits(); })) {
        listener_.OnPhotosWaitToBeDrawn();
    }
}

bool PhotoDesk::DrawWaiting(std::chrono::milliseconds slice) {
    const auto started = std::chrono::steady_clock::now();
    bool drawn = false;
    // Those on top first: they can be seen best.
    for (const core::PhotoId id : photos_.TopToBottom()) {
        PhotoWindow* window = Find(id);
        if (!window || !window->drawingWaits()) {
            continue;
        }
        if (drawn && std::chrono::steady_clock::now() - started >= slice) {
            return true;
        }
        window->DrawIfWaiting();
        drawn = true;
    }
    return false;
}

void PhotoDesk::MoveTopCenterTo(const std::vector<core::PhotoId>& ids, POINT point,
                                std::span<const core::ScreenRect> workAreas) {
    for (const core::PhotoId id : ids) {
        if (PhotoWindow* window = Find(id)) {
            window->MoveTopCenterTo(point, workAreas);
        }
    }
    AfterGeometryChange(ids);
}

void PhotoDesk::CenterIn(const std::vector<core::PhotoId>& ids, const core::ScreenRect& area) {
    for (const core::PhotoId id : ids) {
        if (PhotoWindow* window = Find(id)) {
            window->CenterIn(area);
        }
    }
    AfterGeometryChange(ids);
}

void PhotoDesk::MakeSameAngle(const std::vector<core::PhotoId>& ids, core::PhotoId lead) {
    const PhotoWindow* source = Find(lead);
    if (!source) {
        return;
    }
    const float angle = source->record().placement.angle;
    for (const core::PhotoId id : ids) {
        if (PhotoWindow* window = Find(id); window && id != lead) {
            window->SetAngle(angle, Drawing::Later);
        }
    }
    AfterGeometryChange(ids);
}

void PhotoDesk::ApplySameSize(const std::vector<core::PhotoId>& ids, core::PhotoId lead,
                              bool width) {
    std::vector<core::SizedPhoto> sized;
    std::vector<PhotoWindow*> photos;
    size_t leadIndex = 0;
    for (const core::PhotoId id : ids) {
        PhotoWindow* window = Find(id);
        if (!window) {
            continue;
        }
        if (id == lead) {
            leadIndex = photos.size();
        }
        core::SizedPhoto photo;
        photo.placement = window->record().placement;
        photo.placement.maxSideLength = core::MaxSideLengthFor(window->record().monitor);
        photo.style = window->record().style;
        photo.pictureAspect = window->pictureAspect();
        sized.push_back(std::move(photo));
        photos.push_back(window);
    }
    if (sized.empty()) {
        return;
    }
    if (width) {
        core::MakeSameWidth(sized, leadIndex);
    } else {
        core::MakeSameHeight(sized, leadIndex);
    }
    for (size_t i = 0; i < photos.size(); ++i) {
        photos[i]->SetSideLength(sized[i].placement.sideLength, Drawing::Later);
    }
    AfterGeometryChange(ids);
}

void PhotoDesk::MakeSameWidth(const std::vector<core::PhotoId>& ids, core::PhotoId lead) {
    ApplySameSize(ids, lead, true);
}

void PhotoDesk::MakeSameHeight(const std::vector<core::PhotoId>& ids, core::PhotoId lead) {
    ApplySameSize(ids, lead, false);
}

void PhotoDesk::MakeSameStyle(const std::vector<core::PhotoId>& ids, core::PhotoId lead) {
    const PhotoWindow* source = Find(lead);
    if (!source) {
        return;
    }
    const core::PhotoStyle style = source->record().style;
    for (const core::PhotoId id : ids) {
        if (PhotoWindow* window = Find(id); window && id != lead) {
            window->SetStyle(core::StyleWithOwnCaption(style, window->record().style),
                             Drawing::Later);
        }
    }
    AfterGeometryChange(ids);
}

void PhotoDesk::ChangeEach(const std::vector<core::PhotoId>& ids,
                           const std::function<void(PhotoWindow&)>& change) {
    bool changed = false;
    for (const core::PhotoId id : ids) {
        if (PhotoWindow* window = Find(id)) {
            change(*window);
            changed = true;
        }
    }
    if (changed) {
        AfterGeometryChange(ids);
    }
}

void PhotoDesk::RandomizeAngle(const std::vector<core::PhotoId>& ids, std::mt19937& random) {
    ChangeEach(ids, [&random](PhotoWindow& window) {
        window.SetAngle(core::RandomlyTurned(window.record().placement.angle, random),
                        Drawing::Later);
    });
}

void PhotoDesk::RandomizeSize(const std::vector<core::PhotoId>& ids, std::mt19937& random) {
    ChangeEach(ids, [&random](PhotoWindow& window) {
        const core::PhotoRecord& record = window.record();
        window.SetSideLength(core::RandomlyResized(record.placement.sideLength,
                                                   core::MaxSideLengthFor(record.monitor), random),
                             Drawing::Later);
    });
}

void PhotoDesk::RandomizePosition(const std::vector<core::PhotoId>& ids,
                                  std::span<const core::ScreenRect> workAreas,
                                  std::mt19937& random) {
    ChangeEach(ids, [workAreas, &random](PhotoWindow& window) {
        const core::PhotoRecord& record = window.record();
        window.MoveBy(core::RandomShift(core::BoundsOf(window.layout().outerPolygon),
                                        record.placement.sideLength * record.monitor.scale,
                                        core::WorkAreaOf(record.monitor, workAreas), random));
    });
}

void PhotoDesk::ChangePicture(core::PhotoId id, std::wstring pictureFile,
                              const core::CropRatio& crop, core::PixelBuffer pixels, int fullWidth,
                              int fullHeight) {
    PhotoWindow* window = Find(id);
    if (!window) {
        return;
    }
    pendingPixels_.erase(id);
    window->ChangePicture(std::move(pictureFile), crop, std::move(pixels), fullWidth, fullHeight);
    AfterGeometryChange({id});
}

std::vector<core::PhotoId> PhotoDesk::BrightPhotos() const {
    std::vector<core::PhotoId> bright = attended_;
    if (!attended_.empty() && touched_.has_value()) {
        bright.push_back(*touched_);
    }
    return bright;
}

bool PhotoDesk::IsDimmed(core::PhotoId id) const {
    const std::vector<core::PhotoId> bright = BrightPhotos();
    return !bright.empty() && std::ranges::find(bright, id) == bright.end();
}

void PhotoDesk::SetAttended(std::vector<core::PhotoId> ids) {
    if (ids == attended_) {
        return;
    }
    attended_ = std::move(ids);
    touched_.reset();
    RefreshShading();
}

void PhotoDesk::RefreshShading() {
    const Arranging arranging(arranging_);
    const std::vector<core::PhotoId> topToBottom = photos_.TopToBottom();
    const std::vector<core::PhotoId> bright = BrightPhotos();
    const core::ShadedOrder order = core::SplitForShading(topToBottom, bright);
    if (bright.empty() || !order.NeedsWall()) {
        wall_.Hide();
        ApplyOrder();
        return;
    }

    std::vector<ShadeShape> shapes;
    shapes.reserve(order.dimmed.size());
    for (const core::PhotoId id : order.dimmed) {
        const PhotoWindow* window = Find(id);
        if (!window) {
            continue;
        }
        shapes.push_back(ShadeShapeOf(window->layout(), window->record().style,
                                      window->record().placement.angle, window->resizeAndRotate()));
    }
    if (wall_.visible()) {
        // Other photos are bright now. First they go to their places over and under the wall,
        // then it gets its new shapes: for the moment between the two, a photo that went back
        // is bright where it lies. The other way round it would be bright on top of the
        // others, and the one that comes forward bright under them.
        ApplyOrder();
    }
    if (!wall_.Prepare(win::FindDesktopRoot(), shapes)) {
        wall_.Hide();
    }
    // A wall that was hidden is shown when it lies between the photos, and not before.
    ApplyOrder();
    wall_.Reveal();
}

void PhotoDesk::BringToFront(core::PhotoId id) {
    photos_.BringToFront(id);
    ApplyOrder();
    listener_.OnDeskChanged();
}

void PhotoDesk::SendToBack(core::PhotoId id) {
    photos_.SendToBack(id);
    ApplyOrder();
    listener_.OnDeskChanged();
}

bool PhotoDesk::IsResizeAndRotateEnabled() const {
    return std::ranges::any_of(windows_,
                               [](const auto& window) { return window->resizeAndRotate(); });
}

bool PhotoDesk::IsResizeAndRotateEnabled(core::PhotoId id) const {
    const PhotoWindow* window = Find(id);
    return window && window->resizeAndRotate();
}

void PhotoDesk::SetResizeAndRotateEnabled(bool enabled) {
    if (enabled) {
        SetLocked(false);
    }
    for (const auto& window : windows_) {
        window->SetResizeAndRotate(enabled);
    }
}

void PhotoDesk::SetResizeAndRotateEnabled(core::PhotoId id, bool enabled) {
    if (enabled) {
        SetLocked(false);
    }
    if (PhotoWindow* window = Find(id)) {
        window->SetResizeAndRotate(enabled);
    }
}

void PhotoDesk::SetLocked(bool locked) {
    if (locked_ != locked) {
        locked_ = locked;
        listener_.OnDeskChanged();
    }
    for (const auto& window : windows_) {
        window->SetDraggingEnabled(!locked);
        if (locked) {
            window->SetResizeAndRotate(false);
        }
    }
}

void PhotoDesk::EnsureAttached() {
    const HWND owner = win::FindDesktopRoot();
    if (!owner) {
        if (!desktopMissing_) {
            log_.Write("Desktop not found, waiting for Explorer");
            desktopMissing_ = true;
        }
        return;
    }
    desktopMissing_ = false;

    const Arranging arranging(arranging_);
    if (std::ranges::any_of(windows_, [owner](const auto& window) {
            const HWND before = GetWindow(window->hwnd(), GW_OWNER);
            return before && before != owner;
        })) {
        // If Win+D has raised the desktop already, it lies over the photos, whose owner has stayed
        // below. Then first they go over it, and get it for their owner afterwards: while Windows
        // is busy with Win+D, that took up to 130 ms for 177 photos.
        LieOnDesktop(owner, Way::Up);
    }
    std::vector<PhotoWindow*> attached;
    size_t moved = 0;
    for (const auto& window : windows_) {
        if (window->IsAttachedTo(owner)) {
            continue;
        }
        if (window->ChangeOwner(owner)) {
            ++moved;  // drawn and shown as it was
        } else {
            // When Explorer has started again, every photo is drawn again, as when a profile is
            // opened, and nobody works with any of them yet.
            window->KeepNoPixelsOnceDrawn();
            if (window->AttachTo(owner)) {
                attached.push_back(window.get());
            } else {
                log_.Write(std::format("Photo {}: reattach failed, error {}", window->id(),
                                       GetLastError()));
            }
        }
    }
    if (!attached.empty()) {
        log_.Write(std::format("Attached {} photo(s) to desktop 0x{:X}", attached.size(),
                               reinterpret_cast<std::uintptr_t>(owner)));
        RefreshShading();
        for (PhotoWindow* window : attached) {
            window->Reveal();
        }
    }
    // The layer has its window also while it is hidden. One whose owner is gone gets another when
    // it is needed.
    if (wall_.hwnd() && GetWindow(wall_.hwnd(), GW_OWNER) != owner) {
        wall_.ChangeOwner(owner);
    }
    if (moved > 0) {
        log_.Write(std::format("Moved {} photo(s) to desktop 0x{:X}", moved,
                               reinterpret_cast<std::uintptr_t>(owner)));
        // Windows may have raised the desktop meanwhile. Or it is about to, or in the middle of it:
        // then they have to be looked at once more.
        ApplyOrder();
        LieOnDesktop(owner, Way::UpOrDown);
        listener_.OnDeskDisturbed();
    }
}

void PhotoDesk::OnDisplayChanged() {
    if (adapting_) {
        return;
    }
    adapting_ = true;
    const std::vector<core::MonitorBounds> monitors = win::EnumerateMonitors();
    bool changed = false;
    for (const auto& window : windows_) {
        if (window->AdaptToMonitors(monitors)) {
            photos_.SetOutline(window->id(), window->layout().outerPolygon);
            changed = true;
        }
    }
    adapting_ = false;
    if (changed) {
        RefreshShading();
        listener_.OnDeskChanged();
    }
}

void PhotoDesk::ReleaseIdleMemory() {
    for (const auto& window : windows_) {
        window->ReleaseIdleMemory();
    }
}

std::vector<win::Window*> PhotoDesk::WindowsInOrder() {
    const std::vector<core::PhotoId> topToBottom = photos_.TopToBottom();
    const std::vector<core::PhotoId> bright = BrightPhotos();
    const core::ShadedOrder order = core::SplitForShading(topToBottom, bright);

    std::vector<win::Window*> ordered;
    const auto add = [&ordered](win::Window* window) {
        if (window && window->hwnd()) {
            ordered.push_back(window);
        }
    };
    for (const core::PhotoId id : order.lit) {
        add(Find(id));
    }
    // Also while it is still hidden: it is shown when it lies in its place.
    if (wall_.prepared()) {
        add(&wall_);
    }
    for (const core::PhotoId id : order.dimmed) {
        add(Find(id));
    }
    return ordered;
}

void PhotoDesk::ApplyOrder() {
    const Arranging arranging(arranging_);
    const std::vector<win::Window*> ordered = WindowsInOrder();
    if (ordered.empty()) {
        return;
    }
    const ZOrder now = ZOrderOf(ordered);
    // The window that should be on top has no window to be put under. It goes under the
    // highest one of the desk, which then goes under it: neither move puts any two windows in
    // an order that is neither the old nor the new one.
    const auto raise = [&ordered, &now] {
        if (now.places.empty()) {
            return;
        }
        const HWND highest = ordered[now.places.front()]->hwnd();
        if (highest != ordered.front()->hwnd() && ordered.front()->PlaceUnder(highest)) {
            SetWindowPos(highest, ordered.front()->hwnd(), 0, 0, 0, 0, kOrderOnly);
        }
    };

    if (!now.together || now.places.size() != ordered.size()) {
        // A window of another program has come between them, or Windows does not list them
        // all. Each is hung right under the one before it, which also takes such a window
        // out from between them.
        raise();
        for (size_t place = 1; place < ordered.size(); ++place) {
            ordered[place]->PlaceUnder(ordered[place - 1]->hwnd());
        }
        return;
    }

    // Only the windows that are out of place are moved, each right under the one before it.
    // Hanging every window under the one before it moves the whole heap, one window after
    // another, to let a single photo sink to its place, and the photo lies over those that
    // it belongs under until the last of them has moved.
    const std::vector<bool> stays = core::WindowsThatStay(now.places);
    for (size_t place = 0; place < ordered.size(); ++place) {
        if (stays[place]) {
            continue;
        }
        if (place == 0) {
            raise();
        } else {
            ordered[place]->PlaceUnder(ordered[place - 1]->hwnd());
        }
    }
}

bool PhotoDesk::IsOfTheDesk(HWND window) const {
    return window != nullptr && (window == wall_.hwnd() || IsPhotoWindow(window));
}

bool PhotoDesk::WouldRise(HWND window, HWND above) const {
    if (above == HWND_BOTTOM) {
        return false;
    }
    if (above == HWND_TOPMOST || above == HWND_NOTOPMOST) {
        return true;  // not what Windows does with the windows of the desktop: let it be
    }
    bool passes = false;
    for (HWND higher = GetWindow(window, GW_HWNDPREV); higher;
         higher = GetWindow(higher, GW_HWNDPREV)) {
        if (higher == above) {
            return passes;
        }
        passes = passes || (IsWindowVisible(higher) && !IsOfTheDesk(higher));
    }
    // Under no window at all is over all of them. Any other window was not above this one:
    // the move leads down.
    return above == HWND_TOP && passes;
}

void PhotoDesk::HoldPlace(HWND window, WINDOWPOS& position) {
    // Windows moves the windows that the desktop owns together: the top one under a window of
    // another kind, and each of the others under the one before it, in the order that they
    // had when it began. With 153 photos that is 154 moves, from the top window down. A photo
    // that the desk had brought forward meanwhile went back under the others, by all the
    // others being put over it. And on the owner's screen most of the photos were gone for two
    // pictures of a recording when a window opened after Win+D: taken down, as it seems,
    // before the desktop that Win+D had raised. Only a move that lifts the windows over those
    // of other programs is needed, as when Win+D raises the desktop. From any other one the
    // windows stay where they are, and the desk goes down to the desktop by itself, from its
    // lowest window up (Settle).
    const ULONGLONG now = GetTickCount64();
    const HWND above = position.hwndInsertAfter;
    const auto leader = IsOfTheDesk(above) ? answers_.find(above) : answers_.end();
    bool keep = false;
    if (leader != answers_.end() && now - leader->second.when < kMovedTogetherMs) {
        // Under a window that Windows moves in the same go: with it, or not at all. None of
        // them has moved yet when Windows asks, so where they lie now says nothing.
        keep = leader->second.keep;
    } else {
        keep = !WouldRise(window, above);
        if (keep && arranging_ == 0) {
            listener_.OnDeskDisturbed();
        }
    }
    answers_[window] = {keep, now};
    if (keep) {
        position.flags |= SWP_NOZORDER;
    }
}

void PhotoDesk::OrderDisturbed() {
    // Not while the desk itself moves its windows: that is where most of the news comes from.
    // And not put right at once: Windows tells every window of its new place, one after
    // another, and applying the order looks through all the windows of the desktop. For a heap
    // of 153 photos that was 154 times for one move. The application waits for the last one.
    if (arranging_ == 0) {
        listener_.OnDeskDisturbed();
    }
}

void PhotoDesk::KeepOrder() {
    const Arranging arranging(arranging_);
    ApplyOrder();
    if (const HWND owner = CurrentOwner()) {
        // Up only: a desktop that lies over them is there. One that lies far below may have yet to
        // follow them, and Settle waits for that.
        LieOnDesktop(owner, Way::Up);
    }
}

void PhotoDesk::Settle() {
    const Arranging arranging(arranging_);
    std::erase_if(answers_, [now = GetTickCount64()](const auto& answer) {
        return now - answer.second.when >= kMovedTogetherMs;
    });
    ApplyOrder();
    if (const HWND owner = CurrentOwner()) {
        LieOnDesktop(owner, Way::UpOrDown);
    }
}

HWND PhotoDesk::CurrentOwner() {
    const std::vector<win::Window*> ordered = WindowsInOrder();
    return ordered.empty() ? nullptr : GetWindow(ordered.back()->hwnd(), GW_OWNER);
}

void PhotoDesk::LieOnDesktop(HWND owner, Way way) {
    std::vector<HWND> moves;
    for (const win::Window* window : WindowsInOrder()) {
        moves.push_back(window->hwnd());
    }
    if (moves.empty()) {
        return;
    }
    // One look at the order decides everything here. Windows was asked for one window after another
    // before, and when Win+D raised the desktop meanwhile, the photos went to a place on top in the
    // way that is meant for going down.
    const std::vector<HWND> all = TopLevelWindows();
    const auto desktop = std::ranges::find(all, owner);
    if (desktop == all.end()) {
        return;
    }
    const auto isShown = [&moves](HWND window) {
        return std::ranges::find(moves, window) != moves.end();
    };
    const bool covered = std::any_of(desktop, all.end(), isShown);
    if (!covered) {
        // A window that nobody sees may lie between the desk and the desktop.
        const bool strangerBetween = std::any_of(
            std::ranges::find(all, moves.back()), desktop,
            [this](HWND window) { return IsWindowVisible(window) && !IsOfTheDesk(window); });
        if (way == Way::Up || !strangerBetween) {
            return;
        }
    }
    const auto higher = std::find_if(std::make_reverse_iterator(desktop), all.rend(),
                                     [this](HWND window) { return !IsOfTheDesk(window); });
    if (higher == all.rend()) {
        // Over a real desktop there is the taskbar. HWND_TOP would not do instead: Windows can
        // leave the windows of a program in the background under others all the same.
        return;
    }
    const HWND over = *higher;
    if (!wall_.prepared() && wall_.hwnd()) {
        moves.push_back(wall_.hwnd());  // hidden, and with the photos when it is needed again
    }
    // On the way down from the lowest window up, each right under the window that lies over the
    // desktop: the windows that have gone down lie under those that have not, as they belong. On
    // the way up, from under a desktop that has been raised, from the top one down, each under the
    // one before it. So at no moment does a photo lie over one that it belongs under.
    if (!covered) {
        std::ranges::reverse(moves);
        PlaceTogether(moves, over, Under::TheSame);
        return;
    }
    PlaceTogether(moves, over, Under::TheOneBefore);
    const std::vector<HWND> now = TopLevelWindows();
    if (std::any_of(std::ranges::find(now, owner), now.end(), isShown)) {
        // On a hidden desktop Windows has left all but the top one where they were, each time that
        // it was asked, and said nothing of it. This way it takes them.
        std::ranges::reverse(moves);
        PlaceTogether(moves, over, Under::TheSame);
    }
}

void PhotoDesk::OnPhotoTouched(PhotoWindow& photo) {
    if (IsDimmed(photo.id())) {
        touched_ = photo.id();
        RefreshShading();
    }
}

void PhotoDesk::OnPhotoDragBegan(PhotoWindow& photo) {
    if (settings_.naturalShuffling) {
        photos_.BeginShuffle(photo.id());
    }
}

void PhotoDesk::OnPhotoGeometryChanged(PhotoWindow& photo) {
    photos_.SetOutline(photo.id(), photo.layout().outerPolygon);
    if (wall_.visible() && IsDimmed(photo.id())) {
        RefreshShading();  // a dimmed photo turned with the wheel
    }
    if (photos_.UpdateShuffle()) {
        ApplyOrder();
    }
}

void PhotoDesk::OnPhotoDragEnded(PhotoWindow&) {
    photos_.EndShuffle();
    if (touched_.has_value()) {
        touched_.reset();
        RefreshShading();
    }
}

void PhotoDesk::OnPhotoCommitted(PhotoWindow&) {
    listener_.OnDeskChanged();
}

void PhotoDesk::OnPhotoGripToggleRequested(PhotoWindow& photo) {
    SetResizeAndRotateEnabled(photo.id(), !photo.resizeAndRotate());
}

void PhotoDesk::OnPhotoMenuRequested(PhotoWindow& photo, POINT screenPoint) {
    listener_.OnPhotoMenuRequested(photo.id(), screenPoint);
}

void PhotoDesk::OnPhotoFilesDropped(PhotoWindow& photo, std::vector<std::wstring> files) {
    listener_.OnPhotoFilesDropped(photo.id(), std::move(files));
}

void PhotoDesk::OnPhotoPixelsNeeded(PhotoWindow& photo, int side) {
    const auto pending = pendingPixels_.find(photo.id());
    if (pending != pendingPixels_.end() && pending->second >= side) {
        return;  // a large enough decode is already on its way
    }
    pendingPixels_[photo.id()] = side;
    listener_.OnPhotoPixelsNeeded(photo.record(), side);
}

void PhotoDesk::OnPhotoDpiChanged(PhotoWindow&) {
    OnDisplayChanged();
}

void PhotoDesk::OnPhotoOrderChanging(PhotoWindow& photo, WINDOWPOS& position) {
    HoldPlace(photo.hwnd(), position);
}

void PhotoDesk::OnPhotoOrderChanged(PhotoWindow&) {
    OrderDisturbed();
}

}  // namespace polarpins::ui
