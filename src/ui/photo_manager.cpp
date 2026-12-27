// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/photo_manager.hpp"

#include <uxtheme.h>
#include <windowsx.h>

#include <algorithm>
#include <array>
#include <set>

#include "core/color.hpp"
#include "core/help_contents.hpp"
#include "core/photo_list.hpp"
#include "core/ui_text.hpp"
#include "render/gdiplus.hpp"
#include "ui/photo_drag_window.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/dialog_window.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/keyboard.hpp"
#include "win/dark_mode.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

// The items of the menus, the buttons and the keys that are the business of the window alone.
// Those that ask the program for something have the number of their ui::Command instead.
enum : int {
    kCmdClose = PhotoManagerWindow::kCmdSelectAll + 1,
    kCmdOptReordering,
    kCmdOptDropping,
    kCmdOptBringForward,
    kCmdThumbSizeBase,  // six consecutive commands
    kCmdHelpUsing = kCmdThumbSizeBase + 6,
    kCmdHelpContents,
    kCmdHelpAbout,
};

constexpr int kListId = 100;
constexpr UINT_PTR kDragScrollTimer = 1;
constexpr UINT kDragScrollMs = 50;
constexpr int kDragScrollArea = 30;
constexpr int kThumbRadius = 4;
constexpr int kTileRadius = 6;

// How strongly the tile of a selected photo is filled, at rest and under the
// pointer, and how strong the line around it is: alphas of the accent color,
// or of the ink of the palette while the list has no focus.
struct TileLook {
    BYTE fill;
    BYTE hotFill;
    BYTE line;
};
constexpr TileLook kSelectedLook{32, 48, 140};
constexpr TileLook kIdleSelectedLook{16, 24, 36};
// The photo that leads a selection: denser, with a line twice as thick, so that
// it is told from the others at a glance.
constexpr TileLook kLeadLook{80, 96, 255};
constexpr TileLook kIdleLeadLook{36, 44, 96};
constexpr int kLeadLineWidth = 2;  // in the lines of the others

// What the look of a tile depends on.
struct TileState {
    bool selected = false;
    bool lead = false;           // of a selection of two photos or more
    bool active = false;         // the list has the focus
    bool hot = false;            // the pointer is over the tile
    bool keyboardFocus = false;  // the focus is on the tile, and its marks are shown
};

const TileLook& LookOf(const TileState& state) {
    if (state.active) {
        return state.lead ? kLeadLook : kSelectedLook;
    }
    return state.lead ? kIdleLeadLook : kIdleSelectedLook;
}

// The fill of a tile and the line around it. The line is so many hairlines wide.
chrome::Paint PaintOfTile(const TileState& state, const chrome::Palette& colors, int hairline) {
    chrome::Paint paint;
    paint.fill = colors.ink;
    paint.border = colors.ink;
    paint.borderWidth = hairline * (state.lead ? kLeadLineWidth : 1);
    if (!state.selected) {
        paint.fillAlpha = state.hot ? 12 : 0;
        paint.border = colors.accent;
        paint.borderAlpha = state.keyboardFocus ? 255 : 0;
        return paint;
    }
    const TileLook& look = LookOf(state);
    if (state.active) {
        paint.fill = colors.accent;
        paint.border = colors.accent;
    }
    paint.fillAlpha = state.hot ? look.hotFill : look.fill;
    paint.borderAlpha = state.keyboardFocus ? 255 : look.line;
    if (colors.dark) {
        // On a dark sheet the same share of a color shows less than on a white one.
        paint.fillAlpha = static_cast<BYTE>(std::min(255, paint.fillAlpha * 2));
        paint.borderAlpha = static_cast<BYTE>(std::min(255, paint.borderAlpha * 3 / 2));
    }
    return paint;
}

// The list has the color of a field behind its tiles. It keeps the colors it is given, so
// it gets them again whenever the palette changes.
void GiveListItsColors(HWND list, const chrome::Palette& colors) {
    // What Windows draws of the list: its scroll bar and the frame of a selection that is
    // dragged open, in the theme of Explorer, and the hint with a caption that did not fit.
    win::UseDarkTheme(list, colors.dark, L"explorer");
    win::UseDarkTheme(ListView_GetToolTips(list), colors.dark);
    ListView_SetBkColor(list, colors.field);
    ListView_SetTextBkColor(list, colors.field);
    ListView_SetTextColor(list, colors.fieldText);
}

constexpr int kLabelInset = 6;
constexpr BYTE kLostAlpha = 128;
constexpr int kStatusFirstPart = 120;

// The place of a thumbnail that is not there yet. In a contrast theme, where the colors are
// few and far apart, it is to be seen as well.
constexpr BYTE kPlaceFill = 11;
constexpr BYTE kPlaceSign = 42;
constexpr BYTE kContrastPlaceFill = 28;
constexpr BYTE kContrastPlaceSign = 140;

// The longest that a thumbnail waits to be painted while others follow it.
constexpr std::chrono::milliseconds kLongestUnpainted{15};

// A part of an item of the list, if the list has that item.
std::optional<RECT> ItemRect(HWND list, int index, int part) {
    if (index < 0) {
        return std::nullopt;
    }
    RECT rect{};
    if (!ListView_GetItemRect(list, index, &rect, part)) {
        return std::nullopt;
    }
    return rect;
}

// A list that measures the caption of an item sends the same notification as for drawing it,
// but with no place to draw in, and with the DC of its window. What is drawn comes from memory.
bool OnlyMeasures(const NMLVCUSTOMDRAW& draw) {
    return IsRectEmpty(&draw.nmcd.rc) && WindowFromDC(draw.nmcd.hdc) == draw.nmcd.hdr.hwndFrom;
}

}  // namespace

PhotoManagerWindow::PhotoManagerWindow(const ManagerOptions& options,
                                       PhotoManagerDelegate& delegate)
    : delegate_(delegate), options_(options) {}

PhotoManagerWindow::~PhotoManagerWindow() {
    Destroy();
}

bool PhotoManagerWindow::Open(int logicalWidth, int logicalHeight, bool maximized,
                              std::vector<ManagerItem> items, const core::ScreenRect* place) {
    // The monitor that the window opens on gives it the display scale.
    POINT anchor{};
    if (place) {
        anchor = {(place->left + place->right) / 2, (place->top + place->bottom) / 2};
    } else {
        GetCursorPos(&anchor);
    }
    if (!CreateFrame(strings::kManagerTitle, logicalWidth, logicalHeight, anchor)) {
        return false;
    }
    BuildMenu();
    const ToolButtonSpec tools[] = {
        {CommandId(Command::AddPhotos), ToolbarIcon::AddPhotos, strings::kToolOpen},
        {CommandId(Command::PastePhotos), ToolbarIcon::Paste, strings::kToolPaste},
        {},
        // In the order that the menus have.
        {CommandId(Command::Crop), ToolbarIcon::Crop, strings::kToolCrop},
        {CommandId(Command::Properties), ToolbarIcon::Properties, strings::kToolProperties},
        {},
        {CommandId(Command::Delete), ToolbarIcon::Delete, strings::kToolDelete},
    };
    AddToolbar(tools);
    const int edges[] = {kStatusFirstPart};
    AddStatusBar(edges);
    AddStatusSlider(static_cast<int>(core::kManagerThumbSizes.size()), options_.thumbSizeIndex);
    // clang-format off: a key in each line
    const ACCEL accelerators[] = {
        {FCONTROL | FVIRTKEY, 'W', kCmdClose},
        {FCONTROL | FVIRTKEY, 'O', CommandId(Command::AddPhotos)},
        {FCONTROL | FVIRTKEY, 'V', CommandId(Command::PastePhotos)},
        {FCONTROL | FVIRTKEY, 'R', CommandId(Command::ResizeAndRotate)},
        {FCONTROL | FVIRTKEY, 'P', CommandId(Command::Crop)},
        {FALT | FVIRTKEY, VK_RETURN, CommandId(Command::Properties)},
        {FVIRTKEY, VK_DELETE, CommandId(Command::Delete)},
        {FCONTROL | FVIRTKEY, 'A', kCmdSelectAll},
        {FVIRTKEY, VK_F1, kCmdHelpUsing},
        {FCONTROL | FVIRTKEY, VK_F1, kCmdHelpContents},
    };
    // clang-format on
    SetAccelerators(accelerators);
    CreateList();
    OnContentResized(ContentRect());
    // The list is filled before it is seen. Then the window is painted at once: the thumbnails
    // come as posted messages, and Windows asks for painting only when no message waits.
    Sync(std::move(items));
    ShowFrame(place ? *place : WorkAreaAt(anchor), maximized);
    GiveKeyboardTo(list_);
    PaintNow();
    return true;
}

void PhotoManagerWindow::PaintNow() {
    RedrawWindow(hwnd(), nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
    paintedAt_ = std::chrono::steady_clock::now();
}

void PhotoManagerWindow::BuildMenu() {
    const HMENU bar = CreateMenu();
    const HMENU manager = AddSubmenu(bar, strings::kMenuManager);
    AddItem(manager, CommandId(Command::BackUpProfile), strings::kMenuManagerBackUp);
    AddItem(manager, CommandId(Command::RestoreProfile), strings::kMenuManagerRestore);
    AddSeparator(manager);
    AddItem(manager, kCmdClose, strings::kMenuManagerClose);

    photoMenu_ = AddSubmenu(bar, strings::kMenuPhoto);
    AddItem(photoMenu_, CommandId(Command::AddPhotos), strings::kMenuPhotoOpen);
    AddItem(photoMenu_, CommandId(Command::PastePhotos), strings::kMenuPhotoPaste);
    AddSeparator(photoMenu_);
    AddItem(photoMenu_, CommandId(Command::BringToFront), strings::kMenuBringToFront);
    AddItem(photoMenu_, CommandId(Command::SendToBack), strings::kMenuSendToBack);
    AddSeparator(photoMenu_);
    const HMENU same = AddSubmenu(photoMenu_, strings::kMenuMakeSame);
    AddItem(same, CommandId(Command::MakeSameAngle), strings::kMenuSameAngle);
    AddItem(same, CommandId(Command::MakeSameWidth), strings::kMenuSameWidth);
    AddItem(same, CommandId(Command::MakeSameHeight), strings::kMenuSameHeight);
    AddItem(same, CommandId(Command::MakeSameStyle), strings::kMenuSameStyle);
    const HMENU randomize = AddSubmenu(photoMenu_, strings::kMenuRandomize);
    AddItem(randomize, CommandId(Command::RandomizeAngle), strings::kMenuRandomAngle);
    AddItem(randomize, CommandId(Command::RandomizeSize), strings::kMenuRandomSize);
    AddItem(randomize, CommandId(Command::RandomizePosition), strings::kMenuRandomPosition);
    AddItem(photoMenu_, CommandId(Command::ResizeAndRotate), strings::kMenuResizeRotate);
    AddItem(photoMenu_, CommandId(Command::Crop), strings::kMenuCrop);
    AddItem(photoMenu_, CommandId(Command::Properties), strings::kMenuProperties);
    SetMenuDefaultItem(photoMenu_, CommandId(Command::Properties), FALSE);
    AddSeparator(photoMenu_);
    AddItem(photoMenu_, CommandId(Command::Delete), strings::kMenuDelete);
    AddSeparator(photoMenu_);
    AddItem(photoMenu_, kCmdSelectAll, strings::kMenuSelectAll);

    const HMENU optionsMenu = AddSubmenu(bar, strings::kMenuOptions);
    AddItem(optionsMenu, kCmdOptReordering, strings::kMenuOptReordering);
    AddItem(optionsMenu, kCmdOptDropping, strings::kMenuOptDropping);
    AddItem(optionsMenu, kCmdOptBringForward, strings::kMenuOptBringForward);
    AddSeparator(optionsMenu);
    const HMENU sizes = AddSubmenu(optionsMenu, strings::kMenuOptThumbSize);
    for (size_t i = 0; i < core::kManagerThumbSizes.size(); ++i) {
        AddItem(sizes, kCmdThumbSizeBase + static_cast<int>(i),
                std::to_wstring(core::kManagerThumbSizes[i]).c_str());
    }
    // Not an option of this window, but a setting that is looked for here.
    AddSeparator(optionsMenu);
    AddItem(optionsMenu, CommandId(Command::DefaultStyle), strings::kMenuOptDefaultStyle);

    const HMENU help = AddSubmenu(bar, strings::kMenuHelp);
    AddItem(help, kCmdHelpUsing, strings::kMenuHelpUsing);
    AddItem(help, kCmdHelpContents, strings::kMenuHelpContents);
    AddItem(help, kCmdHelpAbout, strings::kMenuHelpAbout);
    AttachMenu(bar);
}

void PhotoManagerWindow::OnLanguageChanged() {
    if (returnItemShown_) {
        ModifyMenuW(photoMenu_, CommandId(Command::ReturnToScreen), MF_BYCOMMAND | MF_STRING,
                    CommandId(Command::ReturnToScreen), strings::kMenuReturn);
    }
    UpdateStatus();
}

void PhotoManagerWindow::CreateList() {
    list_ = CreateWindowExW(
        0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | LVS_ICON | LVS_AUTOARRANGE |
            LVS_ALIGNTOP | LVS_SHOWSELALWAYS | LVS_NOLABELWRAP |  // every tile has the same height
            LVS_SHAREIMAGELISTS,  // the image list belongs to this class
        0, 0, 0, 0, hwnd(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(kListId)),
        GetModuleHandleW(nullptr), nullptr);
    // The list marks the tile under the pointer itself.
    KeepFingersFromHover(list_);
    ListView_SetExtendedListViewStyle(list_, LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
    ListView_SetInsertMarkColor(list_, palette().accent);
    GiveListItsColors(list_, palette());  // and the theme of Explorer
    SendMessageW(list_, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont()), FALSE);
    RebuildImageList();
}

core::ManagerTiles PhotoManagerWindow::Tiles() const {
    return core::ComputeManagerTiles(options_.thumbSizeIndex, static_cast<int>(dpi()), lineHeight_);
}

win::UniqueBitmap PhotoManagerWindow::ComposePlaceholder() const {
    const bool contrast = palette().highContrast;
    return ComposePlaceholderCell(Tiles(), Px(kThumbRadius),
                                  {palette().text, contrast ? kContrastPlaceFill : kPlaceFill,
                                   contrast ? kContrastPlaceSign : kPlaceSign});
}

win::UniqueBitmap PhotoManagerWindow::ComposeThumbnail(core::PixelBuffer pixels) const {
    const core::ManagerTiles tiles = Tiles();
    return ComposeThumbnailCell(std::move(pixels), tiles.cellSize, tiles.cellHeight, tiles.padding,
                                Px(kThumbRadius), std::max(1, static_cast<int>(dpi()) / 96));
}

std::wstring PhotoManagerWindow::FitCaption(const std::wstring& caption) const {
    if (caption.empty()) {
        return {};
    }
    const HDC dc = GetDC(list_);
    const HGDIOBJ previous = SelectObject(dc, bodyFont());
    const core::TextMeasure measure{
        [dc](std::wstring_view text) {
            SIZE size{};
            GetTextExtentPoint32W(dc, text.data(), static_cast<int>(text.size()), &size);
            return static_cast<int>(size.cx);
        },
        [dc](std::wstring_view text, int width) {
            int count = 0;
            SIZE size{};
            GetTextExtentExPointW(dc, text.data(), static_cast<int>(text.size()), width, &count,
                                  nullptr, &size);
            return count;
        },
    };
    std::wstring fitted =
        core::FitCaption(caption, Tiles().tileWidth - Px(kLabelInset) * 2, measure);
    SelectObject(dc, previous);
    ReleaseDC(list_, dc);
    return fitted;
}

void PhotoManagerWindow::ApplyGrid() {
    const HDC dc = GetDC(list_);
    const HGDIOBJ previous = SelectObject(dc, bodyFont());
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    SelectObject(dc, previous);
    ReleaseDC(list_, dc);
    lineHeight_ = metrics.tmHeight;
    const core::ManagerTiles tiles = Tiles();
    ListView_SetIconSpacing(list_, tiles.tileWidth + tiles.gap, tiles.tileHeight + tiles.gap);
    // The room for a caption has changed with the tile.
    for (size_t i = 0; i < entries_.size(); ++i) {
        std::wstring label = FitCaption(entries_[i].caption);
        if (label != entries_[i].label) {
            entries_[i].label = std::move(label);
            ListView_SetItemText(list_, static_cast<int>(i), 0, entries_[i].label.data());
        }
    }
}

void PhotoManagerWindow::RebuildImageList() {
    const core::ManagerTiles tiles = Tiles();
    win::UniqueImageList images(ImageList_Create(tiles.cellSize, tiles.cellHeight, ILC_COLOR32,
                                                 static_cast<int>(entries_.size()) + 1, 16));
    if (const win::UniqueBitmap placeholder = ComposePlaceholder()) {
        ImageList_Add(images.get(), placeholder.get(), nullptr);
    }
    ListView_SetImageList(list_, images.get(), LVSIL_NORMAL);
    images_ = std::move(images);
    ApplyGrid();
    for (size_t i = 0; i < entries_.size(); ++i) {
        SetImage(static_cast<int>(i), kNoThumbnail);
    }
    if (!entries_.empty()) {
        ListView_Arrange(list_, LVA_DEFAULT);
    }
    RequestThumbnails();
}

void PhotoManagerWindow::SetImage(int index, int image) {
    entries_[static_cast<size_t>(index)].image = image;
    LVITEMW item{};
    item.mask = LVIF_IMAGE;
    item.iItem = index;
    item.iImage = image;
    ListView_SetItem(list_, &item);
}

void PhotoManagerWindow::RequestThumbnails() {
    RECT client{};
    GetClientRect(list_, &client);
    std::vector<core::PhotoId> unseen;
    const int side = Tiles().thumbSide;
    for (size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].loading) {
            continue;
        }
        const std::optional<RECT> item = ItemRect(list_, static_cast<int>(i), LVIR_ICON);
        if (item && item->bottom > client.top && item->top < client.bottom) {
            delegate_.OnManagerThumbnailNeeded(entries_[i].id, side);
        } else {
            unseen.push_back(entries_[i].id);
        }
    }
    for (const core::PhotoId id : unseen) {
        delegate_.OnManagerThumbnailNeeded(id, side);
    }
}

int PhotoManagerWindow::IndexOf(core::PhotoId id) const {
    const auto found =
        std::ranges::find_if(entries_, [id](const Entry& entry) { return entry.id == id; });
    return found == entries_.end() ? -1 : static_cast<int>(found - entries_.begin());
}

void PhotoManagerWindow::RemoveAt(int index) {
    const int image = entries_[static_cast<size_t>(index)].image;
    ListView_DeleteItem(list_, index);
    entries_.erase(entries_.begin() + index);
    if (image == kNoThumbnail) {
        return;
    }
    ImageList_Remove(images_.get(), image);
    for (size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].image > image) {
            SetImage(static_cast<int>(i), entries_[i].image - 1);
        }
    }
}

void PhotoManagerWindow::RemoveAll() {
    ListView_DeleteAllItems(list_);
    entries_.clear();
    ImageList_SetImageCount(images_.get(), kNoThumbnail + 1);
}

void PhotoManagerWindow::AppendEntry(const ManagerItem& item) {
    Entry entry;
    entry.id = item.id;
    entry.caption = item.caption;
    entry.label = FitCaption(entry.caption);
    entry.lost = item.lost;
    entry.resizeAndRotate = item.resizeAndRotate;
    entry.loading = item.loading;
    LVITEMW row{};
    row.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM | LVIF_STATE;
    row.iItem = static_cast<int>(entries_.size());
    row.pszText = entry.label.data();
    row.iImage = entry.image;
    row.lParam = item.id;
    row.state = item.lost ? LVIS_CUT : 0;
    row.stateMask = LVIS_CUT;
    ListView_InsertItem(list_, &row);
    entries_.push_back(std::move(entry));
    if (!item.loading) {
        delegate_.OnManagerThumbnailNeeded(item.id, Tiles().thumbSide);
    }
}

void PhotoManagerWindow::WriteItem(int index, bool selected, bool focused) {
    Entry& entry = entries_[static_cast<size_t>(index)];
    LVITEMW row{};
    row.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM | LVIF_STATE;
    row.iItem = index;
    row.pszText = entry.label.data();
    row.iImage = entry.image;
    row.lParam = entry.id;
    row.state = (selected ? LVIS_SELECTED : 0u) | (focused ? LVIS_FOCUSED : 0u) |
                (entry.lost ? LVIS_CUT : 0u);
    row.stateMask = LVIS_SELECTED | LVIS_FOCUSED | LVIS_CUT;
    ListView_SetItem(list_, &row);
}

void PhotoManagerWindow::Sync(std::vector<ManagerItem> items) {
    if (!list_) {
        return;
    }
    syncing_ = true;
    const std::vector<core::PhotoId> selectedBefore = SelectedIds();
    const std::optional<core::PhotoId> focusedBefore = FocusedId(false);
    const std::set<core::PhotoId> selected(selectedBefore.begin(), selectedBefore.end());

    bool changed = false;
    std::set<core::PhotoId> wanted;
    for (const ManagerItem& item : items) {
        wanted.insert(item.id);
    }
    if (!entries_.empty() && std::ranges::none_of(entries_, [&wanted](const Entry& entry) {
            return wanted.contains(entry.id);
        })) {
        // A restored profile has none of the photos of before. Taken away one by one, each
        // would move the pictures of all the others.
        SendMessageW(list_, WM_SETREDRAW, FALSE, 0);
        changed = true;
        RemoveAll();
    }
    for (int i = static_cast<int>(entries_.size()) - 1; i >= 0; --i) {
        if (!wanted.contains(entries_[static_cast<size_t>(i)].id)) {
            if (!changed) {
                SendMessageW(list_, WM_SETREDRAW, FALSE, 0);
                changed = true;
            }
            RemoveAt(i);
        }
    }
    for (const ManagerItem& item : items) {
        if (IndexOf(item.id) < 0) {
            if (!changed) {
                SendMessageW(list_, WM_SETREDRAW, FALSE, 0);
                changed = true;
            }
            AppendEntry(item);
        }
    }

    // Now both lists hold the same photos, perhaps in another order.
    std::vector<Entry> reordered;
    reordered.reserve(items.size());
    std::vector<core::PhotoId> loaded;  // since the last time
    bool rewrite = false;
    for (size_t i = 0; i < items.size(); ++i) {
        Entry entry = entries_[static_cast<size_t>(IndexOf(items[i].id))];
        rewrite = rewrite || entries_[i].id != entry.id || entry.caption != items[i].caption ||
                  entry.lost != items[i].lost;
        if (entry.caption != items[i].caption) {
            entry.caption = items[i].caption;
            entry.label = FitCaption(entry.caption);
        }
        entry.lost = items[i].lost;
        entry.resizeAndRotate = items[i].resizeAndRotate;
        if (entry.loading && !items[i].loading) {
            loaded.push_back(entry.id);
        }
        entry.loading = items[i].loading;
        reordered.push_back(std::move(entry));
    }
    entries_ = std::move(reordered);
    for (const core::PhotoId id : loaded) {
        delegate_.OnManagerThumbnailNeeded(id, Tiles().thumbSide);
    }
    if (rewrite) {
        if (!changed) {
            SendMessageW(list_, WM_SETREDRAW, FALSE, 0);
            changed = true;
        }
        for (size_t i = 0; i < entries_.size(); ++i) {
            WriteItem(static_cast<int>(i), selected.contains(entries_[i].id),
                      focusedBefore == entries_[i].id);
        }
    }
    if (changed) {
        SendMessageW(list_, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(list_, nullptr, TRUE);
    }
    syncing_ = false;
    UpdateLeadMark();
    UpdateCommands();
    UpdateStatus();
    if (selectedBefore != SelectedIds()) {
        delegate_.OnManagerSelectionChanged();
    }
}

void PhotoManagerWindow::SetThumbnail(core::PhotoId id, core::PixelBuffer pixels) {
    const int index = IndexOf(id);
    if (index < 0 || pixels.empty()) {
        return;
    }
    if (const win::UniqueBitmap cell = ComposeThumbnail(std::move(pixels))) {
        if (const int image = entries_[static_cast<size_t>(index)].image; image != kNoThumbnail) {
            ImageList_Replace(images_.get(), image, cell.get(), nullptr);
        } else if (const int added = ImageList_Add(images_.get(), cell.get(), nullptr); added > 0) {
            SetImage(index, added);
        }
        ListView_RedrawItems(list_, index, index);
    }
    // Windows asks for painting only when no message waits, and the thumbnails of a profile
    // come without a pause. Without this, all of them would show at once at the end.
    if (std::chrono::steady_clock::now() - paintedAt_ >= kLongestUnpainted) {
        PaintNow();
    }
}

void PhotoManagerWindow::ReloadThumbnail(core::PhotoId id) {
    if (IndexOf(id) >= 0) {
        delegate_.OnManagerThumbnailNeeded(id, Tiles().thumbSide);
    }
}

void PhotoManagerWindow::SetOptions(const ManagerOptions& options) {
    const bool sizeChanged = options.thumbSizeIndex != options_.thumbSizeIndex;
    options_ = options;
    if (sizeChanged && list_) {
        RebuildImageList();
    }
    SetStatusSlider(options_.thumbSizeIndex);
    UpdateCommands();
}

void PhotoManagerWindow::ChooseThumbSize(int index) {
    if (index == options_.thumbSizeIndex) {
        return;
    }
    ManagerOptions updated = options_;
    updated.thumbSizeIndex = index;
    SetOptions(updated);
    delegate_.OnManagerOptionsChanged(options_);
}

void PhotoManagerWindow::OnStatusSlider(int position) {
    ChooseThumbSize(position);
}

void PhotoManagerWindow::OnPaletteChanged() {
    if (list_) {
        ListView_SetInsertMarkColor(list_, palette().accent);
        GiveListItsColors(list_, palette());
        if (const win::UniqueBitmap placeholder = ComposePlaceholder()) {
            ImageList_Replace(images_.get(), kNoThumbnail, placeholder.get(), nullptr);
        }
        InvalidateRect(list_, nullptr, TRUE);
    }
}

std::vector<core::PhotoId> PhotoManagerWindow::SelectedIds() const {
    std::vector<core::PhotoId> ids;
    if (!list_) {
        return ids;
    }
    int index = -1;
    while ((index = ListView_GetNextItem(list_, index, LVNI_SELECTED)) >= 0) {
        if (static_cast<size_t>(index) < entries_.size()) {
            ids.push_back(entries_[static_cast<size_t>(index)].id);
        }
    }
    return ids;
}

std::optional<core::PhotoId> PhotoManagerWindow::FocusedId(bool mustBeSelected) const {
    if (!list_) {
        return std::nullopt;
    }
    const int index = ListView_GetNextItem(
        list_, -1, mustBeSelected ? LVNI_FOCUSED | LVNI_SELECTED : LVNI_FOCUSED);
    if (index < 0 || static_cast<size_t>(index) >= entries_.size()) {
        return std::nullopt;
    }
    return entries_[static_cast<size_t>(index)].id;
}

int PhotoManagerWindow::LeadIndex() const {
    if (!list_) {
        return -1;
    }
    const int focused = ListView_GetNextItem(list_, -1, LVNI_FOCUSED | LVNI_SELECTED);
    return focused >= 0 ? focused : ListView_GetNextItem(list_, -1, LVNI_SELECTED);
}

int PhotoManagerWindow::MarkedLeadIndex() const {
    return list_ && ListView_GetSelectedCount(list_) >= 2 ? LeadIndex() : -1;
}

std::optional<core::PhotoId> PhotoManagerWindow::LeadId() const {
    const int index = LeadIndex();
    if (index < 0 || static_cast<size_t>(index) >= entries_.size()) {
        return std::nullopt;
    }
    return entries_[static_cast<size_t>(index)].id;
}

void PhotoManagerWindow::UpdateLeadMark() {
    const int index = MarkedLeadIndex();
    std::optional<core::PhotoId> marked;
    if (index >= 0 && static_cast<size_t>(index) < entries_.size()) {
        marked = entries_[static_cast<size_t>(index)].id;
    }
    if (marked == markedLead_) {
        return;
    }
    for (const int item : {markedLead_.has_value() ? IndexOf(*markedLead_) : -1, index}) {
        if (item >= 0) {
            ListView_RedrawItems(list_, item, item);
        }
    }
    markedLead_ = marked;
}

SIZE PhotoManagerWindow::NormalSize() const {
    WINDOWPLACEMENT placement{sizeof(placement)};
    GetWindowPlacement(hwnd(), &placement);
    const RECT& rect = placement.rcNormalPosition;
    return {ToLogical(rect.right - rect.left), ToLogical(rect.bottom - rect.top)};
}

bool PhotoManagerWindow::maximized() const {
    return IsZoomed(hwnd()) != FALSE;
}

void PhotoManagerWindow::UpdateReturnItem(bool show) {
    if (show == returnItemShown_) {
        return;
    }
    returnItemShown_ = show;
    if (show) {
        InsertMenuW(photoMenu_, 0, MF_BYPOSITION | MF_STRING, CommandId(Command::ReturnToScreen),
                    strings::kMenuReturn);
        InsertMenuW(photoMenu_, 1, MF_BYPOSITION | MF_SEPARATOR, 0, nullptr);
    } else {
        DeleteMenu(photoMenu_, 1, MF_BYPOSITION);
        DeleteMenu(photoMenu_, CommandId(Command::ReturnToScreen), MF_BYCOMMAND);
    }
}

void PhotoManagerWindow::UpdateCommands() {
    const std::vector<core::PhotoId> selected = SelectedIds();
    const bool any = !selected.empty();
    bool anyLost = false;
    bool anyGrip = false;
    for (const core::PhotoId id : selected) {
        const Entry& entry = entries_[static_cast<size_t>(IndexOf(id))];
        anyLost = anyLost || entry.lost;
        anyGrip = anyGrip || entry.resizeAndRotate;
    }
    UpdateReturnItem(anyLost);
    EnableCommand(CommandId(Command::PastePhotos), delegate_.CanPastePhotos());
    for (const Command command :
         {Command::BringToFront, Command::SendToBack, Command::RandomizeAngle,
          Command::RandomizeSize, Command::RandomizePosition, Command::ResizeAndRotate,
          Command::Crop, Command::Properties, Command::Delete}) {
        EnableCommand(CommandId(command), any);
    }
    for (const Command command : {Command::MakeSameAngle, Command::MakeSameWidth,
                                  Command::MakeSameHeight, Command::MakeSameStyle}) {
        EnableCommand(CommandId(command), selected.size() >= 2);
    }
    CheckCommand(CommandId(Command::ResizeAndRotate), anyGrip);
    CheckCommand(kCmdOptReordering, options_.reordering);
    CheckCommand(kCmdOptDropping, options_.dropping);
    CheckCommand(kCmdOptBringForward, options_.bringForward);
    const HMENU menu = GetMenu(hwnd());
    CheckMenuRadioItem(menu, kCmdThumbSizeBase, kCmdThumbSizeBase + 5,
                       kCmdThumbSizeBase + std::clamp(options_.thumbSizeIndex, 0, 5), MF_BYCOMMAND);
}

void PhotoManagerWindow::UpdateStatus() {
    const size_t count = entries_.size();
    const size_t selected = list_ ? static_cast<size_t>(ListView_GetSelectedCount(list_)) : 0;
    SetStatusText(0, count > 0 ? strings::Format(strings::kStatusPhotos, count)
                               : strings::kStatusNoPhotos.str());
    SetStatusText(1, selected > 0 ? strings::Format(strings::kStatusSelected, selected)
                                  : strings::kStatusNoSelected.str());
}

void PhotoManagerWindow::Run(Command command) {
    // Photos that are added lie on the photo with the focus, and on none if it
    // is not selected. Everything else follows the lead that the list marks.
    const bool adds = command == Command::AddPhotos || command == Command::PastePhotos;
    delegate_.OnManagerCommand(command, SelectedIds(), adds ? FocusedId(true) : LeadId());
}

void PhotoManagerWindow::OnCommand(int id, int, HWND) {
    if (id >= kCmdThumbSizeBase &&
        id < kCmdThumbSizeBase + static_cast<int>(core::kManagerThumbSizes.size())) {
        ChooseThumbSize(id - kCmdThumbSizeBase);
        return;
    }
    switch (id) {
        case kCmdClose:
            OnCloseRequested();
            break;
        // An item that asks the program for something has the number of its command.
        case CommandId(Command::BackUpProfile):
        case CommandId(Command::RestoreProfile):
        case CommandId(Command::DefaultStyle):
        case CommandId(Command::ReturnToScreen):
        case CommandId(Command::AddPhotos):
        case CommandId(Command::BringToFront):
        case CommandId(Command::SendToBack):
        case CommandId(Command::MakeSameAngle):
        case CommandId(Command::MakeSameWidth):
        case CommandId(Command::MakeSameHeight):
        case CommandId(Command::MakeSameStyle):
        case CommandId(Command::RandomizeAngle):
        case CommandId(Command::RandomizeSize):
        case CommandId(Command::RandomizePosition):
        case CommandId(Command::Crop):
        case CommandId(Command::Properties):
        case CommandId(Command::Delete):
            Run(static_cast<Command>(id));
            break;
        case CommandId(Command::PastePhotos):
            if (delegate_.CanPastePhotos()) {
                Run(Command::PastePhotos);
            }
            break;
        case CommandId(Command::ResizeAndRotate): {
            const std::vector<core::PhotoId> selected = SelectedIds();
            const bool anyGrip = std::ranges::any_of(selected, [this](core::PhotoId p) {
                return entries_[static_cast<size_t>(IndexOf(p))].resizeAndRotate;
            });
            Run(anyGrip ? Command::DisableResizeRotate : Command::EnableResizeRotate);
            break;
        }
        case kCmdSelectAll:
            ListView_SetItemState(list_, -1, LVIS_SELECTED, LVIS_SELECTED);
            break;
        case kCmdOptReordering:
            options_.reordering = !options_.reordering;
            UpdateCommands();
            delegate_.OnManagerOptionsChanged(options_);
            break;
        case kCmdOptDropping:
            options_.dropping = !options_.dropping;
            UpdateCommands();
            delegate_.OnManagerOptionsChanged(options_);
            break;
        case kCmdOptBringForward:
            options_.bringForward = !options_.bringForward;
            UpdateCommands();
            delegate_.OnManagerOptionsChanged(options_);
            break;
        case kCmdHelpUsing:
            delegate_.OnManagerHelp(core::kHelpPhotoManager);
            break;
        case kCmdHelpContents:
            delegate_.OnManagerHelp(core::kHelpHome);
            break;
        case kCmdHelpAbout:
            delegate_.OnManagerHelp(core::kHelpAbout);
            break;
        default:
            break;
    }
}

LRESULT PhotoManagerWindow::OnNotify(const NMHDR& header) {
    if (header.hwndFrom != list_) {
        return 0;
    }
    switch (header.code) {
        case NM_CUSTOMDRAW: {
            const auto& draw = reinterpret_cast<const NMLVCUSTOMDRAW&>(header);
            switch (draw.nmcd.dwDrawStage) {
                case CDDS_PREPAINT:
                    return CDRF_NOTIFYITEMDRAW;
                case CDDS_ITEMPREPAINT:
                    if (OnlyMeasures(draw)) {
                        return CDRF_DODEFAULT;
                    }
                    if (!palette().highContrast) {
                        return DrawItem(draw);
                    }
                    // A contrast theme draws its own items. Only the mark of
                    // the lead is added, once the item is there.
                    return static_cast<int>(draw.nmcd.dwItemSpec) == MarkedLeadIndex()
                               ? CDRF_NOTIFYPOSTPAINT
                               : CDRF_DODEFAULT;
                case CDDS_ITEMPOSTPAINT:
                    DrawContrastLeadMark(draw);
                    return CDRF_DODEFAULT;
                default:
                    return CDRF_DODEFAULT;
            }
        }
        case LVN_ITEMCHANGING: {
            // Whatever is done with the selection is done with photos on the desktop. So one
            // that is not there yet cannot get into it, in whatever way it is selected.
            const auto& change = reinterpret_cast<const NMLISTVIEW&>(header);
            return !syncing_ && (change.uChanged & LVIF_STATE) != 0 &&
                   (change.uNewState & ~change.uOldState & LVIS_SELECTED) != 0 &&
                   change.iItem >= 0 && static_cast<size_t>(change.iItem) < entries_.size() &&
                   entries_[static_cast<size_t>(change.iItem)].loading;
        }
        case LVN_ITEMCHANGED: {
            const auto& change = reinterpret_cast<const NMLISTVIEW&>(header);
            if (!syncing_ && (change.uChanged & LVIF_STATE) &&
                ((change.uOldState ^ change.uNewState) & (LVIS_SELECTED | LVIS_FOCUSED))) {
                UpdateLeadMark();
                UpdateCommands();
                UpdateStatus();
                delegate_.OnManagerSelectionChanged();
            }
            break;
        }
        case LVN_GETINFOTIP: {
            // A caption that did not fit into its tile is shown in full.
            const auto& tip = reinterpret_cast<const NMLVGETINFOTIPW&>(header);
            if (tip.iItem >= 0 && static_cast<size_t>(tip.iItem) < entries_.size() &&
                tip.cchTextMax > 0) {
                const Entry& entry = entries_[static_cast<size_t>(tip.iItem)];
                lstrcpynW(tip.pszText, entry.label != entry.caption ? entry.caption.c_str() : L"",
                          tip.cchTextMax);
            }
            break;
        }
        case LVN_BEGINDRAG:
            BeginDrag();
            break;
        case NM_DBLCLK:
            if (reinterpret_cast<const NMITEMACTIVATE&>(header).iItem >= 0) {
                Run(Command::Properties);
            }
            break;
        default:
            break;
    }
    return 0;
}

std::optional<core::ManagerTileLayout> PhotoManagerWindow::LayoutOf(int index) const {
    if (index < 0 || static_cast<size_t>(index) >= entries_.size()) {
        return std::nullopt;
    }
    const std::optional<RECT> icon = ItemRect(list_, index, LVIR_ICON);
    const std::optional<RECT> bounds = ItemRect(list_, index, LVIR_BOUNDS);
    if (!icon || !bounds) {
        return std::nullopt;
    }
    return core::LayoutManagerTile(Tiles(), {icon->left, icon->top, icon->right, icon->bottom},
                                   bounds->bottom);
}

void PhotoManagerWindow::DrawContrastLeadMark(const NMLVCUSTOMDRAW& draw) const {
    const std::optional<core::ManagerTileLayout> layout =
        LayoutOf(static_cast<int>(draw.nmcd.dwItemSpec));
    if (!layout) {
        return;
    }
    // Around the cell where the list has drawn it, in the padding of the
    // thumbnail: the tile of the program would cross the caption, which the list
    // has at the bottom of the item. The theme fills a selected item with its
    // highlight, and of its two other colors the one that stands out more from
    // that is the thick line.
    const RECT cell{layout->listCell.left, layout->listCell.top, layout->listCell.right,
                    layout->listCell.bottom};
    const chrome::Palette& colors = palette();
    const auto color = [](COLORREF from) {
        return core::Color{255, GetRValue(from), GetGValue(from), GetBValue(from)};
    };
    const bool text = core::ClearerInkOn(color(colors.accent), color(colors.text),
                                         color(colors.base)) == color(colors.text);
    // The corners follow those of the thumbnail.
    chrome::DrawRing(draw.nmcd.hdc, cell, Px(kThumbRadius) + Tiles().padding,
                     text ? colors.text : colors.base, text ? colors.base : colors.text, dpi());
}

LRESULT PhotoManagerWindow::DrawItem(const NMLVCUSTOMDRAW& draw) const {
    const auto index = static_cast<int>(draw.nmcd.dwItemSpec);
    const std::optional<core::ManagerTileLayout> found = LayoutOf(index);
    if (!found) {
        return CDRF_DODEFAULT;
    }
    const core::ManagerTileLayout& layout = *found;
    const Entry& entry = entries_[static_cast<size_t>(index)];
    const HDC dc = draw.nmcd.hdc;
    const RECT tile{layout.tile.left, layout.tile.top, layout.tile.right, layout.tile.bottom};

    const UINT itemState = ListView_GetItemState(list_, index, LVIS_SELECTED | LVIS_FOCUSED);
    TileState state;
    state.selected = (itemState & LVIS_SELECTED) != 0;
    state.lead = state.selected && MarkedLeadIndex() == index;
    state.active = HasKeyboard(list_);
    state.hot = (draw.nmcd.uItemState & CDIS_HOT) != 0 || ListView_GetHotItem(list_) == index;
    state.keyboardFocus = state.active && (itemState & LVIS_FOCUSED) != 0 &&
                          (SendMessageW(list_, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS) == 0;
    const chrome::Palette& colors = palette();
    chrome::DrawRoundedRect(dc, tile, Px(kTileRadius),
                            PaintOfTile(state, colors, std::max(1, static_cast<int>(dpi()) / 96)));

    IMAGELISTDRAWPARAMS image{sizeof(image)};
    image.himl = images_.get();
    image.i = entry.image;
    image.hdcDst = dc;
    image.x = layout.cell.x;
    image.y = layout.cell.y;
    image.rgbBk = CLR_NONE;
    image.rgbFg = CLR_NONE;
    image.fStyle = ILD_TRANSPARENT;
    if (entry.lost) {
        image.fState = ILS_ALPHA;
        image.Frame = kLostAlpha;
    }
    ImageList_DrawIndirect(&image);

    if (!entry.label.empty()) {
        RECT label{layout.label.left, layout.label.top, layout.label.right, layout.label.bottom};
        const HGDIOBJ previousFont = SelectObject(dc, bodyFont());
        const int previousMode = SetBkMode(dc, TRANSPARENT);
        const COLORREF previousColor =
            SetTextColor(dc, entry.lost ? colors.mutedText : colors.text);
        DrawTextW(dc, entry.label.c_str(), static_cast<int>(entry.label.size()), &label,
                  DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
        SetTextColor(dc, previousColor);
        SetBkMode(dc, previousMode);
        SelectObject(dc, previousFont);
    }
    return CDRF_SKIPDEFAULT;
}

void PhotoManagerWindow::OnContentResized(const RECT& content) {
    if (list_) {
        MoveWindow(list_, content.left, content.top, content.right - content.left,
                   content.bottom - content.top, TRUE);
    }
}

void PhotoManagerWindow::OnDpiApplied() {
    if (list_) {
        SendMessageW(list_, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont()), TRUE);
        RebuildImageList();
    }
}

void PhotoManagerWindow::OnMenuOpening() {
    UpdateCommands();
}

void PhotoManagerWindow::OnActivated(bool active) {
    if (!active) {
        FinishDrag(false);
    }
    UpdateCommands();
}

void PhotoManagerWindow::OnFilesDropped(const std::vector<std::wstring>& files, POINT clientPoint) {
    MapWindowPoints(hwnd(), list_, &clientPoint, 1);
    LVHITTESTINFO hit{};
    hit.pt = clientPoint;
    const int index = ListView_HitTest(list_, &hit);
    std::optional<core::PhotoId> target;
    if (index >= 0 && static_cast<size_t>(index) < entries_.size()) {
        target = entries_[static_cast<size_t>(index)].id;
    }
    delegate_.OnManagerFilesDropped(files, target);
}

void PhotoManagerWindow::ShowContextMenu(POINT screenPoint) {
    UpdateCommands();
    if (screenPoint.x == -1 && screenPoint.y == -1) {
        RECT rect{};
        GetWindowRect(list_, &rect);
        screenPoint = {rect.left, rect.top};
        const int focused = ListView_GetNextItem(list_, -1, LVNI_FOCUSED);
        if (const std::optional<RECT> item = ItemRect(list_, focused, LVIR_ICON)) {
            screenPoint.x += (item->left + item->right) / 2;
            screenPoint.y += (item->top + item->bottom) / 2;
        }
    }
    TrackPopupMenu(photoMenu_, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, screenPoint.x,
                   screenPoint.y, 0, hwnd(), nullptr);
}

void PhotoManagerWindow::BeginDrag() {
    if (!options_.reordering && !options_.dropping) {
        return;
    }
    dragIds_ = SelectedIds();
    if (dragIds_.empty()) {
        return;
    }
    const core::PhotoId top = LeadId().value_or(dragIds_.front());
    dragWindow_ = std::make_unique<PhotoDragWindow>();
    if (!dragWindow_->Open(images_.get(), entries_[static_cast<size_t>(IndexOf(top))].image,
                           static_cast<int>(dragIds_.size()), dpi())) {
        dragWindow_.reset();
        dragIds_.clear();
        return;
    }
    dropTarget_ = DropTarget::None;
    dropItem_ = -1;
    SetCapture(hwnd());
    SetTimer(hwnd(), kDragScrollTimer, kDragScrollMs, nullptr);
    ContinueDrag();
}

void PhotoManagerWindow::ClearInsertMark() {
    LVINSERTMARK mark{sizeof(mark)};
    mark.iItem = -1;
    ListView_SetInsertMark(list_, &mark);
}

void PhotoManagerWindow::ContinueDrag() {
    if (!dragWindow_) {
        return;
    }
    POINT screen{};
    GetCursorPos(&screen);
    const HWND under = WindowFromPoint(screen);

    dropTarget_ = DropTarget::None;
    dropItem_ = -1;
    LVINSERTMARK mark{sizeof(mark)};
    mark.iItem = -1;
    if (options_.reordering && under == list_) {
        POINT client = screen;
        ScreenToClient(list_, &client);
        LVINSERTMARK hit{sizeof(hit)};
        if (ListView_InsertMarkHitTest(list_, &client, &hit) && hit.iItem >= 0) {
            const bool after = (hit.dwFlags & LVIM_AFTER) != 0;
            std::vector<core::PhotoId> order;
            order.reserve(entries_.size());
            for (const Entry& entry : entries_) {
                order.push_back(entry.id);
            }
            if (core::CanDropInList(order, dragIds_, hit.iItem, after)) {
                dropTarget_ = DropTarget::List;
                dropItem_ = hit.iItem;
                dropAfter_ = after;
                mark = hit;
            }
        }
    } else if (options_.dropping && under && delegate_.IsDesktopWindow(under)) {
        dropTarget_ = DropTarget::Desktop;
    }
    ListView_SetInsertMark(list_, &mark);
    dragWindow_->Update(screen, dropTarget_ != DropTarget::None);
}

void PhotoManagerWindow::AutoScrollDuringDrag() {
    if (!dragWindow_) {
        return;
    }
    POINT cursor{};
    GetCursorPos(&cursor);
    ScreenToClient(list_, &cursor);
    RECT client{};
    GetClientRect(list_, &client);
    const int direction =
        core::DragScrollDirection({client.left, client.top, client.right, client.bottom},
                                  {cursor.x, cursor.y}, Px(kDragScrollArea));
    if (direction != 0) {
        SendMessageW(list_, WM_VSCROLL, direction < 0 ? SB_LINEUP : SB_LINEDOWN, 0);
    }
}

void PhotoManagerWindow::FinishDrag(bool drop) {
    if (!dragWindow_) {
        return;
    }
    KillTimer(hwnd(), kDragScrollTimer);
    const DropTarget target = dropTarget_;
    const int item = dropItem_;
    const bool after = dropAfter_;
    std::vector<core::PhotoId> ids = std::move(dragIds_);
    dragIds_.clear();
    dropTarget_ = DropTarget::None;
    dropItem_ = -1;
    dragWindow_.reset();
    ClearInsertMark();
    if (GetCapture() == hwnd()) {
        ReleaseCapture();
    }
    if (!drop) {
        return;
    }
    if (target == DropTarget::List) {
        delegate_.OnManagerMoved(std::move(ids), item, after);
    } else if (target == DropTarget::Desktop) {
        POINT screen{};
        GetCursorPos(&screen);
        delegate_.OnManagerDroppedOnDesktop(std::move(ids), screen);
    }
}

LRESULT PhotoManagerWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_MOUSEMOVE:
            if (dragWindow_) {
                if (GetKeyState(VK_ESCAPE) < 0) {
                    FinishDrag(false);
                } else {
                    ContinueDrag();
                }
                return 0;
            }
            break;
        case WM_LBUTTONUP:
            if (dragWindow_) {
                FinishDrag(true);
                return 0;
            }
            break;
        case WM_RBUTTONDOWN:
            if (dragWindow_) {
                FinishDrag(false);
                return 0;
            }
            break;
        case WM_CAPTURECHANGED:
            if (dragWindow_ && reinterpret_cast<HWND>(lParam) != hwnd()) {
                FinishDrag(false);
            }
            return 0;
        case WM_TIMER:
            if (wParam == kDragScrollTimer) {
                AutoScrollDuringDrag();
                ContinueDrag();
                return 0;
            }
            break;
        case WM_CONTEXTMENU:
            if (reinterpret_cast<HWND>(wParam) == list_) {
                ShowContextMenu({GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
                return 0;
            }
            break;
        case WM_SETFOCUS:
            if (list_) {
                SetFocus(list_);
            }
            return 0;
        default:
            break;
    }
    return SdiWindow::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
