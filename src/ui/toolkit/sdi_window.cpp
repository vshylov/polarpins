// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/sdi_window.hpp"

#include <shellapi.h>

#include <algorithm>

#include "ui/clipboard.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/menu_bar.hpp"
#include "win/dark_mode.hpp"

namespace polarpins::ui {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.Sdi";
constexpr wchar_t kWindowProperty[] = L"PolarPins.SdiWindow";
constexpr int kToolIconSize = 16;
constexpr int kToolPaddingX = 12;  // added to a button's icon and text
constexpr int kToolPaddingY = 12;
constexpr int kToolRadius = 4;
constexpr int kToolSeparatorInset = 5;  // from the ends of a separator to those of its button row
constexpr int kToolSeparatorShade = 44;
constexpr int kBandPadding = 4;  // between the toolbars and the edges of their band
constexpr int kMinWindowWidth = 320;
constexpr int kMinWindowHeight = 240;

// Under a menu bar, in the row above the client area, Windows draws a line in the color of
// its light menus. On dark bars it is a bright stripe, so it gets the color of the bars.
// In a program that was started at another display scale than the window has now, Windows 10
// draws it a row higher or lower, on the menu bar or on the client area: it takes the place at
// the scale of the program and makes it larger or smaller. Nothing is drawn in the usual row
// then, and what was there before is seen, also on light bars. So that row gets the color in any
// case, and the first rows of the client area with it, which are the room above the tools. On the
// menu bar the line is looked for near the right end, where the bar has no item. It can end a
// pixel or two before the last column.
// At the scale of the program nothing is looked for. Windows answers what color a pixel of a
// window has only with the next picture of the desktop, and now and then after half a second. The
// window would stand still for so long each time that its frame is drawn.
// The picture is that of the whole window: of the window itself, or one that it is printed
// into.
void CoverLineUnderMenuBar(HWND window, HDC dc, const chrome::Palette& palette) {
    MENUBARINFO bar{sizeof(bar)};
    if (!GetMenuBarInfo(window, OBJID_MENU, 0, &bar)) {
        return;  // no menu bar
    }
    RECT frame{};
    RECT client{};
    GetWindowRect(window, &frame);
    GetClientRect(window, &client);
    MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
    OffsetRect(&client, -frame.left, -frame.top);
    const UINT dpi = GetDpiForWindow(window);
    const int usual = client.top - 1;
    const int reach = 1 + static_cast<int>(dpi) / USER_DEFAULT_SCREEN_DPI;
    const int column = client.right - 1 - reach;
    const bool lineCanBeElsewhere = dpi != GetDpiForSystem();
    if (palette.highContrast) {
        // The menu bar and its line are those of Windows here. Only the row without either gets
        // the color that the bar has above it.
        const COLORREF ground =
            lineCanBeElsewhere ? GetPixel(dc, column, usual - reach - 1) : CLR_INVALID;
        if (ground != CLR_INVALID) {
            chrome::FillSolidRect(dc, {client.left, usual, client.right, client.top}, ground);
        }
        return;
    }
    chrome::FillSolidRect(dc, {client.left, usual, client.right, client.top + reach}, palette.base);
    for (int row = usual - reach; lineCanBeElsewhere && row < usual; ++row) {
        // Where the pixel cannot be read, as beyond the edge of the screen, the line may be.
        if (GetPixel(dc, column, row) != palette.base) {
            chrome::FillSolidRect(dc, {client.left, row, client.right, row + 1}, palette.base);
        }
    }
    // The light ground that Windows gives the menu bar can end a pixel or two farther to the right
    // than the bar that the program has filled (menu_bar.cpp). Last, or the line is not found.
    chrome::FillSolidRect(dc, {column, bar.rcBar.top - frame.top, client.right, usual},
                          palette.base);
}

void CoverLineUnderMenuBar(HWND window, const chrome::Palette& palette) {
    const HDC dc = GetWindowDC(window);
    CoverLineUnderMenuBar(window, dc, palette);
    ReleaseDC(window, dc);
}

int IdealToolbarWidth(HWND bar) {
    SIZE ideal{};
    return bar && SendMessageW(bar, TB_GETIDEALSIZE, FALSE, reinterpret_cast<LPARAM>(&ideal))
               ? ideal.cx
               : 0;
}

// Sets the width the toolbar wraps to and returns the height of its rows.
int FitToolbarToWidth(HWND bar, int width) {
    RECT current{};
    GetWindowRect(bar, &current);
    SetWindowPos(bar, nullptr, 0, 0, width, std::max<int>(current.bottom - current.top, 1),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    SendMessageW(bar, TB_AUTOSIZE, 0, 0);
    int height = 0;
    const int count = static_cast<int>(SendMessageW(bar, TB_BUTTONCOUNT, 0, 0));
    for (int index = 0; index < count; ++index) {
        RECT item{};
        if (SendMessageW(bar, TB_GETITEMRECT, index, reinterpret_cast<LPARAM>(&item))) {
            height = std::max<int>(height, item.bottom);
        }
    }
    return height;
}

// Whether anything in a menu can be chosen, also in the submenus it opens.
bool HasChoice(HMENU menu) {
    const int count = GetMenuItemCount(menu);
    for (int i = 0; i < count; ++i) {
        MENUITEMINFOW info{sizeof(info), MIIM_FTYPE | MIIM_STATE | MIIM_SUBMENU};
        if (!GetMenuItemInfoW(menu, static_cast<UINT>(i), TRUE, &info) ||
            (info.fType & MFT_SEPARATOR) != 0) {
            continue;
        }
        if (info.hSubMenu ? HasChoice(info.hSubMenu) : (info.fState & MFS_DISABLED) == 0) {
            return true;
        }
    }
    return false;
}

// Windows opens a submenu whose items are all gray as it opens any other. Its item is gray
// instead, and opens nothing. The windows enable the commands one at a time, so this is decided
// when the menu opens, after they have all been enabled.
void GraySubmenusWithNoChoice(HMENU menu) {
    const int count = GetMenuItemCount(menu);
    for (int i = 0; i < count; ++i) {
        if (const HMENU submenu = GetSubMenu(menu, i)) {
            EnableMenuItem(menu, static_cast<UINT>(i),
                           MF_BYPOSITION | (HasChoice(submenu) ? MF_ENABLED : MF_GRAYED));
        }
    }
}

}  // namespace

SdiWindow::~SdiWindow() {
    // Destroy the native window first so child controls drop their references
    // to our fonts, brushes and image lists before those are released.
    Destroy();
}

bool SdiWindow::RouteMessage(MSG& message) {
    if (!message.hwnd) {
        return false;
    }
    const HWND root = GetAncestor(message.hwnd, GA_ROOT);
    if (!root) {
        return false;
    }
    const auto* window = static_cast<const SdiWindow*>(GetPropW(root, kWindowProperty));
    return window && window->accelerators_ &&
           TranslateAcceleratorW(root, window->accelerators_.get(), &message) != 0;
}

bool SdiWindow::CreateFrame(strings::Text title, int logicalWidth, int logicalHeight,
                            POINT anchor) {
    if (!RegisterWindowClass(kClassName, 0, LoadCursorW(nullptr, IDC_ARROW),
                             reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_BTNFACE + 1))) ||
        !CreateNative(kClassName, WS_EX_APPWINDOW | WS_EX_ACCEPTFILES,
                      WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, nullptr)) {
        return false;
    }
    title_ = title;
    SetPropW(hwnd(), kWindowProperty, this);
    SetWindowTextW(hwnd(), title);
    InitTopLevel(anchor);
    CreateBodyFont();
    ApplyPalette();
    // It is not shown larger than its area anyway (PlaceFrame). A size from a larger monitor
    // could have most of the window lie on the next one until then.
    const core::ScreenRect area = WorkAreaAt(anchor);
    SetWindowPos(hwnd(), nullptr, 0, 0, std::min(Px(logicalWidth), area.width()),
                 std::min(Px(logicalHeight), area.height()),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    return true;
}

void SdiWindow::ShowFrame(const core::ScreenRect& area, bool maximized,
                          const core::ScreenRect* subject) {
    PlaceFrame(area, subject);
    ShowPlacedFrame(maximized);
}

void SdiWindow::PlaceFrame(const core::ScreenRect& area, const core::ScreenRect* subject) {
    RECT rect{};
    GetWindowRect(hwnd(), &rect);
    const int width = std::min<int>(rect.right - rect.left, area.width());
    const int height = std::min<int>(rect.bottom - rect.top, area.height());
    const core::ScreenPoint position = subject ? core::PlaceBeside(area, *subject, width, height)
                                               : core::CenterIn(area, width, height);
    SetWindowPos(hwnd(), nullptr, position.x, position.y, width, height,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

void SdiWindow::ShowPlacedFrame(bool maximized) {
    // A window lays its bars out when it is told its size, and the size that it was made with it
    // is told when it is first shown. It draws itself before that, or is never shown.
    LayoutBars();
    if (keptHidden()) {
        return;
    }
    ShowOpened(maximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL, lastFocus());
    SetForegroundWindow(hwnd());
}

HMENU SdiWindow::AddSubmenu(HMENU parent, strings::Text text) {
    const HMENU menu = CreatePopupMenu();
    AppendMenuW(parent, MF_POPUP | MF_STRING, reinterpret_cast<UINT_PTR>(menu), text);
    menuTexts_.emplace_back(parent, 0U, menu, text);
    return menu;
}

void SdiWindow::AddItem(HMENU menu, int command, strings::Text text) {
    AddItem(menu, command, text.c_str());
    menuTexts_.emplace_back(menu, static_cast<UINT>(command), nullptr, text);
}

void SdiWindow::AddItem(HMENU menu, int command, const wchar_t* text) {
    AppendMenuW(menu, MF_STRING, static_cast<UINT_PTR>(command), text);
}

void SdiWindow::AddSeparator(HMENU menu) {
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
}

void SdiWindow::AttachMenu(HMENU bar) {
    SetMenu(hwnd(), bar);
    ApplyPalette();
}

int SdiWindow::HairlineWidth() const {
    return std::max(1, static_cast<int>(dpi()) / 96);
}

void SdiWindow::ApplyPalette() {
    RefreshPalette();
    baseBrush_.reset(CreateSolidBrush(palette().base));
    for (const Toolbar* bar : {&toolbar_, &trailingBar_}) {
        if (bar->hwnd) {
            // The hints of the buttons.
            win::UseDarkTheme(reinterpret_cast<HWND>(SendMessageW(bar->hwnd, TB_GETTOOLTIPS, 0, 0)),
                              palette().dark);
        }
    }
    if (GetMenu(hwnd())) {
        DrawMenuBar(hwnd());
    }
    // The icons of disabled buttons depend on the theme.
    RebuildToolbarImages(toolbar_);
    RebuildToolbarImages(trailingBar_);
    if (status_) {
        status_->SetLook(dpi(), bodyFont_.get(), palette());
    }
    RedrawWindow(hwnd(), nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void SdiWindow::PaintBackground(HDC dc) const {
    RECT client{};
    GetClientRect(hwnd(), &client);
    FillRect(dc, &client, baseBrush_.get());
    // The content lies under the bars as a separate sheet.
    const RECT edge{client.left, barsHeight_, client.right, barsHeight_ + HairlineWidth()};
    chrome::FillSolidRect(dc, edge, palette().divider);
}

void SdiWindow::CreateBodyFont() {
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi())) {
        return;
    }
    const LOGFONTW text = chrome::InterfaceFont(metrics.lfMessageFont);
    if (win::UniqueFont font(CreateFontIndirectW(&text)); font) {
        bodyFont_ = std::move(font);
        bodyFamily_ = text.lfFaceName;
    }
}

// Whether the interface language asks for another font than the window has.
bool SdiWindow::NeedsAnotherFont() const {
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    return SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0,
                                      dpi()) &&
           bodyFamily_ != chrome::InterfaceFont(metrics.lfMessageFont).lfFaceName;
}

void SdiWindow::AddToolbar(std::span<const ToolButtonSpec> buttons) {
    CreateToolbar(toolbar_, buttons, TBSTYLE_WRAPABLE);
    LayoutToolbars();
}

void SdiWindow::AddTrailingToolbar(std::span<const ToolButtonSpec> buttons) {
    CreateToolbar(trailingBar_, buttons, 0);
    LayoutToolbars();
}

void SdiWindow::CreateToolbar(Toolbar& bar, std::span<const ToolButtonSpec> buttons,
                              DWORD extraStyle) {
    bar.buttons.assign(buttons.begin(), buttons.end());
    bar.hwnd = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
                               WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | TBSTYLE_FLAT |
                                   TBSTYLE_LIST | TBSTYLE_TRANSPARENT | TBSTYLE_CUSTOMERASE |
                                   CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE | extraStyle,
                               0, 0, 0, 0, hwnd(), nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!bar.hwnd) {
        return;
    }
    KeepFingersFromHover(bar.hwnd);
    SendMessageW(bar.hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(bar.hwnd, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_DOUBLEBUFFER);
    SendMessageW(bar.hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont_.get()), FALSE);
    RebuildToolbarImages(bar);
    ApplyToolbarMetrics(bar);
    AddToolbarButtons(bar);
}

void SdiWindow::ApplyToolbarMetrics(const Toolbar& bar) {
    SendMessageW(bar.hwnd, TB_SETPADDING, 0, MAKELPARAM(Px(kToolPaddingX), Px(kToolPaddingY)));
}

void SdiWindow::AddToolbarButtons(const Toolbar& bar) {
    std::vector<TBBUTTON> items;
    int image = 0;
    for (const ToolButtonSpec& button : bar.buttons) {
        TBBUTTON item{};
        if (button.command == 0) {
            item.fsStyle = BTNS_SEP;
        } else if (button.icon == ToolbarIcon::None) {
            item.iBitmap = I_IMAGENONE;
            item.idCommand = button.command;
            item.fsStyle = BTNS_BUTTON;  // disabled and empty, it draws nothing
        } else {
            item.iBitmap = image++;
            item.idCommand = button.command;
            item.fsState = TBSTATE_ENABLED;
            item.fsStyle = BTNS_BUTTON | BTNS_AUTOSIZE;
            item.iString = reinterpret_cast<INT_PTR>(button.text.c_str());
        }
        items.push_back(item);
    }
    SendMessageW(bar.hwnd, TB_ADDBUTTONSW, items.size(), reinterpret_cast<LPARAM>(items.data()));
    ApplyBlankWidths(bar);
}

void SdiWindow::ApplyBlankWidths(const Toolbar& bar) {
    for (const ToolButtonSpec& button : bar.buttons) {
        if (button.command != 0 && button.icon == ToolbarIcon::None) {
            TBBUTTONINFOW info{sizeof(info), TBIF_SIZE};
            info.cx = static_cast<WORD>(Px(button.blankWidth));
            SendMessageW(bar.hwnd, TB_SETBUTTONINFOW, static_cast<WPARAM>(button.command),
                         reinterpret_cast<LPARAM>(&info));
        }
    }
}

void SdiWindow::RebuildToolbarButtons(const Toolbar& bar) {
    if (!bar.hwnd) {
        return;
    }
    // A toolbar measures an autosized button only when it is added, so a new
    // text or font needs the buttons added again.
    std::vector<LRESULT> states;
    states.reserve(bar.buttons.size());
    for (const ToolButtonSpec& button : bar.buttons) {
        states.push_back(
            SendMessageW(bar.hwnd, TB_GETSTATE, static_cast<WPARAM>(button.command), 0));
    }
    SendMessageW(bar.hwnd, WM_SETREDRAW, FALSE, 0);
    for (int index = static_cast<int>(SendMessageW(bar.hwnd, TB_BUTTONCOUNT, 0, 0)) - 1; index >= 0;
         --index) {
        SendMessageW(bar.hwnd, TB_DELETEBUTTON, static_cast<WPARAM>(index), 0);
    }
    AddToolbarButtons(bar);
    for (size_t i = 0; i < bar.buttons.size(); ++i) {
        if (bar.buttons[i].command != 0 && states[i] != -1) {
            // The wrap flag belongs to the old layout.
            SendMessageW(bar.hwnd, TB_SETSTATE, static_cast<WPARAM>(bar.buttons[i].command),
                         MAKELPARAM(static_cast<WORD>(states[i]) & ~TBSTATE_WRAP, 0));
        }
    }
    SendMessageW(bar.hwnd, WM_SETREDRAW, TRUE, 0);
}

void SdiWindow::LayoutToolbars() {
    if (!toolbar_.hwnd) {
        return;
    }
    RECT client{};
    GetClientRect(hwnd(), &client);
    const int pad = Px(kBandPadding);
    const int width = std::max<int>(client.right - pad * 2, 1);
    const int previousHeight = barsHeight_;
    constexpr UINT kFlags = SWP_NOZORDER | SWP_NOACTIVATE;

    if (!trailingBar_.hwnd) {
        const int height = FitToolbarToWidth(toolbar_.hwnd, width);
        SetWindowPos(toolbar_.hwnd, nullptr, pad, pad, width, height, kFlags);
        barsHeight_ = height + pad * 2;
    } else {
        const int trailingWidth = IdealToolbarWidth(trailingBar_.hwnd);
        const bool sameRow = width >= IdealToolbarWidth(toolbar_.hwnd) + trailingWidth;
        const int leadWidth = sameRow ? width - trailingWidth : width;
        const int leadHeight = FitToolbarToWidth(toolbar_.hwnd, leadWidth);
        const int trailingHeight =
            FitToolbarToWidth(trailingBar_.hwnd, sameRow ? trailingWidth : width);
        if (sameRow) {
            const int height = std::max(leadHeight, trailingHeight);
            SetWindowPos(toolbar_.hwnd, nullptr, pad, pad, leadWidth, height, kFlags);
            SetWindowPos(trailingBar_.hwnd, nullptr, pad + leadWidth, pad, trailingWidth, height,
                         kFlags);
            barsHeight_ = height + pad * 2;
        } else {
            SetWindowPos(toolbar_.hwnd, nullptr, pad, pad, width, leadHeight, kFlags);
            SetWindowPos(trailingBar_.hwnd, nullptr, pad, pad + leadHeight, width, trailingHeight,
                         kFlags);
            barsHeight_ = leadHeight + trailingHeight + pad * 2;
        }
        InvalidateRect(trailingBar_.hwnd, nullptr, TRUE);
    }
    InvalidateRect(toolbar_.hwnd, nullptr, TRUE);
    // The window itself paints the band around the toolbars and the line under it.
    RECT band{0, 0, client.right, std::max(barsHeight_, previousHeight) + HairlineWidth()};
    InvalidateRect(hwnd(), &band, TRUE);
    OnBarsLayout();
}

int SdiWindow::ToolbarFullWidth() const {
    return IdealToolbarWidth(toolbar_.hwnd) + IdealToolbarWidth(trailingBar_.hwnd) +
           Px(kBandPadding) * 2;
}

bool SdiWindow::ToolbarItemRect(int command, RECT& rect) const {
    for (const Toolbar* bar : {&toolbar_, &trailingBar_}) {
        if (bar->hwnd && SendMessageW(bar->hwnd, TB_GETRECT, static_cast<WPARAM>(command),
                                      reinterpret_cast<LPARAM>(&rect))) {
            MapWindowPoints(bar->hwnd, hwnd(), reinterpret_cast<POINT*>(&rect), 2);
            return true;
        }
    }
    return false;
}

// The text and the icon of a toolbar button that is disabled: the shadow color of Windows, in
// which a toolbar writes such a text itself, or the gray of the dark palette.
COLORREF SdiWindow::DisabledToolColor() const {
    return palette().dark ? chrome::DisabledText(palette()) : GetSysColor(COLOR_BTNSHADOW);
}

void SdiWindow::DrawToolbarBackground(HDC dc, HWND bar) const {
    RECT own{};
    GetClientRect(bar, &own);
    FillRect(dc, &own, baseBrush_.get());
}

LRESULT SdiWindow::DrawToolButton(NMTBCUSTOMDRAW& draw) const {
    const UINT state = draw.nmcd.uItemState;
    // The text of a disabled button is drawn again once the toolbar is done with it.
    const LRESULT after = (state & CDIS_DISABLED) ? CDRF_NOTIFYPOSTPAINT : 0;
    if (palette().highContrast) {
        return CDRF_DODEFAULT | after;  // a contrast theme draws its own buttons
    }
    if (!(state & CDIS_DISABLED) && (state & (CDIS_HOT | CDIS_SELECTED | CDIS_CHECKED))) {
        chrome::Paint paint;
        paint.fill = (state & (CDIS_SELECTED | CDIS_CHECKED)) ? palette().pressed : palette().hover;
        paint.fillAlpha = 255;
        chrome::DrawRoundedRect(draw.nmcd.hdc, draw.nmcd.rc, Px(kToolRadius), paint);
    }
    if (palette().dark) {
        // The toolbar writes in the color of Windows for the text of a button, which stays
        // black in the dark mode of Windows.
        draw.clrText = palette().text;
        return TBCDRF_NOBACKGROUND | TBCDRF_NOEDGES | TBCDRF_NOOFFSET | TBCDRF_USECDCOLORS | after;
    }
    return TBCDRF_NOBACKGROUND | TBCDRF_NOEDGES | TBCDRF_NOOFFSET | after;
}

void SdiWindow::DrawDisabledToolText(const NMTBCUSTOMDRAW& draw, const Toolbar& bar) const {
    // A toolbar draws the text of a disabled button without smoothing, in the
    // system's shadow color, and lets nobody change that. So the text is
    // wiped and drawn again in the same place and color, smooth this time.
    // The place is the toolbar's own for a button with its image on the left:
    // half the padding, the image and a gap of two edges come before the text.
    const auto command = static_cast<int>(draw.nmcd.dwItemSpec);
    const auto button = std::ranges::find_if(
        bar.buttons, [command](const ToolButtonSpec& spec) { return spec.command == command; });
    if (button == bar.buttons.end() || button->text.c_str()[0] == L'\0') {
        return;
    }
    const auto padding = static_cast<DWORD>(SendMessageW(bar.hwnd, TB_GETPADDING, 0, 0));
    int imageWidth = 0;
    int imageHeight = 0;
    ImageList_GetIconSize(bar.images.get(), &imageWidth, &imageHeight);
    RECT area = draw.nmcd.rc;
    area.left += LOWORD(padding) / 2 + imageWidth + GetSystemMetricsForDpi(SM_CXEDGE, dpi()) * 2;
    if (area.left >= area.right) {
        return;
    }
    const HDC dc = draw.nmcd.hdc;
    FillRect(dc, &area, baseBrush_.get());
    const win::ScopedSelectObject previousFont(dc, bodyFont_.get());
    const int previousMode = SetBkMode(dc, TRANSPARENT);
    const COLORREF previousColor = SetTextColor(dc, DisabledToolColor());
    UINT format = DT_SINGLELINE | DT_VCENTER | DT_LEFT;
    if (!(draw.nmcd.uItemState & CDIS_SHOWKEYBOARDCUES)) {
        format |= DT_HIDEPREFIX;
    }
    DrawTextW(dc, button->text.c_str(), -1, &area, format);
    SetTextColor(dc, previousColor);
    SetBkMode(dc, previousMode);
}

void SdiWindow::DrawToolSeparators(HDC dc, const Toolbar& bar) const {
    // The theme draws a separator as a dark line of the full height, and a
    // toolbar gives no chance to draw it oneself. A short quiet line goes over it.
    const auto itemRect = [&bar](size_t index, RECT& rect) {
        return SendMessageW(bar.hwnd, TB_GETITEMRECT, index, reinterpret_cast<LPARAM>(&rect)) != 0;
    };
    RECT client{};
    GetClientRect(bar.hwnd, &client);
    const win::UniqueBrush shade(
        CreateSolidBrush(chrome::Mix(palette().base, palette().ink, kToolSeparatorShade)));
    for (size_t index = 0; index < bar.buttons.size(); ++index) {
        TBBUTTON button{};
        RECT item{};
        if (bar.buttons[index].command != 0 ||
            !SendMessageW(bar.hwnd, TB_GETBUTTON, index, reinterpret_cast<LPARAM>(&button)) ||
            !itemRect(index, item)) {
            continue;
        }
        if (button.fsState & TBSTATE_WRAP) {
            // It ends a row. The theme marks that with a line after the row's
            // last button and another one under the row; the gap is enough.
            RECT last{};
            RECT next{};
            if (index > 0 && itemRect(index - 1, last) && itemRect(index + 1, next)) {
                const RECT tail{last.right, last.top, client.right, last.bottom};
                const RECT under{client.left, last.bottom, client.right, next.top};
                FillRect(dc, &tail, baseBrush_.get());
                FillRect(dc, &under, baseBrush_.get());
            }
            continue;
        }
        FillRect(dc, &item, baseBrush_.get());
        const int left = (item.left + item.right - HairlineWidth()) / 2;
        const RECT line{left, item.top + Px(kToolSeparatorInset), left + HairlineWidth(),
                        item.bottom - Px(kToolSeparatorInset)};
        FillRect(dc, &line, shade.get());
    }
}

void SdiWindow::RebuildToolbarImages(Toolbar& bar) {
    if (!bar.hwnd) {
        return;
    }
    std::vector<ToolbarIcon> icons;
    for (const ToolButtonSpec& button : bar.buttons) {
        if (button.command != 0 && button.icon != ToolbarIcon::None) {
            icons.push_back(button.icon);
        }
    }
    // Normally there is no separate list for disabled buttons: the toolbar
    // then draws their icons gray by itself. In a contrast theme that gray can
    // vanish, as a dark icon does on a black background, and on the dark bars
    // it is too light. There a disabled button shows its icon in the color of
    // its text: in a contrast theme the shape alone, which no theme makes hard to
    // see, and on the dark bars with what is in it, since the shape of a sheet
    // or of a clipboard is a blot.
    DisabledIcons disabled = DisabledIcons::GrayedByToolbar;
    if (palette().highContrast) {
        disabled = DisabledIcons::Silhouettes;
    } else if (palette().dark) {
        disabled = DisabledIcons::Shades;
    }
    ToolbarLists lists =
        CreateToolbarLists(icons, Px(kToolIconSize), disabled, DisabledToolColor());
    SendMessageW(bar.hwnd, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(lists.images.get()));
    bar.images = std::move(lists.images);
    SendMessageW(bar.hwnd, TB_SETDISABLEDIMAGELIST, 0,
                 reinterpret_cast<LPARAM>(lists.disabled.get()));
    bar.disabledImages = std::move(lists.disabled);
}

void SdiWindow::AddStatusBar(std::span<const int> rightEdges) {
    status_ = std::make_unique<StatusStrip>();
    if (!status_->Create(hwnd())) {
        status_.reset();
        return;
    }
    status_->SetLook(dpi(), bodyFont_.get(), palette());
    status_->SetColumns({rightEdges.begin(), rightEdges.end()});
}

void SdiWindow::AddStatusSlider(int count, int position) {
    if (status_) {
        status_->ShowSlider(count, position, [this](int moved) { OnStatusSlider(moved); });
    }
}

void SdiWindow::SetStatusSlider(int position) {
    if (status_) {
        status_->SetSliderPosition(position);
    }
}

void SdiWindow::SetAccelerators(std::span<const ACCEL> accelerators) {
    accelerators_.reset(CreateAcceleratorTableW(const_cast<ACCEL*>(accelerators.data()),
                                                static_cast<int>(accelerators.size())));
}

void SdiWindow::SetStatusText(int part, const std::wstring& text) {
    if (status_) {
        status_->SetText(part, text);
    }
}

void SdiWindow::EnableCommand(int command, bool enabled) {
    if (const HMENU menu = GetMenu(hwnd())) {
        EnableMenuItem(menu, static_cast<UINT>(command),
                       MF_BYCOMMAND | (enabled ? MF_ENABLED : MF_GRAYED));
    }
    for (const Toolbar* bar : {&toolbar_, &trailingBar_}) {
        if (bar->hwnd) {
            SendMessageW(bar->hwnd, TB_ENABLEBUTTON, static_cast<WPARAM>(command),
                         MAKELPARAM(enabled, 0));
        }
    }
}

void SdiWindow::CheckCommand(int command, bool checked) {
    if (const HMENU menu = GetMenu(hwnd())) {
        CheckMenuItem(menu, static_cast<UINT>(command),
                      MF_BYCOMMAND | (checked ? MF_CHECKED : MF_UNCHECKED));
    }
}

RECT SdiWindow::ContentRect() const {
    RECT content{};
    GetClientRect(hwnd(), &content);
    content.top += barsHeight_ + HairlineWidth();
    if (status_) {
        content.bottom -= status_->Height();
    }
    content.bottom = std::max(content.bottom, content.top);
    return content;
}

void SdiWindow::LayoutBars() {
    LayoutToolbars();
    if (status_) {
        RECT client{};
        GetClientRect(hwnd(), &client);
        const int height = status_->Height();
        SetWindowPos(status_->hwnd(), nullptr, 0, client.bottom - height, client.right, height,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
    OnContentResized(ContentRect());
}

void SdiWindow::ApplyDpi() {
    UpdateDpi();
    CreateBodyFont();
    for (Toolbar* bar : {&toolbar_, &trailingBar_}) {
        if (bar->hwnd) {
            SendMessageW(bar->hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont_.get()), FALSE);
            RebuildToolbarImages(*bar);
            ApplyToolbarMetrics(*bar);
            RebuildToolbarButtons(*bar);
        }
    }
    if (status_) {
        status_->SetLook(dpi(), bodyFont_.get(), palette());
    }
    OnDpiApplied();
    // The new size that follows may equal the old one, as for a maximized
    // window, and then brings no WM_SIZE.
    LayoutBars();
}

void SdiWindow::ApplyLanguage() {
    SetWindowTextW(hwnd(), title_);
    for (const MenuText& entry : menuTexts_) {
        std::wstring text = entry.text;  // the menu takes a copy of its own
        MENUITEMINFOW info{sizeof(info), MIIM_STRING};
        info.dwTypeData = text.data();
        if (!entry.submenu) {
            SetMenuItemInfoW(entry.menu, entry.command, FALSE, &info);
            continue;
        }
        const int count = GetMenuItemCount(entry.menu);
        for (int position = 0; position < count; ++position) {
            if (GetSubMenu(entry.menu, position) == entry.submenu) {
                SetMenuItemInfoW(entry.menu, static_cast<UINT>(position), TRUE, &info);
                break;
            }
        }
    }
    DrawMenuBar(hwnd());
    if (NeedsAnotherFont()) {
        // Whatever shows text is made again, as it is at another scale. That
        // takes longer than new texts, so it is done for another font only.
        ApplyDpi();
    } else {
        RebuildToolbarButtons(toolbar_);
        RebuildToolbarButtons(trailingBar_);
    }
    OnLanguageChanged();
    LayoutBars();
}

void SdiWindow::OnCommand(int, int, HWND) {}
LRESULT SdiWindow::OnNotify(const NMHDR&) {
    return 0;
}
void SdiWindow::OnContentResized(const RECT&) {}
void SdiWindow::OnBarsLayout() {}
void SdiWindow::OnDpiApplied() {}
void SdiWindow::OnMenuOpening() {}
void SdiWindow::OnFilesDropped(const std::vector<std::wstring>&, POINT) {}
void SdiWindow::OnLanguageChanged() {}
void SdiWindow::OnStatusSlider(int) {}
void SdiWindow::OnPaletteChanged() {}

LRESULT SdiWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (LRESULT result = 0; PaintMenuBar(hwnd(), message, lParam, palette(), dpi(), result)) {
        return result;
    }
    switch (message) {
        case WM_NCPAINT:
        case WM_NCACTIVATE: {
            // Windows draws the frame with its line first.
            const LRESULT result = TopLevelWindow::OnMessage(message, wParam, lParam);
            CoverLineUnderMenuBar(hwnd(), palette());
            return result;
        }
        case WM_PRINT:
            // A window that is printed is not told to paint its frame, so the line is covered
            // in what it is printed into.
            if (lParam & PRF_NONCLIENT) {
                const LRESULT result = TopLevelWindow::OnMessage(message, wParam, lParam);
                CoverLineUnderMenuBar(hwnd(), reinterpret_cast<HDC>(wParam), palette());
                return result;
            }
            break;
        case WM_COMMAND:
            OnCommand(LOWORD(wParam), HIWORD(wParam), reinterpret_cast<HWND>(lParam));
            return 0;
        case WM_NOTIFY: {
            const auto& header = *reinterpret_cast<const NMHDR*>(lParam);
            if (header.code == NM_CUSTOMDRAW &&
                (header.hwndFrom == toolbar_.hwnd || header.hwndFrom == trailingBar_.hwnd)) {
                auto& draw = *reinterpret_cast<NMTBCUSTOMDRAW*>(lParam);
                switch (draw.nmcd.dwDrawStage) {
                    case CDDS_PREERASE:
                        DrawToolbarBackground(draw.nmcd.hdc, header.hwndFrom);
                        return CDRF_SKIPDEFAULT;
                    case CDDS_PREPAINT:
                        // A contrast theme keeps its own separators.
                        return palette().highContrast ? CDRF_NOTIFYITEMDRAW
                                                      : CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
                    case CDDS_ITEMPREPAINT:
                        return DrawToolButton(draw);
                    case CDDS_ITEMPOSTPAINT:
                        DrawDisabledToolText(
                            draw, header.hwndFrom == toolbar_.hwnd ? toolbar_ : trailingBar_);
                        return CDRF_DODEFAULT;
                    case CDDS_POSTPAINT:
                        DrawToolSeparators(draw.nmcd.hdc, header.hwndFrom == toolbar_.hwnd
                                                              ? toolbar_
                                                              : trailingBar_);
                        return CDRF_DODEFAULT;
                    default:
                        return CDRF_DODEFAULT;
                }
            }
            return OnNotify(header);
        }
        case WM_INITMENUPOPUP:
            OnMenuOpening();
            if (!HIWORD(lParam)) {  // not the menu of the title bar
                GraySubmenusWithNoChoice(reinterpret_cast<HMENU>(wParam));
            }
            return 0;
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) {
                LayoutBars();
            }
            return 0;
        case WM_ERASEBKGND:
            // Children clip this out.
            PaintBackground(reinterpret_cast<HDC>(wParam));
            return 1;
        case WM_GETMINMAXINFO: {
            auto* limits = reinterpret_cast<MINMAXINFO*>(lParam);
            limits->ptMinTrackSize = {Px(kMinWindowWidth), Px(kMinWindowHeight)};
            return 0;
        }
        case WM_DROPFILES: {
            const auto drop = reinterpret_cast<HDROP>(wParam);
            POINT point{};
            DragQueryPoint(drop, &point);
            std::vector<std::wstring> files = ReadPictureFiles(drop);
            DragFinish(drop);
            if (!files.empty()) {
                OnFilesDropped(files, point);
            }
            return 0;
        }
        case WM_DPICHANGED: {
            ApplyDpi();
            GiveIcons();
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(hwnd(), nullptr, suggested->left, suggested->top,
                         suggested->right - suggested->left, suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_SYSCOLORCHANGE:
            for (const Toolbar* bar : {&toolbar_, &trailingBar_}) {
                if (bar->hwnd) {
                    SendMessageW(bar->hwnd, WM_SYSCOLORCHANGE, 0, 0);
                }
            }
            ApplyPalette();
            OnPaletteChanged();
            return 0;
        case WM_SETTINGCHANGE:
            if (wParam == SPI_SETHIGHCONTRAST) {
                ApplyPalette();
                OnPaletteChanged();
            }
            break;
        case WM_NCDESTROY:
            RemovePropW(hwnd(), kWindowProperty);
            break;
        default:
            break;
    }
    return TopLevelWindow::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
