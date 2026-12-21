// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/manager_tiles.hpp"
#include "core/photo.hpp"
#include "core/pixel_buffer.hpp"
#include "core/profile_format.hpp"
#include "core/window_placement.hpp"
#include "ui/commands.hpp"
#include "ui/toolkit/sdi_window.hpp"

namespace polarpins::ui {

struct ManagerItem {
    core::PhotoId id = 0;
    std::wstring caption;
    bool lost = false;  // the photo cannot be seen on any monitor
    bool resizeAndRotate = false;
    // The photo is not on the desktop yet. Its tile keeps its place with the sign of a picture,
    // and nothing can be done with the photo, so the tile cannot be selected.
    bool loading = false;
};

using ManagerOptions = core::ManagerOptions;

class PhotoManagerDelegate {
public:
    // The photos follow the list order. The lead is the photo that the others
    // follow, as PhotoManagerWindow::LeadId has it. For photos that are added,
    // it is the photo they are put on: the focused one, and only if it is selected.
    virtual void OnManagerCommand(Command command, std::vector<core::PhotoId> selected,
                                  std::optional<core::PhotoId> lead) = 0;
    virtual void OnManagerMoved(std::vector<core::PhotoId> moved, int position, bool after) = 0;
    virtual void OnManagerDroppedOnDesktop(std::vector<core::PhotoId> photos,
                                           POINT screenPoint) = 0;
    virtual void OnManagerFilesDropped(std::vector<std::wstring> files,
                                       std::optional<core::PhotoId> target) = 0;
    virtual void OnManagerOptionsChanged(const ManagerOptions& options) = 0;
    virtual void OnManagerSelectionChanged() = 0;
    virtual void OnManagerThumbnailNeeded(core::PhotoId id, int side) = 0;
    virtual bool IsDesktopWindow(HWND window) const = 0;
    virtual bool CanPastePhotos() const = 0;
    virtual void OnManagerHelp(const wchar_t* topic) = 0;

protected:
    ~PhotoManagerDelegate() = default;
};

class PhotoDragWindow;

// A list of all photos with thumbnails: selection, reordering, dragging onto
// the desktop and operations on several photos at once.
class PhotoManagerWindow final : public SdiWindow {
public:
    // The item "Select all", for the smoke tests: it selects the photos that are loaded.
    static constexpr int kCmdSelectAll = kFirstOwnCommand;

    PhotoManagerWindow(const ManagerOptions& options, PhotoManagerDelegate& delegate);
    ~PhotoManagerWindow() override;

    // Opens with these photos, in the middle of the screen that has the mouse
    // pointer, or in the middle of the place, if one is given: a rectangle on
    // the screen that the window has the size for. When this returns, the whole
    // window has been painted, with a sign in place of each thumbnail.
    bool Open(int logicalWidth, int logicalHeight, bool maximized, std::vector<ManagerItem> items,
              const core::ScreenRect* place = nullptr);

    // Brings the list in line with the photos on the desk.
    void Sync(std::vector<ManagerItem> items);
    // Thumbnails may come one after another without a pause: the window paints
    // those that are there from time to time.
    void SetThumbnail(core::PhotoId id, core::PixelBuffer pixels);
    void ReloadThumbnail(core::PhotoId id);
    void SetOptions(const ManagerOptions& options);

    std::vector<core::PhotoId> SelectedIds() const;
    std::optional<core::PhotoId> FocusedId(bool mustBeSelected) const;
    // The photo that leads the selection: the others are made the same as it,
    // and what opens for one photo opens for it. That is the focused photo if
    // it is selected, or else the first of the selection. While two or more
    // photos are selected, its tile is denser and has a thicker line.
    std::optional<core::PhotoId> LeadId() const;

    // The size of the window when it is not maximized, in logical pixels.
    SIZE NormalSize() const;
    bool maximized() const;

protected:
    void OnCommand(int id, int code, HWND control) override;
    LRESULT OnNotify(const NMHDR& header) override;
    void OnContentResized(const RECT& content) override;
    void OnDpiApplied() override;
    void OnMenuOpening() override;
    void OnActivated(bool active) override;
    void OnFilesDropped(const std::vector<std::wstring>& files, POINT clientPoint) override;
    void OnLanguageChanged() override;
    void OnStatusSlider(int position) override;
    void OnPaletteChanged() override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    // The first picture of the image list is the sign that all the photos share whose
    // thumbnail is not there yet. Each thumbnail gets a picture of its own when it comes.
    static constexpr int kNoThumbnail = 0;

    struct Entry {
        core::PhotoId id = 0;
        std::wstring caption;
        std::wstring label;  // the caption cut to the width of a tile
        bool lost = false;
        bool resizeAndRotate = false;
        bool loading = false;
        int image = kNoThumbnail;
    };
    enum class DropTarget { None, List, Desktop };

    void BuildMenu();
    void CreateList();
    void RebuildImageList();
    // The grid of the list: the spacing that fits the tiles of the current thumbnail size.
    void ApplyGrid();
    // The sizes of an item at the current thumbnail size, DPI and font.
    core::ManagerTiles Tiles() const;
    std::wstring FitCaption(const std::wstring& caption) const;
    win::UniqueBitmap ComposePlaceholder() const;
    win::UniqueBitmap ComposeThumbnail(core::PixelBuffer pixels) const;
    // Asks for the thumbnails of all the photos that are loaded, for those in view first.
    void RequestThumbnails();
    // Paints at once whatever the window owes.
    void PaintNow();
    // Where the tile of an item is now. None for an item that the list does not have.
    std::optional<core::ManagerTileLayout> LayoutOf(int index) const;
    LRESULT DrawItem(const NMLVCUSTOMDRAW& draw) const;
    // In a contrast theme, where the list draws the items: the mark of the lead over its item.
    void DrawContrastLeadMark(const NMLVCUSTOMDRAW& draw) const;
    // The item of the lead, or -1 if nothing is selected.
    int LeadIndex() const;
    // The item whose tile shows that it leads, or -1: one photo alone leads nothing.
    int MarkedLeadIndex() const;
    // Repaints the tiles that have got or lost the mark of the lead.
    void UpdateLeadMark();
    void ChooseThumbSize(int index);
    void SetImage(int index, int image);
    void RemoveAt(int index);
    void RemoveAll();
    void AppendEntry(const ManagerItem& item);
    void WriteItem(int index, bool selected, bool focused);
    int IndexOf(core::PhotoId id) const;
    void UpdateCommands();
    void UpdateReturnItem(bool show);
    void UpdateStatus();
    void Run(Command command);
    void ShowContextMenu(POINT screenPoint);

    void BeginDrag();
    void ContinueDrag();
    void FinishDrag(bool drop);
    void ClearInsertMark();
    void AutoScrollDuringDrag();

    PhotoManagerDelegate& delegate_;
    ManagerOptions options_;
    std::vector<Entry> entries_;
    HWND list_ = nullptr;
    win::UniqueImageList images_;
    HMENU photoMenu_ = nullptr;
    int lineHeight_ = 0;  // of a caption, in pixels
    bool returnItemShown_ = false;
    bool syncing_ = false;
    std::chrono::steady_clock::time_point paintedAt_;  // by PaintNow
    // The photo whose tile was last painted as the lead. The list repaints an
    // item when its own state changes, but another item can make it the lead.
    std::optional<core::PhotoId> markedLead_;

    std::unique_ptr<PhotoDragWindow> dragWindow_;
    std::vector<core::PhotoId> dragIds_;
    DropTarget dropTarget_ = DropTarget::None;
    int dropItem_ = -1;
    bool dropAfter_ = false;
};

}  // namespace polarpins::ui
