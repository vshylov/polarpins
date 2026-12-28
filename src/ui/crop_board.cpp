// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/crop_board.hpp"

#include <windowsx.h>

#include <algorithm>
#include <array>
#include <format>

#include "core/help_contents.hpp"
#include "render/handle.hpp"
#include "ui/clipboard.hpp"
#include "ui/dialogs.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/dark_mode.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

constexpr UINT_PTR kCacheTimer = 1;
constexpr UINT kCacheDelayMs = 150;
constexpr int kImageMargin = 15;
constexpr int kZoomStepPixels = 100;
constexpr int kScrollLine = 16;
// Logical pixels. A handle of the selection is a disc that grows under the
// pointer and gets a dot there, a smaller one while it is dragged.
constexpr int kHandleRadius = 5;
constexpr int kHotHandleRadius = 7;
// How far from the box of a handle a finger still takes it. That is a target of 44 by 44, a
// little more than the 40 that Windows asks of what fingers are to hit.
constexpr int kFingerReach = 15;
constexpr float kHotHandleDot = 4.0f;
constexpr float kDraggedHandleDot = 3.0f;
constexpr BYTE kSelectionLineAlpha = 230;
constexpr BYTE kShadeAlpha = 150;
// The lines of the grid are lighter than the selection's, and their edges
// darker than the picture.
constexpr BYTE kGridLineAlpha = 150;
constexpr BYTE kGridEdgeAlpha = 60;
constexpr COLORREF kDarkRoom = RGB(30, 30, 30);
constexpr int kStatusRectWidth = 130;
constexpr int kStatusZoomWidth = 80;
constexpr int kInitialWidth = 640;
constexpr int kInitialHeight = 560;
constexpr int kScreenReserve = 150;
constexpr long long kMaxCachePixels = 16'000'000;

constexpr std::array<core::CropHandle, 8> kHandles{
    core::CropHandle::TopLeft,      core::CropHandle::TopCenter,   core::CropHandle::TopRight,
    core::CropHandle::MiddleLeft,   core::CropHandle::MiddleRight, core::CropHandle::BottomLeft,
    core::CropHandle::BottomCenter, core::CropHandle::BottomRight,
};

bool Contains(const RECT& rect, POINT point) {
    return PtInRect(&rect, point) != FALSE;
}

RECT ToRect(const core::ScreenRect& rect) {
    return {rect.left, rect.top, rect.right, rect.bottom};
}

core::ScreenPoint ToPoint(POINT point) {
    return {point.x, point.y};
}

}  // namespace

CropBoardWindow::CropBoardWindow(core::PhotoId id, const core::CropRatio& crop,
                                 const CropBoardOptions& options, CropBoardDelegate& delegate)
    : id_(id), initialCrop_(crop), delegate_(delegate), options_(options) {}

CropBoardWindow::~CropBoardWindow() {
    Destroy();  // the canvas must outlive its window's messages
}

bool CropBoardWindow::Open(const core::ScreenRect& subject, const core::ScreenRect& workArea,
                           bool centered) {
    subject_ = subject;
    workArea_ = workArea;
    centered_ = centered;
    // The window has the display scale of the monitor that most of it lies on, so it waits for the
    // picture in the area that it opens in, from the corner on, where it has room. The photo may
    // lie on another monitor, or so near the edge of its own that a window made there would lie
    // mostly on the next one. Moved from there to a monitor of another scale, the window would
    // change its size and miss its place.
    const POINT anchor{workArea.left, workArea.top};
    if (!CreateFrame(strings::kCropTitle, kInitialWidth, kInitialHeight, anchor)) {
        return false;
    }
    BuildMenu();
    const ToolButtonSpec tools[] = {
        {kCmdOpen, ToolbarIcon::AddPhotos, strings::kCropToolOpen},
        {},
        {kCmdCopy, ToolbarIcon::Copy, strings::kCropToolCopy},
        {kCmdPaste, ToolbarIcon::Paste, strings::kCropToolPaste},
        {},
        {kCmdRotateLeft, ToolbarIcon::RotateLeft, strings::kCropToolRotateLeft},
        {kCmdRotateRight, ToolbarIcon::RotateRight, strings::kCropToolRotateRight},
        {},
        {kCmdApply, ToolbarIcon::Apply, strings::kCropToolApply},
    };
    AddToolbar(tools);
    const int edges[] = {kStatusRectWidth, kStatusRectWidth + kStatusZoomWidth};
    AddStatusBar(edges);
    SetStatusText(2, strings::kCropStatusTip);
    const ACCEL accelerators[] = {
        {FCONTROL | FVIRTKEY, 'O', kCmdOpen},
        {FVIRTKEY, VK_RETURN, kCmdApply},
        {FCONTROL | FVIRTKEY, 'W', kCmdClose},
        {FVIRTKEY, VK_ESCAPE, kCmdClose},
        {FCONTROL | FVIRTKEY, 'C', kCmdCopy},
        {FCONTROL | FSHIFT | FVIRTKEY, 'C', kCmdCopyAll},
        {FCONTROL | FVIRTKEY, 'V', kCmdPaste},
        {FCONTROL | FVIRTKEY, 'D', kCmdDeselect},
        {FCONTROL | FVIRTKEY, VK_LEFT, kCmdRotateLeft},
        {FCONTROL | FVIRTKEY, VK_RIGHT, kCmdRotateRight},
        {0, '+', kCmdZoomIn},
        {FVIRTKEY, VK_ADD, kCmdZoomIn},
        {FVIRTKEY, VK_UP, kCmdZoomIn},
        {0, '-', kCmdZoomOut},
        {FVIRTKEY, VK_SUBTRACT, kCmdZoomOut},
        {FVIRTKEY, VK_DOWN, kCmdZoomOut},
        {0, '/', kCmdZoomReset},
        {FVIRTKEY, VK_DIVIDE, kCmdZoomReset},
        {0, '*', kCmdZoomFit},
        {FVIRTKEY, VK_MULTIPLY, kCmdZoomFit},
        {FVIRTKEY, VK_F1, kCmdHelpUsing},
        {FCONTROL | FVIRTKEY, VK_F1, kCmdHelpContents},
    };
    SetAccelerators(accelerators);
    canvas_ = std::make_unique<CropCanvas>(static_cast<CropCanvasHost&>(*this));
    if (!canvas_->Create(hwnd())) {
        return false;
    }
    OnPaletteChanged();
    OnContentResized(ContentRect());
    UpdateScrollBars();
    UpdateCommands();
    UpdateStatus();
    RequestPicture({}, Source::Stored);
    return true;
}

void CropBoardWindow::BuildMenu() {
    const HMENU bar = CreateMenu();
    const HMENU file = AddSubmenu(bar, strings::kCropMenuFile);
    AddItem(file, kCmdOpen, strings::kCropMenuOpen);
    AddItem(file, kCmdApply, strings::kCropMenuApply);
    SetMenuDefaultItem(file, kCmdApply, FALSE);
    AddSeparator(file);
    AddItem(file, kCmdClose, strings::kCropMenuClose);

    const HMENU edit = AddSubmenu(bar, strings::kCropMenuEdit);
    AddItem(edit, kCmdCopy, strings::kCropMenuCopy);
    AddItem(edit, kCmdCopyAll, strings::kCropMenuCopyAll);
    AddItem(edit, kCmdPaste, strings::kCropMenuPaste);
    AddSeparator(edit);
    AddItem(edit, kCmdDeselect, strings::kCropMenuDeselect);

    const HMENU picture = AddSubmenu(bar, strings::kCropMenuPicture);
    AddItem(picture, kCmdRotateLeft, strings::kCropMenuRotateLeft);
    AddItem(picture, kCmdRotateRight, strings::kCropMenuRotateRight);
    AddSeparator(picture);
    AddItem(picture, kCmdFlipH, strings::kCropMenuFlipH);
    AddItem(picture, kCmdFlipV, strings::kCropMenuFlipV);

    const HMENU zoom = AddSubmenu(bar, strings::kCropMenuZoom);
    AddItem(zoom, kCmdZoomIn, strings::kCropMenuZoomIn);
    AddItem(zoom, kCmdZoomOut, strings::kCropMenuZoomOut);
    AddItem(zoom, kCmdZoomReset, strings::kCropMenuZoomReset);
    AddSeparator(zoom);
    AddItem(zoom, kCmdZoomFit, strings::kCropMenuZoomFit);

    const HMENU options = AddSubmenu(bar, strings::kCropMenuOptions);
    AddItem(options, kCmdAutoClose, strings::kCropMenuAutoClose);
    AddSeparator(options);
    const HMENU grid = AddSubmenu(options, strings::kCropMenuGrid);
    AddItem(grid, kCmdGridBase, strings::kCropMenuGridOff);
    AddItem(grid, kCmdGridBase + 1, strings::kCropMenuGridThirds);
    AddItem(grid, kCmdGridBase + 2, strings::kCropMenuGridGoldenRatio);

    const HMENU help = AddSubmenu(bar, strings::kCropMenuHelp);
    AddItem(help, kCmdHelpUsing, strings::kCropMenuHelpUsing);
    AddItem(help, kCmdHelpContents, strings::kCropMenuHelpContents);
    AddItem(help, kCmdHelpAbout, strings::kCropMenuHelpAbout);
    AttachMenu(bar);
}

void CropBoardWindow::OnLanguageChanged() {
    UpdateStatus();
    SetStatusText(2, strings::kCropStatusTip);
}

void CropBoardWindow::RequestPicture(const std::filesystem::path& path, Source source) {
    pendingSource_ = source;
    pendingPath_ = path;
    delegate_.OnCropPictureNeeded(*this, path, ++token_);
}

void CropBoardWindow::DeliverPicture(int token, core::PixelBuffer pixels, int fullWidth,
                                     int fullHeight) {
    if (token != token_ || closed()) {
        return;
    }
    if (pixels.empty()) {
        delegate_.OnCropLoadFailed(pendingPath_.empty() ? std::wstring{}
                                                        : pendingPath_.filename().wstring());
        if (!shown_) {
            Close();  // there is nothing to show without the photo's own picture
        }
        return;
    }
    source_ = pendingSource_;
    sourcePath_ = pendingPath_;
    transforms_.clear();
    AdoptPicture(std::move(pixels), fullWidth, fullHeight);
    const bool opens = !shown_;
    if (opens) {
        selection_.SetRatio(initialCrop_);
        if (initialCrop_.width <= 0 || initialCrop_.height <= 0) {
            selection_.Clear();
        }
        shown_ = true;
        SizeForPicture();
        PlaceFrame(workArea_, centered_ ? nullptr : &subject_);
        ApplyFitZoom();
    }
    UpdateCommands();
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
    if (opens) {
        // Last, as the window opens with what is in it by now.
        ShowPlacedFrame(false);
        GiveKeyboardTo(canvas_->hwnd());
    }
}

void CropBoardWindow::AdoptPicture(core::PixelBuffer pixels, int fullWidth, int fullHeight) {
    KillTimer(hwnd(), kCacheTimer);
    scaled_.reset();
    bitmap_.reset();
    pixels_ = std::move(pixels);
    bitmap_ = std::make_unique<gp::Bitmap>(pixels_.width, pixels_.height, pixels_.width * 4,
                                           PixelFormat32bppPARGB,
                                           reinterpret_cast<BYTE*>(pixels_.pixels.data()));
    selection_.SetImageSize(fullWidth, fullHeight);
    scrollX_ = 0;
    scrollY_ = 0;
    fit_ = true;
    ApplyFitZoom();
}

void CropBoardWindow::SizeForPicture() {
    const double aspect = static_cast<double>(selection_.imageWidth()) / selection_.imageHeight();
    const int maxHeight = std::max(workArea_.height() - Px(kScreenReserve), Px(200));
    const int width = std::min(std::max(Px(kInitialWidth), ToolbarFullWidth()), workArea_.width());
    RECT frame{0, 0, width, core::CropBoardClientHeight(aspect, width, maxHeight)};
    const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd(), GWL_STYLE));
    const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd(), GWL_EXSTYLE));
    AdjustWindowRectExForDpi(&frame, style, TRUE, exStyle, dpi());
    SetWindowPos(hwnd(), nullptr, 0, 0, frame.right - frame.left, frame.bottom - frame.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void CropBoardWindow::SetOptions(const CropBoardOptions& options) {
    const bool regrid = options.grid != options_.grid;
    options_ = options;
    UpdateCommands();
    if (regrid && canvas_ && canvas_->hwnd()) {
        InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
    }
}

// A setting chosen here goes to the other boards through the delegate too.
void CropBoardWindow::ChangeOptions(const CropBoardOptions& options) {
    SetOptions(options);
    delegate_.OnCropOptionsChanged(options_);
}

void CropBoardWindow::Dismiss() {
    Close();
}

void CropBoardWindow::UpdateCommands() {
    const bool has = hasPicture();
    const bool cropped = has && selection_.IsCropped();
    EnableCommand(kCmdApply, has);
    EnableCommand(kCmdCopy, cropped);
    EnableCommand(kCmdCopyAll, has);
    EnableCommand(kCmdDeselect, cropped);
    EnableCommand(kCmdPaste, ClipboardHasBitmap());
    for (const int command : {kCmdRotateLeft, kCmdRotateRight, kCmdFlipH, kCmdFlipV, kCmdZoomIn,
                              kCmdZoomOut, kCmdZoomReset}) {
        EnableCommand(command, has);
    }
    CheckCommand(kCmdZoomFit, fit_);
    CheckCommand(kCmdAutoClose, options_.autoClose);
    CheckMenuRadioItem(GetMenu(hwnd()), kCmdGridBase, kCmdGridBase + 2,
                       kCmdGridBase + static_cast<int>(options_.grid), MF_BYCOMMAND);
}

void CropBoardWindow::UpdateStatus() {
    core::PixelRect rect{};
    if (selection_.IsCropped()) {
        rect = selection_.Bounds();
    }
    SetStatusText(0, std::format(L"{}, {}–{}, {}", rect.x, rect.y, rect.x + rect.width,
                                 rect.y + rect.height));
    // As the language of the program writes it, whatever the regional settings of Windows are.
    const int zoom = core::TenthsOfPercent(zoom_);
    SetStatusText(1, strings::Format(strings::kCropStatusZoom, zoom / 10, zoom % 10));
}

void CropBoardWindow::OpenPictureFile() {
    const std::vector<std::wstring> files = ShowOpenPicturesDialog(hwnd());
    if (!files.empty() && !closed()) {
        RequestPicture(files.front(), Source::File);
    }
}

void CropBoardWindow::PastePicture() {
    core::PixelBuffer pasted = ReadClipboardBitmap(hwnd());
    if (pasted.empty()) {
        return;
    }
    ++token_;  // a picture still being read must not replace this one
    const int width = pasted.width;
    const int height = pasted.height;
    source_ = Source::Pasted;
    sourcePath_.clear();
    transforms_.clear();
    AdoptPicture(std::move(pasted), width, height);
    UpdateCommands();
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

void CropBoardWindow::CopyPicture(bool selectionOnly) {
    if (!hasPicture()) {
        return;
    }
    if (selectionOnly) {
        if (selection_.IsCropped()) {
            WriteClipboardBitmap(hwnd(), core::CropPixels(pixels_, selection_.Ratio()));
        }
    } else {
        WriteClipboardBitmap(hwnd(), pixels_);
    }
    UpdateCommands();
}

void CropBoardWindow::Deselect() {
    selection_.Clear();
    UpdateCommands();
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

void CropBoardWindow::Apply() {
    if (!hasPicture()) {
        return;
    }
    if (!selection_.HasAcceptableShape()) {
        delegate_.OnCropTooNarrow();
        return;
    }
    PictureEdit edit;
    edit.crop = selection_.Ratio();
    if (source_ == Source::Pasted) {
        edit.source = pixels_;
    } else {
        edit.transforms = transforms_;
        if (source_ == Source::File) {
            edit.source = sourcePath_;
        }
    }
    if (!delegate_.OnCropApplied(id_, std::move(edit))) {
        return;
    }
    source_ = Source::Stored;
    sourcePath_.clear();
    transforms_.clear();
    if (options_.autoClose) {
        Close();
    }
}

void CropBoardWindow::TransformPicture(core::PictureTransform transform) {
    if (!hasPicture()) {
        return;
    }
    KillTimer(hwnd(), kCacheTimer);
    scaled_.reset();
    bitmap_.reset();
    pixels_ = core::ApplyTransform(pixels_, transform);
    bitmap_ = std::make_unique<gp::Bitmap>(pixels_.width, pixels_.height, pixels_.width * 4,
                                           PixelFormat32bppPARGB,
                                           reinterpret_cast<BYTE*>(pixels_.pixels.data()));
    selection_.Transform(transform);
    if (source_ != Source::Pasted) {
        transforms_.push_back(transform);
    }
    if (transform == core::PictureTransform::RotateLeft ||
        transform == core::PictureTransform::RotateRight) {
        std::swap(scrollX_, scrollY_);
    }
    if (fit_) {
        ApplyFitZoom();
    } else {
        UpdateScrollBars();
        SetTimer(hwnd(), kCacheTimer, kCacheDelayMs, nullptr);
    }
    UpdateCommands();
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

core::CropView CropBoardWindow::View() const {
    RECT client{};
    GetClientRect(canvas_->hwnd(), &client);
    return {selection_.imageWidth(),
            selection_.imageHeight(),
            zoom_,
            scrollX_,
            scrollY_,
            client.right,
            client.bottom};
}

int CropBoardWindow::ZoomedWidth() const {
    return View().ZoomedWidth();
}

int CropBoardWindow::ZoomedHeight() const {
    return View().ZoomedHeight();
}

RECT CropBoardWindow::ImageRect() const {
    return ToRect(View().ImageRect());
}

RECT CropBoardWindow::CropClientRect() const {
    return ToRect(View().ToClient(selection_.Bounds()));
}

// The box of a handle as it is under the pointer. The handle is drawn in the
// middle of it at any size, and the box is its target, so that the target
// does not change with the look.
RECT CropBoardWindow::HandleRect(core::CropHandle handle) const {
    const core::CropView view = View();
    return ToRect(core::CropHandleRect(view, view.ToClient(selection_.Bounds()), handle,
                                       Px(kHotHandleRadius) * 2));
}

core::CropHandle CropBoardWindow::HandleAt(POINT point) const {
    if (!selection_.IsCropped()) {
        return core::CropHandle::None;
    }
    const core::CropView view = View();
    return core::CropHandleAt(view, view.ToClient(selection_.Bounds()), ToPoint(point),
                              Px(kHotHandleRadius) * 2, 0);
}

core::CropHandle CropBoardWindow::HandleUnderFinger(POINT point) const {
    if (!selection_.IsCropped()) {
        return core::CropHandle::None;
    }
    const core::CropView view = View();
    return core::CropHandleUnderFinger(view, view.ToClient(selection_.Bounds()), ToPoint(point),
                                       Px(kHotHandleRadius) * 2, Px(kFingerReach));
}

core::CropHandle CropBoardWindow::HoverHandle() const {
    return pointer_ ? HandleAt(*pointer_) : core::CropHandle::None;
}

bool CropBoardWindow::IsOverSelection() const {
    return pointer_ && selection_.IsCropped() && Contains(CropClientRect(), *pointer_);
}

core::PointF CropBoardWindow::ToImage(POINT point) const {
    return View().ToImage(ToPoint(point));
}

void CropBoardWindow::SetZoom(double zoom) {
    if (!hasPicture()) {
        return;
    }
    ShowView(core::ZoomAroundCenter(View(), zoom));
}

// Takes the zoom and the place of a view. The scroll bars keep the place in their range.
void CropBoardWindow::ShowView(const core::CropView& view) {
    if (view.zoom != zoom_) {
        zoom_ = view.zoom;
        scaled_.reset();
        SetTimer(hwnd(), kCacheTimer, kCacheDelayMs, nullptr);
    }
    scrollX_ = view.scrollX;
    scrollY_ = view.scrollY;
    UpdateScrollBars();
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

void CropBoardWindow::ApplyFitZoom() {
    if (!fit_ || !canvas_ || !canvas_->hwnd() || selection_.imageWidth() <= 0) {
        return;
    }
    RECT outer{};
    GetWindowRect(canvas_->hwnd(), &outer);
    const double zoom =
        core::FitZoom(selection_.imageWidth(), selection_.imageHeight(), outer.right - outer.left,
                      outer.bottom - outer.top, Px(kImageMargin));
    scrollX_ = 0;
    scrollY_ = 0;
    if (zoom != zoom_) {
        zoom_ = zoom;
        scaled_.reset();
        SetTimer(hwnd(), kCacheTimer, kCacheDelayMs, nullptr);
    }
    UpdateScrollBars();
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

void CropBoardWindow::UpdateScrollBars() {
    if (!canvas_ || !canvas_->hwnd() || updatingScroll_) {
        return;
    }
    updatingScroll_ = true;
    const HWND canvas = canvas_->hwnd();
    if (fit_ || !hasPicture()) {
        ShowScrollBar(canvas, SB_BOTH, FALSE);
        scrollX_ = 0;
        scrollY_ = 0;
    } else {
        // Showing one bar narrows the view, so it can make the other one necessary.
        for (int pass = 0; pass < 2; ++pass) {
            RECT client{};
            GetClientRect(canvas, &client);
            SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
            info.nMax = std::max(ZoomedWidth() - 1, 0);
            info.nPage = static_cast<UINT>(client.right);
            info.nPos = scrollX_;
            ShowScrollBar(canvas, SB_HORZ, ZoomedWidth() > client.right);
            scrollX_ =
                ZoomedWidth() > client.right ? SetScrollInfo(canvas, SB_HORZ, &info, TRUE) : 0;
            info.nMax = std::max(ZoomedHeight() - 1, 0);
            info.nPage = static_cast<UINT>(client.bottom);
            info.nPos = scrollY_;
            ShowScrollBar(canvas, SB_VERT, ZoomedHeight() > client.bottom);
            scrollY_ =
                ZoomedHeight() > client.bottom ? SetScrollInfo(canvas, SB_VERT, &info, TRUE) : 0;
        }
    }
    updatingScroll_ = false;
}

void CropBoardWindow::ScrollBy(int dx, int dy) {
    if (fit_) {
        return;
    }
    const HWND canvas = canvas_->hwnd();
    SCROLLINFO info{sizeof(info), SIF_POS};
    if (dx != 0 && (GetWindowLongPtrW(canvas, GWL_STYLE) & WS_HSCROLL)) {
        info.nPos = scrollX_ + dx;
        scrollX_ = SetScrollInfo(canvas, SB_HORZ, &info, TRUE);
    }
    if (dy != 0 && (GetWindowLongPtrW(canvas, GWL_STYLE) & WS_VSCROLL)) {
        info.nPos = scrollY_ + dy;
        scrollY_ = SetScrollInfo(canvas, SB_VERT, &info, TRUE);
    }
    InvalidateRect(canvas, nullptr, FALSE);
}

void CropBoardWindow::ScrollToShow(POINT point) {
    const core::ScreenPoint scroll = core::ScrollToReveal(View(), ToPoint(point));
    if (scroll.x != 0 || scroll.y != 0) {
        ScrollBy(scroll.x, scroll.y);
    }
}

void CropBoardWindow::BuildScaledCache() {
    KillTimer(hwnd(), kCacheTimer);
    const int width = ZoomedWidth();
    const int height = ZoomedHeight();
    if (!hasPicture() || width <= 0 || height <= 0 || width >= pixels_.width ||
        height >= pixels_.height || static_cast<long long>(width) * height > kMaxCachePixels) {
        scaled_.reset();
        return;
    }
    auto cache = std::make_unique<gp::Bitmap>(width, height, PixelFormat32bppPARGB);
    if (cache->GetLastStatus() != gp::Ok) {
        return;
    }
    {
        gp::Graphics graphics(cache.get());
        graphics.SetInterpolationMode(gp::InterpolationModeHighQualityBilinear);
        graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
        gp::ImageAttributes attributes;
        attributes.SetWrapMode(gp::WrapModeTileFlipXY);
        graphics.DrawImage(bitmap_.get(), gp::Rect(0, 0, width, height), 0, 0, pixels_.width,
                           pixels_.height, gp::UnitPixel, &attributes);
    }
    scaled_ = std::move(cache);
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

void CropBoardWindow::OnCanvasPaint(HDC dc, const RECT& client) {
    // Beside dark bars the room is darker than they are, to stay a room.
    chrome::FillSolidRect(dc, client, palette().dark ? palette().field : kDarkRoom);
    if (!hasPicture()) {
        return;
    }
    const RECT image = ImageRect();
    RECT visible{};
    if (!IntersectRect(&visible, &image, &client)) {
        return;
    }
    gp::Graphics graphics(dc);
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);

    gp::Pen frame(gp::Color(255, 0, 0, 0));
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeNone);
    graphics.DrawRectangle(&frame,
                           gp::Rect(image.left - 1, image.top - 1, image.right - image.left + 1,
                                    image.bottom - image.top + 1));
    graphics.SetPixelOffsetMode(gp::PixelOffsetModeHalf);

    const gp::Rect target(visible.left, visible.top, visible.right - visible.left,
                          visible.bottom - visible.top);
    if (scaled_ && static_cast<int>(scaled_->GetWidth()) == image.right - image.left &&
        static_cast<int>(scaled_->GetHeight()) == image.bottom - image.top) {
        graphics.SetInterpolationMode(gp::InterpolationModeNearestNeighbor);
        graphics.DrawImage(scaled_.get(), target, visible.left - image.left,
                           visible.top - image.top, target.Width, target.Height, gp::UnitPixel);
    } else {
        const double toPixelsX =
            static_cast<double>(pixels_.width) / std::max<int>(image.right - image.left, 1);
        const double toPixelsY =
            static_cast<double>(pixels_.height) / std::max<int>(image.bottom - image.top, 1);
        graphics.SetInterpolationMode(toPixelsX > 1 ? gp::InterpolationModeBilinear
                                                    : gp::InterpolationModeNearestNeighbor);
        gp::ImageAttributes attributes;
        attributes.SetWrapMode(gp::WrapModeTileFlipXY);
        graphics.DrawImage(
            bitmap_.get(),
            gp::RectF(static_cast<gp::REAL>(target.X), static_cast<gp::REAL>(target.Y),
                      static_cast<gp::REAL>(target.Width), static_cast<gp::REAL>(target.Height)),
            static_cast<gp::REAL>((visible.left - image.left) * toPixelsX),
            static_cast<gp::REAL>((visible.top - image.top) * toPixelsY),
            static_cast<gp::REAL>(target.Width * toPixelsX),
            static_cast<gp::REAL>(target.Height * toPixelsY), gp::UnitPixel, &attributes);
    }

    // Over what the photo will show: the selection, or the whole picture.
    PaintGrid(graphics, selection_.IsCropped() ? CropClientRect() : image);

    if (selection_.IsCropped()) {
        const RECT crop = CropClientRect();
        gp::Region shade(
            gp::Rect(image.left, image.top, image.right - image.left, image.bottom - image.top));
        shade.Exclude(
            gp::Rect(crop.left, crop.top, crop.right - crop.left, crop.bottom - crop.top));
        gp::SolidBrush shadeBrush(gp::Color(kShadeAlpha, 0, 0, 0));
        graphics.FillRegion(&shadeBrush, &shade);

        // A line around the selection, outside it: over the shade it shows
        // where a dark picture hides the shade's edge.
        const render::HandleColors colors = chrome::HandleColorsOf(palette());
        const int line = chrome::HairlineWidth(dpi());
        gp::Region outline(gp::Rect(crop.left - line, crop.top - line,
                                    crop.right - crop.left + line * 2,
                                    crop.bottom - crop.top + line * 2));
        outline.Exclude(
            gp::Rect(crop.left, crop.top, crop.right - crop.left, crop.bottom - crop.top));
        gp::SolidBrush lineBrush(
            gp::Color(kSelectionLineAlpha, colors.disc.r, colors.disc.g, colors.disc.b));
        graphics.FillRegion(&lineBrush, &outline);

        graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        const float scale = static_cast<float>(dpi()) / USER_DEFAULT_SCREEN_DPI;
        const core::CropHandle marked = changing_ ? activeHandle_ : HoverHandle();
        const auto draw = [&](core::CropHandle handle) {
            const RECT box = HandleRect(handle);
            const core::PointF center{static_cast<float>(box.left + box.right) / 2,
                                      static_cast<float>(box.top + box.bottom) / 2};
            if (handle == marked) {
                render::DrawHandle(graphics, center, static_cast<float>(Px(kHotHandleRadius)),
                                   (changing_ ? kDraggedHandleDot : kHotHandleDot) * scale, scale,
                                   colors);
            } else {
                render::DrawHandle(graphics, center, static_cast<float>(Px(kHandleRadius)), 0,
                                   scale, colors);
            }
        };
        for (const core::CropHandle handle : kHandles) {
            if (handle != marked) {
                draw(handle);
            }
        }
        // Over its neighbors, where a small selection puts them close.
        if (marked != core::CropHandle::None) {
            draw(marked);
        }
    }
}

// Thin light lines with a dark edge on each side, so that they show over a
// light picture as well as over a dark one. Where two lines cross, neither is
// laid over the other twice.
void CropBoardWindow::PaintGrid(gp::Graphics& graphics, const RECT& area) const {
    const int width = chrome::HairlineWidth(dpi());
    const std::vector<core::ScreenRect> lines =
        core::CropGridLines(options_.grid, {area.left, area.top, area.right, area.bottom}, width);
    if (lines.empty()) {
        return;
    }
    gp::Region light;
    light.MakeEmpty();
    gp::Region edges;
    edges.MakeEmpty();
    for (size_t i = 0; i < lines.size(); ++i) {
        const core::ScreenRect& line = lines[i];
        const bool vertical = i < lines.size() / 2;
        light.Union(gp::Rect(line.left, line.top, line.width(), line.height()));
        edges.Union(
            vertical
                ? gp::Rect(line.left - width, line.top, line.width() + width * 2, line.height())
                : gp::Rect(line.left, line.top - width, line.width(), line.height() + width * 2));
    }
    edges.Exclude(&light);
    const chrome::Palette& colors = palette();
    const render::HandleColors handle = chrome::HandleColorsOf(colors);
    gp::SolidBrush edgeBrush(gp::Color(colors.highContrast ? 255 : kGridEdgeAlpha, handle.rim.r,
                                       handle.rim.g, handle.rim.b));
    graphics.FillRegion(&edgeBrush, &edges);
    gp::SolidBrush lineBrush(gp::Color(colors.highContrast ? 255 : kGridLineAlpha, handle.disc.r,
                                       handle.disc.g, handle.disc.b));
    graphics.FillRegion(&lineBrush, &light);
}

void CropBoardWindow::OnCanvasMouseDown(POINT point, bool finger) {
    pointer_ = point;
    if (!hasPicture()) {
        return;
    }
    activeHandle_ = finger ? HandleUnderFinger(point) : HandleAt(point);
    handleHold_ = {};
    if (activeHandle_ != core::CropHandle::None) {
        if (finger) {
            // The finger is seldom on the edge itself. The edge does not jump under it.
            const core::ScreenPoint place =
                core::CropHandlePlace(View().ToClient(selection_.Bounds()), activeHandle_);
            handleHold_ = {point.x - place.x, point.y - place.y};
        }
        selection_.BeginHandleDrag();
    } else if (selection_.IsCropped() && Contains(CropClientRect(), point)) {
        movingSelection_ = true;
        dragPoint_ = point;
    } else {
        selection_.BeginDraw(ToImage(point));
    }
    changing_ = true;
    SetCapture(canvas_->hwnd());
    UpdateCommands();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

void CropBoardWindow::OnCanvasMouseMove(POINT point) {
    const core::CropHandle hovered = HoverHandle();
    pointer_ = point;
    if (!hasPicture()) {
        return;
    }
    if (!changing_) {
        if (HoverHandle() != hovered) {
            InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
        }
        return;
    }
    POINT visible = point;
    if (activeHandle_ != core::CropHandle::None) {
        selection_.DragHandle(activeHandle_,
                              ToImage({point.x - handleHold_.x, point.y - handleHold_.y}));
    } else if (movingSelection_) {
        const core::PointF now = ToImage(point);
        const core::PointF before = ToImage(dragPoint_);
        selection_.MoveBy(now.x - before.x, now.y - before.y);
        const RECT crop = CropClientRect();
        RECT client{};
        GetClientRect(canvas_->hwnd(), &client);
        // The direction comes from the previous point, so it is replaced only afterwards.
        visible.x = core::CoordinateToKeepInView(dragPoint_.x, point.x, crop.left, crop.right,
                                                 client.right);
        visible.y = core::CoordinateToKeepInView(dragPoint_.y, point.y, crop.top, crop.bottom,
                                                 client.bottom);
        dragPoint_ = point;
    } else {
        selection_.ContinueDraw(ToImage(point));
    }
    ScrollToShow(visible);
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

void CropBoardWindow::OnCanvasMouseLeave() {
    // While the canvas holds the mouse, the pointer is its own wherever it is.
    if (changing_) {
        return;
    }
    const bool wasOverHandle = HoverHandle() != core::CropHandle::None;
    pointer_.reset();
    if (wasOverHandle) {
        InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
    }
}

void CropBoardWindow::OnCanvasMouseUp() {
    if (!changing_) {
        return;
    }
    changing_ = false;
    movingSelection_ = false;
    activeHandle_ = core::CropHandle::None;
    if (GetCapture() == canvas_->hwnd()) {
        ReleaseCapture();
    }
    UpdateCommands();
    UpdateStatus();
    InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
}

bool CropBoardWindow::OnCanvasSetCursor() {
    using H = core::CropHandle;
    const H handle = changing_ ? activeHandle_ : HoverHandle();
    const wchar_t* cursor = IDC_ARROW;
    switch (handle) {
        case H::TopLeft:
        case H::BottomRight:
            cursor = IDC_SIZENWSE;
            break;
        case H::TopRight:
        case H::BottomLeft:
            cursor = IDC_SIZENESW;
            break;
        case H::MiddleLeft:
        case H::MiddleRight:
            cursor = IDC_SIZEWE;
            break;
        case H::TopCenter:
        case H::BottomCenter:
            cursor = IDC_SIZENS;
            break;
        default:
            if (movingSelection_ || (!changing_ && IsOverSelection())) {
                cursor = IDC_SIZEALL;
            }
            break;
    }
    SetCursor(LoadCursorW(nullptr, cursor));
    return true;
}

void CropBoardWindow::OnCanvasScroll(int bar, int code) {
    SCROLLINFO info{sizeof(info), SIF_ALL};
    if (!GetScrollInfo(canvas_->hwnd(), bar, &info)) {
        return;
    }
    int position = info.nPos;
    const int line = Px(kScrollLine);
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
    if (bar == SB_HORZ) {
        ScrollBy(position - scrollX_, 0);
    } else {
        ScrollBy(0, position - scrollY_);
    }
}

void CropBoardWindow::OnCanvasResized() {
    OnContentResized(ContentRect());
}

void CropBoardWindow::OnCanvasWheel(int delta) {
    OnWheel(delta);
}

void CropBoardWindow::OnCanvasTwoFingers(POINT from, POINT to, double spread) {
    if (!hasPicture()) {
        return;
    }
    const double zoom = core::ZoomByFingers(zoom_, spread);
    if (zoom != zoom_ && fit_) {
        fit_ = false;
        UpdateCommands();
    }
    // A picture that fits its window is not moved in it.
    if (fit_) {
        return;
    }
    ShowView(core::ZoomAround(View(), zoom, ToPoint(from), ToPoint(to)));
}

void CropBoardWindow::OnWheel(int delta) {
    if (!hasPicture() || delta == 0) {
        return;
    }
    // The wheel zooms, always: see decision 0110. The scroll bars move the picture.
    fit_ = false;
    UpdateCommands();
    SetZoom(core::ZoomByPixels(zoom_, selection_.imageWidth(), selection_.imageHeight(),
                               Px(kZoomStepPixels) * (delta > 0 ? 1 : -1)));
}

void CropBoardWindow::OnCommand(int id, int, HWND) {
    if (id >= kCmdGridBase && id < kCmdGridBase + 3) {
        CropBoardOptions changed = options_;
        changed.grid = core::CropGridFrom(id - kCmdGridBase);
        ChangeOptions(changed);
        return;
    }
    const auto zoomBy = [this](int pixels) {
        if (hasPicture()) {
            fit_ = false;
            UpdateCommands();
            SetZoom(core::ZoomByPixels(zoom_, selection_.imageWidth(), selection_.imageHeight(),
                                       Px(pixels)));
        }
    };
    switch (id) {
        case kCmdOpen:
            OpenPictureFile();
            break;
        case kCmdApply:
            Apply();
            break;
        case kCmdClose:
            OnCloseRequested();
            break;
        case kCmdCopy:
            CopyPicture(true);
            break;
        case kCmdCopyAll:
            CopyPicture(false);
            break;
        case kCmdPaste:
            if (ClipboardHasBitmap()) {
                PastePicture();
            }
            break;
        case kCmdDeselect:
            Deselect();
            break;
        case kCmdRotateLeft:
            TransformPicture(core::PictureTransform::RotateLeft);
            break;
        case kCmdRotateRight:
            TransformPicture(core::PictureTransform::RotateRight);
            break;
        case kCmdFlipH:
            TransformPicture(core::PictureTransform::FlipHorizontal);
            break;
        case kCmdFlipV:
            TransformPicture(core::PictureTransform::FlipVertical);
            break;
        case kCmdZoomIn:
            zoomBy(kZoomStepPixels);
            break;
        case kCmdZoomOut:
            zoomBy(-kZoomStepPixels);
            break;
        case kCmdZoomReset:
            if (hasPicture()) {
                fit_ = false;
                UpdateCommands();
                SetZoom(1);
            }
            break;
        case kCmdZoomFit:
            fit_ = !fit_;
            UpdateCommands();
            if (fit_) {
                ApplyFitZoom();
            } else {
                UpdateScrollBars();
            }
            break;
        case kCmdAutoClose: {
            CropBoardOptions changed = options_;
            changed.autoClose = !changed.autoClose;
            ChangeOptions(changed);
            break;
        }
        case kCmdHelpUsing:
            delegate_.OnCropHelp(core::kHelpCropBoard);
            break;
        case kCmdHelpContents:
            delegate_.OnCropHelp(core::kHelpHome);
            break;
        case kCmdHelpAbout:
            delegate_.OnCropHelp(core::kHelpAbout);
            break;
        default:
            break;
    }
}

void CropBoardWindow::OnContentResized(const RECT& content) {
    if (!canvas_ || !canvas_->hwnd()) {
        return;
    }
    RECT current{};
    GetWindowRect(canvas_->hwnd(), &current);
    MapWindowPoints(HWND_DESKTOP, hwnd(), reinterpret_cast<POINT*>(&current), 2);
    if (!EqualRect(&current, &content)) {
        MoveWindow(canvas_->hwnd(), content.left, content.top, content.right - content.left,
                   content.bottom - content.top, TRUE);
    }
    if (fit_) {
        ApplyFitZoom();
    } else {
        UpdateScrollBars();
    }
}

void CropBoardWindow::OnDpiApplied() {
    if (canvas_ && canvas_->hwnd()) {
        InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
    }
}

void CropBoardWindow::OnMenuOpening() {
    UpdateCommands();
}

void CropBoardWindow::OnActivated(bool) {
    UpdateCommands();
    delegate_.OnEditorActivationChanged();
}

void CropBoardWindow::OnFilesDropped(const std::vector<std::wstring>& files, POINT) {
    if (!files.empty()) {
        RequestPicture(files.front(), Source::File);
    }
}

void CropBoardWindow::OnPaletteChanged() {
    if (canvas_ && canvas_->hwnd()) {
        // The scroll bars of the canvas, which Windows draws, and the room around the picture.
        win::UseDarkTheme(canvas_->hwnd(), palette().dark);
        InvalidateRect(canvas_->hwnd(), nullptr, FALSE);
    }
}

LRESULT CropBoardWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_TIMER:
            if (wParam == kCacheTimer) {
                BuildScaledCache();
                return 0;
            }
            break;
        case WM_CONTEXTMENU: {
            // The menu is that of the picture. The toolbar and the status bar pass the
            // question on to this window, and the title bar has the menu of Windows.
            if (!canvas_ || reinterpret_cast<HWND>(wParam) != canvas_->hwnd()) {
                break;
            }
            POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (point.x == -1 && point.y == -1) {
                point = {0, 0};
                ClientToScreen(canvas_->hwnd(), &point);
            }
            UpdateCommands();
            TrackPopupMenu(GetSubMenu(GetMenu(hwnd()), 1),
                           TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, point.x, point.y, 0,
                           hwnd(), nullptr);
            return 0;
        }
        case WM_MOUSEWHEEL:
            OnWheel(GET_WHEEL_DELTA_WPARAM(wParam));
            return 0;
        case WM_SETFOCUS:
            if (canvas_ && canvas_->hwnd()) {
                SetFocus(canvas_->hwnd());
            }
            return 0;
        default:
            break;
    }
    return SdiWindow::OnMessage(message, wParam, lParam);
}

}  // namespace polarpins::ui
