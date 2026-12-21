// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/properties_window.hpp"

#include <algorithm>
#include <iterator>
#include <string>

#include "core/photo_style.hpp"
#include "render/photo_renderer.hpp"
#include "render/welcome_pictures.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/combo_box.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/tool_button.hpp"
#include "win/failure.hpp"
#include "win/font_faces.hpp"

namespace polarpins::ui {
namespace {

constexpr DWORD kStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU;
constexpr UINT_PTR kBoldSubclassId = 1;

// Logical pixels. Each section is a title over a card, and a card is made of
// rows: a label, then the controls up to the card's right padding.
//
// How wide the labels and the buttons are depends on the language, so the
// widths are measured, see MeasureTexts, and whatever stands to the right of a
// text is placed by LayoutControls. Here are the widths that do not change, and
// those that a text has at least: the ones of the window in English.
constexpr int kCardX = 12;
constexpr int kCardPadding = 12;
constexpr int kRowHeight = 36;
constexpr int kSectionX = 16;
constexpr int kHeaderHeight = 20;
constexpr int kHeaderGap = 4;    // between a title and its card
constexpr int kSectionGap = 10;  // between a card and the next title

constexpr int kLabelX = kCardX + kCardPadding;
constexpr int kLabelWidth = 56;  // of the column of the labels at least
constexpr int kLabelGap = 4;
constexpr int kLongLabelGap = 10;  // after a label that is wider than its column
constexpr int kLabelInset = 4;     // keeps a label off the lines between the rows
// What a row has for its controls at least, after the column of the labels. A
// longer label makes the window wider and leaves the sliders their length.
constexpr int kValueWidth = 248;

constexpr int kFieldHeight = 24;
constexpr int kFontListHeight = 320;
constexpr int kFontItemHeight = 24;
constexpr int kFontSampleHeight = 15;
constexpr int kFontTextInset = 3;
constexpr int kSegmentWidth = 30;
constexpr int kWeightSegmentWidth = 44;  // the bold button, which may have an arrow as well
constexpr int kSegmentHeight = 26;
constexpr int kSegmentCount = 3;
constexpr int kSegmentsGap = 12;  // between the two segmented controls at least
constexpr int kStyleWidth = kWeightSegmentWidth + kSegmentWidth * (kSegmentCount - 1);
constexpr int kSwatchWidth = 44;
constexpr int kSwatchHeight = 24;
constexpr int kNumberWidth = 26;
constexpr int kNumberGap = 8;

constexpr int kCaptionTop = 10;
constexpr int kCaptionCard = kCaptionTop + kHeaderHeight + kHeaderGap;
constexpr int kCaptionRows = 4;
constexpr int kTextRow = kCaptionCard;
constexpr int kFontRow = kTextRow + kRowHeight;
constexpr int kAlignRow = kFontRow + kRowHeight;
constexpr int kSizeRow = kAlignRow + kRowHeight;
constexpr int kFrameTop = kCaptionCard + kRowHeight * kCaptionRows + kSectionGap;
constexpr int kFrameCard = kFrameTop + kHeaderHeight + kHeaderGap;
constexpr int kShadowTop = kFrameCard + kRowHeight + kSectionGap;
constexpr int kShadowCard = kShadowTop + kHeaderHeight + kHeaderGap;

constexpr int kBarTop = kShadowCard + kRowHeight + 14;
constexpr int kButtonsTop = kBarTop + kCardX;
constexpr int kButtonHeight = 25;
constexpr int kButtonGap = 8;
constexpr int kOkWidth = 75;         // of OK and of Cancel at least
constexpr int kDefaultsWidth = 100;  // at least
constexpr int kClientHeight = kButtonsTop + kButtonHeight + kCardX;

// The sample of the default style: a card beside the others and as high as all
// of them, under a title of its own, with a photo in its middle.
constexpr int kSampleWidth = 240;
constexpr int kSampleHeight = kShadowCard + kRowHeight - kCaptionCard;
// The longer side of the photo. The widest shadow has room around it.
constexpr float kSampleSide = 200;
static_assert(kSampleSide + core::kMaxShadowWidth < kSampleWidth &&
              kSampleSide + core::kMaxShadowWidth < kSampleHeight);
constexpr int kSamplePictureSide = 320;  // pixels of the picture drawn for it

// The top of a control of the given height that stands in the middle of a row.
constexpr int InRow(int rowTop, int height) {
    return rowTop + (kRowHeight - height) / 2;
}

constexpr SegmentPlace PlaceOf(size_t index) {
    return index == 0                                        ? SegmentPlace::First
           : index + 1 == static_cast<size_t>(kSegmentCount) ? SegmentPlace::Last
                                                             : SegmentPlace::Middle;
}

// The line of a list that carries the given number, or CB_ERR.
LRESULT ItemWithData(HWND comboBox, std::size_t data) {
    const LRESULT count = SendMessageW(comboBox, CB_GETCOUNT, 0, 0);
    for (LRESULT item = 0; item < count; ++item) {
        if (static_cast<std::size_t>(SendMessageW(comboBox, CB_GETITEMDATA, item, 0)) == data) {
            return item;
        }
    }
    return CB_ERR;
}

RECT RectIn(HWND parent, HWND control) {
    RECT rect{};
    GetWindowRect(control, &rect);
    MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&rect), 2);
    return rect;
}

// A caption to edit gets the caret at its end. A notice is shown from its
// start: the caret at the end of one longer than the field would hide that.
void SetEditText(HWND edit, const std::wstring& text, bool forEditing) {
    const int length = GetWindowTextLengthW(edit);
    std::wstring current(static_cast<size_t>(length) + 1, L'\0');
    GetWindowTextW(edit, current.data(), length + 1);
    current.resize(static_cast<size_t>(length));
    if (current != text) {
        SetWindowTextW(edit, text.c_str());
        const size_t caret = forEditing ? text.size() : 0;
        SendMessageW(edit, EM_SETSEL, static_cast<WPARAM>(caret), static_cast<LPARAM>(caret));
        SendMessageW(edit, EM_SCROLLCARET, 0, 0);
    }
}

}  // namespace

PropertiesWindow::PropertiesWindow(std::vector<core::PhotoId> ids, core::PhotoId lead,
                                   PropertiesDelegate& delegate, PropertiesSubject subject)
    : ids_(std::move(ids)), lead_(lead), delegate_(delegate), subject_(subject) {
    for (const core::PhotoId id : ids_) {
        if (const auto style = delegate_.StyleOf(id)) {
            originalStyles_[id] = *style;
        }
    }
}

PropertiesWindow::~PropertiesWindow() = default;

bool PropertiesWindow::Open(const core::ScreenRect& subject, const core::ScreenRect& workArea,
                            bool centered) {
    const POINT anchor{(subject.left + subject.right) / 2, (subject.top + subject.bottom) / 2};
    const strings::Text title =
        forDefaultStyle() ? strings::kDefaultStyleTitle : strings::kPropertiesTitle;
    if (!CreateFrame(title, kStyle, anchor)) {
        return false;
    }
    SetActivationHandler([this] { delegate_.OnEditorActivationChanged(); });
    BuildControls();
    LayoutControls();
    RefreshControls();
    if (centered) {
        ShowCentered(subject);
    } else {
        ShowBeside(workArea, subject);
    }
    return true;
}

HWND PropertiesWindow::AddRowLabel(strings::Text text, int rowTop) {
    const HWND label = AddLabel(text, LabelPlace(rowTop, kLabelWidth));
    MarkMuted(label);
    return label;
}

// A row with a size and a color: the slider, its value as a number, and the
// color at the end of the row. The color has no caption, so its name goes
// into a hint and into the text that screen readers get.
void PropertiesWindow::AddSizeRow(int rowTop, int trackbarId, int minimum, int maximum,
                                  ColorSlot slot, int colorId, strings::Text colorName,
                                  HWND& trackbar) {
    const size_t index = SlotIndex(slot);
    sizeLabels_[index] = AddRowLabel(strings::kSizeLabel, rowTop);
    trackbar = AddTrackbar(trackbarId, {0, rowTop, kValueWidth, kRowHeight}, minimum, maximum);
    numbers_[index] = AddControl(WC_STATICW, L"", SS_OWNERDRAW, 0,
                                 {0, InRow(rowTop, kFieldHeight), kNumberWidth, kFieldHeight});
    MarkMuted(numbers_[index]);
    swatches_[index] = AddControl(WC_BUTTONW, colorName, WS_TABSTOP | BS_OWNERDRAW, colorId,
                                  {0, InRow(rowTop, kSwatchHeight), kSwatchWidth, kSwatchHeight});
    TrackHover(swatches_[index]);
    AddTooltip(swatches_[index], colorName);
}

// The controls are created in the order in which Tab visits them, each in its
// row and of its height. Where it stands in the row, and how wide it is, comes
// with LayoutControls, which needs them all.
void PropertiesWindow::BuildControls() {
    const auto addHeader = [this](strings::Text text, int top) {
        return AddLabel(text, {kSectionX, top, kValueWidth, kHeaderHeight}, 0, ControlFont::Header);
    };

    headers_[0] = addHeader(strings::kCaptionSection, kCaptionTop);
    textLabel_ = AddRowLabel(strings::kTextLabel, kTextRow);
    textEdit_ = AddEdit(kIdText, {0, InRow(kTextRow, kFieldHeight), kValueWidth, kFieldHeight});

    fontLabel_ = AddRowLabel(strings::kFontLabel, kFontRow);
    fontCombo_ = AddComboBox(
        kIdFont, {0, InRow(kFontRow, kFieldHeight), kValueWidth, kFontListHeight}, CBS_SORT);
    FillFontList();
    UpdateFontItemHeights();

    // The alignment is shown by pictures alone, so each button has a hint. Its
    // name is also the button's text, which only screen readers get.
    alignLabel_ = AddRowLabel(strings::kAlignLabel, kAlignRow);
    const struct {
        int id = 0;
        strings::Text text;
    } aligns[] = {
        {kIdAlignLeft, strings::kAlignLeft},
        {kIdAlignCenter, strings::kAlignCenter},
        {kIdAlignRight, strings::kAlignRight},
    };
    const int segmentTop = InRow(kAlignRow, kSegmentHeight);
    for (size_t i = 0; i < std::size(aligns); ++i) {
        alignButtons_[i] =
            AddControl(WC_BUTTONW, aligns[i].text, WS_TABSTOP | BS_CHECKBOX | BS_PUSHLIKE,
                       aligns[i].id, {0, segmentTop, kSegmentWidth, kSegmentHeight});
        AddTooltip(alignButtons_[i], aligns[i].text);
    }

    const int styleIds[] = {kIdBold, kIdItalic, kIdUnderline};
    for (size_t i = 0; i < styleButtons_.size(); ++i) {
        const int width = i == 0 ? kWeightSegmentWidth : kSegmentWidth;
        styleButtons_[i] = AddControl(WC_BUTTONW, L"", WS_TABSTOP | BS_CHECKBOX | BS_PUSHLIKE,
                                      styleIds[i], {0, segmentTop, width, kSegmentHeight});
        if (i == 0) {
            // The list of weights comes right after the button that opens it,
            // so Tab goes on from the open list as it would from the button.
            weightCombo_ = AddComboBox(kIdWeight, {0, segmentTop, kStyleWidth, kFontListHeight});
            ShowWindow(weightCombo_, SW_HIDE);
            SetWindowSubclass(styleButtons_[0], BoldButtonProc, kBoldSubclassId,
                              reinterpret_cast<DWORD_PTR>(this));
        }
    }

    AddSizeRow(kSizeRow, kIdFontSize, core::kMinFontSize, core::kMaxFontSize, ColorSlot::Text,
               kIdTextColor, strings::kCaptionColorTitle, fontSize_);

    headers_[1] = addHeader(strings::kFrameSection, kFrameTop);
    AddSizeRow(kFrameCard, kIdFrameSize, core::kMinFrameWidth, core::kMaxFrameWidth,
               ColorSlot::Frame, kIdFrameColor, strings::kFrameColorTitle, frameSize_);

    headers_[2] = addHeader(strings::kShadowSection, kShadowTop);
    AddSizeRow(kShadowCard, kIdShadowSize, core::kMinShadowWidth, core::kMaxShadowWidth,
               ColorSlot::Shadow, kIdShadowColor, strings::kShadowColorTitle, shadowSize_);

    if (forDefaultStyle()) {
        sampleHeader_ = addHeader(strings::kSampleSection, kCaptionTop);
    }

    const LogicalRect button{0, kButtonsTop, kOkWidth, kButtonHeight};
    defaultsButton_ = AddButton(kIdDefaults, strings::kDefaults, button);
    okButton_ = AddButton(IDOK, strings::kOk, button, true);
    cancelButton_ = AddButton(IDCANCEL, strings::kCancel, button);
    MarkOnBar(defaultsButton_);
    MarkOnBar(okButton_);
    MarkOnBar(cancelButton_);

    // The caption of the default style cannot be edited, as that of several photos.
    SetInitialFocus(ids_.size() == 1 && !forDefaultStyle() ? textEdit_ : okButton_);
}

LogicalRect PropertiesWindow::LabelPlace(int rowTop, int width) {
    return {kLabelX, rowTop + kLabelInset, width, kRowHeight - kLabelInset * 2};
}

int PropertiesWindow::ValueX() const {
    return kLabelX + labelWidth_ + kLabelGap;
}

int PropertiesWindow::CardWidth() const {
    return contentRight_ + kCardPadding - kCardX;
}

// The window of a photo, and what the window of the default style has to the
// left of its sample.
int PropertiesWindow::RowsWidth() const {
    return kCardX + CardWidth() + kCardX;
}

// The window of the default style has the sample to the right of the cards.
int PropertiesWindow::WindowWidth() const {
    return forDefaultStyle() ? RowsWidth() + kSampleWidth + kCardX : RowsWidth();
}

// The texts are as long as their translations, so their widths are measured in
// the language and at the scale of the moment. A wider one moves what stands
// after it and, when the row has no room to spare, makes the window wider.
void PropertiesWindow::MeasureTexts() {
    labelWidth_ = std::max({kLabelWidth, TextWidth(strings::kTextLabel),
                            TextWidth(strings::kFontLabel), TextWidth(strings::kSizeLabel)});
    // The label of the alignment is the longest in some languages, and its row
    // has room to spare. So that row alone gives the label what it needs and
    // moves its buttons to the right, and the other rows keep their column.
    alignLabelWidth_ = std::max(labelWidth_, TextWidth(strings::kAlignLabel));
    alignX_ =
        alignLabelWidth_ == labelWidth_ ? ValueX() : kLabelX + alignLabelWidth_ + kLongLabelGap;
    const int alignRow = alignX_ + kSegmentWidth * kSegmentCount + kSegmentsGap + kStyleWidth;

    int headers = 0;
    for (const strings::Text header :
         {strings::kCaptionSection, strings::kFrameSection, strings::kShadowSection}) {
        headers = std::max(headers, TextWidth(header, ControlFont::Header));
    }

    // The buttons stand between the outer edges of the cards, Defaults at the
    // left and the other two at the right. The card of the sample is one of
    // the cards.
    okWidth_ = ButtonWidth({strings::kOk, strings::kCancel}, kOkWidth);
    defaultsWidth_ = ButtonWidth({strings::kDefaults}, kDefaultsWidth);
    const int buttons = defaultsWidth_ + kButtonGap * 2 + okWidth_ + kButtonGap + okWidth_;
    const int besideTheRows = forDefaultStyle() ? kCardX + kSampleWidth : 0;

    const int cardWidth = std::max({buttons - besideTheRows, kSectionX - kCardX + headers});
    contentRight_ = std::max({ValueX() + kValueWidth, alignRow, kCardX + cardWidth - kCardPadding});
}

void PropertiesWindow::LayoutControls() {
    MeasureTexts();
    const int valueX = ValueX();
    const int valueWidth = contentRight_ - valueX;
    const int cardWidth = CardWidth();

    ClearCards();
    AddCard({kCardX, kCaptionCard, cardWidth, kRowHeight * kCaptionRows}, kRowHeight);
    AddCard({kCardX, kFrameCard, cardWidth, kRowHeight});
    AddCard({kCardX, kShadowCard, cardWidth, kRowHeight});
    const int headerWidth = kCardX + cardWidth - kSectionX;
    const int headerTops[] = {kCaptionTop, kFrameTop, kShadowTop};
    for (size_t i = 0; i < headers_.size(); ++i) {
        MoveControl(headers_[i], {kSectionX, headerTops[i], headerWidth, kHeaderHeight});
    }

    MoveControl(textLabel_, LabelPlace(kTextRow, labelWidth_));
    MoveControl(textEdit_, {valueX, InRow(kTextRow, kFieldHeight), valueWidth, kFieldHeight});
    MoveControl(fontLabel_, LabelPlace(kFontRow, labelWidth_));
    MoveControl(fontCombo_, {valueX, InRow(kFontRow, kFieldHeight), valueWidth, kFontListHeight});

    const int segmentTop = InRow(kAlignRow, kSegmentHeight);
    MoveControl(alignLabel_, LabelPlace(kAlignRow, alignLabelWidth_));
    for (size_t i = 0; i < alignButtons_.size(); ++i) {
        MoveControl(alignButtons_[i], {alignX_ + kSegmentWidth * static_cast<int>(i), segmentTop,
                                       kSegmentWidth, kSegmentHeight});
    }
    const int styleX = contentRight_ - kStyleWidth;
    int nextStyleX = styleX;
    for (size_t i = 0; i < styleButtons_.size(); ++i) {
        const int width = i == 0 ? kWeightSegmentWidth : kSegmentWidth;
        MoveControl(styleButtons_[i], {nextStyleX, segmentTop, width, kSegmentHeight});
        nextStyleX += width;
    }
    MoveControl(weightCombo_, {styleX, segmentTop, kStyleWidth, kFontListHeight});

    const int swatchX = contentRight_ - kSwatchWidth;
    const int numberX = swatchX - kNumberGap - kNumberWidth;
    const struct {
        int top;
        HWND trackbar;
        ColorSlot slot;
    } sizeRows[] = {
        {kSizeRow, fontSize_, ColorSlot::Text},
        {kFrameCard, frameSize_, ColorSlot::Frame},
        {kShadowCard, shadowSize_, ColorSlot::Shadow},
    };
    for (const auto& row : sizeRows) {
        const size_t index = SlotIndex(row.slot);
        MoveControl(sizeLabels_[index], LabelPlace(row.top, labelWidth_));
        MoveTrackbar(row.trackbar, {valueX, row.top, numberX - kNumberGap - valueX, kRowHeight});
        MoveControl(numbers_[index],
                    {numberX, InRow(row.top, kFieldHeight), kNumberWidth, kFieldHeight});
        MoveControl(swatches_[index],
                    {swatchX, InRow(row.top, kSwatchHeight), kSwatchWidth, kSwatchHeight});
    }

    if (forDefaultStyle()) {
        const int sampleX = RowsWidth();
        AddCard({sampleX, kCaptionCard, kSampleWidth, kSampleHeight});
        // The title stands off the edge of its card as the others do.
        constexpr int kTitleInset = kSectionX - kCardX;
        MoveControl(sampleHeader_, {sampleX + kTitleInset, kCaptionTop, kSampleWidth - kTitleInset,
                                    kHeaderHeight});
        sampleStyle_.reset();  // the photo is drawn for where its card is
    }

    const int cancelX = WindowWidth() - kCardX - okWidth_;
    MoveControl(defaultsButton_, {kCardX, kButtonsTop, defaultsWidth_, kButtonHeight});
    MoveControl(okButton_, {cancelX - kButtonGap - okWidth_, kButtonsTop, okWidth_, kButtonHeight});
    MoveControl(cancelButton_, {cancelX, kButtonsTop, okWidth_, kButtonHeight});

    SetClientSize(WindowWidth(), kClientHeight);
    // Controls that have changed places have drawn over each other on the way.
    RedrawWindow(hwnd(), nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

// A line for every family. The list sorts them its own way, so each line
// carries the number of its family.
void PropertiesWindow::FillFontList() {
    fonts_ = core::FontCatalog(win::ListFontFaces());
    SendMessageW(fontCombo_, WM_SETREDRAW, FALSE, 0);
    for (std::size_t family = 0; family < fonts_.families().size(); ++family) {
        const LRESULT item =
            SendMessageW(fontCombo_, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(fonts_.families()[family].name.c_str()));
        if (item >= 0) {
            SendMessageW(fontCombo_, CB_SETITEMDATA, static_cast<WPARAM>(item),
                         static_cast<LPARAM>(family));
        }
    }
    SendMessageW(fontCombo_, WM_SETREDRAW, TRUE, 0);
}

// The lines of the open list are higher than those of other lists: each shows
// its font. The closed list keeps the height that every list gets.
void PropertiesWindow::UpdateFontItemHeights() {
    SendMessageW(fontCombo_, CB_SETITEMHEIGHT, 0, Px(kFontItemHeight));
}

// A text is not as many times wider at another scale as the scale is larger,
// so the texts are measured again.
void PropertiesWindow::OnDpiApplied() {
    UpdateFontItemHeights();
    if (okButton_) {
        LayoutControls();
    }
}

void PropertiesWindow::OnLanguageChanged() {
    LayoutControls();
    RefreshControls();
}

// The value of a slider beside it. Redrawn at once and in one step, because it
// changes with every move of a dragged slider.
void PropertiesWindow::SetNumber(ColorSlot slot, int value) {
    const HWND label = numbers_[SlotIndex(slot)];
    const std::wstring text = std::to_wstring(value);
    wchar_t current[16]{};
    GetWindowTextW(label, current, static_cast<int>(std::size(current)));
    if (text == current) {
        return;
    }
    SetWindowTextW(label, text.c_str());
    RedrawWindow(label, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
}

void PropertiesWindow::DrawNumber(const DRAWITEMSTRUCT& item) {
    chrome::PaintOffScreen(item.hDC, item.rcItem, [this, &item](HDC dc, const RECT& rect) {
        // The dialog gives the colors of a label that lies where this one does.
        const auto back = reinterpret_cast<HBRUSH>(
            SendMessageW(hwnd(), WM_CTLCOLORSTATIC, reinterpret_cast<WPARAM>(dc),
                         reinterpret_cast<LPARAM>(item.hwndItem)));
        FillRect(dc, &rect, back);
        wchar_t text[16]{};
        GetWindowTextW(item.hwndItem, text, static_cast<int>(std::size(text)));
        const HGDIOBJ previous = SelectObject(dc, font(ControlFont::Body));
        SetBkMode(dc, TRANSPARENT);
        RECT area = rect;
        DrawTextW(dc, text, -1, &area, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, previous);
    });
}

bool PropertiesWindow::Contains(core::PhotoId id) const {
    return std::ranges::find(ids_, id) != ids_.end();
}

bool PropertiesWindow::HasSamePhotos(std::vector<core::PhotoId> ids) const {
    std::vector<core::PhotoId> own = ids_;
    std::ranges::sort(own);
    std::ranges::sort(ids);
    return own == ids;
}

bool PropertiesWindow::IsActiveIn(HWND window) const {
    if (window == hwnd()) {
        return active();
    }
    return std::ranges::any_of(choosers_, [window](const ChooserSlot& slot) {
        return slot.chooser && slot.chooser->hwnd() == window && slot.chooser->active();
    });
}

void PropertiesWindow::RefreshControls() {
    if (!hwnd()) {
        return;
    }
    std::vector<core::PhotoStyle> styles;
    styles.reserve(ids_.size());
    for (const core::PhotoId id : ids_) {
        if (auto style = delegate_.StyleOf(id)) {
            styles.push_back(std::move(*style));
        }
    }
    const auto leadStyle = delegate_.StyleOf(lead_);
    if (styles.empty() || !leadStyle) {
        return;
    }
    const core::StyleSummary summary = core::SummarizeStyles(styles, *leadStyle);
    std::vector<core::PhotoFont> photoFonts;
    photoFonts.reserve(styles.size());
    for (const core::PhotoStyle& style : styles) {
        photoFonts.push_back(style.font);
    }
    const std::optional<std::size_t> familyBefore = shownFonts_.family;
    shownFonts_ = fonts_.Summarize(photoFonts);
    if (shownFonts_.family != familyBefore) {
        // An open list of weights is of the family that the photos had.
        SendMessageW(weightCombo_, CB_SHOWDROPDOWN, FALSE, 0);
    }

    const bool wasUpdating = updating_;
    updating_ = true;

    // The caption is one photo's own. The default style has none, and the
    // field says why, as it does for several photos.
    const bool single = ids_.size() == 1 && !forDefaultStyle();
    EnableWindow(textEdit_, single);
    EnableWindow(textLabel_, single);
    if (forDefaultStyle()) {
        SetEditText(textEdit_, strings::kCaptionOfEachPhoto, false);
    } else if (single || (summary.sameText && !summary.text.empty())) {
        SetEditText(textEdit_, summary.text, single);
    } else {
        SetEditText(textEdit_, strings::kCaptionMultiple, false);
    }

    const auto check = [](HWND button, bool checked) {
        SendMessageW(button, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    };
    check(alignButtons_[0], summary.sameAlign && summary.align == core::TextAlign::Left);
    check(alignButtons_[1], summary.sameAlign && summary.align == core::TextAlign::Center);
    check(alignButtons_[2], summary.sameAlign && summary.align == core::TextAlign::Right);
    check(styleButtons_[0], shownFonts_.anyBold);
    check(styleButtons_[1], summary.anyItalic);
    check(styleButtons_[2], summary.anyUnderline);

    SendMessageW(fontSize_, TBM_SETPOS, TRUE, summary.fontSize);
    SendMessageW(frameSize_, TBM_SETPOS, TRUE, summary.frameWidth);
    SendMessageW(shadowSize_, TBM_SETPOS, TRUE, summary.shadowWidth);
    SetNumber(ColorSlot::Text, summary.fontSize);
    SetNumber(ColorSlot::Frame, summary.frameWidth);
    SetNumber(ColorSlot::Shadow, summary.shadowWidth);

    // The family that the photos share. A font that is not installed shows as
    // the first of the list, as it always did.
    LRESULT fontItem = CB_ERR;
    if (shownFonts_.family.has_value()) {
        fontItem = ItemWithData(fontCombo_, *shownFonts_.family);
    } else if (shownFonts_.sameFamily) {
        fontItem = 0;
    }
    SendMessageW(fontCombo_, CB_SETCURSEL, static_cast<WPARAM>(fontItem), 0);
    // Its field is set in the weight of the photos.
    InvalidateRect(fontCombo_, nullptr, FALSE);

    swatchColors_[SlotIndex(ColorSlot::Text)] = summary.textColor;
    swatchColors_[SlotIndex(ColorSlot::Frame)] = summary.background;
    swatchColors_[SlotIndex(ColorSlot::Shadow)] = summary.shadow;
    for (HWND swatch : swatches_) {
        InvalidateRect(swatch, nullptr, FALSE);
    }
    for (HWND button : alignButtons_) {
        InvalidateRect(button, nullptr, FALSE);
    }
    for (HWND button : styleButtons_) {
        InvalidateRect(button, nullptr, FALSE);
    }
    InvalidateSample();

    updating_ = wasUpdating;
}

bool PropertiesWindow::RemovePhoto(core::PhotoId id) {
    const auto position = std::ranges::find(ids_, id);
    if (position == ids_.end()) {
        return !ids_.empty();
    }
    if (id == lead_) {
        if (position != ids_.begin()) {
            lead_ = *(position - 1);
        } else if (position + 1 != ids_.end()) {
            lead_ = *(position + 1);
        }
    }
    ids_.erase(position);
    originalStyles_.erase(id);
    for (ChooserSlot& slot : choosers_) {
        slot.colorsBefore.erase(id);
    }
    if (ids_.empty()) {
        return false;
    }
    RefreshControls();
    return true;
}

template <typename Change>
void PropertiesWindow::ChangeStyles(Change change) {
    if (updating_) {
        return;
    }
    for (const core::PhotoId id : ids_) {
        if (auto style = delegate_.StyleOf(id)) {
            change(*style);
            delegate_.ApplyStyle(id, *style);
        }
    }
    InvalidateSample();
    delegate_.OnStylesChanged(*this);
}

void PropertiesWindow::SetAlign(core::TextAlign align) {
    ChangeStyles([align](core::PhotoStyle& style) { style.textAlign = align; });
    RefreshControls();
}

void PropertiesWindow::OnFontPicked() {
    const LRESULT item = SendMessageW(fontCombo_, CB_GETCURSEL, 0, 0);
    if (item == CB_ERR) {
        return;
    }
    const auto family = static_cast<std::size_t>(
        SendMessageW(fontCombo_, CB_GETITEMDATA, static_cast<WPARAM>(item), 0));
    ChangeStyles([this, family](core::PhotoStyle& style) { fonts_.SetFamily(style.font, family); });
    // The bold button follows: its mark, and whether it has weights to offer.
    RefreshControls();
}

// The family whose weights the bold button offers: the one of all the photos,
// if it has more of them than the button can switch between.
const core::FontFamily* PropertiesWindow::WeightFamily() const {
    if (!shownFonts_.family.has_value()) {
        return nullptr;
    }
    const core::FontFamily& family = fonts_.families()[*shownFonts_.family];
    return family.HasWeightChoice() ? &family : nullptr;
}

win::UniqueFont PropertiesWindow::CreateSampleFont(const core::FontWeight* weight) const {
    return win::UniqueFont(
        CreateFontW(-Px(kFontSampleHeight), 0, 0, 0, weight ? weight->askWeight : FW_NORMAL, FALSE,
                    FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, VARIABLE_PITCH, weight ? weight->face.c_str() : L""));
}

// The list hangs from the style buttons: as high as they are when closed, so
// it opens below them or above, and as wide as the three together, or as its
// longest line needs.
void PropertiesWindow::OpenWeightList(bool byMouse) {
    const core::FontFamily* family = WeightFamily();
    if (!family || SendMessageW(weightCombo_, CB_GETDROPPEDSTATE, 0, 0)) {
        return;
    }
    SendMessageW(weightCombo_, CB_RESETCONTENT, 0, 0);
    int widest = 0;
    const HDC dc = GetDC(hwnd());
    for (const core::FontWeight& weight : family->weights) {
        SendMessageW(weightCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(weight.label.c_str()));
        const win::UniqueFont sample = CreateSampleFont(&weight);
        const win::ScopedSelectObject selected(dc, sample.get());
        SIZE size{};
        GetTextExtentPoint32W(dc, weight.label.c_str(), static_cast<int>(weight.label.size()),
                              &size);
        widest = std::max(widest, static_cast<int>(size.cx));
    }
    ReleaseDC(hwnd(), dc);
    SendMessageW(weightCombo_, CB_SETCURSEL,
                 shownFonts_.weight.has_value() ? static_cast<WPARAM>(*shownFonts_.weight)
                                                : static_cast<WPARAM>(-1),
                 0);

    const RECT first = RectIn(hwnd(), styleButtons_.front());
    const RECT last = RectIn(hwnd(), styleButtons_.back());
    const int width = last.right - first.left;
    RECT bounds{};
    GetWindowRect(weightCombo_, &bounds);
    const int field =
        static_cast<int>(SendMessageW(weightCombo_, CB_GETITEMHEIGHT, static_cast<WPARAM>(-1), 0));
    const int frame = (bounds.bottom - bounds.top) - field;
    SendMessageW(weightCombo_, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1),
                 std::max(static_cast<int>(first.bottom - first.top) - frame, 1));
    SendMessageW(weightCombo_, CB_SETITEMHEIGHT, 0, Px(kFontItemHeight));
    SetWindowPos(weightCombo_, nullptr, first.left, first.top, width, Px(kFontListHeight),
                 SWP_NOZORDER | SWP_NOACTIVATE);
    const int border = GetSystemMetricsForDpi(SM_CXBORDER, dpi());
    const int listWidth = std::max(width, widest + (Px(kFontTextInset) + border) * 2);
    SendMessageW(weightCombo_, CB_SETDROPPEDWIDTH, static_cast<WPARAM>(listWidth), 0);
    // Opening, the list scrolls to the chosen line by the size it has had so
    // far and only then takes its new one. With room for every line it has
    // nothing to scroll.
    COMBOBOXINFO parts{sizeof(parts)};
    if (GetComboBoxInfo(weightCombo_, &parts) && parts.hwndList) {
        const int lines = static_cast<int>(family->weights.size());
        SetWindowPos(parts.hwndList, nullptr, 0, 0, listWidth,
                     lines * Px(kFontItemHeight) + border * 2,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    // The list takes the keyboard, as any open list does. Pressed with the
    // mouse, it takes the press as well, and so does with it what every
    // drop-down list of the system does: the release leaves the list open,
    // also after a drag to one of its lines, and a click chooses a line.
    openingWeights_ = true;
    if (byMouse) {
        SendMessageW(weightCombo_, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(1, 1));
    } else {
        SendMessageW(weightCombo_, CB_SHOWDROPDOWN, TRUE, 0);
        SetFocus(weightCombo_);
    }
    openingWeights_ = false;
    InvalidateRect(styleButtons_.front(), nullptr, FALSE);
}

void PropertiesWindow::OnWeightListEvent(int code) {
    const HWND bold = styleButtons_.front();
    switch (code) {
        case CBN_SELCHANGE: {
            // A line chosen with the mouse, or reached with a key while the
            // list is open: the caption follows at once, as with the fonts.
            const LRESULT chosen = SendMessageW(weightCombo_, CB_GETCURSEL, 0, 0);
            if (chosen != CB_ERR && shownFonts_.family.has_value()) {
                const std::size_t family = *shownFonts_.family;
                ChangeStyles([this, family, chosen](core::PhotoStyle& style) {
                    fonts_.SetWeight(style.font, family, static_cast<std::size_t>(chosen));
                });
                RefreshControls();
            }
            break;
        }
        case CBN_SETFOCUS:
            // Only an open list has the keyboard. Closed, it is not there to
            // be seen, and what it gets belongs to the button.
            if (!openingWeights_ && !SendMessageW(weightCombo_, CB_GETDROPPEDSTATE, 0, 0)) {
                SetFocus(bold);
            }
            break;
        case CBN_CLOSEUP:
            if (GetFocus() == weightCombo_) {
                SetFocus(bold);
            }
            InvalidateRect(bold, nullptr, FALSE);
            break;
        case CBN_DROPDOWN:
            InvalidateRect(bold, nullptr, FALSE);
            break;
        default:
            break;
    }
}

// The bold button of a family with a choice of weights opens the list of
// them. Otherwise it switches between plain and bold.
void PropertiesWindow::OnBoldClicked() {
    if (WeightFamily()) {
        OpenWeightList(false);
        return;
    }
    const bool enable = SendMessageW(styleButtons_.front(), BM_GETCHECK, 0, 0) != BST_CHECKED;
    ChangeStyles([this, enable](core::PhotoStyle& style) { fonts_.SetBold(style.font, enable); });
    RefreshControls();
}

LRESULT CALLBACK PropertiesWindow::BoldButtonProc(HWND button, UINT message, WPARAM wParam,
                                                  LPARAM lParam, UINT_PTR id,
                                                  DWORD_PTR self) noexcept try {
    auto* window = reinterpret_cast<PropertiesWindow*>(self);
    const auto opens = [window](bool byMouse) {
        if (!window->WeightFamily()) {
            return false;
        }
        window->OpenWeightList(byMouse);
        return true;
    };
    switch (message) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            // Like a drop-down list, the button opens its list as it goes
            // down and does not wait for the release.
            if (opens(true)) {
                return 0;
            }
            break;
        case WM_KEYDOWN:
            if (wParam == VK_F4 && opens(false)) {
                return 0;
            }
            break;
        case WM_SYSKEYDOWN:
            if ((wParam == VK_DOWN || wParam == VK_UP) && opens(false)) {
                return 0;
            }
            break;
        case WM_NCDESTROY:
            RemoveWindowSubclass(button, BoldButtonProc, id);
            break;
        default:
            break;
    }
    return DefSubclassProc(button, message, wParam, lParam);
} catch (...) {
    return win::FailInWindowProcedure();
}

void PropertiesWindow::OnCommand(int id, int code, HWND control) {
    switch (id) {
        case IDOK:
            Accept();
            break;
        case IDCANCEL:
            Cancel();
            break;
        case kIdDefaults: {
            const core::PhotoStyle defaults = delegate_.DefaultStyle();
            ChangeStyles([&defaults](core::PhotoStyle& style) {
                core::ResetStyleKeepingText(style, defaults);
            });
            RefreshControls();
            break;
        }
        case kIdText:
            if (code == EN_CHANGE && !updating_ && ids_.size() == 1 && !forDefaultStyle()) {
                const int length = GetWindowTextLengthW(control);
                std::wstring text(static_cast<size_t>(length) + 1, L'\0');
                GetWindowTextW(control, text.data(), length + 1);
                text.resize(static_cast<size_t>(length));
                ChangeStyles([&text](core::PhotoStyle& style) { style.text = text; });
            }
            break;
        case kIdAlignLeft:
            SetAlign(core::TextAlign::Left);
            break;
        case kIdAlignCenter:
            SetAlign(core::TextAlign::Center);
            break;
        case kIdAlignRight:
            SetAlign(core::TextAlign::Right);
            break;
        case kIdBold:
            OnBoldClicked();
            break;
        case kIdWeight:
            OnWeightListEvent(code);
            break;
        case kIdItalic:
        case kIdUnderline: {
            const bool enable = SendMessageW(control, BM_GETCHECK, 0, 0) != BST_CHECKED;
            ChangeStyles([id, enable](core::PhotoStyle& style) {
                if (id == kIdItalic) {
                    style.font.italic = enable;
                } else {
                    style.font.underline = enable;
                }
            });
            RefreshControls();
            break;
        }
        case kIdFont:
            if (code == CBN_SELCHANGE) {
                OnFontPicked();
            }
            break;
        case kIdTextColor:
            OpenChooser(ColorSlot::Text);
            break;
        case kIdFrameColor:
            OpenChooser(ColorSlot::Frame);
            break;
        case kIdShadowColor:
            OpenChooser(ColorSlot::Shadow);
            break;
        default:
            break;
    }
}

void PropertiesWindow::OnTrackbarChanged(HWND trackbar) {
    const int position = static_cast<int>(SendMessageW(trackbar, TBM_GETPOS, 0, 0));
    // The number first: applying the style may take a while.
    if (trackbar == fontSize_) {
        SetNumber(ColorSlot::Text, position);
        ChangeStyles([position](core::PhotoStyle& style) { style.font.size = position; });
    } else if (trackbar == frameSize_) {
        SetNumber(ColorSlot::Frame, position);
        ChangeStyles([position](core::PhotoStyle& style) { style.frameWidth = position; });
    } else if (trackbar == shadowSize_) {
        SetNumber(ColorSlot::Shadow, position);
        ChangeStyles([position](core::PhotoStyle& style) { style.shadowWidth = position; });
    }
    if (forDefaultStyle()) {
        // The sample follows a dragged slider, as a photo on the desktop does.
        UpdateWindow(hwnd());
    }
}

void PropertiesWindow::DrawFontItem(const DRAWITEMSTRUCT& item) {
    // Each font is shown in its own typeface: a line of the list in the plain
    // text of its family, and the field in the weight that the photos have.
    // Without a chosen font the name is empty and the typeface does not
    // matter. The names are written letter after letter: a page of the open
    // list is in thirty fonts, and Windows takes long to shape text in a font
    // that is new to the program.
    const core::FontWeight* shown = nullptr;
    const std::size_t family = item.itemData;
    if (item.itemID != static_cast<UINT>(-1) && family < fonts_.families().size()) {
        const core::FontFamily& design = fonts_.families()[family];
        const bool inField = (item.itemState & ODS_COMBOBOXEDIT) != 0;
        const bool ofPhotos =
            inField && shownFonts_.family == family && shownFonts_.weight.has_value();
        shown = &design.weights[ofPhotos ? *shownFonts_.weight : design.regular];
    }
    const win::UniqueFont sample = CreateSampleFont(shown);
    DrawComboBoxItem(item, sample.get(), Px(kFontTextInset), ItemText::Plain);
}

// A weight is named in itself: the family of the photos in that weight.
void PropertiesWindow::DrawWeightItem(const DRAWITEMSTRUCT& item) {
    const core::FontFamily* family = WeightFamily();
    if ((item.itemState & ODS_COMBOBOXEDIT) || !family || item.itemID >= family->weights.size()) {
        return;  // the field of this list is never seen
    }
    const win::UniqueFont sample = CreateSampleFont(&family->weights[item.itemID]);
    DrawComboBoxItem(item, sample.get(), Px(kFontTextInset), ItemText::Plain);
}

void PropertiesWindow::OnDrawItem(const DRAWITEMSTRUCT& item) {
    if (item.hwndItem == fontCombo_) {
        DrawFontItem(item);
        return;
    }
    if (item.hwndItem == weightCombo_) {
        DrawWeightItem(item);
        return;
    }
    for (size_t slot = 0; slot < swatches_.size(); ++slot) {
        if (item.hwndItem == swatches_[slot]) {
            DrawColorSwatch(item, swatchColors_[slot], dpi());
            return;
        }
        if (item.hwndItem == numbers_[slot]) {
            DrawNumber(item);
            return;
        }
    }
}

LRESULT PropertiesWindow::OnCustomDraw(const NMCUSTOMDRAW& draw) {
    const HWND control = draw.hdr.hwndFrom;
    static constexpr ToolIcon kAlignIcons[] = {ToolIcon::AlignLeft, ToolIcon::AlignCenter,
                                               ToolIcon::AlignRight};
    static constexpr ToolIcon kStyleIcons[] = {ToolIcon::Bold, ToolIcon::Italic,
                                               ToolIcon::Underline};
    for (size_t i = 0; i < alignButtons_.size(); ++i) {
        if (control == alignButtons_[i]) {
            return DrawSegmentButton(draw, kAlignIcons[i], PlaceOf(i), palette());
        }
    }
    if (control == styleButtons_.front()) {
        // The bold button shows an arrow only when it has weights to open.
        // Without one the letter stands in the middle: the button keeps its
        // width, so its neighbors stay in place as the font changes.
        const bool open = SendMessageW(weightCombo_, CB_GETDROPPEDSTATE, 0, 0) != 0;
        return DrawSegmentButton(draw, ToolIcon::Bold, SegmentPlace::First, palette(),
                                 WeightFamily() ? SegmentArrow::Shown : SegmentArrow::None, open);
    }
    for (size_t i = 1; i < styleButtons_.size(); ++i) {
        if (control == styleButtons_[i]) {
            return DrawSegmentButton(draw, kStyleIcons[i], PlaceOf(i), palette());
        }
    }
    return DialogWindow::OnCustomDraw(draw);
}

void PropertiesWindow::OnPaintBackground(HDC dc, const RECT& client) {
    DrawBottomBar(dc, client, Px(kBarTop));
}

RECT PropertiesWindow::SampleArea() const {
    const int left = RowsWidth();
    return {Px(left), Px(kCaptionCard), Px(left + kSampleWidth), Px(kCaptionCard + kSampleHeight)};
}

void PropertiesWindow::InvalidateSample() const {
    if (forDefaultStyle() && hwnd()) {
        const RECT area = SampleArea();
        InvalidateRect(hwnd(), &area, FALSE);
    }
}

int PropertiesWindow::SamplePictureSide() const {
    return Px(static_cast<int>(kSampleSide));
}

void PropertiesWindow::SetSamplePicture(core::PixelBuffer pixels) {
    if (pixels.empty()) {
        return;  // it could not be read, and the drawing stays
    }
    const int width = pixels.width;
    const int height = pixels.height;
    samplePicture_ = std::make_unique<render::Picture>(std::move(pixels), width, height);
    sampleStyle_.reset();
    InvalidateSample();
}

// The photo as the desktop would show it, straight, in the middle of its card.
void PropertiesWindow::RenderSample(const core::PhotoStyle& style) {
    if (!samplePicture_) {
        samplePicture_ = std::make_unique<render::Picture>(
            render::DrawSamplePicture(kSamplePictureSide), kSamplePictureSide, kSamplePictureSide);
    }
    const RECT area = SampleArea();
    core::PhotoPlacement placement;
    placement.centerX = (area.left + area.right) / 2.0;
    placement.centerY = (area.top + area.bottom) / 2.0;
    placement.sideLength = kSampleSide;
    sampleLayout_ = core::ComputePhotoLayout(placement, style, samplePicture_->aspect(),
                                             static_cast<float>(dpi()) / USER_DEFAULT_SCREEN_DPI);
    if (!sampleLayer_.Resize(sampleLayout_.width, sampleLayout_.height)) {
        sampleLayer_.Release();
        return;
    }
    render::RenderPhoto(sampleLayer_, sampleLayout_, style, *samplePicture_->bitmap(), 0,
                        std::nullopt);
}

void PropertiesWindow::OnPaintContent(HDC dc) {
    if (!forDefaultStyle()) {
        return;
    }
    std::optional<core::PhotoStyle> style = delegate_.StyleOf(lead_);
    if (!style) {
        return;
    }
    // The style has no caption, and the sample needs one to show the font.
    style->text = strings::kSampleCaption.str();
    if (sampleStyle_ != style || sampleDpi_ != dpi()) {
        RenderSample(*style);
        sampleStyle_ = std::move(style);
        sampleDpi_ = dpi();
    }
    if (!sampleLayer_.dc()) {
        return;
    }
    const BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    GdiAlphaBlend(dc, sampleLayout_.originX, sampleLayout_.originY, sampleLayer_.width(),
                  sampleLayer_.height(), sampleLayer_.dc(), 0, 0, sampleLayer_.width(),
                  sampleLayer_.height(), blend);
}

core::Color& PropertiesWindow::ColorField(core::PhotoStyle& style, ColorSlot slot) {
    switch (slot) {
        case ColorSlot::Text:
            return style.textColor;
        case ColorSlot::Frame:
            return style.background;
        case ColorSlot::Shadow:
            return style.shadow;
    }
    return style.shadow;
}

void PropertiesWindow::OpenChooser(ColorSlot slot) {
    ChooserSlot& entry = choosers_[SlotIndex(slot)];
    if (entry.chooser) {
        entry.chooser->BringToForeground();
        return;
    }
    const auto leadStyle = delegate_.StyleOf(lead_);
    if (!leadStyle) {
        return;
    }
    entry.colorsBefore.clear();
    for (const core::PhotoId id : ids_) {
        if (auto style = delegate_.StyleOf(id)) {
            entry.colorsBefore[id] = ColorField(*style, slot);
        }
    }
    core::PhotoStyle lead = *leadStyle;
    auto chooser = std::make_unique<ColorChooser>(
        ColorField(lead, slot), delegate_.RecentColors(),
        [this, slot](std::optional<core::Color> color) { OnChooserPreview(slot, color); },
        [this, slot](std::optional<core::Color> color) { OnChooserResult(slot, color); });
    chooser->SetActivationHandler([this] { delegate_.OnEditorActivationChanged(); });
    chooser->SetClosedHandler([this] { delegate_.OnEditorClosed(); });

    static constexpr strings::Text kTitles[] = {
        strings::kCaptionColorTitle, strings::kFrameColorTitle, strings::kShadowColorTitle};
    RECT bounds{};
    GetWindowRect(hwnd(), &bounds);
    entry.chooser = std::move(chooser);
    if (!entry.chooser->Open(kTitles[SlotIndex(slot)], bounds)) {
        entry.chooser.reset();
    }
}

void PropertiesWindow::SetAllColors(ColorSlot slot, core::Color color) {
    for (const core::PhotoId id : ids_) {
        if (auto style = delegate_.StyleOf(id)) {
            ColorField(*style, slot) = color;
            delegate_.ApplyStyle(id, *style);
        }
    }
}

void PropertiesWindow::RestoreColors(ColorSlot slot) {
    for (const auto& [id, color] : choosers_[SlotIndex(slot)].colorsBefore) {
        if (auto style = delegate_.StyleOf(id)) {
            ColorField(*style, slot) = color;
            delegate_.ApplyStyle(id, *style);
        }
    }
}

void PropertiesWindow::OnChooserPreview(ColorSlot slot, std::optional<core::Color> color) {
    if (color) {
        SetAllColors(slot, *color);
    } else {
        RestoreColors(slot);
    }
    InvalidateSample();
    delegate_.OnStylesChanged(*this);
}

void PropertiesWindow::OnChooserResult(ColorSlot slot, std::optional<core::Color> color) {
    if (color) {
        SetAllColors(slot, *color);
        delegate_.OnColorChosen(*color);
    } else {
        RestoreColors(slot);
    }
    ChooserSlot& entry = choosers_[SlotIndex(slot)];
    // The chooser is still running this call, so it is destroyed later.
    closedChoosers_.push_back(std::move(entry.chooser));
    entry.colorsBefore.clear();
    RefreshControls();
    delegate_.OnStylesChanged(*this);
}

void PropertiesWindow::CloseChoosers() {
    for (ChooserSlot& slot : choosers_) {
        if (slot.chooser) {
            slot.chooser->Cancel();
        }
    }
}

void PropertiesWindow::DestroyClosedChoosers() {
    closedChoosers_.clear();
}

void PropertiesWindow::Accept() {
    CloseChoosers();
    delegate_.OnStylesCommitted();
    Close();
}

void PropertiesWindow::Cancel() {
    if (closed()) {
        return;
    }
    CloseChoosers();
    for (const auto& [id, style] : originalStyles_) {
        delegate_.ApplyStyle(id, style);
    }
    delegate_.OnStylesChanged(*this);
    Close();
}

void PropertiesWindow::OnCloseRequested() {
    Cancel();
}

}  // namespace polarpins::ui
