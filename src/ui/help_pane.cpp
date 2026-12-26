// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/help_pane.hpp"

#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <utility>

#include "ui/toolkit/chrome.hpp"
#include "win/dark_mode.hpp"
#include "win/touch.hpp"

namespace polarpins::ui {
namespace {

constexpr wchar_t kClassName[] = L"PolarPins.HelpPane";

// Posted by the thread that makes pictures ahead, when it has made one.
constexpr UINT kPictureMadeMessage = WM_APP + 1;

constexpr UINT_PTR kScrollTimer = 1;
// Takes the pictures that the page has not shown yet, one at a time, while the page rests.
constexpr UINT_PTR kReadyTimer = 2;
// As long after the page was last drawn. A page that scrolls is drawn more often than that.
constexpr UINT kReadyDelayMs = 40;
constexpr UINT kScrollStepMs = 10;
// Of the way that is left, in every step: the page slows down as it arrives.
constexpr float kScrollEase = 0.3f;
// Nearer than this, the page is there.
constexpr float kArrived = 0.5f;

// Logical pixels, as the browser scrolled the page: for an arrow key or an arrow of the scroll
// bar, and for a notch of the wheel where Windows has three lines for it.
constexpr float kLineStep = 40;
constexpr float kNotchStep = 100;
constexpr UINT kUsualWheelLines = 3;
// Of the height of the pane, for Page Down: some lines stay, to read on from.
constexpr float kPageStep = 0.875f;
// Above and below a link that the keyboard has gone to.
constexpr float kRoomAroundLink = 20;

constexpr wchar_t kNoBreakSpace = 0x00A0;

// The text as a search compares it: in small letters, with a plain space for one that does not
// break. It has as many letters as the text, so a place in it is that place in the text.
std::wstring Folded(std::wstring_view text) {
    std::wstring folded(text);
    if (!folded.empty()) {
        std::wstring lowered(folded.size(), L'\0');
        const int length = static_cast<int>(folded.size());
        if (LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, folded.data(), length,
                          lowered.data(), length, nullptr, nullptr, 0) == length) {
            folded = std::move(lowered);
        }
    }
    std::ranges::replace(folded, kNoBreakSpace, L' ');
    return folded;
}

int ClientWidth(HWND window) {
    RECT client{};
    return window && GetClientRect(window, &client) ? client.right : 0;
}

}  // namespace

HelpPane::HelpPane(HelpPaneHost& host, render::HelpFiles files, render::HelpScenePictures scenes)
    : host_(host), files_(std::move(files)), scenes_(std::move(scenes)) {}

HelpPane::~HelpPane() {
    ForgetAccess();
    Destroy();
}

// Screen readers keep what they had of the page, and it answers nothing from now on.
void HelpPane::ForgetAccess() {
    if (access_) {
        access_->Disconnect();
        access_.Reset();
        if (hwnd()) {
            UiaReturnRawElementProvider(hwnd(), 0, 0, nullptr);
        }
    }
}

bool HelpPane::Create(HWND parent) {
    return RegisterWindowClass(kClassName, 0, LoadCursorW(nullptr, IDC_ARROW)) &&
           CreateNative(kClassName, 0,
                        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | WS_VSCROLL, parent);
}

float HelpPane::Scale() const {
    return hwnd() ? static_cast<float>(GetDpiForWindow(hwnd())) / USER_DEFAULT_SCREEN_DPI : 1.0f;
}

float HelpPane::ViewHeight() const {
    RECT client{};
    if (hwnd()) {
        GetClientRect(hwnd(), &client);
    }
    return static_cast<float>(client.bottom) / Scale();
}

float HelpPane::LastTop() const {
    return view_ ? std::max(view_->height() - ViewHeight(), 0.0f) : 0.0f;
}

void HelpPane::SetPage(core::HelpPage page) {
    // The page of another language has the same blocks, so the reader can stay where they are.
    const bool alike =
        view_ && !blocks_.empty() && view_->page().blocks.size() == page.blocks.size();
    const std::optional<Kept> kept = alike ? std::optional(Keeping()) : std::nullopt;

    folded_.clear();
    for (const core::HelpBlock& block : page.blocks) {
        folded_.push_back(Folded(block.text));
    }
    marks_.clear();
    currentMark_.reset();
    pointed_.reset();
    pressed_.reset();
    view_ = std::make_unique<render::HelpPageView>(std::move(page), files_, scenes_);
    view_->SetContrast(contrast_);
    view_->SetDark(dark_);
    // The thread that makes the pictures ahead tells the window of each, so a pane that has
    // none yet makes them all itself.
    if (hwnd()) {
        view_->MakeAhead(hwnd(), kPictureMadeMessage);
    }
    if (!alike) {
        history_ = {};
        focused_.reset();
        blocks_.clear();
        if (!topic_.empty()) {
            startTopic_ = topic_;
        }
        host_.OnHelpWaysChanged();
    }
    LayOut(ClientWidth(hwnd()), kept);
    if (focused_ && GetFocus() == hwnd()) {
        view_->SetFocusedLink(focused_);
    }
    if (access_) {
        access_->PageChanged();
    }
}

HelpPane::Kept HelpPane::Keeping() const {
    return {IsAtTopic(), core::HelpPlaceAt(blocks_, wanted_)};
}

void HelpPane::Relayout() {
    LayOut(ClientWidth(hwnd()), blocks_.empty() ? std::nullopt : std::optional(Keeping()));
}

// For a pane that is `pixels` wide, which is the pane as it is but for DrawAhead.
void HelpPane::LayOut(int pixels, const std::optional<Kept>& kept) {
    if (!view_ || !hwnd() || pixels <= 0) {
        return;  // it is laid out when the pane gets its width
    }
    const UINT dpi = GetDpiForWindow(hwnd());
    const float scale = Scale();
    const float width = static_cast<float>(pixels) / scale;
    // The scroll bar is always there, so the page is as wide with it as without.
    const float bar = static_cast<float>(GetSystemMetricsForDpi(SM_CXVSCROLL, dpi)) / scale;
    view_->SetScale(scale);
    view_->Layout(width + bar, bar);
    laidOutFor_ = width;
    laidOutAt_ = scale;
    blocks_.clear();
    for (size_t block = 0; block < view_->page().blocks.size(); ++block) {
        const core::RectF box = view_->BoxOf(block);
        blocks_.push_back({box.y, box.height});
    }

    float top = 0;
    if (startTopic_) {
        top = view_->TopOf(*startTopic_).value_or(0.0f);
        startTopic_.reset();
    } else if (kept && kept->atTopic) {
        top = view_->TopOf(topic_).value_or(0.0f);
    } else if (kept) {
        top = core::HelpTopOf(blocks_, kept->place);
    }
    ScrollTo(top, false);
    if (access_) {
        access_->LayoutChanged();  // the lines that screen readers read are others
    }
}

void HelpPane::UpdateScrollBar() {
    RECT client{};
    GetClientRect(hwnd(), &client);
    const float scale = Scale();
    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
    info.nMin = 0;
    info.nMax = view_ ? std::max(static_cast<int>(std::lround(view_->height() * scale)) - 1, 0) : 0;
    info.nPage = static_cast<UINT>(std::max<LONG>(client.bottom, 0));
    info.nPos = static_cast<int>(std::lround(top_ * scale));
    SetScrollInfo(hwnd(), SB_VERT, &info, TRUE);
}

void HelpPane::Redraw() {
    InvalidateRect(hwnd(), nullptr, FALSE);
}

void HelpPane::ScrollTo(float position, bool smooth) {
    wanted_ = std::clamp(position, 0.0f, LastTop());
    if (smooth && std::abs(wanted_ - top_) >= kArrived) {
        SetTimer(hwnd(), kScrollTimer, kScrollStepMs, nullptr);
        return;
    }
    KillTimer(hwnd(), kScrollTimer);
    top_ = wanted_;
    UpdateScrollBar();
    Redraw();
    PointAgain();
}

// As the reader moves about the page with the keys, the wheel, the scroll bar or its topics. A
// screen reader reads on from there then, also when the page is there already.
void HelpPane::ScrollByHand(float position, bool smooth) {
    ScrollTo(position, smooth);
    ForgetReader();
}

void HelpPane::ForgetReader() {
    if (access_) {
        access_->ReaderMoved();
    }
}

void HelpPane::StepScroll() {
    const float left = wanted_ - top_;
    if (std::abs(left) < kArrived) {
        top_ = wanted_;
        KillTimer(hwnd(), kScrollTimer);
    } else {
        top_ += left * kScrollEase;
    }
    UpdateScrollBar();
    Redraw();
    PointAgain();
}

core::HelpStop HelpPane::Here() const {
    return {core::HelpPlaceAt(blocks_, wanted_), topic_, IsAtTopic()};
}

bool HelpPane::IsAtTopic() const {
    const std::optional<float> opened = view_ ? view_->TopOf(topic_) : std::nullopt;
    return opened.has_value() &&
           std::abs(std::clamp(*opened, 0.0f, LastTop()) - wanted_) < kArrived;
}

void HelpPane::Jump(std::wstring_view anchor, bool remember) {
    std::wstring next(anchor);  // the anchor may be the topic of the pane itself
    if (!view_ || blocks_.empty()) {
        // Nothing is laid out yet: the pane opens there.
        startTopic_ = next;
        topic_ = std::move(next);
        return;
    }
    const std::optional<float> opened = view_->TopOf(next);
    if (!opened.has_value()) {
        return;
    }
    // As a browser has it: the same address again is no new page of the way.
    if (remember && next != topic_) {
        history_.Leave(Here());
    }
    topic_ = std::move(next);
    ScrollByHand(*opened, false);
    host_.OnHelpWaysChanged();
}

void HelpPane::OpenTopic(std::wstring_view anchor) {
    Jump(anchor, true);
}

void HelpPane::StartAt(std::wstring_view anchor) {
    Jump(anchor, false);
}

void HelpPane::GoToStop(const core::HelpStop& stop) {
    topic_ = stop.topic;
    const std::optional<float> opened = stop.atTopic ? view_->TopOf(topic_) : std::nullopt;
    ScrollByHand(opened.value_or(core::HelpTopOf(blocks_, stop.place)), false);
    host_.OnHelpTopicShown(topic_);
    host_.OnHelpWaysChanged();
}

void HelpPane::GoBack() {
    if (const std::optional<core::HelpStop> stop = history_.Back(Here())) {
        GoToStop(*stop);
    }
}

void HelpPane::GoForward() {
    if (const std::optional<core::HelpStop> stop = history_.Forward(Here())) {
        GoToStop(*stop);
    }
}

void HelpPane::ShowMarks() {
    if (view_) {
        view_->SetMarks(marks_, currentMark_);
        Redraw();
    }
}

size_t HelpPane::Search(std::wstring_view words) {
    marks_ = core::FindHelpWords(folded_, Folded(words));
    currentMark_.reset();
    ShowMarks();
    return marks_.size();
}

void HelpPane::FindNext(bool backward) {
    currentMark_ = core::NextHelpMark(marks_.size(), currentMark_, backward);
    ShowMarks();
    if (currentMark_.has_value()) {
        const core::HelpMark& mark = marks_[*currentMark_];
        ShowPart(mark.block, mark.range, true, false);
        ForgetReader();
    }
}

// Brings a part of a text into the pane: into its middle, or else only as far as it takes to
// see the part, with some room around it.
void HelpPane::ShowPart(size_t block, core::HelpRange range, bool middle, bool smooth) {
    const std::vector<core::RectF> lines =
        view_ ? view_->BoxesOf(block, range) : std::vector<core::RectF>{};
    if (lines.empty()) {
        return;
    }
    const float from = lines.front().y;
    const float to = lines.back().bottom();
    const float height = ViewHeight();
    if (middle) {
        ScrollTo((from + to - height) / 2, smooth);
    } else if (from - kRoomAroundLink < wanted_) {
        ScrollTo(from - kRoomAroundLink, smooth);
    } else if (to + kRoomAroundLink > wanted_ + height) {
        ScrollTo(to + kRoomAroundLink - height, smooth);
    }
}

// A picture that the program draws is as large as it comes out, and the page knows that only
// once it is drawn. So the pictures that a pane of this size shows are drawn before the page
// is, and the page is laid out again if one has another size than the page expected: the
// reader stays where they are, and no picture is seen in a place that does not fit it.
void HelpPane::SettleScenes(int width, int height) {
    constexpr int kMostTimes = 8;  // every time brings the size of one picture or more
    const float scale = Scale();
    for (int i = 0; i < kMostTimes && view_ && !blocks_.empty() &&
                    view_->DrawScenesFor(top_, static_cast<float>(height) / scale);
         ++i) {
        LayOut(width, Keeping());
    }
}

void HelpPane::DrawAhead(int width, int height) {
    if (!view_ || !hwnd() || width <= 0 || height <= 0) {
        return;
    }
    const float scale = Scale();
    if (static_cast<float>(width) / scale != laidOutFor_ || scale != laidOutAt_) {
        LayOut(width, blocks_.empty() ? std::nullopt : std::optional(Keeping()));
    }
    SettleScenes(width, height);
    // A higher pane cannot begin as far down the page as the pane does now.
    const float last = std::max(view_->height() - static_cast<float>(height) / scale, 0.0f);
    Draw(width, height, std::min(top_, last));
    view_->LookAhead(std::min(wanted_, last));
}

void HelpPane::ApplyScale() {
    if (Scale() != laidOutAt_) {
        Relayout();
    }
}

void HelpPane::SetContrast(bool contrast) {
    contrast_ = contrast;
    if (view_) {
        view_->SetContrast(contrast);
        Relayout();
        Redraw();
    }
}

void HelpPane::ForgetScenes() {
    if (view_) {
        view_->ForgetScenes();
        Redraw();
    }
}

void HelpPane::SetScenes(render::HelpScenePictures scenes) {
    scenes_ = std::move(scenes);
    if (view_) {
        view_->SetScenes(scenes_);
        Redraw();
    }
}

// The colors change and nothing moves, so the page is drawn again as it is laid out.
void HelpPane::SetDark(bool dark) {
    dark_ = dark;
    win::UseDarkTheme(hwnd(), dark);
    if (view_) {
        view_->SetDark(dark);
        Redraw();
    }
}

std::optional<core::HelpLinkPlace> HelpPane::LinkUnder(LPARAM lParam) const {
    if (!view_ || blocks_.empty()) {
        return std::nullopt;
    }
    const float scale = Scale();
    return view_->LinkAt(static_cast<float>(GET_X_LPARAM(lParam)) / scale,
                         static_cast<float>(GET_Y_LPARAM(lParam)) / scale + top_);
}

void HelpPane::PointAt(std::optional<core::HelpLinkPlace> link) {
    if (link != pointed_ && view_) {
        pointed_ = link;
        view_->SetPointedLink(pointed_);
        Redraw();
    }
}

// The page has moved under a pointer that has not.
void HelpPane::PointAgain() {
    if (watchingLeave_) {
        PointAt(LinkUnder(MAKELPARAM(pointer_.x, pointer_.y)));
    }
}

void HelpPane::Focus(std::optional<core::HelpLinkPlace> link) {
    focused_ = link;
    if (view_) {
        // The frame says where the keyboard is, so only a pane that has the keyboard shows it.
        view_->SetFocusedLink(GetFocus() == hwnd() ? focused_ : std::nullopt);
        Redraw();
    }
    if (access_) {
        access_->FocusChanged();
    }
}

void HelpPane::MoveFocus(bool backward) {
    if (!view_ || blocks_.empty()) {
        return;
    }
    const std::optional<core::HelpLinkPlace> next = core::NextHelpLink(
        view_->page(), focused_, core::HelpPlaceAt(blocks_, wanted_).block, backward);
    if (const core::HelpLink* link = next ? view_->Link(*next) : nullptr) {
        Focus(next);
        ShowPart(next->block, link->range, false, true);
        ForgetReader();
    }
}

void HelpPane::Follow(core::HelpLinkPlace place) {
    const core::HelpLink* link = view_ ? view_->Link(place) : nullptr;
    if (!link) {
        return;
    }
    if (link->target.starts_with(L'#')) {
        Jump(std::wstring_view(link->target).substr(1), true);
        host_.OnHelpTopicShown(topic_);
    } else {
        host_.OnHelpLinkOut(link->target);
    }
}

// Draws the page from `top` on into the picture of the pane, which gets this size. False if
// there is no page to draw, or no picture.
bool HelpPane::Draw(int width, int height, float top) {
    if (!view_ || !view_->ok() || blocks_.empty() || !surface_.Resize(width, height)) {
        return false;
    }
    // On its way, the page is drawn again in ten milliseconds.
    view_->Paint(surface_.dc(), width, height, top, std::abs(wanted_ - top_) >= kArrived);
    return true;
}

Microsoft::WRL::ComPtr<IRawElementProviderFragmentRoot> HelpPane::Accessible() {
    if (!access_ && hwnd()) {
        access_.Attach(new HelpPaneAccess(*this));
    }
    return access_;
}

RECT HelpPane::ScreenBoxOf(const core::RectF& box) const {
    POINT corner{};
    ClientToScreen(hwnd(), &corner);
    const float scale = Scale();
    const auto x = [&](float at) { return corner.x + static_cast<LONG>(std::lround(at * scale)); };
    const auto y = [&](float at) {
        return corner.y + static_cast<LONG>(std::lround((at - top_) * scale));
    };
    return {x(box.x), y(box.y), x(box.right()), y(box.bottom())};
}

core::PointF HelpPane::PagePointAt(POINT screen) const {
    ScreenToClient(hwnd(), &screen);
    const float scale = Scale();
    return {static_cast<float>(screen.x) / scale, static_cast<float>(screen.y) / scale + top_};
}

bool HelpPane::Shows(const core::RectF& box) const {
    return box.height > 0 && box.bottom() > top_ && box.y < top_ + ViewHeight();
}

bool HelpPane::HasKeyboard() const {
    return hwnd() && GetFocus() == hwnd();
}

void HelpPane::FollowLink(core::HelpLinkPlace link) {
    Follow(link);
}

void HelpPane::FocusLink(core::HelpLinkPlace link) {
    const core::HelpLink* of = view_ ? view_->Link(link) : nullptr;
    if (!of) {
        return;
    }
    SetFocus(hwnd());
    Focus(link);
    ShowPart(link.block, of->range, false, false);
}

void HelpPane::ShowBlock(size_t block) {
    const core::RectF box = view_ && !blocks_.empty() ? view_->BoxOf(block) : core::RectF{};
    if (box.height <= 0) {
        return;
    }
    const float height = ViewHeight();
    if (box.y - kRoomAroundLink < wanted_) {
        ScrollTo(box.y - kRoomAroundLink, false);
    } else if (box.bottom() + kRoomAroundLink > wanted_ + height) {
        // A block that is higher than the pane shows its beginning.
        ScrollTo(std::min(box.bottom() + kRoomAroundLink - height, box.y - kRoomAroundLink), false);
    }
}

void HelpPane::ShowPlace(size_t block, size_t letter) {
    // A block that is higher than the pane shows its beginning, and the line of the letter may
    // be further down.
    ShowBlock(block);
    ShowPart(block, {letter, 1}, false, false);
}

void HelpPane::PaintInto(HDC dc) {
    RECT client{};
    GetClientRect(hwnd(), &client);
    if (Draw(client.right, client.bottom, top_)) {
        BitBlt(dc, 0, 0, client.right, client.bottom, surface_.dc(), 0, 0, SRCCOPY);
    } else if (dark_ && !contrast_) {
        // A pane that cannot draw its page is as dark as the fields of the window.
        chrome::FillSolidRect(dc, client, chrome::CurrentPalette().field);
    } else {
        FillRect(dc, &client, GetSysColorBrush(COLOR_WINDOW));
    }
}

void HelpPane::OnScrollBar(int code) {
    const float page = ViewHeight() * kPageStep;
    switch (code) {
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: {
            // The message itself has only 16 bits of the place.
            SCROLLINFO info{};
            info.cbSize = sizeof(info);
            info.fMask = SIF_TRACKPOS;
            GetScrollInfo(hwnd(), SB_VERT, &info);
            ScrollByHand(static_cast<float>(info.nTrackPos) / Scale(), false);
            break;
        }
        case SB_LINEUP:
            ScrollByHand(wanted_ - kLineStep, true);
            break;
        case SB_LINEDOWN:
            ScrollByHand(wanted_ + kLineStep, true);
            break;
        case SB_PAGEUP:
            ScrollByHand(wanted_ - page, true);
            break;
        case SB_PAGEDOWN:
            ScrollByHand(wanted_ + page, true);
            break;
        case SB_TOP:
            ScrollByHand(0, false);
            break;
        case SB_BOTTOM:
            ScrollByHand(LastTop(), false);
            break;
        default:
            break;
    }
}

void HelpPane::OnWheel(int delta) {
    UINT lines = kUsualWheelLines;
    SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
    const float notch = lines == WHEEL_PAGESCROLL ? ViewHeight() * kPageStep
                                                  : kNotchStep * static_cast<float>(lines) /
                                                        static_cast<float>(kUsualWheelLines);
    ScrollByHand(wanted_ - static_cast<float>(delta) / static_cast<float>(WHEEL_DELTA) * notch,
                 true);
}

bool HelpPane::OnKey(WPARAM key) {
    const bool shift = GetKeyState(VK_SHIFT) < 0;
    const float page = ViewHeight() * kPageStep;
    switch (key) {
        case VK_DOWN:
            ScrollByHand(wanted_ + kLineStep, true);
            return true;
        case VK_UP:
            ScrollByHand(wanted_ - kLineStep, true);
            return true;
        case VK_NEXT:
            ScrollByHand(wanted_ + page, true);
            return true;
        case VK_PRIOR:
            ScrollByHand(wanted_ - page, true);
            return true;
        case VK_SPACE:
            ScrollByHand(wanted_ + (shift ? -page : page), true);
            return true;
        case VK_HOME:
            ScrollByHand(0, false);
            return true;
        case VK_END:
            ScrollByHand(LastTop(), false);
            return true;
        case VK_TAB:
            MoveFocus(shift);
            return true;
        case VK_RETURN:
            if (focused_) {
                Follow(*focused_);
            }
            return true;
        default:
            return false;
    }
}

LRESULT HelpPane::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            // Before the painting begins: laying the page out again asks for another one.
            if (RECT client{}; GetClientRect(hwnd(), &client)) {
                SettleScenes(client.right, client.bottom);
            }
            PAINTSTRUCT paint{};
            PaintInto(BeginPaint(hwnd(), &paint));
            EndPaint(hwnd(), &paint);
            // The pictures near where the page is going are made on the other thread from now
            // on, while the page goes on. Once it rests, it takes those that are made, the
            // nearest to what it shows first: that may lay it out again.
            if (view_) {
                view_->LookAhead(wanted_);
            }
            SetTimer(hwnd(), kReadyTimer, kReadyDelayMs, nullptr);
            return 0;
        }
        case kPictureMadeMessage:
            // For the page to take it when it rests, if the timer has stopped meanwhile.
            SetTimer(hwnd(), kReadyTimer, kReadyDelayMs, nullptr);
            return 0;
        case WM_PRINTCLIENT:
            PaintInto(reinterpret_cast<HDC>(wParam));
            return 0;
        case WM_SIZE:
            if (static_cast<float>(LOWORD(lParam)) / Scale() != laidOutFor_ ||
                Scale() != laidOutAt_) {
                Relayout();
            } else {
                ScrollTo(wanted_, false);  // a higher pane may be past the end of the page
            }
            return 0;
        case WM_TIMER:
            if (wParam == kScrollTimer) {
                StepScroll();
                return 0;
            }
            if (wParam == kReadyTimer) {
                if (!view_ || !view_->ReadyAPicture(top_)) {
                    KillTimer(hwnd(), kReadyTimer);
                } else if (view_->NeedsLayout()) {
                    // A picture that the program has drawn ahead is larger or smaller than
                    // its place was.
                    Relayout();
                }
                return 0;
            }
            break;
        case WM_MOUSEWHEEL:
            OnWheel(GET_WHEEL_DELTA_WPARAM(wParam));
            return 0;
        case WM_VSCROLL:
            OnScrollBar(LOWORD(wParam));
            return 0;
        case WM_KEYDOWN:
            if (OnKey(wParam)) {
                return 0;
            }
            break;
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
            if (view_) {
                view_->SetFocusedLink(message == WM_SETFOCUS ? focused_ : std::nullopt);
                Redraw();
            }
            if (access_ && message == WM_SETFOCUS) {
                access_->FocusChanged();  // the keyboard comes back to its link
            }
            return 0;
        case WM_GETOBJECT:
            if (static_cast<long>(lParam) == UiaRootObjectId && Accessible()) {
                return UiaReturnRawElementProvider(hwnd(), wParam, lParam, access_.Get());
            }
            break;
        case WM_DESTROY:
            // With its window, when the help window closes before the pane is gone. No picture
            // is made ahead from now on: they are drawn beside the help window, which goes next.
            ForgetAccess();
            if (view_) {
                view_->StopMakingAhead();
            }
            break;
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT && pointed_) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
            break;
        case WM_MOUSEMOVE:
        case WM_MOUSELEAVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
            OnMouse(message, lParam);
            return 0;
        default:
            break;
    }
    return win::Window::OnMessage(message, wParam, lParam);
}

// The pointer over the pane, and its left button.
void HelpPane::OnMouse(UINT message, LPARAM lParam) {
    switch (message) {
        case WM_MOUSEMOVE:
            pointer_ = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (!watchingLeave_) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd(), 0};
                watchingLeave_ = TrackMouseEvent(&track) != FALSE;
            }
            // A finger is no pointer over a link: see core::FingerTrace.
            PointAt(win::MouseIsAFinger(hwnd(), message, lParam) ? std::nullopt
                                                                 : LinkUnder(lParam));
            break;
        case WM_MOUSELEAVE:
            watchingLeave_ = false;
            PointAt(std::nullopt);
            break;
        case WM_LBUTTONDOWN:
            SetFocus(hwnd());
            // A click takes the keyboard off its link: the next Tab starts where the page is.
            Focus(std::nullopt);
            pressed_ = LinkUnder(lParam);
            break;
        default: {
            // The button goes up: a click, if it is on the link that it went down on.
            const std::optional<core::HelpLinkPlace> pressed = std::exchange(pressed_, {});
            if (pressed && LinkUnder(lParam) == pressed) {
                Follow(*pressed);
            }
            break;
        }
    }
}

}  // namespace polarpins::ui
