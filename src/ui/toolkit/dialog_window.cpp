// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/toolkit/dialog_window.hpp"

#include <windowsx.h>

#include <algorithm>

#include "core/value_slider.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/combo_box.hpp"
#include "ui/toolkit/edit_box.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/label.hpp"
#include "ui/toolkit/push_button.hpp"
#include "ui/toolkit/slider.hpp"
#include "win/dark_mode.hpp"

namespace polarpins::ui {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.Dialog";
constexpr wchar_t kDialogProperty[] = L"PolarPins.IsDialog";
constexpr DWORD kExStyle =
    WS_EX_APPWINDOW | WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE | WS_EX_CONTROLPARENT;

// Darker than the face in an ordinary theme, lighter in a dark contrast one.
core::Color ShadedFace(int amount) {
    return core::ShadeApart(FaceColor(), amount);
}

bool IsButton(HWND control) {
    wchar_t className[16]{};
    return control && GetClassNameW(control, className, 16) &&
           CompareStringOrdinal(className, -1, WC_BUTTONW, -1, TRUE) == CSTR_EQUAL;
}

bool IsPushButton(HWND control) {
    if (!IsButton(control)) {
        return false;
    }
    const LONG_PTR type = GetWindowLongPtrW(control, GWL_STYLE) & BS_TYPEMASK;
    return type == BS_PUSHBUTTON || type == BS_DEFPUSHBUTTON;
}

// A check box that looks like one, not one that looks like a push button.
bool IsCheckBox(HWND control) {
    if (!IsButton(control)) {
        return false;
    }
    const LONG_PTR style = GetWindowLongPtrW(control, GWL_STYLE);
    const LONG_PTR type = style & BS_TYPEMASK;
    return !(style & BS_PUSHLIKE) && (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX ||
                                      type == BS_3STATE || type == BS_AUTO3STATE);
}

// What Windows draws of a control in a theme of its own: the scroll bar of a text of several
// lines, and the list that opens from a closed one, which is a window by itself.
void GiveThemeOfPalette(HWND control, bool dark) {
    wchar_t className[32]{};
    GetClassNameW(control, className, static_cast<int>(std::size(className)));
    if (CompareStringOrdinal(className, -1, WC_COMBOBOXW, -1, TRUE) == CSTR_EQUAL) {
        COMBOBOXINFO info{sizeof(info)};
        if (GetComboBoxInfo(control, &info)) {
            win::UseDarkTheme(info.hwndList, dark);
        }
    } else if (GetWindowLongPtrW(control, GWL_STYLE) & (WS_VSCROLL | WS_HSCROLL)) {
        win::UseDarkTheme(control, dark);
    }
}

}  // namespace

COLORREF ToColorRef(core::Color color) {
    return RGB(color.r, color.g, color.b);
}

core::Color FromColorRef(COLORREF color) {
    return {255, GetRValue(color), GetGValue(color), GetBValue(color)};
}

core::ScreenRect WorkAreaAt(POINT point) {
    MONITORINFO info{sizeof(info)};
    GetMonitorInfoW(MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST), &info);
    return {info.rcWork.left, info.rcWork.top, info.rcWork.right, info.rcWork.bottom};
}

core::Color FaceColor() {
    return FromColorRef(chrome::CurrentPalette().base);
}

core::Color SectionTitleColor() {
    return ShadedFace(15);
}

core::Color ButtonBarColor() {
    return chrome::CurrentPalette().highContrast ? ShadedFace(25) : FaceColor();
}

core::Color DarkBorderColor() {
    return ShadedFace(100);
}

DialogWindow::~DialogWindow() {
    // Destroy the native window before releasing the fonts and brushes held by
    // its child controls.
    Destroy();
}

bool DialogWindow::RouteMessage(MSG& message) {
    if (!message.hwnd) {
        return false;
    }
    const HWND root = GetAncestor(message.hwnd, GA_ROOT);
    return root && GetPropW(root, kDialogProperty) && IsDialogMessageW(root, &message);
}

bool DialogWindow::CreateFrame(const std::wstring& title, DWORD style, POINT anchor) {
    if (!RegisterWindowClass(kClassName, 0, LoadCursorW(nullptr, IDC_ARROW),
                             reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_BTNFACE + 1))) ||
        !CreateNative(kClassName, kExStyle, style | WS_CLIPCHILDREN, nullptr)) {
        return false;
    }
    SetPropW(hwnd(), kDialogProperty, reinterpret_cast<HANDLE>(1));
    SetWindowTextW(hwnd(), title.c_str());
    InitTopLevel(anchor);
    CreateFonts();
    ApplyPalette();
    // Focus rectangles appear once the keyboard is used, as in standard dialogs.
    SendMessageW(hwnd(), WM_UPDATEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
    return true;
}

bool DialogWindow::CreateFrame(strings::Text title, DWORD style, POINT anchor) {
    if (!CreateFrame(title.str(), style, anchor)) {
        return false;
    }
    texts_.emplace_back(hwnd(), title);
    return true;
}

void DialogWindow::ApplyLanguage() {
    // Another language may ask for another font.
    CreateFonts();
    ApplyFonts();
    for (const auto& [window, text] : texts_) {
        SetWindowTextW(window, text);
    }
    for (const auto& [control, text] : tips_) {
        std::wstring copy = text;  // the tooltip takes a copy of its own
        TOOLINFOW tool{sizeof(tool)};
        tool.hwnd = hwnd();
        tool.uId = reinterpret_cast<UINT_PTR>(control);
        tool.lpszText = copy.data();
        SendMessageW(tooltips_, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&tool));
    }
    OnLanguageChanged();
    InvalidateRect(hwnd(), nullptr, FALSE);
}

void DialogWindow::CreateFonts() {
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi())) {
        return;
    }
    const LOGFONTW text = chrome::InterfaceFont(metrics.lfMessageFont);
    if (win::UniqueFont body(CreateFontIndirectW(&text)); body) {
        bodyFont_ = std::move(body);
    }
    // Section titles are a step larger than the text, 10.5 points to its 9,
    // and the title of a window is a step above them, 12 points.
    const LOGFONTW heading = chrome::HeadingFont(text);
    LOGFONTW header = heading;
    header.lfHeight = MulDiv(heading.lfHeight, 7, 6);
    if (win::UniqueFont created(CreateFontIndirectW(&header)); created) {
        headerFont_ = std::move(created);
    }
    LOGFONTW title = heading;
    title.lfHeight = MulDiv(heading.lfHeight, 4, 3);
    if (win::UniqueFont created(CreateFontIndirectW(&title)); created) {
        titleFont_ = std::move(created);
    }
}

HFONT DialogWindow::font(ControlFont kind) const {
    switch (kind) {
        case ControlFont::Header:
            return headerFont_.get();
        case ControlFont::Title:
            return titleFont_.get();
        default:
            return bodyFont_.get();
    }
}

void DialogWindow::ApplyPalette() {
    RefreshPalette();
    faceBrush_.reset(CreateSolidBrush(palette().base));
    barBrush_.reset(CreateSolidBrush(ToColorRef(ButtonBarColor())));
    cardBrush_.reset(CreateSolidBrush(palette().card));
    fieldBrush_.reset(CreateSolidBrush(palette().field));
    listBrush_.reset(CreateSolidBrush(chrome::OpenListColor(palette())));
    for (const ControlEntry& entry : controls_) {
        GiveThemeOfPalette(entry.control, palette().dark);
    }
    win::UseDarkTheme(tooltips_, palette().dark);
}

HWND DialogWindow::AddControl(const wchar_t* className, const wchar_t* text, DWORD style, int id,
                              const LogicalRect& rect, ControlFont fontKind, DWORD exStyle,
                              HWND parent) {
    const HWND control = CreateWindowExW(
        exStyle, className, text, WS_CHILD | WS_VISIBLE | style, Px(rect.x), Px(rect.y),
        PxWidth(rect), PxHeight(rect), parent ? parent : hwnd(),
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    if (control) {
        if (IsButton(control)) {
            KeepFingersFromHover(control);
        }
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font(fontKind)), FALSE);
        controls_.emplace_back(control, rect, fontKind);
        if (palette().dark) {
            GiveThemeOfPalette(control, true);
        }
    }
    return control;
}

HWND DialogWindow::AddControl(const wchar_t* className, strings::Text text, DWORD style, int id,
                              const LogicalRect& rect, ControlFont fontKind, DWORD exStyle,
                              HWND parent) {
    const HWND control =
        AddControl(className, text.c_str(), style, id, rect, fontKind, exStyle, parent);
    if (control) {
        texts_.emplace_back(control, text);
    }
    return control;
}

HWND DialogWindow::AddLabel(strings::Text text, const LogicalRect& rect, DWORD extraStyle,
                            ControlFont fontKind, HWND parent) {
    const HWND label = AddControl(WC_STATICW, text, SS_NOPREFIX | SS_CENTERIMAGE | extraStyle, 0,
                                  rect, fontKind, 0, parent);
    if (label) {
        StyleLabel(label);
    }
    return label;
}

HWND DialogWindow::AddLabel(const wchar_t* text, const LogicalRect& rect, DWORD extraStyle,
                            ControlFont fontKind, HWND parent) {
    const HWND label = AddControl(WC_STATICW, text, SS_NOPREFIX | SS_CENTERIMAGE | extraStyle, 0,
                                  rect, fontKind, 0, parent);
    if (label) {
        StyleLabel(label);
    }
    return label;
}

HWND DialogWindow::AddButton(int id, strings::Text text, const LogicalRect& rect, bool isDefault) {
    const HWND button = AddControl(
        WC_BUTTONW, text, WS_TABSTOP | (isDefault ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), id, rect);
    if (isDefault) {
        mainButton_ = button;
    }
    return button;
}

HWND DialogWindow::AddCheckBox(int id, strings::Text text, const LogicalRect& rect, bool threeState,
                               HWND parent) {
    return AddControl(WC_BUTTONW, text,
                      WS_TABSTOP | BS_NOTIFY | (threeState ? BS_AUTO3STATE : BS_AUTOCHECKBOX), id,
                      rect, ControlFont::Body, 0, parent);
}

// The border of the system is what the field falls back on with a high
// contrast theme. Otherwise the program draws its frame, see ui/toolkit/edit_box.hpp.
HWND DialogWindow::AddEdit(int id, const LogicalRect& rect, DWORD extraStyle) {
    const HWND control = AddControl(WC_EDITW, L"", WS_TABSTOP | ES_AUTOHSCROLL | extraStyle, id,
                                    rect, ControlFont::Body, WS_EX_CLIENTEDGE);
    if (control) {
        StyleEditBox(control);
    }
    return control;
}

LogicalRect DialogWindow::TrackbarArea(const LogicalRect& row) {
    return {row.x - core::kValueSliderFocusReach,
            row.y + (row.height - core::kValueSliderHeight) / 2,
            row.width + core::kValueSliderFocusReach * 2, core::kValueSliderHeight};
}

HWND DialogWindow::AddTrackbar(int id, const LogicalRect& rect, int minimum, int maximum) {
    const HWND control = AddControl(TRACKBAR_CLASSW, L"", WS_TABSTOP | TBS_HORZ | TBS_NOTICKS, id,
                                    TrackbarArea(rect));
    if (control) {
        StyleSlider(control);
        SendMessageW(control, TBM_SETRANGEMIN, FALSE, minimum);
        SendMessageW(control, TBM_SETRANGEMAX, TRUE, maximum);
        SendMessageW(control, TBM_SETPAGESIZE, 0, 1);
    }
    return control;
}

// The program draws the field and the lines of the list, so that the field can
// carry the focus ring of the other controls: a list that draws itself puts a
// dotted rectangle into its field.
HWND DialogWindow::AddComboBox(int id, const LogicalRect& rect, DWORD extraStyle, HWND parent) {
    constexpr DWORD kStyle =
        WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS;
    const HWND control =
        AddControl(WC_COMBOBOXW, L"", kStyle | extraStyle, id, rect, ControlFont::Body, 0, parent);
    if (control) {
        StyleComboBox(control);
        comboBoxes_.push_back(control);
        SizeComboBox(control);
    }
    return control;
}

// The closed list is as high as its field and a frame that the system adds,
// which does not grow evenly with the scale. So the frame is measured, and the
// field gets what is left of the height that the list should have.
void DialogWindow::SizeComboBox(HWND comboBox) const {
    constexpr int kLineHeight = 22;
    RECT bounds{};
    GetWindowRect(comboBox, &bounds);
    const int field =
        static_cast<int>(SendMessageW(comboBox, CB_GETITEMHEIGHT, static_cast<WPARAM>(-1), 0));
    const int frame = (bounds.bottom - bounds.top) - field;
    SendMessageW(comboBox, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1),
                 std::max(Px(kComboBoxHeight) - frame, 1));
    SendMessageW(comboBox, CB_SETITEMHEIGHT, 0, Px(kLineHeight));
}

// One pixel more than the text takes, so that it has room after rounding at
// any scale.
int DialogWindow::TextWidth(const wchar_t* text, ControlFont fontKind) const {
    const HDC dc = GetDC(hwnd());
    const HGDIOBJ previous = SelectObject(dc, font(fontKind));
    RECT rect{};
    DrawTextW(dc, text, -1, &rect, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, previous);
    ReleaseDC(hwnd(), dc);
    return ToLogical(rect.right - rect.left) + 1;
}

int DialogWindow::ButtonWidth(std::initializer_list<const wchar_t*> captions, int usual) const {
    int width = usual;
    for (const wchar_t* caption : captions) {
        width = std::max(width, TextWidth(caption) + kButtonTextMargin * 2);
    }
    return width;
}

void DialogWindow::MoveTrackbar(HWND trackbar, const LogicalRect& rect) {
    MoveControl(trackbar, TrackbarArea(rect));
}

void DialogWindow::RememberRect(HWND control, const LogicalRect& rect) {
    const auto entry = std::ranges::find_if(
        controls_, [control](const ControlEntry& e) { return e.control == control; });
    if (entry != controls_.end()) {
        entry->rect = rect;
    }
}

void DialogWindow::MoveControl(HWND control, const LogicalRect& rect) {
    RememberRect(control, rect);
    MoveWindow(control, Px(rect.x), Px(rect.y), PxWidth(rect), PxHeight(rect), TRUE);
}

void DialogWindow::MoveControls(std::initializer_list<std::pair<HWND, LogicalRect>> moves) {
    HDWP batch = BeginDeferWindowPos(static_cast<int>(moves.size()));
    for (const auto& [control, rect] : moves) {
        RememberRect(control, rect);
        if (batch) {
            batch = DeferWindowPos(batch, control, nullptr, Px(rect.x), Px(rect.y), PxWidth(rect),
                                   PxHeight(rect), SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
    if (!batch || !EndDeferWindowPos(batch)) {
        for (const auto& [control, rect] : moves) {
            MoveWindow(control, Px(rect.x), Px(rect.y), PxWidth(rect), PxHeight(rect), TRUE);
        }
    }
}

void DialogWindow::MarkOnBar(HWND control) {
    barControls_.insert(control);
}

void DialogWindow::MarkMuted(HWND control) {
    mutedControls_.insert(control);
}

void DialogWindow::AddCard(const LogicalRect& rect, int rowHeight) {
    cards_.push_back({rect, rowHeight});
}

void DialogWindow::ClearCards() {
    cards_.clear();
}

bool DialogWindow::AddTip(HWND control, const wchar_t* text) {
    if (!tooltips_) {
        tooltips_ = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                                    WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, CW_USEDEFAULT,
                                    CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, hwnd(), nullptr,
                                    GetModuleHandleW(nullptr), nullptr);
        if (!tooltips_) {
            return false;
        }
        win::UseDarkTheme(tooltips_, palette().dark);
    }
    // The tooltip watches the mouse over the control by itself, and keeps a
    // copy of the text.
    std::wstring copy = text;
    TOOLINFOW tool{sizeof(tool)};
    tool.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    tool.hwnd = hwnd();
    tool.uId = reinterpret_cast<UINT_PTR>(control);
    tool.lpszText = copy.data();
    return SendMessageW(tooltips_, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool)) != 0;
}

void DialogWindow::AddTooltip(HWND control, strings::Text text) {
    if (AddTip(control, text.c_str())) {
        tips_.emplace_back(control, text);
    }
}

void DialogWindow::AddTooltip(HWND control, const std::wstring& text) {
    AddTip(control, text.c_str());
}

// By the middle of the control, so one that reaches a little over the edge of
// a card, as a slider does with the room for its focus mark, still counts.
bool DialogWindow::IsOnCard(HWND control) const {
    if (cards_.empty()) {
        return false;
    }
    RECT rect{};
    GetWindowRect(control, &rect);
    MapWindowPoints(nullptr, hwnd(), reinterpret_cast<POINT*>(&rect), 2);
    const POINT middle{(rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2};
    return std::ranges::any_of(cards_, [&](const Card& card) {
        const RECT area{Px(card.rect.x), Px(card.rect.y), Px(card.rect.right()),
                        Px(card.rect.bottom())};
        return PtInRect(&area, middle) != FALSE;
    });
}

void DialogWindow::DrawCards(HDC dc) const {
    for (const Card& card : cards_) {
        const RECT area{Px(card.rect.x), Px(card.rect.y), Px(card.rect.right()),
                        Px(card.rect.bottom())};
        chrome::DrawCard(dc, area, palette(), dpi());
        if (card.rowHeight <= 0) {
            continue;
        }
        for (int y = card.rect.y + card.rowHeight; y < card.rect.bottom(); y += card.rowHeight) {
            chrome::DrawCardDivider(dc, area, Px(y), palette(), dpi());
        }
    }
}

void DialogWindow::SetClientSize(int width, int height) {
    clientWidth_ = width;
    clientHeight_ = height;
    ApplyClientSize();
}

void DialogWindow::ApplyClientSize() {
    const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd(), GWL_STYLE));
    const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd(), GWL_EXSTYLE));
    RECT frame{0, 0, Px(clientWidth_), Px(clientHeight_)};
    AdjustWindowRectExForDpi(&frame, style, FALSE, exStyle, dpi());
    applyingSize_ = true;
    SetWindowPos(hwnd(), nullptr, 0, 0, frame.right - frame.left, frame.bottom - frame.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    applyingSize_ = false;
}

void DialogWindow::Present(core::ScreenPoint position) {
    SetWindowPos(hwnd(), nullptr, position.x, position.y, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    const HWND focus = lastFocus() ? lastFocus() : GetNextDlgTabItem(hwnd(), nullptr, FALSE);
    if (keptHidden()) {
        GiveKeyboardTo(focus);
        return;
    }
    ShowFramed(SW_SHOWNORMAL);
    SetForegroundWindow(hwnd());
    if (focus) {
        SetFocus(focus);
    }
}

void DialogWindow::ShowCentered(const core::ScreenRect& area) {
    RECT rect{};
    GetWindowRect(hwnd(), &rect);
    Present(core::CenterIn(area, rect.right - rect.left, rect.bottom - rect.top));
}

void DialogWindow::ShowBeside(const core::ScreenRect& area, const core::ScreenRect& subject) {
    RECT rect{};
    GetWindowRect(hwnd(), &rect);
    Present(core::PlaceBeside(area, subject, rect.right - rect.left, rect.bottom - rect.top));
}

void DialogWindow::DrawBottomBar(HDC dc, const RECT& client, int top) const {
    DrawBar(dc, RECT{client.left, top, client.right, client.bottom}, false);
}

void DialogWindow::DrawSideBar(HDC dc, const RECT& client, int left) const {
    DrawBar(dc, RECT{left, client.top, client.right, client.bottom}, true);
}

// The edge towards the rest of the window is the top one, or the left one of
// a vertical bar.
void DialogWindow::DrawBar(HDC dc, const RECT& bar, bool vertical) const {
    FillRect(dc, &bar, barBrush_.get());
    const auto drawEdge = [&](int offset, int width, COLORREF color) {
        RECT edge = bar;
        if (vertical) {
            edge.left += offset;
            edge.right = edge.left + width;
        } else {
            edge.top += offset;
            edge.bottom = edge.top + width;
        }
        chrome::FillSolidRect(dc, edge, color);
    };
    if (!palette().highContrast) {
        drawEdge(0, chrome::HairlineWidth(dpi()), palette().divider);
        return;
    }
    // A band of its own color with an engraved edge.
    const int line = std::max(1, Px(1));
    drawEdge(0, line, ToColorRef(ShadedFace(50)));
    drawEdge(line, line, ToColorRef(ShadedFace(35)));
}

// The fonts are new ones: the controls still have those that are gone.
void DialogWindow::ApplyFonts() {
    for (const ControlEntry& entry : controls_) {
        SendMessageW(entry.control, WM_SETFONT, reinterpret_cast<WPARAM>(font(entry.font)), FALSE);
    }
    for (const HWND comboBox : comboBoxes_) {
        SizeComboBox(comboBox);
    }
}

void DialogWindow::ApplyDpi() {
    UpdateDpi();
    CreateFonts();
    for (const ControlEntry& entry : controls_) {
        SendMessageW(entry.control, WM_SETFONT, reinterpret_cast<WPARAM>(font(entry.font)), FALSE);
        MoveWindow(entry.control, Px(entry.rect.x), Px(entry.rect.y), PxWidth(entry.rect),
                   PxHeight(entry.rect), TRUE);
    }
    for (const HWND comboBox : comboBoxes_) {
        SizeComboBox(comboBox);
    }
    OnDpiApplied();
    ApplyClientSize();
    InvalidateRect(hwnd(), nullptr, TRUE);
}

void DialogWindow::PaintClient(HDC dc) {
    RECT client{};
    GetClientRect(hwnd(), &client);
    FillRect(dc, &client, faceBrush_.get());
    DrawCards(dc);
    OnPaintBackground(dc, client);
    OnPaintContent(dc);
}

LRESULT DialogWindow::OnControlColor(HDC dc, HWND control) const {
    SetTextColor(dc, mutedControls_.contains(control) ? palette().mutedText : palette().text);
    if (barControls_.contains(control)) {
        SetBkColor(dc, ToColorRef(ButtonBarColor()));
        return reinterpret_cast<LRESULT>(barBrush_.get());
    }
    const bool onCard = IsOnCard(control);
    SetBkColor(dc, onCard ? palette().card : palette().base);
    return reinterpret_cast<LRESULT>(onCard ? cardBrush_.get() : faceBrush_.get());
}

void DialogWindow::OnCommand(int, int, HWND) {}
void DialogWindow::OnTrackbarChanged(HWND) {}
void DialogWindow::OnDrawItem(const DRAWITEMSTRUCT& item) {
    constexpr int kTextInset = 4;
    if (item.CtlType == ODT_COMBOBOX) {
        DrawComboBoxItem(item, bodyFont_.get(), Px(kTextInset));
    }
}
LRESULT DialogWindow::OnCustomDraw(const NMCUSTOMDRAW& draw) {
    const HWND control = draw.hdr.hwndFrom;
    if (IsPushButton(control)) {
        return DrawPushButton(draw, palette(), control == mainButton_);
    }
    if (IsCheckBox(control)) {
        return DrawCheckBox(draw, palette());
    }
    return CDRF_DODEFAULT;
}
void DialogWindow::OnPaintBackground(HDC, const RECT&) {}
void DialogWindow::OnPaintContent(HDC) {}
void DialogWindow::OnDpiApplied() {}
void DialogWindow::OnClientResized() {}
void DialogWindow::OnMinMaxInfo(MINMAXINFO&) {}
void DialogWindow::OnLanguageChanged() {}

LRESULT DialogWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            auto control = reinterpret_cast<HWND>(lParam);
            // The dialog manager reports Enter as IDOK even when another button has focus.
            if (id == IDOK) {
                const HWND focus = GetFocus();
                if (IsPushButton(focus) && GetDlgCtrlID(focus) != IDOK) {
                    id = GetDlgCtrlID(focus);
                    control = focus;
                }
            }
            OnCommand(id, HIWORD(wParam), control);
            return 0;
        }
        case WM_HSCROLL:
            if (lParam) {
                OnTrackbarChanged(reinterpret_cast<HWND>(lParam));
            }
            return 0;
        case WM_NOTIFY: {
            const auto* header = reinterpret_cast<const NMHDR*>(lParam);
            if (header->code == NM_CUSTOMDRAW) {
                return OnCustomDraw(*reinterpret_cast<const NMCUSTOMDRAW*>(lParam));
            }
            return 0;
        }
        case WM_DRAWITEM:
            OnDrawItem(*reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
            return TRUE;
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
            // Windows answers these two with its white, also in its dark mode.
            if (palette().dark) {
                const bool list = message == WM_CTLCOLORLISTBOX;
                const auto dc = reinterpret_cast<HDC>(wParam);
                SetTextColor(dc, palette().fieldText);
                SetBkColor(dc, list ? chrome::OpenListColor(palette()) : palette().field);
                return reinterpret_cast<LRESULT>(list ? listBrush_.get() : fieldBrush_.get());
            }
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLORSCROLLBAR:
            return OnControlColor(reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam));
        case WM_ERASEBKGND:
            return 1;  // WM_PAINT covers everything from an off-screen buffer
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            const HDC dc = BeginPaint(hwnd(), &paint);
            RECT client{};
            GetClientRect(hwnd(), &client);
            const win::UniqueDc memory(CreateCompatibleDC(dc));
            const win::UniqueBitmap bitmap(CreateCompatibleBitmap(dc, client.right, client.bottom));
            if (memory && bitmap) {
                const win::ScopedSelectObject selected(memory.get(), bitmap.get());
                PaintClient(memory.get());
                BitBlt(dc, paint.rcPaint.left, paint.rcPaint.top,
                       paint.rcPaint.right - paint.rcPaint.left,
                       paint.rcPaint.bottom - paint.rcPaint.top, memory.get(), paint.rcPaint.left,
                       paint.rcPaint.top, SRCCOPY);
            }
            EndPaint(hwnd(), &paint);
            return 0;
        }
        case WM_PRINTCLIENT:
            PaintClient(reinterpret_cast<HDC>(wParam));
            return 0;
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) {
                if (!applyingSize_) {
                    clientWidth_ = ToLogical(GET_X_LPARAM(lParam));
                    clientHeight_ = ToLogical(GET_Y_LPARAM(lParam));
                }
                OnClientResized();
            }
            return 0;
        case WM_GETMINMAXINFO:
            if (hwnd() && !controls_.empty()) {
                OnMinMaxInfo(*reinterpret_cast<MINMAXINFO*>(lParam));
            }
            return 0;
        case WM_DPICHANGED: {
            ApplyDpi();
            GiveIcons();
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(hwnd(), nullptr, suggested->left, suggested->top, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_SYSCOLORCHANGE:
            ApplyPalette();
            for (const ControlEntry& entry : controls_) {
                SendMessageW(entry.control, WM_SYSCOLORCHANGE, 0, 0);
            }
            RedrawWindow(hwnd(), nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
            return 0;
        case WM_SETTINGCHANGE:
            if (wParam == SPI_SETHIGHCONTRAST) {
                ApplyPalette();
                RedrawWindow(hwnd(), nullptr, nullptr,
                             RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
            }
            break;
        case WM_NCDESTROY:
            RemovePropW(hwnd(), kDialogProperty);
            break;
        default:
            break;
    }
    return TopLevelWindow::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
