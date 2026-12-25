// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <format>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "core/scaling.hpp"
#include "core/status_slider.hpp"
#include "core/value_slider.hpp"
#include "dark_palette.hpp"
#include "draw_text_calls.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/combo_box.hpp"
#include "ui/toolkit/edit_box.hpp"
#include "ui/toolkit/hover.hpp"
#include "ui/toolkit/label.hpp"
#include "ui/toolkit/push_button.hpp"
#include "ui/toolkit/slider.hpp"
#include "ui/toolkit/tool_button.hpp"
#include "win/window.hpp"

using namespace polarpins;
using test::Apart;
using test::Canvas;
using test::OnHiddenDesktop;
using test::PaintPending;
using test::StalePixels;
namespace chrome = polarpins::ui::chrome;

namespace {

constexpr wchar_t kHostClass[] = L"PolarPinsTestControlHost";
constexpr COLORREF kHostColor = RGB(200, 30, 40);
constexpr int kChildId = 7;

// A hidden window that stands in for a dialog: it gives its controls their
// background and records what a slider reports.
class Host final : public win::Window {
public:
    explicit Host(COLORREF color = kHostColor) : color_(color), brush_(CreateSolidBrush(color)) {}
    ~Host() override {
        Destroy();
        DeleteObject(brush_);
    }

    bool Create() {
        INITCOMMONCONTROLSEX classes{sizeof(classes), ICC_STANDARD_CLASSES | ICC_BAR_CLASSES};
        InitCommonControlsEx(&classes);
        return RegisterWindowClass(kHostClass, 0, nullptr) &&
               CreateNative(kHostClass, WS_EX_TOOLWINDOW, WS_POPUP, nullptr);
    }

    HWND AddChild(const wchar_t* className, const wchar_t* text, DWORD style, int width,
                  int height) {
        return CreateWindowExW(0, className, text, WS_CHILD | WS_VISIBLE | style, 0, 0, width,
                               height, hwnd(),
                               reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChildId)),
                               GetModuleHandleW(nullptr), nullptr);
    }

    // Only on a desktop of its own, see OnHiddenDesktop.
    void Show(int width, int height) {
        SetWindowPos(hwnd(), nullptr, 0, 0, width, height, SWP_NOZORDER | SWP_SHOWWINDOW);
        ShowKeyboardCues(true);
    }

    // Whether the controls mark the keyboard focus, as they do once a key has
    // been used.
    void ShowKeyboardCues(bool show) {
        SendMessageW(hwnd(), WM_UPDATEUISTATE,
                     MAKEWPARAM(show ? UIS_CLEAR : UIS_SET, UISF_HIDEFOCUS), 0);
    }

    bool SawScroll(int code) const { return std::ranges::find(scrolls_, code) != scrolls_.end(); }
    void ForgetScrolls() { scrolls_.clear(); }
    // How many steps of the wheel came to the host, from a control or not.
    int Wheels() const { return wheels_; }

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override {
        switch (message) {
            case WM_CTLCOLORSTATIC:
                // Also behind a text, which a label writes on a cell of its own.
                SetBkColor(reinterpret_cast<HDC>(wParam), color_);
                return reinterpret_cast<LRESULT>(brush_);
            case WM_CTLCOLORBTN:
                return reinterpret_cast<LRESULT>(brush_);
            case WM_HSCROLL:
                scrolls_.push_back(LOWORD(wParam));
                return 0;
            case WM_MOUSEWHEEL:
                ++wheels_;
                return 0;
            case WM_DRAWITEM:
                // The field and the lines of an owner-drawn list, as a dialog
                // draws them.
                ui::DrawComboBoxItem(*reinterpret_cast<const DRAWITEMSTRUCT*>(lParam), nullptr, 4);
                return TRUE;
            default:
                return Window::OnMessage(message, wParam, lParam);
        }
    }

private:
    COLORREF color_;
    HBRUSH brush_;
    std::vector<int> scrolls_;
    int wheels_ = 0;
};

// Blending rounds a little differently from Mix.
bool Near(COLORREF actual, COLORREF expected) {
    return Apart(actual, expected) <= 1;
}

// Scribbles over the control on the screen, past its own painting.
void Deface(HWND control) {
    RECT client{};
    GetClientRect(control, &client);
    const HDC screen = GetDC(control);
    FillRect(screen, &client, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    ReleaseDC(control, screen);
}

// What a control on the host prints: the pixels of another color than the
// host's, and the box around them.
struct Printed {
    std::vector<COLORREF> written;
    RECT box{LONG_MAX, LONG_MAX, LONG_MIN, LONG_MIN};
};

Printed PrintOf(HWND control) {
    RECT client{};
    GetClientRect(control, &client);
    Canvas canvas(client.right, client.bottom);
    SendMessageW(control, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    Printed printed;
    const std::vector<DWORD> pixels = canvas.Pixels();
    for (LONG y = 0; y < client.bottom; ++y) {
        for (LONG x = 0; x < client.right; ++x) {
            const COLORREF color =
                test::ColorOfPixel(pixels[static_cast<size_t>(y) * client.right + x]);
            if (color != kHostColor) {
                printed.written.push_back(color);
                printed.box = {std::min(printed.box.left, x), std::min(printed.box.top, y),
                               std::max(printed.box.right, x + 1),
                               std::max(printed.box.bottom, y + 1)};
            }
        }
    }
    return printed;
}

// Two boxes around the same text in other colors: the faintest pixels at its
// edges may fall to the background in one of them.
bool NearlyTheSame(const RECT& one, const RECT& other) {
    return std::abs(one.left - other.left) <= 1 && std::abs(one.top - other.top) <= 1 &&
           std::abs(one.right - other.right) <= 1 && std::abs(one.bottom - other.bottom) <= 1;
}

struct TestSlider {
    HWND hwnd = nullptr;
    core::ValueSliderLayout layout;
    int width = 0;
    int height = 0;

    int Value() const { return static_cast<int>(SendMessageW(hwnd, TBM_GETPOS, 0, 0)); }
    int CenterOf(int value) const { return core::ValueSliderThumbCenter(layout, 0, 10, value); }
    void Mouse(UINT message, int x) const {
        SendMessageW(hwnd, message, message == WM_LBUTTONUP ? 0 : MK_LBUTTON,
                     MAKELPARAM(x, layout.centerY));
    }
};

// A slider from 0 to 10 at 5, the way a dialog makes one.
TestSlider MakeSlider(Host& host) {
    TestSlider slider;
    slider.hwnd = host.AddChild(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS, 10, 10);
    const int dpi = static_cast<int>(GetDpiForWindow(slider.hwnd));
    slider.width = MulDiv(148, dpi, 96);
    slider.height = MulDiv(core::kValueSliderHeight, dpi, 96);
    MoveWindow(slider.hwnd, 0, 0, slider.width, slider.height, FALSE);
    slider.layout = core::LayoutValueSlider({0, 0, slider.width, slider.height}, dpi);
    SendMessageW(slider.hwnd, TBM_SETRANGEMIN, FALSE, 0);
    SendMessageW(slider.hwnd, TBM_SETRANGEMAX, FALSE, 10);
    SendMessageW(slider.hwnd, TBM_SETPAGESIZE, 0, 1);
    SendMessageW(slider.hwnd, TBM_SETPOS, FALSE, 5);
    ui::StyleSlider(slider.hwnd);
    return slider;
}

struct Middle {
    double x = 0;
    double y = 0;
};

// Where the middle of what differs between two pictures lies, in pixels from
// their corner: the center of mass of the difference. Of two pictures of a
// shape on a white and on a black background, or of a shape in white and in
// black, the difference in each pixel is the share of it that the shape covers,
// or leaves uncovered.
Middle MiddleOfDifference(const Canvas& first, const Canvas& second, bool uncovered) {
    const std::vector<DWORD> one = first.Pixels();
    const std::vector<DWORD> other = second.Pixels();
    const int width = first.width();
    double x = 0;
    double y = 0;
    double total = 0;
    for (size_t i = 0; i < one.size(); ++i) {
        const int green = std::abs(static_cast<int>((one[i] >> 8) & 0xFF) -
                                   static_cast<int>((other[i] >> 8) & 0xFF));
        const double weight = uncovered ? 255 - green : green;
        x += weight * (static_cast<double>(static_cast<int>(i) % width) + 0.5);
        y += weight * (static_cast<double>(static_cast<int>(i) / width) + 0.5);
        total += weight;
    }
    return total > 0 ? Middle{x / total, y / total} : Middle{};
}

NMCUSTOMDRAW PrePaint(HWND button, const Canvas& canvas, UINT state) {
    NMCUSTOMDRAW draw{};
    draw.hdr.hwndFrom = button;
    draw.hdr.code = static_cast<UINT>(NM_CUSTOMDRAW);
    draw.dwDrawStage = CDDS_PREPAINT;
    draw.hdc = canvas.dc();
    draw.rc = canvas.rect();
    draw.uItemState = state;
    return draw;
}

}  // namespace

TEST(SliderThumbGoesWhereThePointerPresses) {
    Host host;
    CHECK(host.Create());
    const TestSlider slider = MakeSlider(host);
    CHECK(slider.Value() == 5);

    slider.Mouse(WM_LBUTTONDOWN, slider.CenterOf(8));
    CHECK(slider.Value() == 8);
    CHECK(host.SawScroll(TB_THUMBTRACK));
    CHECK(GetCapture() == slider.hwnd);

    // It follows the pointer, also beyond the ends of the track.
    slider.Mouse(WM_MOUSEMOVE, slider.CenterOf(2));
    CHECK(slider.Value() == 2);
    slider.Mouse(WM_MOUSEMOVE, slider.width * 3);
    CHECK(slider.Value() == 10);
    slider.Mouse(WM_MOUSEMOVE, -slider.width);
    CHECK(slider.Value() == 0);

    CHECK(!host.SawScroll(TB_ENDTRACK));
    slider.Mouse(WM_LBUTTONUP, 0);
    CHECK(GetCapture() != slider.hwnd);
    CHECK(host.SawScroll(TB_THUMBPOSITION) && host.SawScroll(TB_ENDTRACK));

    // Without the button held the pointer moves nothing.
    host.ForgetScrolls();
    SendMessageW(slider.hwnd, WM_MOUSEMOVE, 0,
                 MAKELPARAM(slider.CenterOf(6), slider.layout.centerY));
    CHECK(slider.Value() == 0);
    CHECK(!host.SawScroll(TB_THUMBTRACK));
    SendMessageW(slider.hwnd, WM_MOUSELEAVE, 0, 0);
}

// Windows moves its pointer to where a finger touches the screen and leaves it there, with
// moves of its own for it. The thumb would look as under a pointer until a mouse moves.
TEST(SliderThumbShowsNoPointerWhereAFingerLeftIt) {
    Host host;
    CHECK(host.Create());
    const TestSlider slider = MakeSlider(host);
    const auto painted = [&slider] {
        Canvas canvas(slider.width, slider.height);
        SendMessageW(slider.hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                     PRF_CLIENT);
        return canvas.Pixels();
    };
    const auto moveTo = [&slider](int x) {
        SendMessageW(slider.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, slider.layout.centerY));
    };
    // A press gives the slider the keyboard, which it may show: it has it from the start here.
    SetFocus(slider.hwnd);
    const auto resting = painted();
    // The mouse first: without this, the test would show nothing.
    moveTo(slider.CenterOf(5));
    REQUIRE(painted() != resting);
    SendMessageW(slider.hwnd, WM_MOUSELEAVE, 0, 0);
    REQUIRE(painted() == resting);

    {
        const test::AsAFinger finger;
        moveTo(slider.CenterOf(5));
        CHECK(painted() == resting);
        slider.Mouse(WM_LBUTTONDOWN, slider.CenterOf(5));
        CHECK(painted() != resting);  // held
        slider.Mouse(WM_LBUTTONUP, slider.CenterOf(5));
        CHECK(painted() == resting);
    }
    // The moves that Windows sends for the pointer that rests there are not marked.
    moveTo(slider.CenterOf(5));
    CHECK(painted() == resting);
    // A mouse that moves is a pointer again.
    moveTo(slider.CenterOf(5) + 1);
    CHECK(painted() != resting);
    SendMessageW(slider.hwnd, WM_MOUSELEAVE, 0, 0);
}

// A control that the program marks as under the pointer, as a list or a color.
TEST(ControlIsNotMarkedWhereAFingerLeftIt) {
    Host host;
    CHECK(host.Create());
    const HWND control = host.AddChild(WC_BUTTONW, L"", BS_OWNERDRAW, 60, 30);
    REQUIRE(control != nullptr);
    ui::TrackHover(control);
    const LPARAM on = MAKELPARAM(20, 10);
    // The mouse first: without this, the test would show nothing.
    SendMessageW(control, WM_MOUSEMOVE, 0, on);
    REQUIRE(ui::IsHovered(control));
    SendMessageW(control, WM_MOUSELEAVE, 0, 0);
    REQUIRE(!ui::IsHovered(control));

    {
        // A finger held on it, which is a right click when it goes.
        const test::AsAFinger finger;
        SendMessageW(control, WM_RBUTTONDOWN, MK_RBUTTON, on);
        SendMessageW(control, WM_RBUTTONUP, 0, on);
        CHECK(!ui::IsHovered(control));
    }
    SendMessageW(control, WM_MOUSEMOVE, 0, on);
    CHECK(!ui::IsHovered(control));
    // A mouse that moves is a pointer again, and a finger takes its mark away.
    SendMessageW(control, WM_MOUSEMOVE, 0, on + 1);
    CHECK(ui::IsHovered(control));
    {
        const test::AsAFinger finger;
        SendMessageW(control, WM_MOUSEMOVE, 0, on);
        CHECK(!ui::IsHovered(control));
    }
    SendMessageW(control, WM_MOUSEMOVE, 0, MAKELPARAM(40, 20));
    SendMessageW(control, WM_MOUSELEAVE, 0, 0);
}

// A button of Windows marks itself as under the pointer, and is kept from doing so for a
// finger.
TEST(ButtonOfWindowsIsNotHotWhereAFingerLeftIt) {
    Host host;
    CHECK(host.Create());
    const HWND button = host.AddChild(WC_BUTTONW, L"Button", BS_PUSHBUTTON, 90, 30);
    REQUIRE(button != nullptr);
    ui::KeepFingersFromHover(button);
    const LPARAM on = MAKELPARAM(20, 10);
    const auto state = [button] { return SendMessageW(button, BM_GETSTATE, 0, 0); };
    // The mouse first: without this, the test would show nothing.
    SendMessageW(button, WM_MOUSEMOVE, 0, on);
    REQUIRE((state() & BST_HOT) != 0);
    SendMessageW(button, WM_MOUSELEAVE, 0, 0);
    REQUIRE((state() & BST_HOT) == 0);

    {
        // A tap: the pointer goes there, and a button of the mouse goes down and up.
        const test::AsAFinger finger;
        SendMessageW(button, WM_MOUSEMOVE, 0, on);
        CHECK((state() & BST_HOT) == 0);
        SendMessageW(button, WM_LBUTTONDOWN, MK_LBUTTON, on);
        CHECK((state() & BST_PUSHED) != 0);
        // The button has to hear where a finger is that presses it.
        SendMessageW(button, WM_MOUSEMOVE, MK_LBUTTON, on);
        CHECK((state() & BST_PUSHED) != 0);
        SendMessageW(button, WM_LBUTTONUP, 0, on);
        CHECK((state() & (BST_PUSHED | BST_HOT)) == 0);
    }
    SendMessageW(button, WM_MOUSEMOVE, 0, on);
    CHECK((state() & BST_HOT) == 0);
    // A mouse that moves is a pointer again.
    SendMessageW(button, WM_MOUSEMOVE, 0, on + 1);
    CHECK((state() & BST_HOT) != 0);
    SendMessageW(button, WM_MOUSELEAVE, 0, 0);
}

TEST(SliderReportsOnlyChangesOfTheValue) {
    Host host;
    CHECK(host.Create());
    const TestSlider slider = MakeSlider(host);
    slider.Mouse(WM_LBUTTONDOWN, slider.CenterOf(5));
    CHECK(slider.Value() == 5);
    CHECK(!host.SawScroll(TB_THUMBTRACK));
    slider.Mouse(WM_LBUTTONUP, slider.CenterOf(5));
    CHECK(host.SawScroll(TB_ENDTRACK));
}

TEST(SliderKeepsTheKeyboardOfATrackbar) {
    Host host;
    CHECK(host.Create());
    const TestSlider slider = MakeSlider(host);
    SendMessageW(slider.hwnd, WM_KEYDOWN, VK_RIGHT, 0);
    CHECK(slider.Value() == 6);
    CHECK(host.SawScroll(TB_LINEDOWN));
    SendMessageW(slider.hwnd, WM_KEYDOWN, VK_END, 0);
    CHECK(slider.Value() == 10);
    SendMessageW(slider.hwnd, WM_KEYDOWN, VK_HOME, 0);
    CHECK(slider.Value() == 0);
}

TEST(SliderPaintsItsTrackUpToTheThumb) {
    Host host;
    CHECK(host.Create());
    const TestSlider slider = MakeSlider(host);
    const chrome::Palette palette = chrome::CurrentPalette();
    const core::ValueSliderLayout& layout = slider.layout;
    const int inset = layout.thumbSize / 2;

    Canvas canvas(slider.width, slider.height);
    SendMessageW(slider.hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    CHECK(canvas.At(0, 0) == kHostColor);
    CHECK(canvas.At(slider.width - 1, slider.height - 1) == kHostColor);
    CHECK(canvas.At(layout.track.left + inset, layout.centerY) == palette.control);
    CHECK(canvas.At(layout.track.right - inset, layout.centerY) == palette.track);
    // The thumb: a dot of the control color on a light disc.
    const COLORREF disc = palette.highContrast ? GetSysColor(COLOR_WINDOW) : RGB(255, 255, 255);
    CHECK(canvas.At(slider.CenterOf(5), layout.centerY) == palette.control);
    // Halfway between the dot and the edge: the border on the edge grows with
    // the display scale.
    const int dot = MulDiv(chrome::kSliderDot, static_cast<int>(GetDpiForWindow(slider.hwnd)), 96);
    const int halfway = (layout.thumbSize + dot) / 4;
    CHECK(canvas.At(slider.CenterOf(5) - halfway, layout.centerY) == disc);

    // At the lowest value nothing is filled.
    SendMessageW(slider.hwnd, TBM_SETPOS, TRUE, 0);
    SendMessageW(slider.hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    CHECK(canvas.At(slider.CenterOf(5), layout.centerY) == palette.track);
    CHECK(canvas.At(slider.CenterOf(0), layout.centerY) == palette.control);

    // A disabled slider gives up the control color.
    SendMessageW(slider.hwnd, TBM_SETPOS, TRUE, 10);
    EnableWindow(slider.hwnd, FALSE);
    SendMessageW(slider.hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    CHECK(canvas.At(layout.track.left + inset, layout.centerY) != palette.control);
    CHECK(canvas.At(slider.CenterOf(10), layout.centerY) != palette.control);
}

TEST(SliderShrinksTheDotOfAPressedThumb) {
    Host host;
    CHECK(host.Create());
    const TestSlider slider = MakeSlider(host);
    const chrome::Palette palette = chrome::CurrentPalette();
    const int dpi = static_cast<int>(GetDpiForWindow(slider.hwnd));
    // Inside the resting dot, 10 across, and outside the pressed one, 8 across.
    const int x = slider.CenterOf(5) + MulDiv(4, dpi, 96);

    Canvas canvas(slider.width, slider.height);
    SendMessageW(slider.hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    const COLORREF resting = canvas.At(x, slider.layout.centerY);
    slider.Mouse(WM_LBUTTONDOWN, slider.CenterOf(5));
    SendMessageW(slider.hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    const COLORREF pressed = canvas.At(x, slider.layout.centerY);
    slider.Mouse(WM_LBUTTONUP, slider.CenterOf(5));
    CHECK(resting != pressed);
    CHECK(canvas.At(slider.CenterOf(5), slider.layout.centerY) == palette.control);
}

// At rest, under the pointer and pressed, at every display scale, in a dialog
// and in the status bar. A disc and a dot of an odd and an even size have no
// middle in common on whole pixels, and a dot placed in whole pixels lay half a
// pixel aside, diagonally: its white ring was a pixel wider on two sides.
// Smoothing alone moves the middle of a shape by about a tenth of a pixel, the
// same for both: placed right, the two middles are 0.03 pixels apart at most.
TEST(SliderThumbHasItsDotInTheMiddleAtEveryScale) {
    chrome::Palette palette;  // as without a contrast theme, where the disc is of the paper
    palette.paper = RGB(255, 255, 255);
    constexpr int kMargin = 2;
    for (int dpi = 96; dpi <= 480; dpi += 4) {
        const int hairline = chrome::HairlineWidth(static_cast<UINT>(dpi));
        const int thumbs[] = {core::LayoutValueSlider({0, 0, 100, 100}, dpi).thumbSize,
                              core::LayoutStatusSlider({0, 0, 400, 100}, hairline, dpi).thumbSize};
        for (const int thumb : thumbs) {
            const int side = thumb + kMargin * 2;
            const RECT disc{kMargin, kMargin, kMargin + thumb, kMargin + thumb};
            for (const int logical :
                 {chrome::kSliderDot, chrome::kSliderDotHot, chrome::kSliderDotPressed}) {
                const int dot = MulDiv(logical, dpi, 96);
                const auto draw = [&](const Canvas& canvas, COLORREF background, COLORREF ink) {
                    chrome::FillSolidRect(canvas.dc(), canvas.rect(), background);
                    chrome::DrawSliderThumb(canvas.dc(), disc, dot, ink, palette, hairline);
                };
                const Canvas onWhite(side, side);
                const Canvas onBlack(side, side);
                const Canvas whiteDot(side, side);
                const Canvas blackDot(side, side);
                draw(onWhite, RGB(255, 255, 255), RGB(0, 0, 0));
                draw(onBlack, RGB(0, 0, 0), RGB(0, 0, 0));
                draw(whiteDot, RGB(0, 0, 0), RGB(255, 255, 255));
                draw(blackDot, RGB(0, 0, 0), RGB(0, 0, 0));
                const Middle whole = MiddleOfDifference(onWhite, onBlack, true);
                const Middle inner = MiddleOfDifference(whiteDot, blackDot, false);
                CHECK_FOR(std::abs(inner.x - whole.x) < 0.1 && std::abs(inner.y - whole.y) < 0.1,
                          std::format(L"{} DPI, a thumb of {} and a dot of {}: {:.2f}, {:.2f} "
                                      L"from the middle",
                                      dpi, thumb, dot, inner.x - whole.x, inner.y - whole.y));
            }
        }
    }
}

TEST(MainButtonIsFilledWithTheControlColor) {
    Host host;
    CHECK(host.Create());
    const HWND button = host.AddChild(WC_BUTTONW, L"OK", BS_DEFPUSHBUTTON, 90, 30);
    const chrome::Palette palette = chrome::CurrentPalette();
    Canvas canvas(90, 30);
    const LRESULT result = ui::DrawPushButton(PrePaint(button, canvas, 0), palette, true);
    if (palette.highContrast) {
        CHECK(result == CDRF_DODEFAULT);  // the system draws the button
        return;
    }
    CHECK(result == CDRF_SKIPDEFAULT);
    CHECK(canvas.At(8, 15) == palette.control);
    CHECK(canvas.At(82, 15) == palette.control);
    // The corners are rounded and show what lies behind the button.
    CHECK(canvas.At(0, 0) == kHostColor);
    CHECK(canvas.At(89, 29) == kHostColor);
    // The caption stands in the middle of the face.
    bool captionFound = false;
    for (int x = 30; x < 60 && !captionFound; ++x) {
        for (int y = 8; y < 22 && !captionFound; ++y) {
            captionFound = canvas.At(x, y) != palette.control;
        }
    }
    CHECK(captionFound);

    // Pressed and disabled, the button looks different.
    ui::DrawPushButton(PrePaint(button, canvas, CDIS_SELECTED), palette, true);
    CHECK(canvas.At(8, 15) != palette.control);
    ui::DrawPushButton(PrePaint(button, canvas, CDIS_DISABLED), palette, true);
    CHECK(canvas.At(8, 15) != palette.control);
}

TEST(PlainButtonIsALightFaceOnTheDialog) {
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    Host host(palette.base);
    CHECK(host.Create());
    const HWND button = host.AddChild(WC_BUTTONW, L"Cancel", BS_PUSHBUTTON, 90, 30);
    Canvas canvas(90, 30);
    CHECK(ui::DrawPushButton(PrePaint(button, canvas, 0), palette, false) == CDRF_SKIPDEFAULT);
    const COLORREF resting = canvas.At(8, 15);
    CHECK(Near(resting, chrome::Mix(palette.base, RGB(255, 255, 255), 179)));
    CHECK(canvas.At(0, 0) == palette.base);
    // The border is darker than the face, and darkest along the bottom.
    const int top = GetRValue(canvas.At(45, 0));
    const int bottom = GetRValue(canvas.At(45, 29));
    CHECK(top < GetRValue(resting));
    CHECK(bottom < top);

    ui::DrawPushButton(PrePaint(button, canvas, CDIS_HOT), palette, false);
    const COLORREF hot = canvas.At(8, 15);
    CHECK(hot != resting);
    ui::DrawPushButton(PrePaint(button, canvas, CDIS_SELECTED), palette, false);
    CHECK(canvas.At(8, 15) != resting && canvas.At(8, 15) != hot);
}

TEST(ButtonStatesStandWellApart) {
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    Host host(palette.base);
    CHECK(host.Create());
    const HWND button = host.AddChild(WC_BUTTONW, L"Cancel", BS_PUSHBUTTON, 90, 30);
    Canvas canvas(90, 30);
    for (const bool isMain : {false, true}) {
        const auto face = [&](UINT state) {
            ui::DrawPushButton(PrePaint(button, canvas, state), palette, isMain);
            return canvas.At(8, 15);
        };
        const COLORREF resting = face(0);
        const COLORREF hot = face(CDIS_HOT);
        const COLORREF pressed = face(CDIS_SELECTED);
        // Steps that the eye catches at once. The first version had 5 and 6
        // levels between these states, which went unnoticed.
        CHECK(Apart(hot, resting) >= 16);
        CHECK(Apart(pressed, resting) >= 16);
        CHECK(Apart(pressed, hot) >= 12);
    }
}

TEST(EveryButtonMarksTheFocusWithTheSameRing) {
    const chrome::Palette palette = chrome::CurrentPalette();
    Host host(palette.base);
    CHECK(host.Create());
    const HWND button = host.AddChild(WC_BUTTONW, L"OK", BS_PUSHBUTTON, 90, 30);
    const auto font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    const core::Color face{255, GetRValue(palette.base), GetGValue(palette.base),
                           GetBValue(palette.base)};
    Canvas canvas(90, 30);
    // The ring: the outermost pixels in the middle of every side.
    const auto ringed = [&] {
        return canvas.At(45, 0) == palette.text && canvas.At(45, 29) == palette.text &&
               canvas.At(0, 15) == palette.text && canvas.At(89, 15) == palette.text;
    };
    const auto push = [&](UINT state) {
        ui::DrawPushButton(PrePaint(button, canvas, state), palette, false);
        return ringed();
    };
    const auto tool = [&](UINT state) {
        ui::DrawToolButton(PrePaint(button, canvas, state), ui::ToolIcon::AlignLeft, L"Left", font,
                           GetDpiForWindow(button), face);
        return ringed();
    };

    host.ShowKeyboardCues(true);
    CHECK(tool(CDIS_FOCUS));
    CHECK(!tool(0));
    if (!palette.highContrast) {  // otherwise the system draws the push buttons
        CHECK(push(CDIS_FOCUS));
        CHECK(!push(0));
    }
    // Until the keyboard has been used, nothing is marked.
    host.ShowKeyboardCues(false);
    CHECK(!tool(CDIS_FOCUS));
    CHECK(!push(CDIS_FOCUS));
}

TEST(SegmentsShareOneOutlineRoundedAtItsEnds) {
    const chrome::Palette palette = chrome::CurrentPalette();
    Host host(palette.base);
    CHECK(host.Create());
    const int dpi = static_cast<int>(GetDpiForWindow(host.hwnd()));
    const auto px = [dpi](int logical) { return MulDiv(logical, dpi, 96); };
    const int width = px(40);
    const int height = px(30);
    const HWND button =
        host.AddChild(WC_BUTTONW, L"Left", BS_CHECKBOX | BS_PUSHLIKE, width, height);
    Canvas canvas(width, height);
    // The last column and row, and the middle ones.
    const int right = width - 1;
    const int bottom = height - 1;
    const int middleX = width / 2;
    const int middleY = height / 2;
    const auto draw = [&](ui::SegmentPlace place, UINT state) {
        CHECK(ui::DrawSegmentButton(PrePaint(button, canvas, state), ui::ToolIcon::AlignLeft, place,
                                    palette) == CDRF_SKIPDEFAULT);
    };
    // The face, away from the icon in the middle and from the edges: the middle of the circle
    // that rounds a corner (kSegmentRadius in tool_button.cpp), which its line does not reach.
    const auto face = [&] { return canvas.At(px(4), px(4)); };

    // Only the outer corners of the control are rounded.
    draw(ui::SegmentPlace::First, 0);
    const COLORREF resting = face();
    CHECK(canvas.At(0, 0) == palette.base);
    CHECK(canvas.At(0, bottom) == palette.base);
    CHECK(canvas.At(right, 0) != palette.base);
    // The first button draws the left edge, the others leave it to a neighbor.
    CHECK(canvas.At(0, middleY) != resting);
    CHECK(canvas.At(right, middleY) != resting);
    draw(ui::SegmentPlace::Middle, 0);
    CHECK(canvas.At(0, 0) != palette.base);
    CHECK(canvas.At(right, bottom) != palette.base);
    CHECK(canvas.At(0, middleY) == resting);
    CHECK(canvas.At(right, middleY) != resting);
    draw(ui::SegmentPlace::Last, 0);
    CHECK(canvas.At(0, 0) != palette.base);
    CHECK(canvas.At(right, 0) == palette.base);
    CHECK(canvas.At(right, bottom) == palette.base);
    CHECK(canvas.At(0, middleY) == resting);
    // The icon stands in the middle.
    bool iconFound = false;
    for (int x = px(12); x < px(28) && !iconFound; ++x) {
        for (int y = px(8); y < px(22) && !iconFound; ++y) {
            iconFound = Apart(canvas.At(x, y), resting) > 100;
        }
    }
    CHECK(iconFound);

    // The states stand apart, and the chosen one differs from them all.
    draw(ui::SegmentPlace::Middle, CDIS_HOT);
    const COLORREF hot = face();
    draw(ui::SegmentPlace::Middle, CDIS_SELECTED);
    const COLORREF pressed = face();
    SendMessageW(button, BM_SETCHECK, BST_CHECKED, 0);
    draw(ui::SegmentPlace::Middle, 0);
    const COLORREF checked = face();
    draw(ui::SegmentPlace::Middle, CDIS_HOT);
    const COLORREF checkedHot = face();
    CHECK(checked != resting && checked != hot && checked != pressed);
    if (!palette.highContrast) {  // there the colors are the theme's own
        CHECK(Apart(hot, resting) >= 16);
        CHECK(Apart(pressed, hot) >= 12);
        CHECK(Apart(checked, resting) >= 16);
        CHECK(Apart(checked, hot) >= 16);
        CHECK(Apart(checked, pressed) >= 16);
        CHECK(Apart(checkedHot, checked) >= 12);
    }

    // The focus is marked by the ring of the other controls.
    host.ShowKeyboardCues(true);
    draw(ui::SegmentPlace::Middle, CDIS_FOCUS);
    CHECK(canvas.At(middleX, 0) == palette.text && canvas.At(0, middleY) == palette.text);
    host.ShowKeyboardCues(false);
    draw(ui::SegmentPlace::Middle, CDIS_FOCUS);
    CHECK(canvas.At(middleX, 0) != palette.text);

    NMCUSTOMDRAW later = PrePaint(button, canvas, 0);
    later.dwDrawStage = CDDS_POSTPAINT;
    CHECK(ui::DrawSegmentButton(later, ui::ToolIcon::Bold, ui::SegmentPlace::First, palette) ==
          CDRF_DODEFAULT);
}

TEST(SegmentWithAnArrowTellsWhetherItHasAListToOpen) {
    const chrome::Palette palette = chrome::CurrentPalette();
    Host host(palette.base);
    CHECK(host.Create());
    const int dpi = static_cast<int>(GetDpiForWindow(host.hwnd()));
    const int width = MulDiv(44, dpi, 96);
    const int height = MulDiv(26, dpi, 96);
    const HWND button = host.AddChild(WC_BUTTONW, L"", BS_CHECKBOX | BS_PUSHLIKE, width, height);
    Canvas canvas(width, height);
    const auto draw = [&](ui::SegmentArrow arrow, bool open = false, UINT state = 0) {
        ui::DrawSegmentButton(PrePaint(button, canvas, state), ui::ToolIcon::Bold,
                              ui::SegmentPlace::First, palette, arrow, open);
    };
    const auto face = [&] { return canvas.At(4, 4); };
    // What is drawn on the face, its edges left out: the columns that the
    // drawing spans.
    struct Drawing {
        int left = 0;
        int right = 0;
    };
    const int edge = MulDiv(4, dpi, 96);
    const auto drawing = [&] {
        Drawing found{width, 0};
        const COLORREF back = face();
        for (int x = edge; x < width - edge; ++x) {
            for (int y = edge; y < height - edge; ++y) {
                if (Apart(canvas.At(x, y), back) > 40) {
                    found.left = std::min(found.left, x);
                    found.right = std::max(found.right, x);
                }
            }
        }
        return found;
    };

    // Without an arrow the letter stands in the middle.
    draw(ui::SegmentArrow::None);
    const Drawing alone = drawing();
    CHECK(std::abs((alone.left + alone.right) / 2 - width / 2) <= MulDiv(2, dpi, 96));
    // With one it moves aside, and the two stand in the middle together.
    draw(ui::SegmentArrow::Shown);
    const Drawing shown = drawing();
    CHECK(shown.left < alone.left);
    CHECK(shown.right > alone.right + MulDiv(4, dpi, 96));
    CHECK(std::abs((shown.left + shown.right) / 2 - width / 2) <= MulDiv(2, dpi, 96));

    // While its list is open, the segment stays pressed, and keeps the mark
    // of the focus that the list has taken. The face is looked at without
    // that mark: a new window shows it if the keyboard was used last, and at
    // 125 % the inner ring of the mark crosses the point looked at.
    host.ShowKeyboardCues(false);
    draw(ui::SegmentArrow::Shown, false, CDIS_SELECTED);
    const COLORREF pressed = face();
    draw(ui::SegmentArrow::Shown, false);
    const COLORREF resting = face();
    draw(ui::SegmentArrow::Shown, true);
    CHECK(face() == pressed && pressed != resting);
    host.ShowKeyboardCues(true);
    draw(ui::SegmentArrow::Shown, true);
    CHECK(canvas.At(width / 2, 0) == palette.text && canvas.At(0, height / 2) == palette.text);
    draw(ui::SegmentArrow::Shown, false);
    CHECK(canvas.At(width / 2, 0) != palette.text);
    host.ShowKeyboardCues(false);
    draw(ui::SegmentArrow::Shown, true);
    CHECK(canvas.At(width / 2, 0) != palette.text);
}

TEST(CheckBoxIsDrawnAnewForEveryScale) {
    const chrome::Palette palette = chrome::CurrentPalette();
    const ui::CheckBoxStatus checked{ui::CheckMark::Check, false, false, false};
    const auto render = [&](Canvas& canvas, int side, UINT dpi) {
        const RECT all = canvas.rect();
        const HBRUSH back = CreateSolidBrush(palette.base);
        FillRect(canvas.dc(), &all, back);
        DeleteObject(back);
        ui::PaintCheckBoxMark(canvas.dc(), RECT{0, 0, side, side}, checked, palette.base, palette,
                              dpi);
    };
    Canvas single(16, 16);
    render(single, 16, 96);
    Canvas twice(32, 32);
    render(twice, 32, 192);
    // The box is filled, with a mark of another color on it.
    CHECK(single.At(3, 3) == palette.control);
    CHECK(twice.At(6, 6) == palette.control);
    CHECK(twice.At(0, 0) == palette.base);  // the corner is rounded

    // A picture stretched to twice its size is made of blocks of two by two
    // equal pixels. One drawn for the scale has smooth edges, which are not.
    const std::vector<DWORD> pixels = twice.Pixels();
    int blocksWithDetail = 0;
    int unlikeTheStretched = 0;
    for (int y = 0; y < 32; y += 2) {
        for (int x = 0; x < 32; x += 2) {
            const DWORD first = pixels[static_cast<size_t>(y) * 32 + x];
            blocksWithDetail += first != pixels[static_cast<size_t>(y) * 32 + x + 1] ||
                                first != pixels[static_cast<size_t>(y + 1) * 32 + x] ||
                                first != pixels[static_cast<size_t>(y + 1) * 32 + x + 1];
            unlikeTheStretched += twice.At(x, y) != single.At(x / 2, y / 2);
        }
    }
    CHECK(blocksWithDetail >= 20);
    CHECK(unlikeTheStretched >= 10);
}

TEST(CheckBoxShowsItsStateItsCaptionAndTheFocus) {
    const chrome::Palette palette = chrome::CurrentPalette();
    Host host(palette.base);
    CHECK(host.Create());
    const HWND box = host.AddChild(WC_BUTTONW, L"Preview", BS_AUTO3STATE, 220, 30);
    const int dpi = static_cast<int>(GetDpiForWindow(box));
    const int height = MulDiv(ui::kCheckBoxHeight, dpi, 96);
    const int side = MulDiv(ui::kCheckBoxSide, dpi, 96);
    const int left = MulDiv(ui::kCheckBoxPadding, dpi, 96);
    const int top = (height - side) / 2;
    const int width = MulDiv(220, dpi, 96);
    MoveWindow(box, 0, 0, width, height, FALSE);
    Canvas canvas(width, height);
    const auto draw = [&](UINT state) {
        CHECK(ui::DrawCheckBox(PrePaint(box, canvas, state), palette) == CDRF_SKIPDEFAULT);
    };
    // The face of the box away from its mark, and a place on its middle line
    // that the dash of the third state covers and the tick does not.
    const auto face = [&] { return canvas.At(left + side / 5, top + side / 5); };
    const auto dashPlace = [&] { return canvas.At(left + side * 13 / 32, top + side / 2); };

    draw(0);
    const COLORREF empty = face();
    CHECK(canvas.At(0, 0) == palette.base);
    CHECK(dashPlace() == empty);
    // The caption stands after the box.
    bool captionFound = false;
    for (int x = left + side + 4; x < left + side + 60 && !captionFound; ++x) {
        for (int y = 4; y < height - 4 && !captionFound; ++y) {
            captionFound = Apart(canvas.At(x, y), palette.base) > 60;
        }
    }
    CHECK(captionFound);

    SendMessageW(box, BM_SETCHECK, BST_CHECKED, 0);
    draw(0);
    CHECK(face() == palette.control);
    CHECK(dashPlace() == palette.control);
    // Somewhere on the box is the tick, in the color for marks.
    bool tickFound = false;
    for (int x = left; x < left + side && !tickFound; ++x) {
        for (int y = top; y < top + side && !tickFound; ++y) {
            tickFound = Apart(canvas.At(x, y), palette.onControl) <= 8;
        }
    }
    CHECK(tickFound);
    SendMessageW(box, BM_SETCHECK, BST_INDETERMINATE, 0);
    draw(0);
    CHECK(face() == palette.control);
    CHECK(Apart(dashPlace(), palette.onControl) < Apart(dashPlace(), palette.control));

    if (!palette.highContrast) {  // there the colors are the theme's own
        const COLORREF marked = face();
        draw(CDIS_HOT);
        const COLORREF markedHot = face();
        draw(CDIS_SELECTED);
        CHECK(Apart(markedHot, marked) >= 16 && Apart(face(), marked) >= 16);
        SendMessageW(box, BM_SETCHECK, BST_UNCHECKED, 0);
        draw(CDIS_HOT);
        const COLORREF emptyHot = face();
        draw(CDIS_SELECTED);
        CHECK(Apart(emptyHot, empty) >= 16 && Apart(face(), emptyHot) >= 12);
        draw(CDIS_DISABLED);
        CHECK(face() != empty);
    }

    // The focus is marked by the ring of the other controls, around the box
    // and the caption and not around the room left after them.
    const auto ringAt = [&](int x, int y) { return canvas.At(x, y) == palette.text; };
    host.ShowKeyboardCues(true);
    draw(CDIS_FOCUS);
    CHECK(ringAt(left + side, 0) && ringAt(left + side, height - 1) && ringAt(0, height / 2));
    CHECK(!ringAt(width - 1, height / 2) && !ringAt(width - 40, 0));
    host.ShowKeyboardCues(false);
    draw(CDIS_FOCUS);
    CHECK(!ringAt(left + side, 0));

    NMCUSTOMDRAW later = PrePaint(box, canvas, 0);
    later.dwDrawStage = CDDS_POSTPAINT;
    CHECK(ui::DrawCheckBox(later, palette) == CDRF_DODEFAULT);
    CHECK(ui::CheckBoxWidth(50) ==
          ui::kCheckBoxPadding + ui::kCheckBoxSide + ui::kCheckBoxGap + 50 + ui::kCheckBoxTail);
}

// The system embosses the text of a disabled label: in its shadow color, with a
// white copy a pixel lower and without smoothing. The label writes it itself.
TEST(DisabledLabelWritesItsTextWhereItStandsInTheDisabledColor) {
    const COLORREF ink = chrome::DisabledText(chrome::CurrentPalette());
    const bool ran = OnHiddenDesktop([ink] {
        Host host;
        CHECK(host.Create());
        // Letters with bars across, which are whole pixels of the ink at any
        // smoothing, and the style of a dialog's labels.
        const HWND label =
            host.AddChild(WC_STATICW, L"TEXT FILE", SS_NOPREFIX | SS_CENTERIMAGE, 10, 10);
        SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),
                     FALSE);
        ui::StyleLabel(label);
        const int dpi = static_cast<int>(GetDpiForWindow(label));
        const int width = MulDiv(120, dpi, 96);
        const int height = MulDiv(24, dpi, 96);
        MoveWindow(label, 0, 0, width, height, FALSE);

        const Printed enabled = PrintOf(label);
        REQUIRE(!enabled.written.empty());

        EnableWindow(label, FALSE);
        const Printed disabled = PrintOf(label);
        REQUIRE(!disabled.written.empty());
        // Where the system wrote the text of the enabled label.
        CHECK(NearlyTheSame(disabled.box, enabled.box));
        // Every pixel is a blend of the ink and the background, and the ink is
        // there itself.
        int blended = 0;
        int inked = 0;
        for (const COLORREF color : disabled.written) {
            blended += test::IsBlendOf(color, ink, kHostColor);
            inked += Apart(color, ink) <= 2;
        }
        CHECK_EQ(blended, static_cast<int>(disabled.written.size()));
        CHECK(inked >= 5);

        // On the screen too, and at once.
        host.Show(width, height);
        PaintPending();
        CHECK(StalePixels(label) == 0);
        EnableWindow(label, TRUE);
        PaintPending();
        CHECK(StalePixels(label) == 0);
        EnableWindow(label, FALSE);
        PaintPending();
        CHECK(StalePixels(label) == 0);

        // Enabled again, the label is the system's: its text is black, as no
        // color was given to it.
        EnableWindow(label, TRUE);
        const Printed again = PrintOf(label);
        CHECK(std::ranges::any_of(again.written,
                                  [](COLORREF color) { return Apart(color, RGB(0, 0, 0)) <= 2; }));
    });
    CHECK(ran);
}

// However a label lays out its text, the disabled text stands where the system
// writes the enabled one. A label that shows no text is left to the system.
TEST(DisabledLabelKeepsThePlaceOfItsTextInEveryLayout) {
    Host host;
    CHECK(host.Create());
    const auto font = reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT));
    const int dpi = static_cast<int>(GetDpiForWindow(host.hwnd()));
    const auto px = [dpi](int logical) { return MulDiv(logical, dpi, 96); };
    const auto make = [&](const wchar_t* text, DWORD style, int width) {
        const HWND label = host.AddChild(WC_STATICW, text, style, 10, 10);
        SendMessageW(label, WM_SETFONT, font, FALSE);
        MoveWindow(label, 0, 0, px(width), px(40), FALSE);
        return label;
    };
    constexpr wchar_t kLong[] = L"TEXT FILE TEXT FILE TEXT FILE";
    const struct {
        const wchar_t* name;
        const wchar_t* text;
        DWORD style;
        int width;
    } layouts[] = {
        {L"left", L"TEXT FILE", SS_LEFT, 160},
        {L"centered", L"TEXT FILE", SS_CENTER, 160},
        {L"right", L"TEXT FILE", SS_RIGHT, 160},
        {L"right, in the middle of the height", L"TEXT FILE", SS_RIGHT | SS_CENTERIMAGE, 160},
        {L"wrapped", kLong, SS_LEFT, 70},
        {L"never wrapped", kLong, SS_LEFTNOWORDWRAP, 70},
        {L"cut at the end", kLong, SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS, 70},
        {L"cut at a word", kLong, SS_LEFT | SS_CENTERIMAGE | SS_WORDELLIPSIS, 70},
        {L"cut in a path", L"C:\\TEXT\\FILE\\TEXT\\FILE\\TEXT.TXT",
         SS_LEFT | SS_CENTERIMAGE | SS_PATHELLIPSIS, 70},
        {L"with an access letter", L"&TEXT FILE", SS_LEFT, 160},
    };
    for (const bool lettersHidden : {false, true}) {
        for (const auto& layout : layouts) {
            const std::wstring name =
                std::format(L"{}, {}", layout.name, lettersHidden ? L"letters hidden" : L"shown");
            const HWND label = make(layout.text, layout.style, layout.width);
            SendMessageW(label, WM_UPDATEUISTATE,
                         MAKEWPARAM(lettersHidden ? UIS_SET : UIS_CLEAR, UISF_HIDEACCEL), 0);
            ui::StyleLabel(label);
            const Printed enabled = PrintOf(label);
            EnableWindow(label, FALSE);
            const Printed disabled = PrintOf(label);
            CHECK_FOR(!enabled.written.empty(), name);
            CHECK_FOR(NearlyTheSame(disabled.box, enabled.box), name);
            DestroyWindow(label);
        }
    }

    // A frame: the program draws no text, and leaves it as the system draws it.
    const HWND own = make(L"", SS_ETCHEDFRAME, 40);
    const HWND systems = make(L"", SS_ETCHEDFRAME, 40);
    ui::StyleLabel(own);
    EnableWindow(own, FALSE);
    EnableWindow(systems, FALSE);
    const Printed ownFrame = PrintOf(own);
    CHECK(!ownFrame.written.empty());
    CHECK(ownFrame.written == PrintOf(systems).written);
}

TEST(SliderIsWholeOnTheScreenAfterEveryMove) {
    const bool ran = OnHiddenDesktop([] {
        Host host;
        CHECK(host.Create());
        const TestSlider slider = MakeSlider(host);
        host.Show(slider.width, slider.height);
        PaintPending();
        CHECK(StalePixels(slider.hwnd) == 0);

        // Asked for a corner alone, the slider still paints all of itself. The
        // trackbar inside it asks just for the places of its own thumb.
        Deface(slider.hwnd);
        CHECK(StalePixels(slider.hwnd) > 0);
        const RECT corner{0, 0, 3, 3};
        InvalidateRect(slider.hwnd, &corner, FALSE);
        UpdateWindow(slider.hwnd);
        CHECK(StalePixels(slider.hwnd) == 0);

        // A drag: every move shows at once, with no pieces of the old thumb
        // left until a later paint. Meanwhile the parent may be busy for long.
        slider.Mouse(WM_LBUTTONDOWN, slider.CenterOf(5));
        for (const int value : {6, 9, 2, 10, 0}) {
            PaintPending();
            slider.Mouse(WM_MOUSEMOVE, slider.CenterOf(value));
            CHECK(slider.Value() == value);
            CHECK(StalePixels(slider.hwnd) == 0);
        }
        slider.Mouse(WM_LBUTTONUP, 0);
        CHECK(StalePixels(slider.hwnd) == 0);

        // The same with the focus mark around the thumb, and by the keyboard.
        SetFocus(slider.hwnd);
        CHECK(GetFocus() == slider.hwnd);
        PaintPending();
        SendMessageW(slider.hwnd, WM_KEYDOWN, VK_RIGHT, 0);
        CHECK(slider.Value() == 1);
        CHECK(StalePixels(slider.hwnd) == 0);
        slider.Mouse(WM_LBUTTONDOWN, slider.CenterOf(1));
        PaintPending();
        slider.Mouse(WM_MOUSEMOVE, slider.CenterOf(7));
        CHECK(StalePixels(slider.hwnd) == 0);
        slider.Mouse(WM_LBUTTONUP, 0);
    });
    CHECK(ran);
}

TEST(SliderFocusMarkIsWholeAlsoInALowControl) {
    const bool ran = OnHiddenDesktop([] {
        Host host;
        CHECK(host.Create());
        const TestSlider slider = MakeSlider(host);
        const chrome::Palette palette = chrome::CurrentPalette();
        const int dpi = static_cast<int>(GetDpiForWindow(slider.hwnd));
        const int ring = MulDiv(2, dpi, 96);
        // The standard height, and one pixel less than the thumb with the full
        // reach of its mark needs, which rounding at 125% once came to.
        const int needed = core::ScaleForDpi(core::kValueSliderThumb, dpi) +
                           core::ScaleForDpi(core::kValueSliderFocusReach, dpi) * 2;
        for (const int height : {slider.height, needed - 1}) {
            MoveWindow(slider.hwnd, 0, 0, slider.width, height, FALSE);
            host.Show(slider.width, height);
            SetFocus(slider.hwnd);
            CHECK(GetFocus() == slider.hwnd);
            const core::ValueSliderLayout layout =
                core::LayoutValueSlider({0, 0, slider.width, height}, dpi);
            const core::ScreenRect thumb =
                core::ValueSliderThumbRect(layout, 0, 10, 5, layout.thumbSize);
            const int top = thumb.top - layout.focusReach;
            const int bottom = thumb.bottom + layout.focusReach;
            CHECK(top >= 0 && bottom <= height);

            Canvas canvas(slider.width, height);
            SendMessageW(slider.hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_CLIENT);
            // The ring is there above the thumb and below it alike.
            const int x = (thumb.left + thumb.right) / 2;
            const auto isRing = [&](int y) {
                const COLORREF pixel = canvas.At(x, y);
                return Apart(pixel, palette.text) < Apart(pixel, kHostColor);
            };
            CHECK(isRing(top + ring / 2));
            CHECK(isRing(bottom - 1 - ring / 2));
        }
    });
    CHECK(ran);
}

TEST(ComboBoxWearsTheFocusRingOfTheOtherControls) {
    const chrome::Palette palette = chrome::CurrentPalette();
    DRAWITEMSTRUCT field{};
    field.itemState = ODS_COMBOBOXEDIT | ODS_SELECTED | ODS_FOCUS;
    CHECK(ui::HasPlainComboBoxField(field) == !palette.highContrast);
    field.itemState = ODS_SELECTED | ODS_FOCUS;  // a line of the open list
    CHECK(!ui::HasPlainComboBoxField(field));
    if (palette.highContrast) {
        return;  // the system draws the control and its focus
    }
    const bool ran = OnHiddenDesktop([&palette] {
        Host host(palette.base);
        CHECK(host.Create());
        // Drawn by its owner, like the list of fonts: for such a list the
        // system leaves the DC clipped to the field, which would cut the ring.
        const HWND comboBox = host.AddChild(
            WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 160, 200);
        SendMessageW(comboBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"One"));
        SendMessageW(comboBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Two"));
        SendMessageW(comboBox, CB_SETCURSEL, 0, 0);
        ui::StyleComboBox(comboBox);
        RECT client{};
        GetClientRect(comboBox, &client);
        const int width = client.right;
        const int height = client.bottom;
        host.Show(width, height);
        PaintPending();

        Canvas canvas(width, height);
        const auto ringed = [&] {
            SendMessageW(comboBox, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_CLIENT);
            return canvas.At(width / 2, 0) == palette.text &&
                   canvas.At(width / 2, height - 1) == palette.text &&
                   canvas.At(0, height / 2) == palette.text &&
                   canvas.At(width - 1, height / 2) == palette.text;
        };
        CHECK(!ringed());
        CHECK(StalePixels(comboBox) == 0);

        // The ring comes with the focus, on the screen too and at once.
        SetFocus(comboBox);
        CHECK(GetFocus() == comboBox);
        CHECK(ringed());
        CHECK(StalePixels(comboBox) == 0);
        // It stays whole when the control redraws its field alone.
        PaintPending();
        SendMessageW(comboBox, WM_KEYDOWN, VK_DOWN, 0);
        CHECK(SendMessageW(comboBox, CB_GETCURSEL, 0, 0) == 1);
        PaintPending();
        CHECK(ringed());
        CHECK(StalePixels(comboBox) == 0);
        // Not shown until the keyboard has been used.
        host.ShowKeyboardCues(false);
        CHECK(!ringed());
        CHECK(StalePixels(comboBox) == 0);
        host.ShowKeyboardCues(true);
        CHECK(ringed());

        SetFocus(host.hwnd());
        CHECK(!ringed());
        CHECK(StalePixels(comboBox) == 0);
    });
    CHECK(ran);
}

TEST(ComboBoxAnswersThePointerLikeAButton) {
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;  // the system draws the control there
    }
    const bool ran = OnHiddenDesktop([&palette] {
        Host host(palette.base);
        CHECK(host.Create());
        const HWND comboBox = host.AddChild(
            WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 160, 200);
        SendMessageW(comboBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"One"));
        SendMessageW(comboBox, CB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(L"A line that is far too long for this field"));
        SendMessageW(comboBox, CB_SETCURSEL, 0, 0);
        ui::StyleComboBox(comboBox);
        RECT client{};
        GetClientRect(comboBox, &client);
        const int width = client.right;
        const int height = client.bottom;
        host.Show(width, height);
        host.ShowKeyboardCues(false);
        PaintPending();

        const int dpi = static_cast<int>(GetDpiForWindow(comboBox));
        const auto px = [dpi](int logical) { return MulDiv(logical, dpi, 96); };
        COMBOBOXINFO parts{sizeof(parts)};
        CHECK(GetComboBoxInfo(comboBox, &parts));
        // The field ends before the chevron, which has the rest up to the edge.
        const RECT field{parts.rcItem.left, parts.rcItem.top, width - px(20), parts.rcItem.bottom};
        const RECT beside{field.right, 0, width, height};
        // Past the short text of the field, and above the chevron beside it.
        const POINT inField{field.right - 3, height / 2};
        const POINT byChevron{width - px(12), 4};
        Canvas canvas(width, height);
        const auto print = [&] {
            SendMessageW(comboBox, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_CLIENT);
        };
        // The whole body has the color, the field that the owner draws too.
        const auto bodyIs = [&](COLORREF color) {
            print();
            return canvas.At(inField.x, inField.y) == color &&
                   canvas.At(byChevron.x, byChevron.y) == color;
        };
        const COLORREF rest = ui::PlainButtonColor({}, palette, palette.base);
        CHECK(Apart(rest, palette.hover) > 12);
        CHECK(Apart(palette.hover, palette.pressed) > 8);

        // At rest: the body of a button on the dialog, round at the corners,
        // with the chosen item and a chevron.
        CHECK(bodyIs(rest));
        CHECK(canvas.At(0, 0) == palette.base);
        CHECK(canvas.At(width - 1, height - 1) == palette.base);
        const auto inked = [&](const RECT& area) {
            for (int y = area.top; y < area.bottom; ++y) {
                for (int x = area.left; x < area.right; ++x) {
                    if (Apart(canvas.At(x, y), rest) > 60) {
                        return true;
                    }
                }
            }
            return false;
        };
        CHECK(inked(field));
        CHECK(StalePixels(comboBox) == 0);
        // The chevron stands in the middle of the height and well off the
        // right edge, where the control's own arrow would almost touch it.
        const auto inkBeside = [&] {
            RECT extent{width, height, 0, 0};
            for (int y = 0; y < height; ++y) {
                for (int x = beside.left; x < beside.right; ++x) {
                    if (Apart(canvas.At(x, y), rest) > 60) {
                        extent.left = std::min<LONG>(extent.left, x);
                        extent.top = std::min<LONG>(extent.top, y);
                        extent.right = std::max<LONG>(extent.right, x + 1);
                        extent.bottom = std::max<LONG>(extent.bottom, y + 1);
                    }
                }
            }
            return extent;
        };
        const RECT chevron = inkBeside();
        CHECK(chevron.right - chevron.left >= px(6));
        CHECK(width - chevron.right >= px(6) && width - chevron.right <= px(8));
        CHECK(chevron.left - beside.left >= 2);
        CHECK(std::abs((chevron.top + chevron.bottom) - height) <= 2);

        // Under the pointer, and all of it on the screen with the next paint.
        SendMessageW(comboBox, WM_MOUSEMOVE, 0, MAKELPARAM(10, 10));
        CHECK(bodyIs(palette.hover));
        UpdateWindow(comboBox);
        CHECK(StalePixels(comboBox) == 0);
        // The pointer is not really there, so the system reports it gone.
        PaintPending();
        CHECK(bodyIs(rest));
        CHECK(StalePixels(comboBox) == 0);

        // A pointer that the control hears of from outside itself, as it does
        // while it holds the mouse, is not over it.
        SendMessageW(comboBox, WM_MOUSEMOVE, 0, MAKELPARAM(10, height + 40));
        CHECK(bodyIs(rest));
        PaintPending();

        // Pressed for as long as the list is open.
        SendMessageW(comboBox, CB_SHOWDROPDOWN, TRUE, 0);
        CHECK(SendMessageW(comboBox, CB_GETDROPPEDSTATE, 0, 0) != 0);
        CHECK(bodyIs(palette.pressed));
        PaintPending();
        CHECK(StalePixels(comboBox) == 0);
        // The control draws the field alone when another line is chosen: in
        // the color of that moment.
        SendMessageW(comboBox, WM_KEYDOWN, VK_DOWN, 0);
        CHECK(SendMessageW(comboBox, CB_GETCURSEL, 0, 0) == 1);
        CHECK(StalePixels(comboBox) == 0);
        CHECK(bodyIs(palette.pressed));
        SendMessageW(comboBox, CB_SHOWDROPDOWN, FALSE, 0);
        CHECK(SendMessageW(comboBox, CB_GETDROPPEDSTATE, 0, 0) == 0);
        CHECK(bodyIs(rest));
        PaintPending();
        CHECK(StalePixels(comboBox) == 0);

        // A line longer than the field stops before the chevron, also when
        // the control draws the field by itself, past any painting.
        SendMessageW(comboBox, CB_SETCURSEL, 0, 0);
        PaintPending();
        print();
        const RECT nearChevron{field.right - px(12), field.top, field.right, field.bottom};
        CHECK(!inked(nearChevron));
        SendMessageW(comboBox, WM_KEYDOWN, VK_DOWN, 0);
        CHECK(SendMessageW(comboBox, CB_GETCURSEL, 0, 0) == 1);
        CHECK(StalePixels(comboBox) == 0);
        print();
        CHECK(inked(nearChevron));
        const RECT chevronThen = inkBeside();
        CHECK(EqualRect(&chevron, &chevronThen));
        // Whatever room the control gives the field, all of itself even, the
        // chevron stays whole.
        DRAWITEMSTRUCT wide{};
        wide.CtlType = ODT_COMBOBOX;
        wide.itemID = 1;
        wide.itemState = ODS_COMBOBOXEDIT;
        wide.hwndItem = comboBox;
        wide.hDC = canvas.dc();
        wide.rcItem = client;
        ui::DrawComboBoxItem(wide, nullptr, 4);
        const RECT chevronUnderWide = inkBeside();
        CHECK(EqualRect(&chevron, &chevronUnderWide));
        PaintPending();
        CHECK(StalePixels(comboBox) == 0);

        // A disabled list does not answer.
        EnableWindow(comboBox, FALSE);
        ui::ButtonState disabled;
        disabled.disabled = true;
        CHECK(bodyIs(ui::PlainButtonColor(disabled, palette, palette.base)));
        CHECK(StalePixels(comboBox) == 0);
    });
    CHECK(ran);
}

// Windows gives the wheel to the window under the pointer, so a list on a page
// that scrolls would change its choice on the way past.
TEST(ComboBoxTakesTheWheelOnlyWithTheFocus) {
    const bool ran = OnHiddenDesktop([] {
        Host host;
        CHECK(host.Create());
        const auto addList = [&host](DWORD style) {
            const HWND list = host.AddChild(WC_COMBOBOXW, L"", style | CBS_HASSTRINGS, 160, 200);
            for (const wchar_t* line : {L"One", L"Two", L"Three"}) {
                SendMessageW(list, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line));
            }
            SendMessageW(list, CB_SETCURSEL, 0, 0);
            return list;
        };
        const auto roll = [](HWND target) {
            SendMessageW(target, WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA), 0);
        };
        const auto chosen = [](HWND list) { return SendMessageW(list, CB_GETCURSEL, 0, 0); };

        const HWND comboBox = addList(CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED);
        ui::StyleComboBox(comboBox);
        host.Show(160, 80);
        PaintPending();

        // Under the pointer alone, the list keeps its choice and hands the
        // wheel on to its parent, which may scroll.
        SetFocus(host.hwnd());
        roll(comboBox);
        CHECK(chosen(comboBox) == 0);
        CHECK(host.Wheels() == 1);
        // With the focus, it takes the wheel as every list of Windows does.
        SetFocus(comboBox);
        CHECK(GetFocus() == comboBox);
        roll(comboBox);
        CHECK(chosen(comboBox) == 1);
        CHECK(host.Wheels() == 1);

        // A list with a field to type in, as the search of the help has, holds
        // the focus in that field, and the pointer may be over it.
        const HWND typed = addList(CBS_DROPDOWN);
        ui::TakeWheelOnlyWithFocus(typed);
        COMBOBOXINFO parts{sizeof(parts)};
        CHECK(GetComboBoxInfo(typed, &parts));
        CHECK(parts.hwndItem != nullptr);
        SetFocus(host.hwnd());
        roll(typed);
        roll(parts.hwndItem);
        CHECK(chosen(typed) == 0);
        CHECK(host.Wheels() == 3);
        SetFocus(parts.hwndItem);
        CHECK(GetFocus() == parts.hwndItem);
        roll(typed);
        CHECK(chosen(typed) == 1);
        CHECK(host.Wheels() == 3);
    });
    CHECK(ran);
}

// A line in the font of the dialogs stands where DrawText centers its cell, as
// it always has: only a line whose letters would be cut there moves.
TEST(ComboBoxLineStandsWhereItsCellIsCentered) {
    Host host;
    CHECK(host.Create());
    const HWND comboBox = host.AddChild(
        WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 160, 200);
    constexpr wchar_t kLine[] = L"Typography, quietly";
    SendMessageW(comboBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(kLine));
    // The fonts of the dialogs in English and in the languages that have their
    // own, at 9 points and 100%, 125%, 150% and 200%.
    for (const wchar_t* face :
         {L"Segoe UI", L"Yu Gothic UI", L"Microsoft YaHei UI", L"Malgun Gothic"}) {
        for (const int pixels : {12, 15, 18, 24}) {
            const HFONT font = CreateFontW(-pixels, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                           DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                           CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
            Canvas drawn(220, 60);
            Canvas centered(220, 60);
            const HGDIOBJ previous = SelectObject(centered.dc(), font);
            TEXTMETRICW metrics{};
            GetTextMetricsW(centered.dc(), &metrics);
            SetBkMode(centered.dc(), TRANSPARENT);
            SetTextColor(centered.dc(), GetSysColor(COLOR_WINDOWTEXT));
            for (int height = metrics.tmHeight; height <= metrics.tmHeight + 12; ++height) {
                DRAWITEMSTRUCT line{};
                line.CtlType = ODT_COMBOBOX;
                line.itemAction = ODA_DRAWENTIRE;
                line.hwndItem = comboBox;
                line.hDC = drawn.dc();
                line.rcItem = {0, 0, 220, height};
                ui::DrawComboBoxItem(line, font, 4);

                FillRect(centered.dc(), &line.rcItem, GetSysColorBrush(COLOR_WINDOW));
                RECT area{4, 0, 220, height};
                DrawTextW(centered.dc(), kLine, -1, &area,
                          DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                CHECK_FOR(drawn.Pixels() == centered.Pixels(), std::wstring(face) + L" " +
                                                                   std::to_wstring(pixels) + L"/" +
                                                                   std::to_wstring(height));
            }
            SelectObject(centered.dc(), previous);
            DeleteObject(font);
        }
    }
}

namespace {

constexpr int kLineInset = 4;
constexpr int kLineHeight = 30;

HFONT LineFont(const wchar_t* face) {
    return CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
}

// An owner-drawn list of one line, which the tests draw by themselves.
HWND ListOfOneLine(Host& host, const std::wstring& line) {
    const HWND comboBox = host.AddChild(
        WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 160, 200);
    SendMessageW(comboBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    return comboBox;
}

// That line over the whole canvas, in the font and written the way given.
void DrawLine(HWND comboBox, const Canvas& canvas, HFONT font, ui::ItemText writing) {
    DRAWITEMSTRUCT line{};
    line.CtlType = ODT_COMBOBOX;
    line.itemAction = ODA_DRAWENTIRE;
    line.hwndItem = comboBox;
    line.hDC = canvas.dc();
    line.rcItem = canvas.rect();
    ui::DrawComboBoxItem(line, font, kLineInset, writing);
}

bool HasEveryLetter(HFONT font, const std::wstring& text) {
    const Canvas canvas(8, 8);
    const HGDIOBJ previous = SelectObject(canvas.dc(), font);
    std::vector<WORD> glyphs(text.size());
    const DWORD found = GetGlyphIndicesW(canvas.dc(), text.c_str(), static_cast<int>(text.size()),
                                         glyphs.data(), GGI_MARK_NONEXISTING_GLYPHS);
    SelectObject(canvas.dc(), previous);
    return found != GDI_ERROR &&
           std::ranges::find(glyphs, static_cast<WORD>(0xFFFF)) == glyphs.end();
}

int WidthIn(HFONT font, const std::wstring& text) {
    const Canvas canvas(8, 8);
    const HGDIOBJ previous = SelectObject(canvas.dc(), font);
    SIZE size{};
    GetTextExtentPoint32W(canvas.dc(), text.c_str(), static_cast<int>(text.size()), &size);
    SelectObject(canvas.dc(), previous);
    return static_cast<int>(size.cx);
}

bool IsOfOneColor(const Canvas& canvas) {
    const std::vector<DWORD> pixels = canvas.Pixels();
    return std::ranges::all_of(pixels, [&pixels](DWORD pixel) { return pixel == pixels.front(); });
}

}  // namespace

// The lists of fonts have every line in a font of its own, thirty of them to a
// page. DrawTextW shapes its text, and that takes milliseconds in a font that
// the program has not written in before: the desktop waited for a tenth of a
// second and more when such a list opened.
TEST(ComboBoxWritesAPlainLineLetterAfterLetter) {
    Host host;
    CHECK(host.Create());
    const std::wstring text = L"Typography, quietly";
    const HWND comboBox = ListOfOneLine(host, text);
    for (const wchar_t* face : {L"Segoe UI", L"Verdana", L"Times New Roman", L"Courier New"}) {
        const HFONT font = LineFont(face);
        const Canvas plain(320, kLineHeight);
        const Canvas shaped(320, kLineHeight);
        {
            const test::DrawTextCalls calls;
            REQUIRE(calls.placed());
            DrawLine(comboBox, plain, font, ui::ItemText::Plain);
            CHECK_FOR(calls.count() == 0, face);
            DrawLine(comboBox, shaped, font, ui::ItemText::Shaped);
            CHECK_FOR(calls.count() == 1, face);
        }
        CHECK_FOR(!IsOfOneColor(plain), face);

        // The letters as the font has them, one after another, where DrawTextW
        // begins its text: with the cell of the font in the middle of the line.
        // A letter that leans out on the left ends at the inset, as in every
        // line: the T of Verdana does by a part of a pixel.
        const Canvas byHand(320, kLineHeight);
        const RECT all = byHand.rect();
        FillRect(byHand.dc(), &all, GetSysColorBrush(COLOR_WINDOW));
        const int saved = SaveDC(byHand.dc());
        SelectObject(byHand.dc(), font);
        TEXTMETRICW metrics{};
        GetTextMetricsW(byHand.dc(), &metrics);
        SetBkMode(byHand.dc(), TRANSPARENT);
        SetTextColor(byHand.dc(), GetSysColor(COLOR_WINDOWTEXT));
        IntersectClipRect(byHand.dc(), kLineInset, 0, all.right, all.bottom);
        ExtTextOutW(byHand.dc(), kLineInset, (kLineHeight - metrics.tmHeight) / 2, 0, nullptr,
                    text.c_str(), static_cast<UINT>(text.size()), nullptr);
        RestoreDC(byHand.dc(), saved);
        CHECK_FOR(plain.Pixels() == byHand.Pixels(), face);

        // In a font whose letters are all of one width, nothing is kerned or
        // joined, and both ways give the same line.
        if (std::wstring(face) == L"Courier New") {
            CHECK(plain.Pixels() == shaped.Pixels());
        }
        DeleteObject(font);
    }
}

// Windows takes a letter that the font lacks from another font. Written letter
// after letter, the name of a font of icons would be a row of empty boxes.
TEST(ComboBoxLeavesALineToWindowsWhenItsFontLacksALetter) {
    Host host;
    CHECK(host.Create());
    // The icons of Windows itself, which every Windows 10 and 11 has.
    const std::wstring text = L"Segoe MDL2 Assets";
    const HWND comboBox = ListOfOneLine(host, text);
    const HFONT font = LineFont(text.c_str());
    REQUIRE(!HasEveryLetter(font, text));
    const Canvas plain(320, kLineHeight);
    const Canvas shaped(320, kLineHeight);
    {
        const test::DrawTextCalls calls;
        REQUIRE(calls.placed());
        DrawLine(comboBox, plain, font, ui::ItemText::Plain);
        CHECK(calls.count() == 1);
    }
    DrawLine(comboBox, shaped, font, ui::ItemText::Shaped);
    CHECK(plain.Pixels() == shaped.Pixels());
    CHECK(!IsOfOneColor(plain));
    DeleteObject(font);
}

// Only DrawTextW ends a text with an ellipsis.
TEST(ComboBoxEndsAPlainLineThatIsTooLongWithAnEllipsis) {
    Host host;
    CHECK(host.Create());
    const std::wstring text = L"A line of plain letters";
    const HWND comboBox = ListOfOneLine(host, text);
    const HFONT font = LineFont(L"Courier New");
    const int width = WidthIn(font, text);
    REQUIRE(width > 100);

    // A line with just the room for its text is whole.
    const Canvas whole(kLineInset + width, kLineHeight);
    {
        const test::DrawTextCalls calls;
        REQUIRE(calls.placed());
        DrawLine(comboBox, whole, font, ui::ItemText::Plain);
        CHECK(calls.count() == 0);
    }
    // With one pixel less it is what Windows makes of it.
    const Canvas plain(kLineInset + width - 1, kLineHeight);
    const Canvas shaped(kLineInset + width - 1, kLineHeight);
    {
        const test::DrawTextCalls calls;
        DrawLine(comboBox, plain, font, ui::ItemText::Plain);
        CHECK(calls.count() == 1);
    }
    DrawLine(comboBox, shaped, font, ui::ItemText::Shaped);
    CHECK(plain.Pixels() == shaped.Pixels());
    // The ellipsis takes the place of more than one letter.
    const Canvas wholeAgain(kLineInset + width - 1, kLineHeight);
    BitBlt(wholeAgain.dc(), 0, 0, kLineInset + width - 1, kLineHeight, whole.dc(), 0, 0, SRCCOPY);
    CHECK(plain.Pixels() != wholeAgain.Pixels());
    DeleteObject(font);
}

// Hebrew is written from the right, and other scripts join their letters or
// put them onto one another: Windows knows how, the font alone does not.
TEST(ComboBoxLeavesALineOfAnotherScriptToWindows) {
    Host host;
    CHECK(host.Create());
    const std::wstring text{wchar_t{0x05D2}, wchar_t{0x05D5}, wchar_t{0x05E4}, wchar_t{0x05DF}};
    const HWND comboBox = ListOfOneLine(host, text);
    const HFONT font = LineFont(L"Arial");
    // The font has the letters, so the script alone decides.
    REQUIRE(HasEveryLetter(font, text));
    const Canvas plain(320, kLineHeight);
    const Canvas shaped(320, kLineHeight);
    {
        const test::DrawTextCalls calls;
        REQUIRE(calls.placed());
        DrawLine(comboBox, plain, font, ui::ItemText::Plain);
        CHECK(calls.count() == 1);
    }
    DrawLine(comboBox, shaped, font, ui::ItemText::Shaped);
    CHECK(plain.Pixels() == shaped.Pixels());
    CHECK(!IsOfOneColor(plain));
    DeleteObject(font);
}

TEST(EditBoxFrameIsARoundedOutlineWithALineBelow) {
    const chrome::Palette palette = chrome::CurrentPalette();
    constexpr COLORREF kField = RGB(255, 255, 255);
    const COLORREF outline = chrome::Mix(kField, RGB(0, 0, 0), ui::kButtonEdgeAlpha);
    // Drawn anew for every scale: a hairline and the line under a field that
    // has the keyboard both thicken with it.
    for (const int scale : {1, 2}) {
        const UINT dpi = static_cast<UINT>(96 * scale);
        const int width = 120 * scale;
        const int height = 24 * scale;
        const int middle = width / 2;
        const std::wstring at = scale == 1 ? L"100%" : L"200%";
        Canvas canvas(width, height);
        const auto paint = [&](bool disabled, bool focused) {
            ui::PaintEditBoxFrame(canvas.dc(), canvas.rect(),
                                  {kHostColor, kField, disabled, focused}, palette, dpi);
        };

        // At rest: the field with the outline of a resting button, round at the
        // corners, and along the bottom the dark hairline of the system's field.
        paint(false, false);
        CHECK_FOR(canvas.At(0, 0) == kHostColor, at);
        CHECK_FOR(canvas.At(width - 1, 0) == kHostColor, at);
        CHECK_FOR(canvas.At(0, height - 1) == kHostColor, at);
        CHECK_FOR(canvas.At(width - 1, height - 1) == kHostColor, at);
        CHECK_FOR(canvas.At(middle, height / 2) == kField, at);
        CHECK_FOR(Near(canvas.At(middle, 0), outline), at);
        CHECK_FOR(Near(canvas.At(middle, scale - 1), outline), at);
        CHECK_FOR(canvas.At(middle, scale) == kField, at);
        CHECK_FOR(Near(canvas.At(0, height / 2), outline), at);
        CHECK_FOR(Near(canvas.At(width - 1, height / 2), outline), at);
        const COLORREF restLine = canvas.At(middle, height - 1);
        CHECK_FOR(Apart(restLine, RGB(131, 131, 131)) <= 2, at);
        CHECK_FOR(canvas.At(middle, height - scale) == restLine, at);
        CHECK_FOR(canvas.At(middle, height - scale - 1) == kField, at);

        // With the keyboard: a thicker line in the control color, which ends
        // with the rounded corners. The rest of the outline stays.
        paint(false, true);
        CHECK_FOR(canvas.At(middle, height - 1) == palette.control, at);
        CHECK_FOR(canvas.At(middle, height - 2 * scale) == palette.control, at);
        CHECK_FOR(canvas.At(middle, height - 2 * scale - 1) == kField, at);
        CHECK_FOR(canvas.At(0, height - 1) == kHostColor, at);
        CHECK_FOR(canvas.At(width - 1, height - 1) == kHostColor, at);
        CHECK_FOR(Near(canvas.At(middle, 0), outline), at);
        CHECK_FOR(Near(canvas.At(0, height / 2), outline), at);

        // A field that takes no text has the outline alone.
        paint(true, false);
        CHECK_FOR(Near(canvas.At(middle, height - 1), outline), at);
        CHECK_FOR(Near(canvas.At(middle, 0), outline), at);
        paint(true, true);
        CHECK_FOR(Near(canvas.At(middle, height - 1), outline), at);

        // A part in another color, as the arrow of a list with a field has under the
        // pointer: round where the field is, and under the outline and the line.
        constexpr COLORREF kTone = RGB(90, 160, 70);
        const int from = width - 20 * scale;
        const auto paintToned = [&](bool focused) {
            ui::EditBoxFrame frame{kHostColor, kField, false, focused};
            frame.toned = {from, 0, width, height};
            frame.tone = kTone;
            ui::PaintEditBoxFrame(canvas.dc(), canvas.rect(), frame, palette, dpi);
        };
        paintToned(false);
        CHECK_FOR(canvas.At(from, height / 2) == kTone, at);
        CHECK_FOR(canvas.At(from - 1, height / 2) == kField, at);
        CHECK_FOR(canvas.At(width - scale - 1, height / 2) == kTone, at);
        CHECK_FOR(canvas.At(from + 4, scale) == kTone, at);
        CHECK_FOR(canvas.At(from + 4, height - scale - 1) == kTone, at);
        CHECK_FOR(
            Near(canvas.At(from + 4, 0), chrome::Mix(kTone, RGB(0, 0, 0), ui::kButtonEdgeAlpha)),
            at);
        CHECK_FOR(canvas.At(width - 1, 0) == kHostColor, at);
        CHECK_FOR(canvas.At(width - 1, height - 1) == kHostColor, at);
        CHECK_FOR(canvas.At(middle, height / 2) == kField, at);
        CHECK_FOR(canvas.At(middle, height - 1) == restLine, at);
        paintToned(true);
        CHECK_FOR(canvas.At(from + 4, height - 1) == palette.control, at);
        CHECK_FOR(canvas.At(from + 4, height - 2 * scale - 1) == kTone, at);
    }
}

TEST(EditBoxWearsItsFrameAroundALineOfText) {
    const chrome::Palette palette = chrome::CurrentPalette();
    const bool ran = OnHiddenDesktop([&palette] {
        Host host(palette.base);
        CHECK(host.Create());
        const HWND edit =
            host.AddChild(WC_EDITW, L"Some words to press on", ES_AUTOHSCROLL, 10, 10);
        ui::StyleEditBox(edit);
        const bool systemBorder = (GetWindowLongPtrW(edit, GWL_EXSTYLE) & WS_EX_CLIENTEDGE) != 0;
        CHECK(systemBorder == palette.highContrast);
        if (palette.highContrast) {
            return;  // the system draws the field there
        }
        const int dpi = static_cast<int>(GetDpiForWindow(edit));
        const auto px = [dpi](int logical) { return MulDiv(logical, dpi, 96); };
        const int width = px(160);
        const int height = px(24);
        MoveWindow(edit, 0, 0, width, height, FALSE);
        host.Show(width, height);
        host.ShowKeyboardCues(false);  // the line of the focus does not wait for them
        PaintPending();

        const auto lineOf = [](HFONT font) {
            const HDC dc = GetDC(nullptr);
            const HGDIOBJ previous = SelectObject(dc, font);
            TEXTMETRICW metrics{};
            GetTextMetricsW(dc, &metrics);
            SelectObject(dc, previous);
            ReleaseDC(nullptr, dc);
            return static_cast<int>(metrics.tmHeight);
        };
        // Where the control has its text, measured from its own corner.
        const auto textArea = [&] {
            RECT client{};
            GetClientRect(edit, &client);
            MapWindowPoints(edit, host.hwnd(), reinterpret_cast<POINT*>(&client), 2);
            return client;
        };

        // The text has one line in the middle of the height, with the font
        // that the control starts with and with one given to it later.
        const auto system = static_cast<HFONT>(GetStockObject(SYSTEM_FONT));
        const auto font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        CHECK(lineOf(system) != lineOf(font));
        RECT text = textArea();
        CHECK(text.bottom - text.top == lineOf(system));
        SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
        const int line = lineOf(font);
        text = textArea();
        CHECK(text.bottom - text.top == line);
        CHECK(text.top == (height - line) / 2);
        CHECK(text.left == px(2) && text.right == width - px(2));
        PaintPending();

        Canvas canvas(width, height);
        const auto print = [&] {
            SendMessageW(edit, WM_PRINT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND);
        };
        // How much of the frame the screen shows differently from what the
        // control prints now. The text is left out: the caret blinks there.
        const auto staleFrame = [&] {
            Canvas shown(width, height);
            const HDC screen = GetWindowDC(edit);
            BitBlt(shown.dc(), 0, 0, width, height, screen, 0, 0, SRCCOPY);
            ReleaseDC(edit, screen);
            print();
            const std::vector<DWORD> before = shown.Pixels();
            const std::vector<DWORD> after = canvas.Pixels();
            int stale = 0;
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    const POINT at{x, y};
                    if (!PtInRect(&text, at)) {
                        const size_t index = static_cast<size_t>(y) * width + x;
                        stale += before[index] != after[index];
                    }
                }
            }
            return stale;
        };

        // At rest: the frame in the color of the field, round at the corners,
        // where the parent shows, and the text printed in its place.
        const COLORREF field = GetSysColor(COLOR_WINDOW);
        const COLORREF outline = chrome::Mix(field, RGB(0, 0, 0), ui::kButtonEdgeAlpha);
        const int middle = width / 2;
        CHECK(staleFrame() == 0);
        CHECK(canvas.At(0, 0) == palette.base);
        CHECK(canvas.At(width - 1, height - 1) == palette.base);
        CHECK(Near(canvas.At(middle, 0), outline));
        CHECK(canvas.At(middle, text.top - 1) == field);
        CHECK(canvas.At(middle, text.bottom) == field);
        const COLORREF restLine = canvas.At(middle, height - 1);
        CHECK(Apart(restLine, outline) > 60);
        CHECK(restLine != palette.control);
        const auto textShown = [&] {
            for (int y = text.top; y < text.bottom; ++y) {
                for (int x = text.left; x < text.right; ++x) {
                    if (Apart(canvas.At(x, y), field) > 100) {
                        return true;
                    }
                }
            }
            return false;
        };
        const bool textAtRest = textShown();
        CHECK(textAtRest);
        // Whether the screen has the text at this moment.
        const auto textOnScreen = [&] {
            Canvas shown(width, height);
            const HDC screen = GetWindowDC(edit);
            BitBlt(shown.dc(), 0, 0, width, height, screen, 0, 0, SRCCOPY);
            ReleaseDC(edit, screen);
            const std::vector<DWORD> pixels = shown.Pixels();
            for (int y = text.top; y < text.bottom; ++y) {
                for (int x = text.left; x < text.right; ++x) {
                    const DWORD pixel = pixels[static_cast<size_t>(y) * width + x];
                    if (Apart(RGB(GetBValue(pixel), GetGValue(pixel), GetRValue(pixel)), field) >
                        100) {
                        return true;
                    }
                }
            }
            return false;
        };
        const bool textOnScreenAtRest = textOnScreen();
        CHECK(textOnScreenAtRest);

        // The pointer changes nothing about the frame, when it comes and when
        // the system reports it gone: it is not really there.
        SendMessageW(edit, WM_MOUSEMOVE, 0, MAKELPARAM(px(40), 2));
        CHECK(staleFrame() == 0);
        PaintPending();
        CHECK(staleFrame() == 0);
        CHECK(canvas.At(middle, height - 1) == restLine);

        // The line of the focus comes with the focus, on the screen too and at
        // once, and goes with it. The frame is drawn around the text, which
        // stays on the screen all the while.
        SetFocus(edit);
        CHECK(GetFocus() == edit);
        CHECK(staleFrame() == 0);
        CHECK(canvas.At(middle, height - 1) == palette.control);
        CHECK(canvas.At(middle, height - px(2)) == palette.control);
        CHECK(canvas.At(middle, height - px(2) - 1) == field);
        CHECK(Near(canvas.At(middle, 0), outline));
        SetFocus(host.hwnd());
        const bool textOnScreenAfterTheFocus = textOnScreen();
        CHECK(textOnScreenAfterTheFocus);
        CHECK(staleFrame() == 0);
        CHECK(canvas.At(middle, height - 1) == restLine);

        // A press on the frame, above the line of text, is a press on the text.
        RECT bounds{};
        GetWindowRect(edit, &bounds);
        CHECK(SendMessageW(edit, WM_NCHITTEST, 0,
                           MAKELPARAM(bounds.left + px(40), bounds.top + 1)) == HTCLIENT);
        SendMessageW(edit, EM_SETSEL, 0, 0);
        SendMessageW(edit, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(px(40), -2));
        SendMessageW(edit, WM_LBUTTONUP, 0, MAKELPARAM(px(40), -2));
        DWORD from = 0;
        DWORD to = 0;
        SendMessageW(edit, EM_GETSEL, reinterpret_cast<WPARAM>(&from),
                     reinterpret_cast<LPARAM>(&to));
        CHECK(from == to && from > 0);
        CHECK(GetFocus() == edit);
        SetFocus(host.hwnd());

        // A field that takes no text has the color that the parent gives a
        // label and no line, at once as well.
        EnableWindow(edit, FALSE);
        CHECK(staleFrame() == 0);
        CHECK(canvas.At(middle, text.top - 1) == palette.base);
        CHECK(Near(canvas.At(middle, height - 1),
                   chrome::Mix(palette.base, RGB(0, 0, 0), ui::kButtonEdgeAlpha)));
        EnableWindow(edit, TRUE);
        CHECK(staleFrame() == 0);
        CHECK(canvas.At(middle, height - 1) == restLine);

        // The frame stays the program's when the colors of the system change.
        SendMessageW(edit, WM_SYSCOLORCHANGE, 0, 0);
        SendMessageW(edit, WM_THEMECHANGED, 0, 0);
        CHECK(!(GetWindowLongPtrW(edit, GWL_EXSTYLE) & WS_EX_CLIENTEDGE));
        const RECT textThen = textArea();
        CHECK(EqualRect(&text, &textThen));
        PaintPending();
        CHECK(staleFrame() == 0);

        // In a higher control the text is still in the middle. In one too low
        // for it the text gives way to the outline and to the line below.
        MoveWindow(edit, 0, 0, width, px(40), TRUE);
        text = textArea();
        CHECK(text.bottom - text.top == line);
        CHECK(text.top == (px(40) - line) / 2);
        MoveWindow(edit, 0, 0, width, line, TRUE);
        text = textArea();
        CHECK(text.top >= 1 && text.bottom <= line - px(2));
        CHECK(text.bottom > text.top);
        MoveWindow(edit, 0, 0, 2, 2, TRUE);
        text = textArea();
        CHECK(text.right >= text.left && text.bottom >= text.top);

        // Asked for its client area alone, the control prints the text only.
        MoveWindow(edit, 0, 0, width, height, TRUE);
        const RECT all = canvas.rect();
        FillRect(canvas.dc(), &all, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        SendMessageW(edit, WM_PRINT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
        CHECK(canvas.At(middle, height - 1) == RGB(0, 0, 0));
    });
    CHECK(ran);
}

TEST(ButtonIsDrawnOnlyBeforeTheSystemWould) {
    Host host;
    CHECK(host.Create());
    const HWND button = host.AddChild(WC_BUTTONW, L"OK", BS_PUSHBUTTON, 90, 30);
    Canvas canvas(90, 30);
    NMCUSTOMDRAW draw = PrePaint(button, canvas, 0);
    draw.dwDrawStage = CDDS_POSTPAINT;
    CHECK(ui::DrawPushButton(draw, chrome::CurrentPalette(), false) == CDRF_DODEFAULT);
    // A button without an area draws nothing and still stops the system.
    draw = PrePaint(button, canvas, 0);
    draw.rc = RECT{0, 0, 0, 0};
    chrome::Palette palette = chrome::CurrentPalette();
    palette.highContrast = false;
    CHECK(ui::DrawPushButton(draw, palette, false) == CDRF_SKIPDEFAULT);
    palette.highContrast = true;
    CHECK(ui::DrawPushButton(PrePaint(button, canvas, 0), palette, true) == CDRF_DODEFAULT);
}

TEST(FocusRingLiesInsideItsRectangle) {
    const chrome::Palette palette = chrome::CurrentPalette();
    Canvas canvas(60, 40);
    const RECT all = canvas.rect();
    const HBRUSH back = CreateSolidBrush(kHostColor);
    FillRect(canvas.dc(), &all, back);
    DeleteObject(back);
    chrome::DrawFocusRing(canvas.dc(), RECT{10, 10, 50, 30}, 4, palette, 96);
    CHECK(canvas.At(30, 10) == palette.text);
    CHECK(canvas.At(30, 11) == palette.text);
    CHECK(canvas.At(30, 9) == kHostColor);
    CHECK(canvas.At(30, 20) == kHostColor);  // the middle is left alone
    CHECK(canvas.At(9, 20) == kHostColor);
    CHECK(canvas.At(10, 20) == palette.text);
    const COLORREF inner = palette.highContrast ? palette.base : RGB(255, 255, 255);
    CHECK(canvas.At(30, 12) == inner);
    CHECK(canvas.At(30, 13) == kHostColor);
}

// The controls take their black and their white from the palette, and the tones of the bars
// are mixed from the two. The numbers are what the windows looked like before the palette
// had them: whoever changes one changes the look of every window.
TEST(PaletteHasBlackInkAndWhitePaperWithoutAContrastTheme) {
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;  // ContrastThemeGivesThePaletteItsTextAsInkAndItsBarsAsPaper has that one
    }
    CHECK(palette.ink == RGB(0, 0, 0));
    CHECK(palette.paper == RGB(255, 255, 255));
    CHECK(palette.disabledFace == RGB(249, 249, 249));
    CHECK(palette.base == RGB(243, 243, 243));
    CHECK(palette.hover == RGB(229, 229, 229));
    CHECK(palette.pressed == RGB(216, 216, 216));
    CHECK(palette.track == RGB(138, 138, 138));
    CHECK(palette.card == RGB(253, 253, 253));
    CHECK(chrome::DisabledText(palette) == RGB(155, 155, 155));
    // What Windows has for a field, and the disc of a thumb and the dot of a handle as ever.
    CHECK(palette.thumb == RGB(255, 255, 255));
    CHECK(palette.field == GetSysColor(COLOR_WINDOW));
    CHECK(palette.fieldText == GetSysColor(COLOR_WINDOWTEXT));
    CHECK(palette.handle == palette.control);
}

// In the dark palette a plain button is lighter than what lies behind it, on the bars and on
// a sheet alike, and lighter again under the pointer and when pressed, each time by a step
// that shows.
TEST(DarkPlainButtonStandsOutFromWhatLiesBehindItInEveryState) {
    const test::DarkPalette dark;
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    for (const COLORREF behind : {palette.base, palette.card}) {
        ui::ButtonState state;
        const int ground = GetRValue(behind);
        const int rest = GetRValue(ui::PlainButtonColor(state, palette, behind));
        state.hot = true;
        const int hot = GetRValue(ui::PlainButtonColor(state, palette, behind));
        state.pressed = true;
        const int pressed = GetRValue(ui::PlainButtonColor(state, palette, behind));
        ui::ButtonState off;
        off.disabled = true;
        const int disabled = GetRValue(ui::PlainButtonColor(off, palette, behind));
        const std::wstring where =
            std::format(L"behind {}: {} {} {} {}", ground, rest, hot, pressed, disabled);
        CHECK_FOR(rest - ground >= 10, where);
        CHECK_FOR(hot - rest >= 12, where);
        CHECK_FOR(pressed - hot >= 12, where);
        CHECK_FOR(disabled > ground && disabled < rest, where);
    }
}

TEST(DarkMainButtonDarkensUnderThePointerAndMoreWhenPressed) {
    const test::DarkPalette dark;
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    Host host(palette.base);
    CHECK(host.Create());
    const HWND button = host.AddChild(WC_BUTTONW, L"OK", BS_DEFPUSHBUTTON, 90, 30);
    Canvas canvas(90, 30);
    const auto light = [](COLORREF color) {
        return GetRValue(color) + GetGValue(color) + GetBValue(color);
    };
    CHECK(ui::DrawPushButton(PrePaint(button, canvas, 0), palette, true) == CDRF_SKIPDEFAULT);
    const COLORREF rest = canvas.At(8, 15);
    CHECK(rest == palette.control);
    // The caption is dark on the light button.
    bool darkCaption = false;
    for (int x = 30; x < 60 && !darkCaption; ++x) {
        for (int y = 8; y < 22 && !darkCaption; ++y) {
            darkCaption = light(canvas.At(x, y)) < light(palette.control) / 3;
        }
    }
    CHECK(darkCaption);
    ui::DrawPushButton(PrePaint(button, canvas, CDIS_HOT), palette, true);
    const COLORREF hot = canvas.At(8, 15);
    ui::DrawPushButton(PrePaint(button, canvas, CDIS_SELECTED), palette, true);
    const COLORREF pressed = canvas.At(8, 15);
    CHECK(light(hot) < light(rest) && light(pressed) < light(hot));
}

TEST(DarkCheckBoxIsALightOutlineAroundADarkerBox) {
    const test::DarkPalette dark;
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    const auto render = [&palette](const Canvas& canvas, const ui::CheckBoxStatus& status) {
        chrome::FillSolidRect(canvas.dc(), canvas.rect(), palette.card);
        ui::PaintCheckBoxMark(canvas.dc(), RECT{0, 0, 16, 16}, status, palette.card, palette, 96);
    };
    const Canvas empty(16, 16);
    render(empty, {ui::CheckMark::None, false, false, false});
    CHECK(GetRValue(empty.At(8, 8)) < GetRValue(palette.card));
    CHECK(GetRValue(empty.At(8, 0)) > GetRValue(palette.card) + 40);
    const Canvas checked(16, 16);
    render(checked, {ui::CheckMark::Check, false, false, false});
    CHECK(checked.At(3, 3) == palette.control);
    // A disabled box is fainter than both.
    const Canvas disabled(16, 16);
    render(disabled, {ui::CheckMark::None, false, false, true});
    CHECK(GetRValue(disabled.At(8, 0)) < GetRValue(empty.At(8, 0)));
}

TEST(DarkSliderThumbIsAGrayDiscWithADarkRim) {
    const test::DarkPalette dark;
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    const Canvas canvas(24, 24);
    chrome::FillSolidRect(canvas.dc(), canvas.rect(), palette.card);
    chrome::DrawSliderThumb(canvas.dc(), RECT{2, 2, 22, 22}, 10, palette.control, palette, 1);
    CHECK(canvas.At(12, 12) == palette.control);
    CHECK(canvas.At(12, 4) == palette.thumb);
    CHECK(GetRValue(canvas.At(12, 2)) < GetRValue(palette.thumb));
    CHECK(GetRValue(palette.thumb) > GetRValue(palette.card));
}

TEST(DarkFocusRingIsLightWithADarkLineInside) {
    const test::DarkPalette dark;
    const chrome::Palette palette = chrome::CurrentPalette();
    if (palette.highContrast) {
        return;
    }
    const Canvas canvas(60, 40);
    chrome::FillSolidRect(canvas.dc(), canvas.rect(), palette.base);
    chrome::DrawFocusRing(canvas.dc(), RECT{10, 10, 50, 30}, 4, palette, 96);
    CHECK(canvas.At(30, 10) == RGB(255, 255, 255));
    CHECK(canvas.At(30, 11) == RGB(255, 255, 255));
    CHECK(canvas.At(30, 12) == RGB(0, 0, 0));
    CHECK(canvas.At(30, 20) == palette.base);
}

TEST(HairlineThickensAtTwiceTheScale) {
    CHECK(chrome::HairlineWidth(96) == 1);
    CHECK(chrome::HairlineWidth(144) == 1);
    CHECK(chrome::HairlineWidth(191) == 1);
    CHECK(chrome::HairlineWidth(192) == 2);
    CHECK(chrome::HairlineWidth(288) == 3);
}

namespace {

LOGFONTW TextFont(const wchar_t* face, LONG height) {
    LOGFONTW font{};
    font.lfHeight = height;
    font.lfWeight = FW_NORMAL;
    font.lfCharSet = DEFAULT_CHARSET;
    wcscpy_s(font.lfFaceName, face);
    return font;
}

// What the system really draws with when asked for the font.
struct GivenFont {
    std::wstring face;
    LONG weight = 0;
};

GivenFont Given(const LOGFONTW& font) {
    GivenFont given;
    const HFONT created = CreateFontIndirectW(&font);
    const HDC dc = CreateCompatibleDC(nullptr);
    const HGDIOBJ previous = SelectObject(dc, created);
    wchar_t face[LF_FACESIZE]{};
    GetTextFaceW(dc, LF_FACESIZE, face);
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    SelectObject(dc, previous);
    DeleteDC(dc);
    DeleteObject(created);
    given.face = face;
    given.weight = metrics.tmWeight;
    return given;
}

}  // namespace

TEST(HeadingFontIsTheSemiboldCutOfTheFamily) {
    const LOGFONTW text = TextFont(L"Segoe UI", -12);
    const LOGFONTW heading = chrome::HeadingFont(text);
    CHECK(std::wstring(heading.lfFaceName) == L"Segoe UI Semibold");
    CHECK(heading.lfWeight == FW_SEMIBOLD);
    CHECK(heading.lfHeight == text.lfHeight);
    // The system has that cut and draws with it. A face that it makes up by
    // thickening the regular one reports the weight of a bold face.
    const GivenFont given = Given(heading);
    CHECK(given.face == L"Segoe UI Semibold");
    CHECK(given.weight == FW_SEMIBOLD);
}

TEST(HeadingFontIsTheBoldFaceOfAFamilyWithoutASemibold) {
    const LOGFONTW heading = chrome::HeadingFont(TextFont(L"Tahoma", -15));
    CHECK(std::wstring(heading.lfFaceName) == L"Tahoma");
    CHECK(heading.lfWeight == FW_BOLD);
    CHECK(heading.lfHeight == -15);
    const GivenFont given = Given(heading);
    CHECK(given.face == L"Tahoma");
    CHECK(given.weight == FW_BOLD);

    // A name that leaves no room for the name of the cut stays as it is.
    const wchar_t* const longName = L"A family with a long name";
    const LOGFONTW kept = chrome::HeadingFont(TextFont(longName, -12));
    CHECK(std::wstring(kept.lfFaceName) == longName);
    CHECK(kept.lfWeight == FW_BOLD);
}
