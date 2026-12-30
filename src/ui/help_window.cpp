// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/help_window.hpp"

#include <shellapi.h>
#include <uxtheme.h>
#include <windowsx.h>

#include <algorithm>
#include <cwctype>
#include <optional>
#include <utility>

#include "core/help_page.hpp"
#include "ui/toolkit/combo_box.hpp"
#include "version.hpp"
#include "win/content.hpp"
#include "win/dark_mode.hpp"
#include "win/file_io.hpp"

namespace polarpins::ui {
namespace {

enum : int {
    kCmdClose = 400,
    kCmdBack,
    kCmdForward,
    kCmdHome,
    kCmdSearch,
    kCmdSearchBox,
    kCmdFindNext,
    kCmdFindPrevious,
};

constexpr int kTreeId = 101;
constexpr int kSearchBoxId = 102;

constexpr char kAppNameMark[] = "%APPNAME%";
constexpr char kAppNameUtf8[] = "Polar Pins";
constexpr wchar_t kAppNameMarkWide[] = L"%APPNAME%";
constexpr char kVersionMark[] = "%VERSION%";

// Logical pixels.
constexpr int kSplitterWidth = 8;
constexpr int kMinTreeWidth = 120;
constexpr int kMinPageWidth = 200;
constexpr int kSearchBoxWidth = 200;
constexpr int kSearchDropDown = 200;
constexpr int kTreeItemHeight = 20;
constexpr int kTreeIconSize = 16;

constexpr int kImageBook = 0;
constexpr int kImagePage = 1;

void ReplaceAll(std::string& text, std::string_view from, std::string_view to) {
    size_t at = text.find(from);
    while (at != std::string::npos) {
        text.replace(at, from.size(), to);
        at = text.find(from, at + to.size());
    }
}

// The page of the current language. A language without its own page uses the English one.
std::optional<std::string_view> FindHelpPage() {
    const std::wstring page = strings::kHelpPage.str();
    if (std::wstring_view(page).ends_with(L".htm")) {
        if (const auto content = win::FindContent(page)) {
            return content;
        }
    }
    return win::FindContent(core::kHelpPageName);
}

// A page as it is built in, with the name and the version of the program in their places.
std::string WithNameAndVersion(std::string_view content) {
    std::string page(content);
    ReplaceAll(page, kAppNameMark, kAppNameUtf8);
    ReplaceAll(page, kVersionMark, POLARPINS_VERSION_TEXT);
    return page;
}

// A file of the page, which is built into the program.
std::string_view FileOfHelp(std::wstring_view name) {
    return win::FindContent(core::HelpFileName(name)).value_or(std::string_view{});
}

void OpenInTheDefaultBrowser(const std::wstring& url) {
    ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

}  // namespace

HelpWindow::HelpWindow(const HelpGeometry& geometry, HelpSceneSetting scenes)
    : geometry_(geometry), scenes_(std::move(scenes)), openLink_(OpenInTheDefaultBrowser) {}

HelpWindow::~HelpWindow() {
    // The page is a child of this window, and goes before it.
    pane_.reset();
    Destroy();
}

void HelpWindow::SetScenes(HelpSceneSetting scenes) {
    scenes_ = std::move(scenes);
    if (pane_) {
        pane_->SetScenes(ScenePictures());
    }
}

// The page shows the program as it is now: it draws the pictures of its windows when the page
// comes near them, for the screen that this window is on. They are drawn on another thread as
// well (render::HelpPicturesAhead), so what draws them has the setting with it.
render::HelpScenePictures HelpWindow::ScenePictures() const {
    return [beside = hwnd(), setting = std::make_shared<const HelpSceneSetting>(scenes_)](
               std::wstring_view name) { return DrawHelpScene(name, beside, *setting); };
}

void HelpWindow::SetLinkOpener(LinkOpener opener) {
    openLink_ = std::move(opener);
}

bool HelpWindow::Open(std::wstring_view topic) {
    POINT cursor{};
    GetCursorPos(&cursor);
    if (!CreateFrame(strings::kHelpTitle, geometry_.width, geometry_.height, cursor)) {
        return false;
    }
    DragAcceptFiles(hwnd(), FALSE);
    pendingTopic_ = topic.empty() ? std::wstring_view(core::kHelpHome) : topic;
    BuildMenu();
    const ToolButtonSpec tools[] = {
        {kCmdBack, ToolbarIcon::Back, strings::kHelpToolBackward},
        {kCmdForward, ToolbarIcon::Forward, strings::kHelpToolForward},
        {kCmdHome, ToolbarIcon::Home, strings::kHelpToolHome},
    };
    AddToolbar(tools);
    const ToolButtonSpec searchTools[] = {
        {kCmdSearch, ToolbarIcon::Search},
        {kCmdSearchBox, ToolbarIcon::None, {}, kSearchBoxWidth},
        {kCmdFindNext, ToolbarIcon::FindNext},
        {kCmdFindPrevious, ToolbarIcon::FindPrevious},
    };
    AddTrailingToolbar(searchTools);
    AddStatusBar({});
    // clang-format off: a key in each line
    const ACCEL accelerators[] = {
        {FCONTROL | FVIRTKEY, 'W', kCmdClose},
        {FALT | FVIRTKEY, VK_LEFT, kCmdBack},
        {FALT | FVIRTKEY, VK_RIGHT, kCmdForward},
        {FALT | FVIRTKEY, VK_HOME, kCmdHome},
        {FCONTROL | FVIRTKEY, 'F', kCmdSearch},
        {FVIRTKEY, VK_F3, kCmdFindNext},
        {FSHIFT | FVIRTKEY, VK_F3, kCmdFindPrevious},
    };
    // clang-format on
    SetAccelerators(accelerators);
    CreateChildren();
    BuildContents();
    pane_->StartAt(pendingTopic_);
    OnBarsLayout();
    SizeSearchList();
    OnContentResized(ContentRect());
    ScrollTreeToSelection();  // it was filled while it had no height
    UpdateCommands();
    SetInitialFocus(pane_->hwnd());
    const core::ScreenRect area = WorkAreaAt(cursor);
    PlaceFrame(area);
    DrawPageAhead(area);
    ShowPlacedFrame(geometry_.maximized);
    return true;
}

// The page is laid out and drawn before the window is shown, at the size that its pane is
// going to have: the first drawing of a page takes a tenth of a second, and the window would
// stand there with an empty page while Windows lets it appear.
void HelpWindow::DrawPageAhead(const core::ScreenRect& area) {
    RECT pane{};
    GetClientRect(pane_->hwnd(), &pane);
    if (geometry_.maximized) {
        // A maximized frame has its borders outside the screen: its client area is as wide as
        // the work area, and lower than it by the title and the menu. The page gets what the
        // frame gains.
        RECT frame{};
        RECT client{};
        GetWindowRect(hwnd(), &frame);
        GetClientRect(hwnd(), &client);
        const int borders = frame.right - frame.left - client.right;
        const int bars = frame.bottom - frame.top - client.bottom - borders;
        pane.right += area.width() - client.right;
        pane.bottom += area.height() - bars - client.bottom;
    }
    pane_->DrawAhead(pane.right, pane.bottom);
}

void HelpWindow::BuildMenu() {
    const HMENU bar = CreateMenu();
    const HMENU file = AddSubmenu(bar, strings::kHelpMenuFile);
    AddItem(file, kCmdClose, strings::kHelpMenuClose);
    const HMENU navigation = AddSubmenu(bar, strings::kHelpMenuNavigation);
    AddItem(navigation, kCmdBack, strings::kHelpMenuBackward);
    AddItem(navigation, kCmdForward, strings::kHelpMenuForward);
    AddItem(navigation, kCmdHome, strings::kHelpMenuHome);
    AddSeparator(navigation);
    AddItem(navigation, kCmdSearch, strings::kHelpMenuSearch);
    AddItem(navigation, kCmdFindNext, strings::kHelpMenuFindNext);
    AddItem(navigation, kCmdFindPrevious, strings::kHelpMenuFindPrev);
    AttachMenu(bar);
}

void HelpWindow::CreateChildren() {
    tree_ = CreateWindowExW(
        0, WC_TREEVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | TVS_HASBUTTONS | TVS_TRACKSELECT |
            TVS_SHOWSELALWAYS | TVS_NOHSCROLL,  // a long title gets a tooltip, the tree stays put
        0, 0, 0, 0, hwnd(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTreeId)),
        GetModuleHandleW(nullptr), nullptr);
    SetWindowTheme(tree_, L"explorer", nullptr);
    TreeView_SetExtendedStyle(tree_, TVS_EX_DOUBLEBUFFER, TVS_EX_DOUBLEBUFFER);
    SendMessageW(tree_, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont()), FALSE);
    TreeView_SetItemHeight(tree_, Px(kTreeItemHeight));
    RebuildTreeImages();

    searchBox_ = CreateWindowExW(
        0, WC_COMBOBOXW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL, 0, 0, 0,
        0, hwnd(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSearchBoxId)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(searchBox_, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont()), FALSE);
    // Its list holds the earlier searches, which the wheel would otherwise
    // run through under the pointer.
    TakeWheelOnlyWithFocus(searchBox_);
    StyleComboBoxWithField(searchBox_);

    pane_ = std::make_unique<HelpPane>(*this, FileOfHelp, ScenePictures());
    pane_->Create(hwnd());
    GiveChildrenThePalette();
}

// The contents are a control of Windows, which draws them in a theme of its own. The search
// box asks the window for its colors, and the page is told which it has.
void HelpWindow::GiveChildrenThePalette() {
    const chrome::Palette& colors = palette();
    // What Windows has for a tree, by its own number.
    constexpr auto kOfWindows = static_cast<COLORREF>(-1);
    win::UseDarkTheme(tree_, colors.dark, L"explorer");
    TreeView_SetBkColor(tree_, colors.dark ? colors.field : kOfWindows);
    TreeView_SetTextColor(tree_, colors.dark ? colors.fieldText : kOfWindows);
    // A title that is longer than the tree is wide gets a hint.
    win::UseDarkTheme(TreeView_GetToolTips(tree_), colors.dark);

    // The list of earlier searches has a scroll bar when they are many.
    if (COMBOBOXINFO info{sizeof(info)}; GetComboBoxInfo(searchBox_, &info)) {
        win::UseDarkTheme(info.hwndList, colors.dark);
    }
    barBrush_.reset(CreateSolidBrush(colors.base));
    fieldBrush_.reset(CreateSolidBrush(colors.field));
    listBrush_.reset(CreateSolidBrush(chrome::OpenListColor(colors)));

    pane_->SetContrast(colors.highContrast);
    pane_->SetDark(colors.dark);
}

void HelpWindow::RebuildTreeImages() {
    // In the order of kImageBook and kImagePage.
    const ToolbarIcon icons[] = {ToolbarIcon::Book, ToolbarIcon::Page};
    win::UniqueImageList images = CreateToolbarImageList(icons, Px(kTreeIconSize));
    TreeView_SetImageList(tree_, images.get(), TVSIL_NORMAL);
    // A tree makes its indent wider for wider pictures and keeps it for narrower ones, as a
    // smaller scale brings them: every level stood too far to the right then. Asked for no
    // indent, the tree takes the narrowest that its pictures allow, which it also begins with.
    TreeView_SetIndent(tree_, 0);
    treeImages_ = std::move(images);
}

void HelpWindow::ScrollTreeToSelection() {
    SendMessageW(tree_, WM_VSCROLL, SB_TOP, 0);
    if (const HTREEITEM selected = TreeView_GetSelection(tree_)) {
        TreeView_EnsureVisible(tree_, selected);
    }
}

void HelpWindow::BuildContents() {
    const auto content = FindHelpPage();
    if (!content) {
        return;
    }
    page_ = WithNameAndVersion(*content);

    SendMessageW(tree_, WM_SETREDRAW, FALSE, 0);
    syncingTree_ = true;
    TreeView_DeleteAllItems(tree_);
    topics_ = core::ParseHelpContents(win::DecodeText(*content));
    std::vector<bool> hasChildren(topics_.size(), false);
    for (const core::HelpTopic& topic : topics_) {
        if (topic.parent >= 0) {
            hasChildren[static_cast<size_t>(topic.parent)] = true;
        }
    }
    treeItems_.assign(topics_.size(), nullptr);
    for (size_t i = 0; i < topics_.size(); ++i) {
        core::HelpTopic& topic = topics_[i];
        if (topic.title == kAppNameMarkWide) {
            topic.title = strings::kAppName;
        }
        const bool book = topic.parent < 0 || hasChildren[i];
        TVINSERTSTRUCTW insert{};
        insert.hParent =
            topic.parent >= 0 ? treeItems_[static_cast<size_t>(topic.parent)] : TVI_ROOT;
        insert.hInsertAfter = TVI_LAST;
        insert.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
        insert.item.pszText = topic.title.data();
        insert.item.lParam = static_cast<LPARAM>(i);
        insert.item.iImage = book ? kImageBook : kImagePage;
        insert.item.iSelectedImage = insert.item.iImage;
        treeItems_[i] = TreeView_InsertItem(tree_, &insert);
    }
    for (size_t i = 0; i < topics_.size(); ++i) {
        if (hasChildren[i]) {
            TreeView_Expand(tree_, treeItems_[i], TVE_EXPAND);
        }
    }
    if (!treeItems_.empty()) {
        TreeView_EnsureVisible(tree_, treeItems_.front());
    }
    syncingTree_ = false;
    SelectTopic(pendingTopic_);
    SendMessageW(tree_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(tree_, nullptr, TRUE);

    pane_->SetPage(core::ReadHelpPage(win::DecodeText(page_)));
}

void HelpWindow::ShowTopic(const std::wstring& topic) {
    pendingTopic_ = topic.empty() ? core::kHelpHome : topic;
    BringToForeground();
    SelectTopic(pendingTopic_);
    if (pane_) {
        pane_->OpenTopic(pendingTopic_);
    }
}

void HelpWindow::OnHelpTopicShown(std::wstring_view anchor) {
    SelectTopic(anchor);
}

void HelpWindow::OnHelpWaysChanged() {
    UpdateCommands();
}

// Nothing but a site on the web opens from the help: see core::IsWebLink.
void HelpWindow::OnHelpLinkOut(const std::wstring& target) {
    if (core::IsWebLink(target) && openLink_) {
        openLink_(target);
    }
}

void HelpWindow::SelectTopic(std::wstring_view anchor) {
    const auto topic = std::ranges::find_if(
        topics_, [anchor](const core::HelpTopic& t) { return t.anchor == anchor; });
    if (topic == topics_.end()) {
        return;
    }
    const HTREEITEM item = treeItems_[static_cast<size_t>(topic - topics_.begin())];
    if (TreeView_GetSelection(tree_) != item) {
        syncingTree_ = true;
        TreeView_SelectItem(tree_, item);
        syncingTree_ = false;
    }
}

std::wstring HelpWindow::SelectedAnchor() const {
    TVITEMW item{};
    item.mask = TVIF_PARAM;
    item.hItem = TreeView_GetSelection(tree_);
    if (item.hItem && TreeView_GetItem(tree_, &item) &&
        static_cast<size_t>(item.lParam) < topics_.size()) {
        return topics_[static_cast<size_t>(item.lParam)].anchor;
    }
    return pendingTopic_;
}

void HelpWindow::UpdateCommands() {
    EnableCommand(kCmdBack, pane_ && pane_->CanGoBack());
    EnableCommand(kCmdForward, pane_ && pane_->CanGoForward());
    const bool hasText = searchBox_ && GetWindowTextLengthW(searchBox_) > 0;
    EnableCommand(kCmdFindNext, hasText);
    EnableCommand(kCmdFindPrevious, hasText);
}

std::wstring HelpWindow::SearchBoxText() const {
    std::wstring text(static_cast<size_t>(GetWindowTextLengthW(searchBox_)) + 1, L'\0');
    const int length = GetWindowTextW(searchBox_, text.data(), static_cast<int>(text.size()));
    text.resize(static_cast<size_t>(length));
    return text;
}

void HelpWindow::BeginSearch() {
    if (!appliedSearch_.empty()) {
        appliedSearch_.clear();
        pane_->Search({});
    }
    SetFocus(searchBox_);
    SendMessageW(searchBox_, CB_SETEDITSEL, 0, MAKELPARAM(0, -1));
}

void HelpWindow::FindInPage(bool backward) {
    const std::wstring text = SearchBoxText();
    if (text.empty()) {
        return;
    }
    if (text != appliedSearch_) {
        appliedSearch_ = text;
        pane_->Search(text);  // nothing is marked for spaces alone
    }
    if (!backward) {
        // The most recent search goes to the top of the list.
        const LRESULT existing =
            SendMessageW(searchBox_, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
                         reinterpret_cast<LPARAM>(text.c_str()));
        if (existing != 0) {
            if (existing != CB_ERR) {
                SendMessageW(searchBox_, CB_DELETESTRING, static_cast<WPARAM>(existing), 0);
            }
            SendMessageW(searchBox_, CB_INSERTSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
            SetWindowTextW(searchBox_, text.c_str());
            SendMessageW(searchBox_, CB_SETEDITSEL, 0, MAKELPARAM(text.size(), text.size()));
        }
    }
    pane_->FindNext(backward);
}

bool HelpWindow::HandleKey(const MSG& message) {
    if (message.message != WM_KEYDOWN ||
        (message.wParam != VK_RETURN && message.wParam != VK_ESCAPE) || !searchBox_ ||
        (message.hwnd != searchBox_ && GetParent(message.hwnd) != searchBox_) ||
        SendMessageW(searchBox_, CB_GETDROPPEDSTATE, 0, 0)) {
        return false;
    }
    if (message.wParam == VK_RETURN) {
        FindInPage(false);
    } else {
        BeginSearch();
    }
    return true;
}

HelpGeometry HelpWindow::CurrentGeometry() const {
    HelpGeometry geometry = geometry_;
    if (hwnd()) {
        WINDOWPLACEMENT placement{sizeof(placement)};
        GetWindowPlacement(hwnd(), &placement);
        const RECT& rect = placement.rcNormalPosition;
        geometry.width = ToLogical(rect.right - rect.left);
        geometry.height = ToLogical(rect.bottom - rect.top);
        geometry.maximized = IsZoomed(hwnd()) != FALSE;
    }
    return geometry;
}

void HelpWindow::OnCommand(int id, int code, HWND) {
    if (id == kSearchBoxId) {
        if (code == CBN_EDITCHANGE) {
            UpdateCommands();
        } else if (code == CBN_SELCHANGE) {
            // The edit field gets the chosen text only after this notification.
            const LRESULT index = SendMessageW(searchBox_, CB_GETCURSEL, 0, 0);
            if (index != CB_ERR) {
                EnableCommand(kCmdFindNext, true);
                EnableCommand(kCmdFindPrevious, true);
            }
        }
        return;
    }
    switch (id) {
        case kCmdClose:
            OnCloseRequested();
            break;
        case kCmdBack:
            pane_->GoBack();
            break;
        case kCmdForward:
            pane_->GoForward();
            break;
        case kCmdHome:
            SelectTopic(core::kHelpHome);
            pane_->OpenTopic(core::kHelpHome);
            break;
        case kCmdSearch:
            BeginSearch();
            break;
        case kCmdFindNext:
            FindInPage(false);
            break;
        case kCmdFindPrevious:
            FindInPage(true);
            break;
        default:
            break;
    }
}

LRESULT HelpWindow::OnNotify(const NMHDR& header) {
    if (header.hwndFrom == tree_ && header.code == TVN_SELCHANGEDW && !syncingTree_) {
        const auto& change = reinterpret_cast<const NMTREEVIEWW&>(header);
        const auto index = static_cast<size_t>(change.itemNew.lParam);
        if (index < topics_.size()) {
            pane_->OpenTopic(topics_[index].anchor);
        }
    }
    return 0;
}

int HelpWindow::TreeWidth(const RECT& content) const {
    const int available = content.right - content.left;
    const int largest = std::max(available - Px(kSplitterWidth + kMinPageWidth), Px(kMinTreeWidth));
    return std::clamp(Px(geometry_.splitter), Px(kMinTreeWidth), largest);
}

RECT HelpWindow::SplitterRect() const {
    const RECT content = ContentRect();
    const int left = content.left + TreeWidth(content);
    return {left, content.top, left + Px(kSplitterWidth), content.bottom};
}

bool HelpWindow::IsOverSplitter(POINT point) const {
    const RECT splitter = SplitterRect();
    return PtInRect(&splitter, point) != FALSE;
}

void HelpWindow::OnContentResized(const RECT& content) {
    if (!tree_ || !pane_) {
        return;
    }
    const int treeWidth = TreeWidth(content);
    MoveWindow(tree_, content.left, content.top, treeWidth, content.bottom - content.top, TRUE);
    const int left = content.left + treeWidth + Px(kSplitterWidth);
    MoveWindow(pane_->hwnd(), left, content.top, std::max<int>(content.right - left, 0),
               content.bottom - content.top, TRUE);
    InvalidateRect(hwnd(), &content, FALSE);
}

void HelpWindow::OnBarsLayout() {
    RECT box{};
    if (searchBox_ && ToolbarItemRect(kCmdSearchBox, box)) {
        // At the height of its field, which the box sets itself: any more
        // would become the height of its list (see SizeSearchList).
        RECT field{};
        GetWindowRect(searchBox_, &field);
        const int fieldHeight = field.bottom - field.top;
        const int inset = std::max(1, Px(1));
        const int top = box.top + (box.bottom - box.top - fieldHeight) / 2;
        SetWindowPos(searchBox_, HWND_TOP, box.left + inset, top, box.right - box.left - inset * 2,
                     fieldHeight, SWP_NOACTIVATE);
    }
}

// A drop-down list keeps the height of its field and takes any more as the
// height of its open list, which shows while the list is empty: with earlier
// searches in it, the list is as high as they are. But the box does take the
// whole height first, over the page, and then goes back to its field without
// repainting what it covered. Given at every layout, that left a light box
// under the field at each step of a drag of the frame. So the list gets its
// height once the box has a width, without which the box would stay that
// high, and again at a new scale. Nothing is redrawn: the box ends as it was.
void HelpWindow::SizeSearchList() {
    RECT field{};
    GetWindowRect(searchBox_, &field);
    SetWindowPos(searchBox_, nullptr, 0, 0, field.right - field.left,
                 field.bottom - field.top + Px(kSearchDropDown),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
}

void HelpWindow::OnDpiApplied() {
    if (tree_) {
        SendMessageW(tree_, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont()), TRUE);
        TreeView_SetItemHeight(tree_, Px(kTreeItemHeight));
        RebuildTreeImages();
    }
    if (searchBox_) {
        SendMessageW(searchBox_, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont()), TRUE);
        SizeSearchList();
    }
    if (pane_) {
        pane_->ApplyScale();
    }
}

// The keys that move about a page go to the page, not to the frame around it.
void HelpWindow::OnActivated(bool active) {
    if (active && pane_ && GetFocus() == hwnd()) {
        SetFocus(pane_->hwnd());
    }
}

void HelpWindow::OnPaletteChanged() {
    if (pane_) {
        GiveChildrenThePalette();
        // Another accent color changes the pictures of the page as well.
        pane_->ForgetScenes();
        RedrawWindow(tree_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
        RedrawWindow(searchBox_, nullptr, nullptr,
                     RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
    }
}

void HelpWindow::OnLanguageChanged() {
    const auto content = FindHelpPage();
    if (!content) {
        return;
    }
    if (WithNameAndVersion(*content) == page_) {
        return;  // this language shares its page with the previous one
    }
    pendingTopic_ = SelectedAnchor();
    appliedSearch_.clear();  // the marks are gone with the old page
    // The page of every language has the same blocks, so the reader stays where they were.
    BuildContents();
    ScrollTreeToSelection();
}

void HelpWindow::PaintFrame(HDC dc) const {
    // The splitter belongs to the bars: their tone between two hairlines.
    const RECT splitter = SplitterRect();
    chrome::FillSolidRect(dc, splitter, palette().base);
    const int hairline = std::max(1, static_cast<int>(dpi()) / 96);
    const win::UniqueBrush line(CreateSolidBrush(palette().divider));
    const RECT leftEdge{splitter.left, splitter.top, splitter.left + hairline, splitter.bottom};
    const RECT rightEdge{splitter.right - hairline, splitter.top, splitter.right, splitter.bottom};
    FillRect(dc, &leftEdge, line.get());
    FillRect(dc, &rightEdge, line.get());
}

LRESULT HelpWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(hwnd(), &paint);
            PaintFrame(dc);
            EndPaint(hwnd(), &paint);
            return 0;
        }
        case WM_PRINTCLIENT:
            PaintFrame(reinterpret_cast<HDC>(wParam));
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                POINT point{};
                GetCursorPos(&point);
                ScreenToClient(hwnd(), &point);
                if (IsOverSplitter(point)) {
                    SetCursor(LoadCursorW(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
            }
            break;
        case WM_LBUTTONDOWN:
            if (IsOverSplitter({GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)})) {
                draggingSplitter_ = true;
                SetCapture(hwnd());
                return 0;
            }
            break;
        case WM_MOUSEMOVE:
            if (draggingSplitter_) {
                const RECT content = ContentRect();
                const int wanted = GET_X_LPARAM(lParam) - content.left - Px(kSplitterWidth) / 2;
                const int largest =
                    std::max<int>(content.right - content.left - Px(kSplitterWidth + kMinPageWidth),
                                  Px(kMinTreeWidth));
                geometry_.splitter = ToLogical(std::clamp(wanted, Px(kMinTreeWidth), largest));
                OnContentResized(content);
                return 0;
            }
            break;
        case WM_LBUTTONUP:
            if (draggingSplitter_) {
                ReleaseCapture();
                return 0;
            }
            break;
        case WM_CAPTURECHANGED:
            draggingSplitter_ = false;
            break;
        case WM_CTLCOLORSTATIC:
            // What shows around the rounded corners of the search box, which the program draws
            // unless a contrast theme is on: the bar that it stands on.
            if (!palette().highContrast && reinterpret_cast<HWND>(lParam) == searchBox_) {
                return reinterpret_cast<LRESULT>(barBrush_.get());
            }
            break;
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
            // The field of the search box and its list of earlier searches ask the window for
            // their colors, and Windows answers with its white, also in its dark mode.
            if (palette().dark) {
                const bool list = message == WM_CTLCOLORLISTBOX;
                const auto dc = reinterpret_cast<HDC>(wParam);
                SetTextColor(dc, palette().fieldText);
                SetBkColor(dc, list ? chrome::OpenListColor(palette()) : palette().field);
                return reinterpret_cast<LRESULT>(list ? listBrush_.get() : fieldBrush_.get());
            }
            break;
        default:
            break;
    }
    return SdiWindow::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
