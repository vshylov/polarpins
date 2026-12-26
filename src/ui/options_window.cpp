// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/options_window.hpp"

#include <uxtheme.h>
#include <windowsx.h>

#include <algorithm>

#include "render/gdiplus.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/tool_button.hpp"
#include "win/dark_mode.hpp"
#include "win/failure.hpp"
#include "win/handles.hpp"
#include "win/window.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

enum : int {
    kIdChevronBase = 100,  // one per section
    kIdAutoStart = 110,
    kIdLanguage,
    kIdNaturalShuffling,
    kIdAdaptToResolution,
    kIdBringForward,
    kIdConfirmDelete,
    kIdThumbSize,
    kIdReordering,
    kIdDropping,
    kIdManagerBringForward,
    kIdAutoClose,
    kIdGrid,
    kIdSystemAccent,  // added later than the others, so their numbers stay
};

constexpr wchar_t kPanelClass[] = L"PolarPins.OptionsPanel";
constexpr DWORD kStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME;

// Logical pixels. Each section is a title with a chevron over a card, and a
// card is made of rows: a check box, or a label with its list at the end.
constexpr int kCardX = 12;
constexpr int kCardPadding = 12;
constexpr int kMinCardWidth = 300;
constexpr int kRowHeight = 36;
constexpr int kTopMargin = 10;
constexpr int kBottomMargin = 14;
constexpr int kTitleX = 16;
constexpr int kTitleHeight = 20;
constexpr int kTitleGap = 4;     // between a title and its card
constexpr int kSectionGap = 10;  // between a card and the next title
constexpr int kChevronSize = 20;
constexpr int kLabelInset = 4;  // keeps a label off the lines between the rows
constexpr int kSelectGap = 16;  // between a label and its list at least
constexpr int kDropDownHeight = 200;
constexpr int kComboExtra = 34;  // the arrow of a list and the margins of its text
constexpr int kMinComboWidth = 40;
constexpr int kScrollBarGap = 4;  // between the cards and the scroll bar
constexpr int kButtonWidth = 75;
constexpr int kButtonHeight = 25;
constexpr int kButtonGap = 8;
constexpr int kBarHeight = kButtonHeight + kCardX * 2;
constexpr int kMinClientHeight = 200;
constexpr int kWheelLineHeight = 16;
constexpr int kGripArea = 14;
constexpr int kGripInset = 2;

constexpr UINT_PTR kEveryClickPressesSubclass = 1;

// The system makes the second of two quick clicks a double click, and a push
// button with BS_NOTIFY answers it with BN_DOUBLECLICKED instead of a press.
// A chevron then opened and closed its section only on every other quick
// click. Here the second click presses the button like the first.
LRESULT CALLBACK EveryClickPressesProc(HWND control, UINT message, WPARAM wParam, LPARAM lParam,
                                       UINT_PTR, DWORD_PTR) noexcept try {
    if (message == WM_LBUTTONDBLCLK) {
        message = WM_LBUTTONDOWN;
    } else if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(control, EveryClickPressesProc, kEveryClickPressesSubclass);
    }
    return DefSubclassProc(control, message, wParam, lParam);
} catch (...) {
    return win::FailInWindowProcedure();
}

}  // namespace

// The scrolling area with the sections. Controls report to the dialog.
class OptionsPanel final : public win::Window {
public:
    explicit OptionsPanel(OptionsWindow& owner) : owner_(owner) {}

    bool Create(HWND parent) {
        return RegisterWindowClass(kPanelClass, 0, LoadCursorW(nullptr, IDC_ARROW)) &&
               CreateNative(kPanelClass, WS_EX_CONTROLPARENT,
                            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_VSCROLL, parent);
    }

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override {
        switch (message) {
            case WM_COMMAND:
            case WM_NOTIFY:
            case WM_DRAWITEM:
            case WM_CTLCOLORSTATIC:
            case WM_CTLCOLORBTN:
            case WM_CTLCOLOREDIT:
            case WM_CTLCOLORLISTBOX:
                return SendMessageW(GetParent(hwnd()), message, wParam, lParam);
            case WM_ERASEBKGND:
                return 1;  // WM_PAINT covers everything from an off-screen buffer
            case WM_PAINT:
                PaintBuffered();
                return 0;
            case WM_PRINTCLIENT:
                Paint(reinterpret_cast<HDC>(wParam));
                return 0;
            case WM_VSCROLL:
                OnScroll(LOWORD(wParam));
                return 0;
            case WM_MOUSEWHEEL:
                OnWheel(GET_WHEEL_DELTA_WPARAM(wParam));
                return 0;
            default:
                return Window::OnMessage(message, wParam, lParam);
        }
    }

private:
    void Paint(HDC dc) {
        RECT client{};
        GetClientRect(hwnd(), &client);
        FillRect(dc, &client, owner_.faceBrush());
        owner_.PaintPanel(dc);
    }

    void PaintBuffered() {
        PAINTSTRUCT paint{};
        const HDC dc = BeginPaint(hwnd(), &paint);
        RECT client{};
        GetClientRect(hwnd(), &client);
        const win::UniqueDc memory(CreateCompatibleDC(dc));
        const win::UniqueBitmap bitmap(CreateCompatibleBitmap(dc, client.right, client.bottom));
        {
            const win::ScopedSelectObject selected(memory.get(), bitmap.get());
            Paint(memory.get());
            BitBlt(dc, paint.rcPaint.left, paint.rcPaint.top,
                   paint.rcPaint.right - paint.rcPaint.left,
                   paint.rcPaint.bottom - paint.rcPaint.top, memory.get(), paint.rcPaint.left,
                   paint.rcPaint.top, SRCCOPY);
        }
        EndPaint(hwnd(), &paint);
    }

    void OnScroll(int code) {
        SCROLLINFO info{sizeof(info), SIF_ALL};
        GetScrollInfo(hwnd(), SB_VERT, &info);
        int position = info.nPos;
        const int line = owner_.Px(kWheelLineHeight);
        switch (code) {
            case SB_LINEUP:
                position -= line;
                break;
            case SB_LINEDOWN:
                position += line;
                break;
            case SB_PAGEUP:
                position -= static_cast<int>(info.nPage);
                break;
            case SB_PAGEDOWN:
                position += static_cast<int>(info.nPage);
                break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
                position = info.nTrackPos;
                break;
            case SB_TOP:
                position = info.nMin;
                break;
            case SB_BOTTOM:
                position = info.nMax;
                break;
            default:
                return;
        }
        owner_.ScrollTo(owner_.ToLogical(position));
    }

    void OnWheel(int delta) {
        UINT lines = 3;
        SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
        if (lines == WHEEL_PAGESCROLL) {
            lines = 10;
        }
        const int amount = MulDiv(delta, static_cast<int>(lines) * kWheelLineHeight, WHEEL_DELTA);
        owner_.ScrollTo(owner_.scrollY_ - amount);
    }

    OptionsWindow& owner_;
};

OptionsWindow::OptionsWindow(core::Settings settings, const core::OptionsCollapsed& collapsed,
                             std::vector<strings::LanguageChoice> languages,
                             bool canStartWithWindows, ApplyHandler onApply,
                             CollapseHandler onCollapse)
    : settings_(std::move(settings)),
      collapsed_(collapsed),
      languages_(std::move(languages)),
      canStartWithWindows_(canStartWithWindows),
      onApply_(std::move(onApply)),
      onCollapse_(std::move(onCollapse)) {}

OptionsWindow::~OptionsWindow() {
    Destroy();  // the panel must outlive its window's messages
}

bool OptionsWindow::Open(const POINT* at) {
    POINT cursor{};
    if (at) {
        cursor = *at;
    } else {
        GetCursorPos(&cursor);
    }
    if (!CreateFrame(strings::kOptionsTitle, kStyle, cursor)) {
        return false;
    }
    panel_ = std::make_unique<OptionsPanel>(*this);
    if (!panel_->Create(hwnd())) {
        return false;
    }
    win::UseDarkTheme(panel_->hwnd(), palette().dark);
    BuildControls();
    ComputeWidth();
    laidOut_ = true;
    SetClientSize(ClientWidth(), FitClientHeight());
    LayoutWindow();
    SetInitialFocus(okButton_);
    ShowCentered(WorkAreaAt(cursor));
    return true;
}

OptionsWindow::Section& OptionsWindow::AddSection(OptionsSection id, strings::Text title,
                                                  bool collapsed) {
    Section& section = sections_[sectionCount_];
    section.title = title;
    section.collapsed = collapsed;
    // BS_NOTIFY, so that a chevron reports the focus like the rows do.
    section.chevron =
        AddControl(WC_BUTTONW, L"", WS_TABSTOP | BS_PUSHBUTTON | BS_NOTIFY,
                   kIdChevronBase + static_cast<int>(id), {0, 0, kChevronSize, kChevronSize},
                   ControlFont::Body, 0, panel_->hwnd());
    // A themed button fades from one state to the next, also when the program
    // draws it, and a click fades the chevron pointing one way into the one
    // pointing the other way: halfway through, the two make a cross. Without
    // a theme the button changes at once, but it no longer redraws itself when
    // the pointer comes or goes: TrackHover does that.
    SetWindowTheme(section.chevron, L"", L"");
    TrackHover(section.chevron);
    SetWindowSubclass(section.chevron, EveryClickPressesProc, kEveryClickPressesSubclass, 0);
    ++sectionCount_;
    return section;
}

HWND OptionsWindow::AddSwitch(Section& section, int id, strings::Text text, bool threeState) {
    Row row;
    row.control = AddCheckBox(id, text, {0, 0, 10, kCheckBoxHeight}, threeState, panel_->hwnd());
    row.controlWidth = CheckBoxWidth(TextWidth(text));
    section.rows.push_back(row);
    return row.control;
}

HWND OptionsWindow::AddSelect(Section& section, int id, strings::Text text,
                              const std::vector<std::wstring>& items) {
    Row row;
    row.labelWidth = TextWidth(text);
    row.label = AddLabel(text, {0, 0, row.labelWidth, kRowHeight - kLabelInset * 2}, 0,
                         ControlFont::Body, panel_->hwnd());
    row.control = AddComboBox(id, {0, 0, 10, kDropDownHeight}, 0, panel_->hwnd());
    int width = kMinComboWidth;
    for (const std::wstring& item : items) {
        SendMessageW(row.control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
        width = std::max(width, TextWidth(item.c_str()));
    }
    row.controlWidth = width + kComboExtra;
    section.rows.push_back(row);
    return row.control;
}

// Which of the lists has the longest line depends on the language. These get
// the width of the widest of them, so that they begin at one line as they end
// at one, whatever the translation.
void OptionsWindow::MakeAsWideAsEachOther(std::initializer_list<HWND> lists) {
    std::vector<Row*> rows;
    for (size_t i = 0; i < sectionCount_; ++i) {
        for (Row& row : sections_[i].rows) {
            if (std::ranges::find(lists, row.control) != lists.end()) {
                rows.push_back(&row);
            }
        }
    }
    int width = 0;
    for (const Row* row : rows) {
        width = std::max(width, row->controlWidth);
    }
    for (Row* row : rows) {
        row->controlWidth = width;
    }
}

// The controls are created in the order in which Tab visits them.
void OptionsWindow::BuildControls() {
    const auto check = [](HWND box, bool value) {
        SendMessageW(box, BM_SETCHECK, value ? BST_CHECKED : BST_UNCHECKED, 0);
    };

    Section& program =
        AddSection(OptionsSection::Program, strings::kSectionProgram, collapsed_.program);
    autoStart_ = AddSwitch(program, kIdAutoStart, strings::kOptionAutoStart, true);
    std::vector<std::wstring> languageNames;
    size_t currentLanguage = 0;
    for (size_t i = 0; i < languages_.size(); ++i) {
        languageNames.push_back(languages_[i].name);
        if (_wcsicmp(languages_[i].id.c_str(), settings_.language.c_str()) == 0) {
            currentLanguage = i;
        }
    }
    language_ = AddSelect(program, kIdLanguage, strings::kOptionLanguage, languageNames);
    systemAccent_ = AddSwitch(program, kIdSystemAccent, strings::kOptionSystemAccent);
    EnableWindow(autoStart_, canStartWithWindows_);
    SendMessageW(autoStart_, BM_SETCHECK,
                 !canStartWithWindows_                                ? BST_UNCHECKED
                 : settings_.autoStart == core::AutoStartMode::Always ? BST_CHECKED
                 : settings_.autoStart == core::AutoStartMode::Smart  ? BST_INDETERMINATE
                                                                      : BST_UNCHECKED,
                 0);
    SendMessageW(language_, CB_SETCURSEL, currentLanguage, 0);
    check(systemAccent_, settings_.systemAccentColor);

    Section& photos =
        AddSection(OptionsSection::Photos, strings::kSectionPhotos, collapsed_.photos);
    naturalShuffling_ = AddSwitch(photos, kIdNaturalShuffling, strings::kOptionNaturalShuffling);
    adaptToResolution_ = AddSwitch(photos, kIdAdaptToResolution, strings::kOptionAdaptToResolution);
    bringForward_ = AddSwitch(photos, kIdBringForward, strings::kOptionBringForward);
    confirmDelete_ = AddSwitch(photos, kIdConfirmDelete, strings::kOptionConfirmDelete);
    check(naturalShuffling_, settings_.naturalShuffling);
    check(adaptToResolution_, settings_.adaptToResolution);
    check(bringForward_, settings_.bringForward);
    check(confirmDelete_, settings_.confirmDelete);

    Section& manager = AddSection(OptionsSection::PhotoManager, strings::kSectionPhotoManager,
                                  collapsed_.photoManager);
    thumbSize_ = AddSelect(manager, kIdThumbSize, strings::kOptionThumbSize,
                           {L"32", L"48", L"64", L"96", L"128", L"256"});
    reordering_ = AddSwitch(manager, kIdReordering, strings::kOptionReordering);
    dropping_ = AddSwitch(manager, kIdDropping, strings::kOptionDropping);
    managerBringForward_ =
        AddSwitch(manager, kIdManagerBringForward, strings::kOptionManagerBringForward);
    SendMessageW(thumbSize_, CB_SETCURSEL,
                 static_cast<WPARAM>(std::clamp(settings_.photoManager.thumbSizeIndex, 0, 5)), 0);
    check(reordering_, settings_.photoManager.reordering);
    check(dropping_, settings_.photoManager.dropping);
    check(managerBringForward_, settings_.photoManager.bringForward);

    Section& cropBoard =
        AddSection(OptionsSection::CropBoard, strings::kSectionCropBoard, collapsed_.cropBoard);
    autoClose_ = AddSwitch(cropBoard, kIdAutoClose, strings::kOptionAutoClose);
    grid_ = AddSelect(cropBoard, kIdGrid, strings::kOptionGrid,
                      {strings::kGridOff, strings::kGridThirds, strings::kGridGoldenRatio});
    check(autoClose_, settings_.cropBoard.autoClose);
    SendMessageW(grid_, CB_SETCURSEL, static_cast<WPARAM>(settings_.cropBoard.grid), 0);

    // The sizes of the thumbnails are numbers in every language, and their
    // list stays as narrow as they are.
    MakeAsWideAsEachOther({language_, grid_});

    okButton_ = AddButton(IDOK, strings::kOk, {0, 0, kButtonWidth, kButtonHeight}, true);
    cancelButton_ = AddButton(IDCANCEL, strings::kCancel, {0, 0, kButtonWidth, kButtonHeight});
    MarkOnBar(okButton_);
    MarkOnBar(cancelButton_);
}

// The cards are as wide as the widest row needs. They get narrower when the
// window is too low for them all and a scroll bar takes its place beside them,
// so the width leaves room for that.
void OptionsWindow::ComputeWidth() {
    int widest = 0;
    for (size_t i = 0; i < sectionCount_; ++i) {
        // A title stands a little inside the card and ends before its chevron.
        const int title = TextWidth(sections_[i].title, ControlFont::Header);
        widest = std::max(widest, kTitleX - kCardX + title + kChevronSize - kCardPadding * 2);
        for (const Row& row : sections_[i].rows) {
            // The box of a check box stands at the padding, the room before it within.
            const int width = row.label ? row.labelWidth + kSelectGap + row.controlWidth
                                        : row.controlWidth - kCheckBoxPadding;
            widest = std::max(widest, width);
        }
    }
    const int scrollBar = ToLogical(GetSystemMetricsForDpi(SM_CXVSCROLL, dpi()));
    const int lostToScrollBar = std::max(scrollBar + kScrollBarGap - kCardX, 0);
    // The buttons below the cards end where the cards do.
    buttonWidth_ = ButtonWidth({strings::kOk, strings::kCancel}, kButtonWidth);
    cardWidth_ = std::max({widest + kCardPadding * 2 + lostToScrollBar, kMinCardWidth,
                           buttonWidth_ * 2 + kButtonGap});
}

int OptionsWindow::ClientWidth() const {
    return kCardX + cardWidth_ + kCardX;
}

int OptionsWindow::ContentHeight() const {
    int y = kTopMargin;
    for (size_t i = 0; i < sectionCount_; ++i) {
        const Section& section = sections_[i];
        y += kTitleHeight;
        if (!section.collapsed) {
            y += kTitleGap + kRowHeight * static_cast<int>(section.rows.size());
        }
        y += i + 1 < sectionCount_ ? kSectionGap : kBottomMargin;
    }
    return y;
}

int OptionsWindow::FitClientHeight() const {
    const int fit = ContentHeight() + kBarHeight;
    RECT window{};
    GetWindowRect(hwnd(), &window);
    const core::ScreenRect area = WorkAreaAt({window.left, window.top});
    const int frame = ToLogical(window.bottom - window.top) - clientHeight();
    return std::min(fit, ToLogical(area.height()) - std::max(frame, 0));
}

int OptionsWindow::PanelHeight() const {
    return std::max(clientHeight() - kBarHeight, 0);
}

// Where the cards end: at the margin, or just before the scroll bar when the
// panel has one.
int OptionsWindow::CardRight() const {
    RECT panel{};
    GetClientRect(panel_->hwnd(), &panel);
    const bool scrolls = panel.right < Px(clientWidth());
    return scrolls ? ToLogical(panel.right) - kScrollBarGap : clientWidth() - kCardX;
}

void OptionsWindow::LayoutWindow() {
    if (!laidOut_) {
        return;
    }
    const int buttonsTop = clientHeight() - kButtonHeight - kCardX;
    const int cancelX = clientWidth() - kCardX - buttonWidth_;
    MoveControls({
        {okButton_, {cancelX - kButtonGap - buttonWidth_, buttonsTop, buttonWidth_, kButtonHeight}},
        {cancelButton_, {cancelX, buttonsTop, buttonWidth_, kButtonHeight}},
        {panel_->hwnd(), {0, 0, clientWidth(), PanelHeight()}},
    });
    UpdateScrollBar();
    if (sectionsDirty_ || sectionsScrollY_ != scrollY_ || cardRight_ != CardRight()) {
        SuspendPanelRedraw();
        LayoutSections();
        ResumePanelRedraw();
    }
    InvalidateRect(hwnd(), nullptr, FALSE);  // the button bar has moved
}

// While suspended, moved controls neither draw nor copy their old pixels around.
// One redraw afterwards shows the finished layout.
void OptionsWindow::SuspendPanelRedraw() {
    if (panelRedrawSuspensions_++ == 0) {
        SendMessageW(panel_->hwnd(), WM_SETREDRAW, FALSE, 0);
    }
}

void OptionsWindow::ResumePanelRedraw() {
    if (--panelRedrawSuspensions_ == 0) {
        SendMessageW(panel_->hwnd(), WM_SETREDRAW, TRUE, 0);
        RedrawWindow(panel_->hwnd(), nullptr, nullptr,
                     RDW_ERASE | RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
}

void OptionsWindow::UpdateScrollBar() {
    const int page = PanelHeight();
    const int content = ContentHeight();
    scrollY_ = std::clamp(scrollY_, 0, std::max(content - page, 0));
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    info.nMin = 0;
    info.nMax = Px(content) - 1;
    info.nPage = static_cast<UINT>(Px(page));
    info.nPos = Px(scrollY_);
    SetScrollInfo(panel_->hwnd(), SB_VERT, &info, TRUE);
}

void OptionsWindow::LayoutSections() {
    cardRight_ = CardRight();
    const int contentLeft = kCardX + kCardPadding;
    const int contentRight = cardRight_ - kCardPadding;
    int y = kTopMargin - scrollY_;
    for (size_t i = 0; i < sectionCount_; ++i) {
        Section& section = sections_[i];
        section.top = y;
        MoveControl(section.chevron,
                    {cardRight_ - kChevronSize, y + (kTitleHeight - kChevronSize) / 2, kChevronSize,
                     kChevronSize});
        y += kTitleHeight;
        const int show = section.collapsed ? SW_HIDE : SW_SHOWNA;
        for (const Row& row : section.rows) {
            ShowWindow(row.control, show);
            if (row.label) {
                ShowWindow(row.label, show);
            }
        }
        if (!section.collapsed) {
            y += kTitleGap;
            for (const Row& row : section.rows) {
                if (row.label) {
                    // The list ends the row, and the label gets the rest of it.
                    const int listX = contentRight - row.controlWidth;
                    MoveControl(row.label, {contentLeft, y + kLabelInset,
                                            std::max(listX - kSelectGap / 2 - contentLeft, 0),
                                            kRowHeight - kLabelInset * 2});
                    MoveControl(row.control, {listX, y + (kRowHeight - kComboBoxHeight) / 2,
                                              row.controlWidth, kDropDownHeight});
                } else {
                    // The box of a check box, not the room before it, stands at the padding.
                    const int x = contentLeft - kCheckBoxPadding;
                    MoveControl(row.control,
                                {x, y + (kRowHeight - kCheckBoxHeight) / 2,
                                 std::min(row.controlWidth, contentRight - x), kCheckBoxHeight});
                }
                y += kRowHeight;
            }
        }
        y += kSectionGap;
    }
    sectionsDirty_ = false;
    sectionsScrollY_ = scrollY_;
}

void OptionsWindow::ScrollTo(int position) {
    const int limit = std::max(ContentHeight() - PanelHeight(), 0);
    const int target = std::clamp(position, 0, limit);
    if (target == scrollY_) {
        return;
    }
    scrollY_ = target;
    SuspendPanelRedraw();
    SetScrollPos(panel_->hwnd(), SB_VERT, Px(scrollY_), FALSE);
    LayoutSections();
    ResumePanelRedraw();
}

// Brings the whole row of the control into view. The first row of a section
// comes with its title, and the ends of the panel with their margins.
void OptionsWindow::EnsureVisible(HWND control) {
    for (size_t i = 0; i < sectionCount_; ++i) {
        const Section& section = sections_[i];
        const auto row = std::ranges::find_if(
            section.rows, [control](const Row& r) { return r.control == control; });
        const bool isChevron = section.chevron == control;
        if (!isChevron && row == section.rows.end()) {
            continue;
        }
        // Counted from the top of all the sections, not of what is in view.
        const int titleTop = section.top + scrollY_;
        const int index = isChevron ? 0 : static_cast<int>(row - section.rows.begin());
        const int rowTop = titleTop + kTitleHeight + kTitleGap + kRowHeight * index;
        int top = index == 0 ? titleTop : rowTop;
        int bottom = isChevron ? titleTop + kTitleHeight : rowTop + kRowHeight;
        if (i == 0 && index == 0) {
            top = 0;
        }
        if (i + 1 == sectionCount_ && !isChevron && row + 1 == section.rows.end()) {
            bottom += kBottomMargin;
        }
        if (top < scrollY_) {
            ScrollTo(top);
        } else if (bottom > scrollY_ + PanelHeight()) {
            ScrollTo(bottom - PanelHeight());
        }
        return;
    }
}

void OptionsWindow::ToggleSection(size_t index) {
    Section& section = sections_[index];
    section.collapsed = !section.collapsed;
    sectionsDirty_ = true;
    if (onCollapse_) {
        onCollapse_(static_cast<OptionsSection>(index), section.collapsed);
    }
    SuspendPanelRedraw();
    SetClientSize(clientWidth(), FitClientHeight());
    LayoutWindow();  // the height may have stayed the same
    ResumePanelRedraw();
}

void OptionsWindow::Apply() {
    const auto checked = [](HWND box) {
        return SendMessageW(box, BM_GETCHECK, 0, 0) == BST_CHECKED;
    };
    // What was shown, with what each row has now.
    core::Settings values = settings_;
    if (canStartWithWindows_) {
        const LRESULT autoStart = SendMessageW(autoStart_, BM_GETCHECK, 0, 0);
        values.autoStart = autoStart == BST_CHECKED         ? core::AutoStartMode::Always
                           : autoStart == BST_INDETERMINATE ? core::AutoStartMode::Smart
                                                            : core::AutoStartMode::Off;
    }
    const LRESULT language = SendMessageW(language_, CB_GETCURSEL, 0, 0);
    values.language = language >= 0 && static_cast<size_t>(language) < languages_.size()
                          ? languages_[static_cast<size_t>(language)].id
                          : settings_.language;
    values.systemAccentColor = checked(systemAccent_);
    values.naturalShuffling = checked(naturalShuffling_);
    values.adaptToResolution = checked(adaptToResolution_);
    values.bringForward = checked(bringForward_);
    values.confirmDelete = checked(confirmDelete_);
    values.photoManager.thumbSizeIndex =
        static_cast<int>(SendMessageW(thumbSize_, CB_GETCURSEL, 0, 0));
    values.photoManager.reordering = checked(reordering_);
    values.photoManager.dropping = checked(dropping_);
    values.photoManager.bringForward = checked(managerBringForward_);
    values.cropBoard.autoClose = checked(autoClose_);
    values.cropBoard.grid =
        core::CropGridFrom(static_cast<int>(SendMessageW(grid_, CB_GETCURSEL, 0, 0)));
    if (onApply_) {
        onApply_(values);
    }
}

void OptionsWindow::OnCommand(int id, int code, HWND control) {
    if (id == IDOK) {
        Apply();
        Close();
    } else if (id == IDCANCEL) {
        Close();
    } else if (id >= kIdChevronBase && id < kIdChevronBase + static_cast<int>(sectionCount_) &&
               code == BN_CLICKED) {
        ToggleSection(static_cast<size_t>(id - kIdChevronBase));
    }
    // The keyboard may have moved to a control out of view. A list and a button
    // report the focus with different codes.
    const bool isList = id == kIdLanguage || id == kIdThumbSize || id == kIdGrid;
    const bool isPanelControl = id >= kIdChevronBase && id <= kIdSystemAccent;
    if (control && isPanelControl && code == (isList ? CBN_SETFOCUS : BN_SETFOCUS)) {
        EnsureVisible(control);
    }
}

LRESULT OptionsWindow::OnCustomDraw(const NMCUSTOMDRAW& draw) {
    for (size_t i = 0; i < sectionCount_; ++i) {
        if (draw.hdr.hwndFrom == sections_[i].chevron) {
            return DrawToolButton(
                draw, sections_[i].collapsed ? ToolIcon::ChevronDown : ToolIcon::ChevronUp, nullptr,
                font(ControlFont::Body), dpi(), FaceColor());
        }
    }
    return DialogWindow::OnCustomDraw(draw);
}

// The rows of the panel lie on cards that the panel paints itself. The
// chevrons stand beside the titles, on the face of the dialog.
bool OptionsWindow::IsOnCard(HWND control) const {
    if (!panel_ || GetParent(control) != panel_->hwnd()) {
        return false;
    }
    return std::none_of(sections_.begin(),
                        sections_.begin() + static_cast<std::ptrdiff_t>(sectionCount_),
                        [control](const Section& section) { return section.chevron == control; });
}

void OptionsWindow::PaintPanel(HDC dc) const {
    const HGDIOBJ previousFont = SelectObject(dc, font(ControlFont::Header));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, palette().text);
    for (size_t i = 0; i < sectionCount_; ++i) {
        const Section& section = sections_[i];
        RECT title{Px(kTitleX), Px(section.top), Px(cardRight_ - kChevronSize),
                   Px(section.top + kTitleHeight)};
        DrawTextW(dc, section.title, -1, &title,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (section.collapsed) {
            continue;
        }
        const int cardTop = section.top + kTitleHeight + kTitleGap;
        const int rows = static_cast<int>(section.rows.size());
        const RECT card{Px(kCardX), Px(cardTop), Px(cardRight_), Px(cardTop + kRowHeight * rows)};
        chrome::DrawCard(dc, card, palette(), dpi());
        for (int row = 1; row < rows; ++row) {
            chrome::DrawCardDivider(dc, card, Px(cardTop + kRowHeight * row), palette(), dpi());
        }
    }
    SelectObject(dc, previousFont);
}

void OptionsWindow::OnPaintBackground(HDC dc, const RECT& client) {
    DrawBottomBar(dc, client, client.bottom - Px(kBarHeight));

    // The size grip: a small triangle of dots in the corner.
    gp::Graphics graphics(dc);
    graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
    const core::Color color = core::ShadeApart(ButtonBarColor(), 80);
    gp::SolidBrush brush(gp::Color(255, color.r, color.g, color.b));
    const int dot = std::max(2, MulDiv(3, static_cast<int>(dpi()), 192));
    const int step = dot + std::max(1, Px(1));
    const int right = client.right - Px(kGripInset);
    const int bottom = client.bottom - Px(kGripInset);
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3 - row; ++column) {
            graphics.FillEllipse(&brush, right - dot - column * step, bottom - dot - row * step,
                                 dot, dot);
        }
    }
}

void OptionsWindow::OnDpiApplied() {
    if (laidOut_) {
        sectionsDirty_ = true;
        ComputeWidth();
        SetClientSize(ClientWidth(), clientHeight());
        LayoutWindow();
    }
}

void OptionsWindow::OnClientResized() {
    LayoutWindow();
}

void OptionsWindow::OnMinMaxInfo(MINMAXINFO& info) {
    if (!laidOut_) {
        return;
    }
    const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd(), GWL_STYLE));
    const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd(), GWL_EXSTYLE));
    const int fit = FitClientHeight();
    RECT smallest{0, 0, Px(clientWidth()), Px(std::min(kMinClientHeight, fit))};
    RECT largest{0, 0, Px(clientWidth()), Px(fit)};
    AdjustWindowRectExForDpi(&smallest, style, FALSE, exStyle, dpi());
    AdjustWindowRectExForDpi(&largest, style, FALSE, exStyle, dpi());
    info.ptMinTrackSize = {smallest.right - smallest.left, smallest.bottom - smallest.top};
    info.ptMaxTrackSize = {largest.right - largest.left, largest.bottom - largest.top};
}

LRESULT OptionsWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_NCHITTEST: {
            // The width is fixed, so the corner grip only changes the height.
            POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(hwnd(), &point);
            RECT client{};
            GetClientRect(hwnd(), &client);
            if (point.x >= client.right - Px(kGripArea) && point.x < client.right &&
                point.y >= client.bottom - Px(kGripArea) && point.y < client.bottom) {
                return HTBOTTOM;
            }
            break;
        }
        case WM_MOUSEWHEEL:
            if (panel_ && panel_->hwnd()) {
                return SendMessageW(panel_->hwnd(), message, wParam, lParam);
            }
            break;
        case WM_SYSCOLORCHANGE: {
            const LRESULT result = DialogWindow::OnMessage(message, wParam, lParam);
            if (panel_ && panel_->hwnd()) {
                // The scroll bar of the panel, which Windows draws.
                win::UseDarkTheme(panel_->hwnd(), palette().dark);
            }
            return result;
        }
        default:
            break;
    }
    return DialogWindow::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
