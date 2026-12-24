// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/color_chooser.hpp"

#include <windowsx.h>

#include <algorithm>

#include "core/color_field.hpp"
#include "core/recent_colors.hpp"
#include "render/gdiplus.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/hover.hpp"
#include "win/touch.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

enum : int {
    kIdHex = 100,
    kIdRed,
    kIdGreen,
    kIdBlue,
    kIdPreview,
    kIdQuick,  // the first of the quick colors, the others follow
};

constexpr DWORD kStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU;

// Logical pixels, from top to bottom: the field, the bar of hues, the color
// in its fields with their names below, the quick colors, the buttons.
//
// The texts of the last row are as long as their translations, so the window
// is as wide as they need, see LayoutControls, and this wide at least.
constexpr int kMargin = 12;
constexpr int kContentWidth = 244;

constexpr int kFieldHeight = 140;
constexpr int kFieldRadius = 6;
constexpr int kMarkSize = 14;
constexpr int kMarkRing = 2;

constexpr int kHueTop = kMargin + kFieldHeight + 14;
constexpr int kHueHeight = 12;
constexpr int kHueThumb = 18;

constexpr int kEditsTop = kHueTop + kHueHeight + 14;
constexpr int kEditHeight = 24;
constexpr int kEditGap = 6;
constexpr int kSwatchWidth = 44;
constexpr int kSwatchRadius = 4;
constexpr int kHexX = kMargin + kSwatchWidth + kEditGap;
constexpr int kHexWidth = 70;
constexpr int kChannelX = kHexX + kHexWidth + kEditGap;
constexpr int kChannelCount = 3;
constexpr int kNamesTop = kEditsTop + kEditHeight + 2;
constexpr int kNameHeight = 16;

// A quick color is a button with room for the focus ring around its dot.
constexpr int kQuickTop = kNamesTop + kNameHeight + 10;
constexpr int kQuickSize = 22;
constexpr int kQuickGap = 3;
constexpr int kQuickDotInset = 3;
constexpr int kQuickHotInset = 1;
constexpr int kQuickPressedInset = 5;
constexpr int kQuickCount = static_cast<int>(core::kQuickColorCount);
constexpr int kClockSize = 14;

constexpr int kBarTop = kQuickTop + kQuickSize + 12;
constexpr int kButtonsTop = kBarTop + kMargin;
constexpr int kButtonWidth = 70;  // of OK and of Cancel at least
constexpr int kButtonHeight = 25;
constexpr int kButtonGap = 8;
constexpr int kClientHeight = kButtonsTop + kButtonHeight + kMargin;

constexpr BYTE kOutlineAlpha = 64;  // the dark line around a color, as on a swatch

gp::Color ToGdi(core::Color color) {
    return {color.a, color.r, color.g, color.b};
}

gp::Color ToGdi(COLORREF color, BYTE alpha = 255) {
    return {alpha, GetRValue(color), GetGValue(color), GetBValue(color)};
}

core::Color Opaque(core::Color color) {
    color.a = 255;
    return color;
}

gp::RectF ToRectF(const core::ScreenRect& rect) {
    return {static_cast<float>(rect.left), static_cast<float>(rect.top),
            static_cast<float>(rect.width()), static_cast<float>(rect.height())};
}

// A gradient brush wraps around at its exact edge, so it is made a little
// larger than what it fills.
gp::RectF Around(gp::RectF rect) {
    rect.Inflate(1, 1);
    return rect;
}

}  // namespace

ColorChooser::ColorChooser(core::Color color, const std::vector<core::Color>& recent,
                           PreviewHandler onPreview, ResultHandler onResult)
    : original_(color),
      color_(color),
      hsv_(core::ToHsv(color)),
      quick_(core::QuickColors(recent)),
      onPreview_(std::move(onPreview)),
      onResult_(std::move(onResult)) {}

// The controls are created in the order in which Tab visits them, and a name
// before its field, where screen readers look for it. Those that stand by the
// right edge of the window get their places from LayoutControls.
bool ColorChooser::Open(const std::wstring& title, const RECT& parentBounds) {
    const POINT anchor{(parentBounds.left + parentBounds.right) / 2,
                       (parentBounds.top + parentBounds.bottom) / 2};
    if (!CreateFrame(title, kStyle, anchor)) {
        return false;
    }
    MarkMuted(AddLabel(L"Hex", {kHexX, kNamesTop, kHexWidth, kNameHeight}, SS_CENTER));
    const HWND hex =
        AddEdit(kIdHex, {kHexX, kEditsTop, kHexWidth, kEditHeight}, ES_UPPERCASE | ES_CENTER);
    SendMessageW(hex, EM_SETLIMITTEXT, 7, 0);
    const wchar_t* const channels[kChannelCount] = {L"R", L"G", L"B"};
    for (int i = 0; i < kChannelCount; ++i) {
        channelLabels_[i] =
            AddLabel(channels[i], {kChannelX, kNamesTop, kHexWidth, kNameHeight}, SS_CENTER);
        MarkMuted(channelLabels_[i]);
        const HWND field = AddEdit(kIdRed + i, {kChannelX, kEditsTop, kHexWidth, kEditHeight},
                                   ES_NUMBER | ES_CENTER);
        SendMessageW(field, EM_SETLIMITTEXT, 3, 0);
    }

    // The quick colors are one stop for Tab, and the arrows go through them.
    for (int i = 0; i < static_cast<int>(quick_.size()); ++i) {
        const std::wstring name = core::ColorToHex(quick_[i]);
        const HWND button = AddControl(WC_BUTTONW, name.c_str(),
                                       BS_OWNERDRAW | (i == 0 ? WS_TABSTOP | WS_GROUP : 0),
                                       kIdQuick + i, {0, kQuickTop, kQuickSize, kQuickSize});
        TrackHover(button);
        AddTooltip(button, name);
        quickButtons_.push_back(button);
    }

    const LogicalRect button{0, kButtonsTop, kButtonWidth, kButtonHeight};
    previewBox_ =
        AddCheckBox(kIdPreview, strings::kPreview, {0, kButtonsTop, kButtonWidth, kCheckBoxHeight});
    // Ends the group of the quick colors.
    SetWindowLongPtrW(previewBox_, GWL_STYLE, GetWindowLongPtrW(previewBox_, GWL_STYLE) | WS_GROUP);
    okButton_ = AddButton(IDOK, strings::kOk, button, true);
    cancelButton_ = AddButton(IDCANCEL, strings::kCancel, button);
    MarkOnBar(previewBox_);
    MarkOnBar(okButton_);
    MarkOnBar(cancelButton_);
    SetInitialFocus(okButton_);

    ShowFields(Source::Pick);
    UpdateQuickMark();
    LayoutControls();
    ShowCentered({parentBounds.left, parentBounds.top, parentBounds.right, parentBounds.bottom});
    return true;
}

int ColorChooser::ContentRight() const {
    return kMargin + contentWidth_;
}

int ColorChooser::ClientWidth() const {
    return ContentRight() + kMargin;
}

// The check box and the two buttons of the last row are as wide as their texts
// in the language, and the window is as wide as the three need. The field, the
// bar and the rows between them and the buttons reach as far as the window.
void ColorChooser::LayoutControls() {
    buttonWidth_ = ButtonWidth({strings::kOk, strings::kCancel}, kButtonWidth);
    // The box of the check box, not the room before it, stands at the margin.
    const int previewX = kMargin - kCheckBoxPadding;
    const int previewWidth = CheckBoxWidth(TextWidth(strings::kPreview));
    contentWidth_ = std::max(kContentWidth,
                             previewX + previewWidth + (kButtonGap + buttonWidth_) * 2 - kMargin);
    const int right = ContentRight();

    const int channelWidth = (right - kChannelX - kEditGap * (kChannelCount - 1)) / kChannelCount;
    for (int i = 0; i < kChannelCount; ++i) {
        const int x = kChannelX + (channelWidth + kEditGap) * i;
        MoveControl(channelLabels_[i], {x, kNamesTop, channelWidth, kNameHeight});
        MoveControl(GetDlgItem(hwnd(), kIdRed + i), {x, kEditsTop, channelWidth, kEditHeight});
    }
    const int quickX = right - kQuickSize * kQuickCount - kQuickGap * (kQuickCount - 1);
    for (int i = 0; i < static_cast<int>(quickButtons_.size()); ++i) {
        MoveControl(quickButtons_[i],
                    {quickX + (kQuickSize + kQuickGap) * i, kQuickTop, kQuickSize, kQuickSize});
    }
    const int cancelX = right - buttonWidth_;
    const int okX = cancelX - kButtonGap - buttonWidth_;
    MoveControl(previewBox_, {previewX, kButtonsTop + (kButtonHeight - kCheckBoxHeight) / 2,
                              okX - kButtonGap - previewX, kCheckBoxHeight});
    MoveControl(okButton_, {okX, kButtonsTop, buttonWidth_, kButtonHeight});
    MoveControl(cancelButton_, {cancelX, kButtonsTop, buttonWidth_, kButtonHeight});

    SetClientSize(ClientWidth(), kClientHeight);
    // Controls that have changed places have drawn over each other on the way.
    RedrawWindow(hwnd(), nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

// A text is not as many times wider at another scale as the scale is larger,
// so the texts are measured again.
void ColorChooser::OnDpiApplied() {
    if (okButton_) {
        LayoutControls();
    }
}

void ColorChooser::OnLanguageChanged() {
    LayoutControls();
}

core::ScreenRect ColorChooser::FieldRect() const {
    return {Px(kMargin), Px(kMargin), Px(ContentRight()), Px(kMargin + kFieldHeight)};
}

core::ScreenRect ColorChooser::HueRect() const {
    return {Px(kMargin), Px(kHueTop), Px(ContentRight()), Px(kHueTop + kHueHeight)};
}

RECT ColorChooser::HueThumbRect() const {
    const core::ScreenRect bar = HueRect();
    const int size = Px(kHueThumb);
    const int left = core::XOfHue(bar, hsv_.hue) - size / 2;
    const int top = (bar.top + bar.bottom) / 2 - size / 2;
    return {left, top, left + size, top + size};
}

RECT ColorChooser::SwatchRect() const {
    return {Px(kMargin), Px(kEditsTop), Px(kMargin + kSwatchWidth), Px(kEditsTop + kEditHeight)};
}

int ColorChooser::ReadField(int id) const {
    wchar_t text[8]{};
    GetDlgItemTextW(hwnd(), id, text, 8);
    return core::ParseClampedInt(text, 0, 255);
}

void ColorChooser::WriteText(int id, const std::wstring& text) {
    wchar_t current[16]{};
    GetDlgItemTextW(hwnd(), id, current, 16);
    if (text != current) {
        SetDlgItemTextW(hwnd(), id, text.c_str());
    }
}

void ColorChooser::ShowFields(Source source) {
    updatingFields_ = true;
    if (source != Source::Channels) {
        WriteText(kIdRed, std::to_wstring(color_.r));
        WriteText(kIdGreen, std::to_wstring(color_.g));
        WriteText(kIdBlue, std::to_wstring(color_.b));
    }
    if (source != Source::Hex) {
        WriteText(kIdHex, core::ColorToHex(color_));
    }
    updatingFields_ = false;
}

void ColorChooser::UpdateQuickMark() {
    const auto found = std::ranges::find(quick_, Opaque(color_));
    const int marked = found == quick_.end() ? -1 : static_cast<int>(found - quick_.begin());
    if (marked == markedQuick_) {
        return;
    }
    for (const int index : {markedQuick_, marked}) {
        if (index >= 0 && index < static_cast<int>(quickButtons_.size())) {
            InvalidateRect(quickButtons_[index], nullptr, FALSE);
        }
    }
    markedQuick_ = marked;
}

// A color given exactly: typed, or picked among the quick ones.
void ColorChooser::SetColor(core::Color color, Source source) {
    color_ = {original_.a, color.r, color.g, color.b};
    hsv_ = core::ToHsv(color_);
    ApplyChange(source);
}

// Everything is on the screen in its new state before the photos, which may
// take a while to render again, are told.
void ColorChooser::ApplyChange(Source source) {
    exact_ = source != Source::Pointer;
    ShowFields(source);
    UpdateQuickMark();
    InvalidatePanel();
    RedrawWindow(hwnd(), nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
    NotifyPreview();
}

void ColorChooser::InvalidatePanel() {
    const RECT panel{0, 0, Px(ClientWidth()), Px(kBarTop)};
    InvalidateRect(hwnd(), &panel, FALSE);
}

void ColorChooser::NotifyPreview() {
    if (SendMessageW(previewBox_, BM_GETCHECK, 0, 0) == BST_CHECKED && lastPreview_ != color_) {
        lastPreview_ = color_;
        onPreview_(color_);
    }
}

void ColorChooser::Finish(std::optional<core::Color> result) {
    if (finished_) {
        return;
    }
    finished_ = true;
    if (result && !exact_ && hsv_ == core::ToHsv(original_)) {
        // The field and the bar are coarser than RGB: a color that they leave
        // where it was must not drift.
        result = original_;
    }
    onResult_(result);
    Close();
}

void ColorChooser::Cancel() {
    Finish(std::nullopt);
}

void ColorChooser::OnCloseRequested() {
    Cancel();
}

void ColorChooser::OnCommand(int id, int code, HWND) {
    if (id >= kIdQuick && id < kIdQuick + static_cast<int>(quick_.size())) {
        if (code == BN_CLICKED) {
            SetColor(quick_[id - kIdQuick], Source::Pick);
        }
        return;
    }
    switch (id) {
        case IDOK:
            Finish(color_);
            break;
        case IDCANCEL:
            Cancel();
            break;
        case kIdPreview:
            if (code == BN_CLICKED) {
                if (SendMessageW(previewBox_, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                    lastPreview_ = color_;
                    onPreview_(color_);
                } else {
                    lastPreview_.reset();
                    onPreview_(std::nullopt);
                }
            }
            break;
        case kIdRed:
        case kIdGreen:
        case kIdBlue:
            if (code == EN_CHANGE && !updatingFields_) {
                SetColor({255, static_cast<std::uint8_t>(ReadField(kIdRed)),
                          static_cast<std::uint8_t>(ReadField(kIdGreen)),
                          static_cast<std::uint8_t>(ReadField(kIdBlue))},
                         Source::Channels);
            } else if (code == EN_KILLFOCUS) {
                ShowFields(Source::Pick);
            }
            break;
        case kIdHex:
            if (code == EN_CHANGE && !updatingFields_) {
                // An unfinished code changes nothing yet.
                wchar_t text[16]{};
                GetDlgItemTextW(hwnd(), kIdHex, text, 16);
                if (const auto typed = core::ParseHexColor(text)) {
                    SetColor(*typed, Source::Hex);
                }
            } else if (code == EN_KILLFOCUS) {
                ShowFields(Source::Pick);
            }
            break;
        default:
            break;
    }
}

void ColorChooser::DrawQuickColor(const DRAWITEMSTRUCT& item, size_t index) {
    chrome::PaintOffScreen(item.hDC, item.rcItem, [this, &item, index](HDC dc, const RECT& rect) {
        const auto back = reinterpret_cast<HBRUSH>(
            SendMessageW(hwnd(), WM_CTLCOLORBTN, reinterpret_cast<WPARAM>(dc),
                         reinterpret_cast<LPARAM>(item.hwndItem)));
        FillRect(dc, &rect, back);

        // Like the thumb of a slider, the dot grows under the pointer and
        // shrinks when pressed.
        const bool pressed = (item.itemState & ODS_SELECTED) != 0;
        const int inset = Px(pressed                    ? kQuickPressedInset
                             : IsHovered(item.hwndItem) ? kQuickHotInset
                                                        : kQuickDotInset);
        RECT dot = rect;
        InflateRect(&dot, -inset, -inset);
        chrome::Paint paint;
        paint.fill = ToColorRef(quick_[index]);
        paint.fillAlpha = 255;
        paint.border = palette().highContrast ? palette().text : RGB(0, 0, 0);
        paint.borderAlpha = palette().highContrast ? BYTE{255} : kOutlineAlpha;
        paint.borderWidth = chrome::HairlineWidth(dpi());
        chrome::DrawEllipse(dc, dot, paint);

        const int radius = (rect.right - rect.left) / 2;
        if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT)) {
            chrome::DrawFocusRing(dc, rect, radius, palette(), dpi());
        } else if (static_cast<int>(index) == markedQuick_) {
            // The color that is chosen now.
            chrome::Paint ring;
            ring.border = palette().control;
            ring.borderAlpha = 255;
            ring.borderWidth = Px(kMarkRing);
            chrome::DrawEllipse(dc, rect, ring);
        }
    });
}

void ColorChooser::OnDrawItem(const DRAWITEMSTRUCT& item) {
    const auto found = std::ranges::find(quickButtons_, item.hwndItem);
    if (found != quickButtons_.end()) {
        DrawQuickColor(item, static_cast<size_t>(found - quickButtons_.begin()));
    }
}

void ColorChooser::OnPaintBackground(HDC dc, const RECT& client) {
    DrawBottomBar(dc, client, Px(kBarTop));
}

void ColorChooser::OnPaintContent(HDC dc) {
    const float line = static_cast<float>(chrome::HairlineWidth(dpi()));
    const gp::Color outline =
        palette().highContrast ? ToGdi(palette().text) : gp::Color(kOutlineAlpha, 0, 0, 0);
    {
        gp::Graphics graphics(dc);
        graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);

        // Saturation and value of the chosen hue.
        const core::ScreenRect fieldRect = FieldRect();
        const gp::RectF field = ToRectF(fieldRect);
        gp::GraphicsPath fieldShape;
        chrome::AddRoundedRect(fieldShape, field.X, field.Y, field.Width, field.Height,
                               static_cast<float>(Px(kFieldRadius)));
        const gp::LinearGradientBrush saturation(
            Around(field), gp::Color(255, 255, 255, 255),
            ToGdi(core::FromHsv({hsv_.hue, core::kMaxSaturation, core::kMaxValue})),
            gp::LinearGradientModeHorizontal);
        graphics.FillPath(&saturation, &fieldShape);
        const gp::LinearGradientBrush value(Around(field), gp::Color(0, 0, 0, 0),
                                            gp::Color(255, 0, 0, 0),
                                            gp::LinearGradientModeVertical);
        graphics.FillPath(&value, &fieldShape);

        // The mark: a white ring, with a dark line around it for the light
        // corner of the field.
        const core::ScreenPoint at =
            core::PointOfSaturationValue(fieldRect, hsv_.saturation, hsv_.value);
        const float size = static_cast<float>(Px(kMarkSize));
        const float ring = static_cast<float>(Px(kMarkRing));
        gp::RectF mark(static_cast<float>(at.x) - size / 2, static_cast<float>(at.y) - size / 2,
                       size, size);
        const gp::SolidBrush chosen(ToGdi(Opaque(color_)));
        graphics.FillEllipse(&chosen, mark);
        mark.Inflate(-line / 2, -line / 2);
        const gp::Pen darkPen(gp::Color(140, 0, 0, 0), line);
        graphics.DrawEllipse(&darkPen, mark);
        mark.Inflate(-(line + ring) / 2, -(line + ring) / 2);
        const gp::Pen whitePen(gp::Color(255, 255, 255, 255), ring);
        graphics.DrawEllipse(&whitePen, mark);

        // All the hues.
        const gp::RectF bar = ToRectF(HueRect());
        gp::GraphicsPath barShape;
        chrome::AddRoundedRect(barShape, bar.X, bar.Y, bar.Width, bar.Height, bar.Height / 2);
        constexpr int kStops = 7;
        gp::Color hueColors[kStops];
        gp::REAL huePositions[kStops];
        for (int i = 0; i < kStops; ++i) {
            hueColors[i] = ToGdi(core::FromHsv({60 * i, core::kMaxSaturation, core::kMaxValue}));
            huePositions[i] = static_cast<gp::REAL>(i) / (kStops - 1);
        }
        gp::LinearGradientBrush hues(Around(bar), gp::Color(255, 0, 0, 0),
                                     gp::Color(255, 255, 255, 255),
                                     gp::LinearGradientModeHorizontal);
        hues.SetInterpolationColors(hueColors, huePositions, kStops);
        graphics.FillPath(&hues, &barShape);

        // The color as it was, and beside it as it is now.
        const RECT swatchRect = SwatchRect();
        const gp::RectF swatch(static_cast<float>(swatchRect.left),
                               static_cast<float>(swatchRect.top),
                               static_cast<float>(swatchRect.right - swatchRect.left),
                               static_cast<float>(swatchRect.bottom - swatchRect.top));
        const float swatchRadius = static_cast<float>(Px(kSwatchRadius));
        gp::GraphicsPath swatchShape;
        chrome::AddRoundedRect(swatchShape, swatch.X, swatch.Y, swatch.Width, swatch.Height,
                               swatchRadius);
        graphics.FillPath(&chosen, &swatchShape);
        const gp::SolidBrush before(ToGdi(Opaque(original_)));
        graphics.SetClip(gp::RectF(swatch.X, swatch.Y, swatch.Width / 2, swatch.Height));
        graphics.FillPath(&before, &swatchShape);
        graphics.ResetClip();
        gp::GraphicsPath swatchEdge;
        chrome::AddRoundedRect(swatchEdge, swatch.X + line / 2, swatch.Y + line / 2,
                               swatch.Width - line, swatch.Height - line, swatchRadius - line / 2);
        const gp::Pen edgePen(outline, line);
        graphics.DrawPath(&edgePen, &swatchEdge);

        // A clock before the quick colors: the latest come first.
        const float scale = static_cast<float>(dpi()) / USER_DEFAULT_SCREEN_DPI;
        const float clock = static_cast<float>(Px(kClockSize));
        const float centerX = static_cast<float>(Px(kMargin + kSwatchWidth / 2));
        const float centerY = static_cast<float>(Px(kQuickTop + kQuickSize / 2));
        gp::Pen clockPen(ToGdi(palette().mutedText), 1.25f * scale);
        clockPen.SetStartCap(gp::LineCapRound);
        clockPen.SetEndCap(gp::LineCapRound);
        graphics.DrawEllipse(&clockPen, centerX - clock / 2, centerY - clock / 2, clock, clock);
        graphics.DrawLine(&clockPen, centerX, centerY, centerX, centerY - clock * 0.28f);
        graphics.DrawLine(&clockPen, centerX, centerY, centerX + clock * 0.2f,
                          centerY + clock * 0.12f);
    }

    // The thumb of a slider, with the hue for its dot.
    const int dot = drag_ == DragTarget::Hue ? chrome::kSliderDotPressed
                    : hueHot_                ? chrome::kSliderDotHot
                                             : chrome::kSliderDot;
    chrome::DrawSliderThumb(
        dc, HueThumbRect(), Px(dot),
        ToColorRef(core::FromHsv({hsv_.hue, core::kMaxSaturation, core::kMaxValue})), palette(),
        chrome::HairlineWidth(dpi()));
}

void ColorChooser::UpdateFromMouse(int x, int y) {
    const core::Hsv before = hsv_;
    if (drag_ == DragTarget::SaturationValue) {
        const core::SaturationValue chosen = core::SaturationValueAt(FieldRect(), {x, y});
        hsv_.saturation = chosen.saturation;
        hsv_.value = chosen.value;
    } else if (drag_ == DragTarget::Hue) {
        hsv_.hue = core::HueAt(HueRect(), x);
    }
    if (hsv_ == before) {
        return;
    }
    color_ = core::FromHsv(hsv_, original_.a);
    ApplyChange(Source::Pointer);
}

void ColorChooser::SetHueHot(bool hot) {
    if (hueHot_ != hot) {
        hueHot_ = hot;
        InvalidatePanel();
    }
}

LRESULT ColorChooser::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_LBUTTONDOWN: {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            const core::ScreenRect field = FieldRect();
            const core::ScreenRect bar = HueRect();
            // A press beside the field or the bar, where their marks may reach,
            // counts as one on the nearest point of them. The bar is thin, so
            // this is what makes its thumb easy to take.
            const int markReach = Px(kMarkSize) / 2;
            const int thumbReach = Px(kHueThumb) / 2;
            const int barReach = (Px(kHueThumb) - bar.height()) / 2;
            const RECT fieldArea{field.left - markReach, field.top - markReach,
                                 field.right + markReach, field.bottom + markReach};
            const RECT barArea{bar.left - thumbReach, bar.top - barReach, bar.right + thumbReach,
                               bar.bottom + barReach};
            RECT wasArea = SwatchRect();
            wasArea.right = (wasArea.left + wasArea.right) / 2;
            if (PtInRect(&fieldArea, point)) {
                drag_ = DragTarget::SaturationValue;
            } else if (PtInRect(&barArea, point)) {
                drag_ = DragTarget::Hue;
            } else if (PtInRect(&wasArea, point)) {
                SetColor(original_, Source::Pick);  // back to the color as it was
            }
            if (drag_ != DragTarget::None) {
                SetCapture(hwnd());
                InvalidatePanel();
                UpdateFromMouse(point.x, point.y);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (drag_ != DragTarget::None) {
                UpdateFromMouse(point.x, point.y);
                return 0;
            }
            const RECT thumb = HueThumbRect();
            // A finger is no pointer over the thumb: see core::FingerTrace.
            SetHueHot(!win::MouseIsAFinger(hwnd(), message, lParam) &&
                      PtInRect(&thumb, point) != FALSE);
            if (!trackingLeave_) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd(), 0};
                trackingLeave_ = TrackMouseEvent(&track) != FALSE;
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            trackingLeave_ = false;
            SetHueHot(false);
            return 0;
        case WM_LBUTTONUP:
            if (drag_ != DragTarget::None) {
                ReleaseCapture();
            }
            return 0;
        case WM_CAPTURECHANGED:
            if (drag_ != DragTarget::None) {
                drag_ = DragTarget::None;
                InvalidatePanel();
            }
            return 0;
        default:
            return DialogWindow::OnMessage(message, wParam, lParam);
    }
}

}  // namespace polarpins::ui
