// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/confirm_delete_window.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <optional>

#include "render/gdiplus.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/chrome.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr int kIdDontAsk = 200;
constexpr UINT_PTR kIconTimer = 1;
constexpr UINT kIconIntervalMs = 1500;

// Logical pixels.
constexpr int kClientWidth = 360;
constexpr int kIconWidth = 56;
constexpr int kIconHeight = 64;
constexpr int kDontAskGap = 6;  // between the question and the check box

// The miniature: the picture in a white frame that is deeper below it, a
// little askew, as a photo lies on the desktop. Logical pixels of the icon.
constexpr float kPictureSide = 40;     // the longer side of the picture
constexpr float kPictureMinSide = 24;  // a narrower picture is cut to this
constexpr float kFrame = 4;
constexpr float kFrameBelow = 12;
constexpr float kTilt = -4;       // degrees
constexpr float kTiltBehind = 6;  // of the frame under it, when there are several photos

const gp::Color kFrameColor(255, 255, 255, 255);
const gp::Color kEmptyPicture(255, 232, 232, 232);  // until the picture is loaded

gp::Color ToGdi(COLORREF color) {
    return {255, GetRValue(color), GetGValue(color), GetBValue(color)};
}

}  // namespace

ConfirmDeleteWindow::ConfirmDeleteWindow(std::vector<core::PhotoId> ids, bool confirmEnabled,
                                         ConfirmDeleteDelegate& delegate)
    : MessageWindow(MessageIcon::Custom, MessageButtons::YesNo,
                    [this](bool accepted) {
                        if (accepted) {
                            delegate_.OnDeleteConfirmed(ids_);
                        }
                    }),
      ids_(std::move(ids)),
      confirmEnabled_(confirmEnabled),
      delegate_(delegate) {
    SetIconSize(kIconWidth, kIconHeight);
    SetTextFont(ControlFont::Title);
    SetWidth(kClientWidth);
}

ConfirmDeleteWindow::~ConfirmDeleteWindow() {
    if (hwnd()) {
        KillTimer(hwnd(), kIconTimer);
    }
}

std::wstring ConfirmDeleteWindow::MessageText() const {
    if (ids_.size() == 1) {
        return strings::kConfirmDeleteSingle;
    }
    return strings::Format(strings::kConfirmDeleteMulti, ids_.size());
}

bool ConfirmDeleteWindow::Ask(const core::ScreenRect* subject) {
    if (!MessageWindow::Open(strings::kConfirmDeleteTitle, MessageText(), subject)) {
        return false;
    }
    SetActivationHandler([this] { delegate_.OnEditorActivationChanged(); });
    SetTimer(hwnd(), kIconTimer, kIconIntervalMs, nullptr);
    for (const core::PhotoId id : ids_) {
        delegate_.OnThumbnailNeeded(id);
    }
    return true;
}

void ConfirmDeleteWindow::OnLanguageChanged() {
    SetWindowTextW(hwnd(), strings::kConfirmDeleteTitle);
    SetText(MessageText());
}

void ConfirmDeleteWindow::OnCreateControls() {
    dontAsk_ = AddCheckBox(kIdDontAsk, strings::kDontAskAgain, {0, 0, 10, kCheckBoxHeight});
    SendMessageW(dontAsk_, BM_SETCHECK, confirmEnabled_ ? BST_UNCHECKED : BST_CHECKED, 0);
}

int ConfirmDeleteWindow::HeightBelowText() const {
    return kDontAskGap + kCheckBoxHeight;
}

int ConfirmDeleteWindow::DontAskWidth() const {
    return CheckBoxWidth(TextWidth(strings::kDontAskAgain));
}

// The box, not the room before it, stands under the left edge of the question.
void ConfirmDeleteWindow::OnLayoutBelowText(const LogicalRect& area) {
    const int x = area.x - kCheckBoxPadding;
    MoveControl(dontAsk_, {x, area.y + kDontAskGap, std::min(DontAskWidth(), area.right() - x),
                           kCheckBoxHeight});
}

bool ConfirmDeleteWindow::HasSamePhotos(std::vector<core::PhotoId> ids) const {
    std::vector<core::PhotoId> own = ids_;
    std::ranges::sort(own);
    std::ranges::sort(ids);
    return own == ids;
}

void ConfirmDeleteWindow::SetThumbnail(core::PhotoId id, core::PixelBuffer pixels) {
    if (pixels.empty() || std::ranges::find(ids_, id) == ids_.end()) {
        return;
    }
    const int width = pixels.width;
    const int height = pixels.height;
    thumbnails_[id] = std::make_unique<render::Picture>(std::move(pixels), width, height);
    InvalidateIcon();
}

bool ConfirmDeleteWindow::RemovePhoto(core::PhotoId id) {
    if (std::erase(ids_, id) == 0) {
        return !ids_.empty();
    }
    thumbnails_.erase(id);
    if (ids_.empty()) {
        return false;
    }
    iconIndex_ %= ids_.size();
    SetText(MessageText());
    InvalidateIcon();
    return true;
}

void ConfirmDeleteWindow::OnCommand(int id, int code, HWND control) {
    if (id == kIdDontAsk) {
        if (code == BN_CLICKED) {
            delegate_.OnConfirmDeleteOptionChanged(SendMessageW(control, BM_GETCHECK, 0, 0) !=
                                                   BST_CHECKED);
        }
        return;
    }
    MessageWindow::OnCommand(id, code, control);
}

void ConfirmDeleteWindow::PaintIcon(HDC dc, const RECT& rect) {
    if (ids_.empty()) {
        return;
    }
    const auto found = thumbnails_.find(ids_[iconIndex_ % ids_.size()]);
    const render::Picture* picture = found != thumbnails_.end() ? found->second.get() : nullptr;
    gp::Bitmap* image = picture ? picture->bitmap() : nullptr;

    chrome::PaintOffScreen(dc, rect, [this, image, picture](HDC memory, const RECT& area) {
        FillRect(memory, &area, faceBrush());
        gp::Graphics graphics(memory);
        graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(gp::PixelOffsetModeHighQuality);
        graphics.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic);

        // The frame takes the shape of the picture.
        float pictureWidth = kPictureSide;
        float pictureHeight = kPictureSide;
        if (image) {
            const float aspect = picture->aspect();
            if (aspect > 1) {
                pictureHeight = std::max(kPictureSide / aspect, kPictureMinSide);
            } else {
                pictureWidth = std::max(kPictureSide * aspect, kPictureMinSide);
            }
        }
        const float scale = static_cast<float>(area.right) / kIconWidth;
        const float width = (pictureWidth + kFrame * 2) * scale;
        const float height = (pictureHeight + kFrame + kFrameBelow) * scale;
        const gp::RectF frame(-width / 2, -height / 2, width, height);
        const gp::RectF inside(frame.X + kFrame * scale, frame.Y + kFrame * scale,
                               pictureWidth * scale, pictureHeight * scale);

        const chrome::Palette& colors = palette();
        const gp::SolidBrush paper(kFrameColor);
        const gp::SolidBrush empty(kEmptyPicture);
        const gp::Pen edge(
            ToGdi(colors.highContrast ? colors.text : chrome::Mix(colors.base, colors.text, 44)),
            static_cast<float>(chrome::HairlineWidth(dpi())));

        // The picture is first brought to its size in the frame, losing what
        // does not fit, and then fills its place there as a texture: the
        // edges of an image drawn askew come out ragged, those of a filled
        // shape smooth.
        std::optional<gp::Bitmap> straight;
        std::optional<gp::TextureBrush> texture;
        if (image) {
            const float imageWidth = static_cast<float>(image->GetWidth());
            const float imageHeight = static_cast<float>(image->GetHeight());
            const float fill = std::max(inside.Width / imageWidth, inside.Height / imageHeight);
            const float sourceWidth = inside.Width / fill;
            const float sourceHeight = inside.Height / fill;
            const gp::RectF whole(0, 0, std::ceil(inside.Width), std::ceil(inside.Height));
            straight.emplace(static_cast<INT>(whole.Width), static_cast<INT>(whole.Height),
                             PixelFormat32bppPARGB);
            {
                gp::Graphics resized(&*straight);
                resized.SetPixelOffsetMode(gp::PixelOffsetModeHighQuality);
                resized.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic);
                gp::ImageAttributes attributes;
                attributes.SetWrapMode(gp::WrapModeTileFlipXY);  // no fringe along the edges
                resized.DrawImage(image, whole, (imageWidth - sourceWidth) / 2,
                                  (imageHeight - sourceHeight) / 2, sourceWidth, sourceHeight,
                                  gp::UnitPixel, &attributes);
            }
            texture.emplace(&*straight, gp::WrapModeClamp);
            texture->TranslateTransform(inside.X, inside.Y);
        }

        const auto drawPhoto = [&](float angle, bool withPicture) {
            graphics.ResetTransform();
            graphics.TranslateTransform(static_cast<float>(area.right) / 2,
                                        static_cast<float>(area.bottom) / 2);
            graphics.RotateTransform(angle);
            graphics.FillRectangle(&paper, frame);
            graphics.DrawRectangle(&edge, frame);
            if (withPicture && texture) {
                graphics.FillRectangle(&*texture, inside);
            } else {
                graphics.FillRectangle(&empty, inside);
            }
        };
        if (ids_.size() > 1) {
            drawPhoto(kTiltBehind, false);
        }
        drawPhoto(kTilt, true);
    });
}

LRESULT ConfirmDeleteWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_TIMER && wParam == kIconTimer) {
        if (ids_.size() > 1) {
            iconIndex_ = (iconIndex_ + 1) % ids_.size();
            InvalidateIcon();
        }
        return 0;
    }
    return MessageWindow::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
